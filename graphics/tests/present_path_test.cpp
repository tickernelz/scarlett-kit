#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <vector>
#include <algorithm>
#define __in_ecount_opt(x)
#include "d3d12_xs.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT(D3DAPI* sk_pfn_vm_config)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("PP: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } } while (0)

static const UINT sk_width = 640;
static const UINT sk_height = 360;
static const UINT64 sk_copy_bytes = 32ull << 20;

struct sk_ctx
{
    HWND window;
    ID3D12Device11* dev;
    ID3D12CommandQueue* queue;
    ID3D12Fence* fence;
    UINT64 fence_value;
    ID3D12CommandAllocator* alloc[2];
    ID3D12GraphicsCommandList6* list[2];
    ID3D12Resource* target;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv;
    bool target_is_rt;
};

static LRESULT CALLBACK sk_wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

static HWND sk_create_window(HINSTANCE instance)
{
    WNDCLASSW wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = sk_wnd_proc;
    wc.hInstance = instance;
    wc.lpszClassName = L"scarlett-kit-present-path";
    if (!RegisterClassW(&wc))
        return nullptr;
    RECT rc = { 0, 0, static_cast<LONG>(sk_width), static_cast<LONG>(sk_height) };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowExW(0, L"scarlett-kit-present-path", L"scarlett-kit present path", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left,
        rc.bottom - rc.top, nullptr, nullptr, instance, nullptr);
    if (hwnd)
    {
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
    }
    return hwnd;
}

static void sk_pump_for(UINT ms)
{
    const ULONGLONG end = GetTickCount64() + ms;
    do
    {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(5);
    } while (GetTickCount64() < end);
}

static UINT sk_env_uint(const char* name, UINT fallback)
{
    char text[32];
    const DWORD n = GetEnvironmentVariableA(name, text, sizeof(text));
    return (n > 0 && n < sizeof(text)) ? static_cast<UINT>(atoi(text)) : fallback;
}

static double sk_now_ms(void)
{
    static LARGE_INTEGER freq;
    if (!freq.QuadPart)
        QueryPerformanceFrequency(&freq);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);
}

static void sk_spin_ms(double ms)
{
    const double end = sk_now_ms() + ms;
    while (sk_now_ms() < end)
        YieldProcessor();
}

static bool sk_capture_center(HWND hwnd, uint8_t rgb[3])
{
    HDC window_dc = GetDC(hwnd);
    HDC mem_dc = CreateCompatibleDC(window_dc);
    HBITMAP bmp = CreateCompatibleBitmap(window_dc, sk_width, sk_height);
    HBITMAP old = static_cast<HBITMAP>(SelectObject(mem_dc, bmp));
    const bool copied = BitBlt(mem_dc, 0, 0, sk_width, sk_height, window_dc, 0, 0, SRCCOPY) != 0;
    BITMAPINFOHEADER header;
    memset(&header, 0, sizeof(header));
    header.biSize = sizeof(header);
    header.biWidth = sk_width;
    header.biHeight = -static_cast<LONG>(sk_height);
    header.biPlanes = 1;
    header.biBitCount = 32;
    header.biCompression = BI_RGB;
    std::vector<uint8_t> pixels(static_cast<size_t>(sk_width) * sk_height * 4);
    const int lines = copied ? GetDIBits(mem_dc, bmp, 0, sk_height, pixels.data(), reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS) : 0;
    SelectObject(mem_dc, old);
    DeleteObject(bmp);
    DeleteDC(mem_dc);
    ReleaseDC(hwnd, window_dc);
    if (lines != static_cast<int>(sk_height))
        return false;
    const uint8_t* p = &pixels[(static_cast<size_t>(sk_height / 2) * sk_width + sk_width / 2) * 4];
    rgb[0] = p[2];
    rgb[1] = p[1];
    rgb[2] = p[0];
    return true;
}

static bool sk_color_matches(const uint8_t rgb[3], const float color[4])
{
    for (int i = 0; i < 3; ++i)
    {
        const int expected = static_cast<int>(color[i] * 255.0f + 0.5f);
        if (abs(static_cast<int>(rgb[i]) - expected) > 3)
            return false;
    }
    return true;
}

static void sk_wait_idle(sk_ctx& c)
{
    ++c.fence_value;
    CHECK(SUCCEEDED(c.queue->Signal(c.fence, c.fence_value)));
    HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    CHECK(SUCCEEDED(c.fence->SetEventOnCompletion(c.fence_value, ev)));
    CHECK(WaitForSingleObject(ev, 30000) == WAIT_OBJECT_0);
    CloseHandle(ev);
}

static void sk_transition(ID3D12GraphicsCommandList6* list, ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER barrier;
    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = before;
    barrier.Transition.StateAfter = after;
    list->ResourceBarrier(1, &barrier);
}

static ID3D12CommandList* sk_record_clear(sk_ctx& c, UINT which, const float color[4])
{
    ID3D12GraphicsCommandList6* list = c.list[which];
    CHECK(SUCCEEDED(c.alloc[which]->Reset()));
    CHECK(SUCCEEDED(list->Reset(c.alloc[which], nullptr)));
    if (!c.target_is_rt)
        sk_transition(list, c.target, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    list->OMSetRenderTargets(1, &c.rtv, FALSE, nullptr);
    list->ClearRenderTargetView(c.rtv, color, 0, nullptr);
    sk_transition(list, c.target, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    c.target_is_rt = false;
    CHECK(SUCCEEDED(list->Close()));
    return list;
}

static HRESULT sk_present(sk_ctx& c)
{
    ID3D12Resource* resources[1] = { c.target };
    D3D12XBOX_PRESENT_PLANE_PARAMETERS plane;
    memset(&plane, 0, sizeof(plane));
    plane.ResourceCount = 1;
    plane.ppResources = resources;
    plane.ColorSpace = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
    plane.ScaleFilter = D3D12XBOX_PRESENT_PLANE_SCALE_FILTER_DEFAULT;
    D3D12XBOX_PRESENT_PARAMETERS present;
    memset(&present, 0, sizeof(present));
    return c.queue->PresentX(1, &plane, &present);
}

static void sk_test_rotation(sk_ctx& c)
{
    static const float colors[8][4] = {
        { 1.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 0.0f, 1.0f },
        { 1.0f, 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.5f, 0.25f, 0.75f, 1.0f },
    };
    UINT matched = 0;
    for (UINT frame = 0; frame < 8; ++frame)
    {
        sk_wait_idle(c);
        ID3D12CommandList* list = sk_record_clear(c, 0, colors[frame]);
        c.queue->ExecuteCommandLists(1, &list);
        const HRESULT hr = sk_present(c);
        CHECK(SUCCEEDED(hr));
        sk_pump_for(200);
        uint8_t rgb[3] = {};
        const bool captured = sk_capture_center(c.window, rgb);
        const bool ok = captured && sk_color_matches(rgb, colors[frame]);
        matched += ok ? 1 : 0;
        printf("PP: rotation frame=%u PresentX hr=0x%08lx expected=%.2f,%.2f,%.2f captured=%u,%u,%u ok=%d\n", frame, (unsigned long)hr, colors[frame][0], colors[frame][1],
            colors[frame][2], rgb[0], rgb[1], rgb[2], ok ? 1 : 0);
    }
    printf("PP: rotation result: %u/8 presented frames show their own colour\n", matched);
    CHECK(matched == 8);
}

static ID3D12Resource* sk_create_buffer(sk_ctx& c)
{
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = sk_copy_bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* buffer = nullptr;
    const HRESULT hr = c.dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&buffer));
    CHECK(SUCCEEDED(hr) && buffer);
    return buffer;
}

static void sk_test_overlap(sk_ctx& c)
{
    ID3D12Resource* src = sk_create_buffer(c);
    ID3D12Resource* dst = sk_create_buffer(c);
    ID3D12CommandAllocator* heavy_alloc = nullptr;
    CHECK(SUCCEEDED(c.dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&heavy_alloc))));
    D3D12XBOX_COMMAND_LIST_DESC list_desc = { D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS, 1, 0 };
    ID3D12GraphicsCommandList6* heavy = nullptr;
    CHECK(SUCCEEDED(c.dev->CreateCommandListX(&list_desc, heavy_alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&heavy))));
    if (!src || !dst || !heavy)
        return;
    heavy->Close();
    double gpu_ms = 0.0;
    UINT copies = 16;
    for (; copies <= 8192; copies *= 2)
    {
        sk_wait_idle(c);
        CHECK(SUCCEEDED(heavy_alloc->Reset()));
        CHECK(SUCCEEDED(heavy->Reset(heavy_alloc, nullptr)));
        for (UINT i = 0; i < copies; ++i)
            heavy->CopyBufferRegion(dst, 0, src, 0, sk_copy_bytes);
        CHECK(SUCCEEDED(heavy->Close()));
        ID3D12CommandList* lists[1] = { heavy };
        const double t0 = sk_now_ms();
        c.queue->ExecuteCommandLists(1, lists);
        sk_wait_idle(c);
        gpu_ms = sk_now_ms() - t0;
        if (gpu_ms >= 40.0)
            break;
    }
    printf("PP: overlap calibration: %u copies of %llu MiB take %.2f ms of GPU time\n", copies, (unsigned long long)(sk_copy_bytes >> 20), gpu_ms);
    CHECK(gpu_ms >= 20.0);
    static const float shown[4] = { 0.25f, 0.5f, 1.0f, 1.0f };
    static const float poison[4] = { 1.0f, 0.5f, 0.0f, 1.0f };
    sk_wait_idle(c);
    ID3D12CommandList* lists[2] = { heavy, sk_record_clear(c, 0, shown) };
    c.queue->ExecuteCommandLists(2, lists);
    const double t1 = sk_now_ms();
    const HRESULT hr = sk_present(c);
    const double present_ms = sk_now_ms() - t1;
    ID3D12CommandList* after = sk_record_clear(c, 1, poison);
    c.queue->ExecuteCommandLists(1, &after);
    sk_wait_idle(c);
    sk_pump_for(300);
    uint8_t rgb[3] = {};
    const bool captured = sk_capture_center(c.window, rgb);
    const bool shown_ok = captured && sk_color_matches(rgb, shown);
    printf("PP: overlap PresentX hr=0x%08lx cpu=%.2f ms with %.2f ms of queued GPU work, presented=%u,%u,%u expected=%.2f,%.2f,%.2f ok=%d\n", (unsigned long)hr, present_ms, gpu_ms,
        rgb[0], rgb[1], rgb[2], shown[0], shown[1], shown[2], shown_ok ? 1 : 0);
    CHECK(SUCCEEDED(hr));
    CHECK(present_ms < gpu_ms / 4.0);
    CHECK(shown_ok);
    heavy->Release();
    heavy_alloc->Release();
    src->Release();
    dst->Release();
}

static void sk_test_clock(sk_ctx& c)
{
    const UINT warmup = 30;
    const UINT frames = sk_env_uint("PP_CLOCK_FRAMES", 300);
    CHECK(SUCCEEDED(c.dev->SetFrameIntervalX(nullptr, 33333, 3, D3D12XBOX_FRAME_INTERVAL_FLAG_NONE)));
    CHECK(SUCCEEDED(c.dev->ScheduleFrameEventX(D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, D3D12XBOX_SCHEDULE_FRAME_EVENT_FLAG_NONE)));
    CHECK(SUCCEEDED(c.dev->ScheduleFrameEventX(D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP, 0, nullptr, D3D12XBOX_SCHEDULE_FRAME_EVENT_FLAG_NONE)));
    std::vector<double> flips;
    flips.reserve(warmup + frames + 1);
    UINT failed = 0;
    for (UINT i = 0; i <= warmup + frames; ++i)
    {
        D3D12XBOX_FRAME_PIPELINE_TOKEN token = 0;
        failed += FAILED(c.dev->WaitFrameEventX(D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, D3D12XBOX_WAIT_FRAME_EVENT_FLAG_PROCESS_TOKEN_ON_TIMEOUT, &token)) ? 1 : 0;
        sk_spin_ms(10.0);
        failed += FAILED(c.dev->WaitFrameEventX(D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP, INFINITE, nullptr, D3D12XBOX_WAIT_FRAME_EVENT_FLAG_NONE, &token)) ? 1 : 0;
        flips.push_back(sk_now_ms());
        sk_spin_ms(5.0);
    }
    std::vector<double> periods;
    for (size_t i = warmup + 1; i < flips.size(); ++i)
        periods.push_back(flips[i] - flips[i - 1]);
    double sum = 0.0;
    UINT over50 = 0;
    for (double p : periods)
    {
        sum += p;
        over50 += p > 50.0 ? 1 : 0;
    }
    const double mean = sum / static_cast<double>(periods.size());
    std::sort(periods.begin(), periods.end());
    const double p99 = periods[(periods.size() * 99) / 100];
    printf("PP: clock %zu periods at 33.333 ms: mean=%.3f ms p99=%.3f ms max=%.3f ms over50=%u wait failures=%u\n", periods.size(), mean, p99, periods.back(), over50, failed);
    CHECK(failed == 0);
    CHECK(mean > 33.283 && mean < 33.383);
    CHECK(over50 == 0);
}

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    if (!shim)
    {
        printf("PP: FAIL LoadLibraryA(d3d12_xs.dll) err=%lu\n", GetLastError());
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    sk_pfn_vm_config vm_config = reinterpret_cast<sk_pfn_vm_config>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    HMODULE xmem = LoadLibraryA("xmem.dll");
    CHECK(create_device && vm_config && xmem);
    if (!create_device || !vm_config)
        return 1;
    D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
    memset(&vm, 0, sizeof(vm));
    CHECK(SUCCEEDED(vm_config(&vm)));
    sk_ctx c;
    memset(&c, 0, sizeof(c));
    c.window = sk_create_window(GetModuleHandleW(nullptr));
    CHECK(c.window != nullptr);
    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableTessellationShaderAllocations = TRUE;
    HRESULT hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&c.dev));
    printf("PP: D3D12XboxCreateDevice hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr) && c.dev);
    if (!c.dev || !c.window)
        return 1;
    D3D12_COMMAND_QUEUE_DESC direct = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 1 };
    CHECK(SUCCEEDED(c.dev->CreateCommandQueue(&direct, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&c.queue))));
    CHECK(SUCCEEDED(c.dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&c.fence))));
    D3D12XBOX_COMMAND_LIST_DESC list_desc = { D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS, 1, 0 };
    for (UINT i = 0; i < 2; ++i)
    {
        CHECK(SUCCEEDED(c.dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&c.alloc[i]))));
        CHECK(SUCCEEDED(c.dev->CreateCommandListX(&list_desc, c.alloc[i], nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&c.list[i]))));
        if (!c.list[i])
            return 1;
        c.list[i]->Close();
    }
    D3D12_DESCRIPTOR_HEAP_DESC rtv_heap_desc;
    memset(&rtv_heap_desc, 0, sizeof(rtv_heap_desc));
    rtv_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtv_heap_desc.NumDescriptors = 1;
    ID3D12DescriptorHeap* rtv_heap = nullptr;
    CHECK(SUCCEEDED(c.dev->CreateDescriptorHeap(&rtv_heap_desc, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&rtv_heap))));
    D3D12_HEAP_PROPERTIES default_hp;
    memset(&default_hp, 0, sizeof(default_hp));
    default_hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC target_desc;
    memset(&target_desc, 0, sizeof(target_desc));
    target_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    target_desc.Width = sk_width;
    target_desc.Height = sk_height;
    target_desc.DepthOrArraySize = 1;
    target_desc.MipLevels = 1;
    target_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    target_desc.SampleDesc.Count = 1;
    target_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    target_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    CHECK(SUCCEEDED(c.dev->CreateCommittedResource(&default_hp, D3D12_HEAP_FLAG_NONE, &target_desc, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_ID3D12Resource,
        reinterpret_cast<void**>(&c.target))));
    if (!rtv_heap || !c.target || !c.queue || !c.fence)
        return 1;
    c.rtv = rtv_heap->GetCPUDescriptorHandleForHeapStart();
    c.dev->CreateRenderTargetView(c.target, nullptr, c.rtv);
    c.target_is_rt = true;

    sk_test_rotation(c);
    sk_test_overlap(c);
    sk_test_clock(c);

    sk_wait_idle(c);
    printf("present_path_test: %d failure(s)\n", sk_failures);
    return sk_failures == 0 ? 0 : 1;
}
