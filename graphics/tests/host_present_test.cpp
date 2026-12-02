#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <vector>
#define __in_ecount_opt(x)
#include "d3d12_xs.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
typedef HRESULT(D3DAPI* sk_pfn_vm_config)(D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION*);
typedef ULONGLONG(*sk_pfn_u64)(void);
struct sk_kit_window
{
    UINT64 Base;
    UINT64 Size;
    UINT32 Index;
    UINT32 Reserved;
};
typedef BOOL(WINAPI* sk_pfn_window_of)(UINT64, sk_kit_window*);
typedef BOOL(WINAPI* sk_pfn_window_at)(UINT32, sk_kit_window*);

static int sk_failures;


#define CHECK(cond) do { if (!(cond)) { printf("HP: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } } while (0)

static const char* const sk_wnd_class = "scarlett-kit-host-present";
static const UINT sk_wnd_width = 640;
static const UINT sk_wnd_height = 360;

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
    wc.lpszClassName = L"scarlett-kit-host-present";
    if (!RegisterClassW(&wc))
        return nullptr;
    RECT rc = { 0, 0, static_cast<LONG>(sk_wnd_width), static_cast<LONG>(sk_wnd_height) };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowExW(0, L"scarlett-kit-host-present", L"scarlett-kit host present", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, instance, nullptr);
    if (hwnd)
    {
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
    }
    return hwnd;
}

static bool sk_save_client_bmp(HWND hwnd, const char* path)
{
    RECT rc = {};
    if (!GetClientRect(hwnd, &rc))
        return false;
    const int width = rc.right - rc.left;
    const int height = rc.bottom - rc.top;
    HDC window_dc = GetDC(hwnd);
    HDC mem_dc = CreateCompatibleDC(window_dc);
    HBITMAP bmp = CreateCompatibleBitmap(window_dc, width, height);
    HBITMAP old = static_cast<HBITMAP>(SelectObject(mem_dc, bmp));
    const bool copied = BitBlt(mem_dc, 0, 0, width, height, window_dc, 0, 0, SRCCOPY) != 0;
    BITMAPINFOHEADER header;
    memset(&header, 0, sizeof(header));
    header.biSize = sizeof(header);
    header.biWidth = width;
    header.biHeight = -height;
    header.biPlanes = 1;
    header.biBitCount = 32;
    header.biCompression = BI_RGB;
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 4);
    const int lines = copied ? GetDIBits(mem_dc, bmp, 0, height, pixels.data(), reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS) : 0;
    SelectObject(mem_dc, old);
    DeleteObject(bmp);
    DeleteDC(mem_dc);
    ReleaseDC(hwnd, window_dc);
    if (lines != height)
        return false;
    BITMAPFILEHEADER file_header;
    memset(&file_header, 0, sizeof(file_header));
    file_header.bfType = 0x4d42;
    file_header.bfOffBits = sizeof(file_header) + sizeof(header);
    file_header.bfSize = file_header.bfOffBits + static_cast<DWORD>(pixels.size());
    FILE* f = nullptr;
    fopen_s(&f, path, "wb");
    if (!f)
        return false;
    size_t distinct = 0;
    for (size_t i = 4; i < pixels.size(); i += 4)
        distinct += memcmp(&pixels[i], &pixels[0], 4) != 0;
    printf("HP: client capture %dx%d written=%d pixels_differing_from_first=%zu first=0x%02x%02x%02x\n", width, height, 1, distinct, pixels[2], pixels[1], pixels[0]);
    fwrite(&file_header, sizeof(file_header), 1, f);
    fwrite(&header, sizeof(header), 1, f);
    fwrite(pixels.data(), pixels.size(), 1, f);
    fclose(f);
    return true;
}

static void sk_pump_messages(void)
{
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

static UINT sk_env_ms(const char* name, UINT fallback)
{
    char text[32];
    DWORD n = GetEnvironmentVariableA(name, text, sizeof(text));
    text[sizeof(text) - 1] = 0;
    return (n > 0 && n < sizeof(text)) ? static_cast<UINT>(atoi(text)) : fallback;
}

struct sk_race_ctx
{
    HANDLE gate;
    ID3D12Device11* dev;
    UINT64 base;
    UINT64 offset;
    D3D12_RESOURCE_DESC1 desc;
    ID3D12Resource* out;
    HRESULT hr;
};

static DWORD WINAPI sk_race_thread(LPVOID param)
{
    sk_race_ctx* ctx = static_cast<sk_race_ctx*>(param);
    WaitForSingleObject(ctx->gate, INFINITE);
    ctx->out = nullptr;
    ctx->hr = ctx->dev->CreatePlacedResourceX1(ctx->base + ctx->offset, &ctx->desc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&ctx->out));
    return 0;
}

int main()
{
    HMODULE shim = LoadLibraryA("d3d12_xs.dll");
    if (!shim)
    {
        printf("HP: FAIL LoadLibraryA(d3d12_xs.dll) err=%lu\n", GetLastError());
        return 1;
    }
    HRESULT hr_vm = E_FAIL;
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(shim, "D3D12XboxCreateDevice"));
    if (!create_device)
    {
        printf("HP: FAIL GetProcAddress(D3D12XboxCreateDevice)\n");
        return 1;
    }
    sk_pfn_vm_config vm_config = reinterpret_cast<sk_pfn_vm_config>(GetProcAddress(shim, "D3D12ConfigureVirtualMemoryX"));
    HMODULE xmem = LoadLibraryA("xmem.dll");
    printf("HP: xmem.dll loaded=%d ConfigureVirtualMemoryX=%d\n", xmem != nullptr, vm_config != nullptr);
    CHECK(xmem != nullptr && vm_config != nullptr);
    sk_pfn_u64 arena_base = xmem ? reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_arena_base")) : nullptr;
    sk_pfn_u64 arena_size = xmem ? reinterpret_cast<sk_pfn_u64>(GetProcAddress(xmem, "xmem_kit_arena_size")) : nullptr;
    D3D12XBOX_VIRTUAL_MEMORY_CONFIGURATION vm;
    memset(&vm, 0, sizeof(vm));
    if (vm_config)
    {
        hr_vm = vm_config(&vm);
        printf("HP: D3D12ConfigureVirtualMemoryX hr=0x%08lx range=0x%llx..0x%llx\n", (unsigned long)hr_vm, (unsigned long long)vm.MinimumValidGraphicsAddress, (unsigned long long)vm.MaximumValidGraphicsAddress);
        CHECK(SUCCEEDED(hr_vm));
    }
    HWND window = sk_create_window(GetModuleHandleW(nullptr));
    printf("HP: window hwnd=%p\n", window);
    CHECK(window != nullptr);

    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = 0x20004;
    params.ProcessDebugFlags = static_cast<D3D12XBOX_PROCESS_DEBUG_FLAGS>(0x100000);
    params.GraphicsCommandQueueRingSizeBytes = 0;
    params.GraphicsScratchMemorySizeBytes = 0;
    params.ComputeScratchMemorySizeBytes = 1;
    params.DisableGeometryShaderAllocations = FALSE;
    params.DisableTessellationShaderAllocations = TRUE;

    ID3D12Device11* dev = nullptr;
    HRESULT hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&dev));
    printf("HP: D3D12XboxCreateDevice hr=0x%08lx dev=%p params.Version=0x%x\n", (unsigned long)hr, dev, params.Version);
    CHECK(SUCCEEDED(hr) && dev);
    if (!dev)
        return 1;
    CHECK(dev->Device11Function() == reinterpret_cast<D3D12Device11_Function_Table*>(dev->m_pFunction));
    const UINT64 hint = dev->SetDriverHintX(0x11f, 1);
    printf("HP: SetDriverHintX(0x11f,1)=0x%llx\n", (unsigned long long)hint);
    const LUID luid = dev->GetAdapterLuid();
    printf("HP: GetAdapterLuid low=0x%08lx high=0x%08x\n", (unsigned long)luid.LowPart, (unsigned)luid.HighPart);
    CHECK(luid.LowPart != 0 || luid.HighPart != 0);
    for (UINT heap_type = 1; heap_type <= 3; ++heap_type)
    {
        const D3D12_HEAP_PROPERTIES hp = dev->GetCustomHeapProperties(0, static_cast<D3D12_HEAP_TYPE>(heap_type));
        printf("HP: GetCustomHeapProperties(%u) type=%u cpu=%u pool=%u\n", heap_type, hp.Type, hp.CPUPageProperty, hp.MemoryPoolPreference);
        CHECK(hp.Type == D3D12_HEAP_TYPE_CUSTOM);
        CHECK(heap_type != D3D12_HEAP_TYPE_UPLOAD || (hp.CPUPageProperty == D3D12_CPU_PAGE_PROPERTY_WRITE_COMBINE && hp.MemoryPoolPreference == D3D12_MEMORY_POOL_L0));
        CHECK(heap_type != D3D12_HEAP_TYPE_READBACK || (hp.CPUPageProperty == D3D12_CPU_PAGE_PROPERTY_WRITE_BACK && hp.MemoryPoolPreference == D3D12_MEMORY_POOL_L0));
    }
    UINT inc[5];
    for (UINT t = 0; t < 5; ++t)
        inc[t] = dev->GetDescriptorHandleIncrementSize(static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(t));
    printf("HP: GetDescriptorHandleIncrementSize cbv=%u sampler=%u rtv=%u dsv=%u xs4=%u\n", inc[0], inc[1], inc[2], inc[3], inc[4]);
    CHECK(inc[0] && inc[1] && inc[2] && inc[3]);

    D3D12_COMMAND_QUEUE_DESC direct = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 1 };
    ID3D12CommandQueue* queue = nullptr;
    hr = dev->CreateCommandQueue(&direct, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&queue));
    printf("HP: CreateCommandQueue(DIRECT) hr=0x%08lx queue=%p\n", (unsigned long)hr, queue);
    CHECK(SUCCEEDED(hr) && queue);
    ID3D12CommandQueue* compute[4] = {};
    const D3D12XBOX_COMMAND_QUEUE_DESC compute_desc[4] = {
        { D3D12_COMMAND_LIST_TYPE_COMPUTE, D3D12_COMMAND_QUEUE_FLAG_NONE, 1, 0 },
        { D3D12_COMMAND_LIST_TYPE_COMPUTE, D3D12_COMMAND_QUEUE_FLAG_NONE, 0, 1 },
        { D3D12_COMMAND_LIST_TYPE_COMPUTE, D3D12_COMMAND_QUEUE_FLAG_NONE, 3, 0 },
        { D3D12_COMMAND_LIST_TYPE_COMPUTE, D3D12_COMMAND_QUEUE_FLAG_NONE, 0, 1 },
    };
    for (UINT i = 0; i < 4; ++i)
    {
        hr = dev->CreateCommandQueueX(&compute_desc[i], IID_ID3D12CommandQueue, reinterpret_cast<void**>(&compute[i]));
        printf("HP: CreateCommandQueueX(COMPUTE pipe=%u index=%u) hr=0x%08lx queue=%p\n", compute_desc[i].EngineOrPipeIndex, compute_desc[i].QueueIndex, (unsigned long)hr, compute[i]);
        CHECK(SUCCEEDED(hr) && compute[i]);
    }

    ID3D12CommandAllocator* alloc = nullptr;
    hr = dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc));
    printf("HP: CreateCommandAllocator(DIRECT) hr=0x%08lx alloc=%p\n", (unsigned long)hr, alloc);
    CHECK(SUCCEEDED(hr) && alloc);
    D3D12XBOX_COMMAND_LIST_DESC list_desc = { D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS, 1, 0 };
    ID3D12GraphicsCommandList6* list = nullptr;
    hr = dev->CreateCommandListX(&list_desc, alloc, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&list));
    printf("HP: CreateCommandListX(DIRECT flags=0x%x node=%u, IID List6) hr=0x%08lx list=%p\n", (unsigned)list_desc.Flags, list_desc.NodeMask, (unsigned long)hr, list);
    CHECK(SUCCEEDED(hr) && list);
    if (!list)
        return 1;
    list->SyncBottomOfPipeX(static_cast<D3D12XBOX_SYNC_FLAGS>(0x700000), D3D12XBOX_SYNC_CONTROL_FLAG_NONE, 0xffffffffffffff00ULL, 0);
    list->SyncTopOfPipeX(static_cast<D3D12XBOX_SYNC_FLAGS>(0xc3c0), static_cast<D3D12XBOX_SYNC_CONTROL_FLAGS>(0x80020000), 0xffffffffffffff00ULL, 0);
    printf("HP: SyncBottomOfPipeX/SyncTopOfPipeX returned\n");

    D3D12_DESCRIPTOR_HEAP_DESC rtv_heap_desc;
    memset(&rtv_heap_desc, 0, sizeof(rtv_heap_desc));
    rtv_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtv_heap_desc.NumDescriptors = 1;
    ID3D12DescriptorHeap* rtv_heap = nullptr;
    hr = dev->CreateDescriptorHeap(&rtv_heap_desc, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&rtv_heap));
    printf("HP: CreateDescriptorHeap(RTV) hr=0x%08lx heap=%p\n", (unsigned long)hr, rtv_heap);
    CHECK(SUCCEEDED(hr) && rtv_heap);
    D3D12_HEAP_PROPERTIES default_hp;
    memset(&default_hp, 0, sizeof(default_hp));
    default_hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC target_desc;
    memset(&target_desc, 0, sizeof(target_desc));
    target_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    target_desc.Width = sk_wnd_width;
    target_desc.Height = sk_wnd_height;
    target_desc.DepthOrArraySize = 1;
    target_desc.MipLevels = 1;
    target_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    target_desc.SampleDesc.Count = 1;
    target_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    target_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    ID3D12Resource* target = nullptr;
    hr = dev->CreateCommittedResource(&default_hp, D3D12_HEAP_FLAG_NONE, &target_desc, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&target));
    printf("HP: CreateCommittedResource(TEX2D %ux%u RT) hr=0x%08lx target=%p\n", sk_wnd_width, sk_wnd_height, (unsigned long)hr, target);
    CHECK(SUCCEEDED(hr) && target);
    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtv_heap->GetCPUDescriptorHandleForHeapStart();
    dev->CreateRenderTargetView(target, nullptr, rtv);
    const float teal[4] = { 0.0f, 0.75f, 0.75f, 1.0f };
    list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    list->ClearRenderTargetView(rtv, teal, 0, nullptr);
    printf("HP: OMSetRenderTargets + ClearRenderTargetView rgb=(%.2f,%.2f,%.2f)\n", teal[0], teal[1], teal[2]);
    D3D12_RESOURCE_BARRIER to_copy;
    memset(&to_copy, 0, sizeof(to_copy));
    to_copy.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    to_copy.Transition.pResource = target;
    to_copy.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    to_copy.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    to_copy.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    list->ResourceBarrier(1, &to_copy);
    printf("HP: ResourceBarrier RT->COPY_SOURCE submitted\n");
    hr = list->Close();
    printf("HP: Close hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr));
    ID3D12CommandList* lists[1] = { list };
    queue->ExecuteCommandLists(1, lists);
    printf("HP: ExecuteCommandLists submitted\n");

    ID3D12Resource* plane_resources[1] = { target };
    D3D12XBOX_PRESENT_PLANE_PARAMETERS plane;
    memset(&plane, 0, sizeof(plane));
    plane.ResourceCount = 1;
    plane.ppResources = plane_resources;
    plane.ColorSpace = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
    plane.ScaleFilter = D3D12XBOX_PRESENT_PLANE_SCALE_FILTER_DEFAULT;
    D3D12XBOX_PRESENT_PARAMETERS present;
    memset(&present, 0, sizeof(present));
    const UINT hold_ms = sk_env_ms("HP_HOLD_MS", 0);
    const UINT frames = sk_env_ms("HP_FRAMES", 1);
    for (UINT frame = 0; frame < frames; ++frame)
    {
        hr = queue->PresentX(1, &plane, &present);
        printf("HP: PresentX(PlaneCount=1, ResourceCount=1) frame=%u hr=0x%08lx\n", frame, (unsigned long)hr);
        CHECK(SUCCEEDED(hr));
        sk_pump_messages();
    }
    hr = dev->ScheduleFrameEventX(D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP, 0, nullptr, D3D12XBOX_SCHEDULE_FRAME_EVENT_FLAG_NONE);
    printf("HP: ScheduleFrameEventX(DISPLAY_FLIP) hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr));
    D3D12XBOX_FRAME_PIPELINE_TOKEN token = 0;
    hr = dev->WaitFrameEventX(D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP, 1000, nullptr, D3D12XBOX_WAIT_FRAME_EVENT_FLAG_NONE, &token);
    printf("HP: WaitFrameEventX(DISPLAY_FLIP) hr=0x%08lx token=%llu\n", (unsigned long)hr, (unsigned long long)token);
    CHECK(SUCCEEDED(hr) && token != 0);

    for (UINT elapsed = 0; elapsed < hold_ms; elapsed += 20)
    {
        sk_pump_messages();
        Sleep(20);
    }
    RECT client = {};
    GetClientRect(window, &client);
    printf("HP: client rect %ldx%ld hold_ms=%u\n", client.right, client.bottom, hold_ms);
    CHECK(client.right == sk_wnd_width && client.bottom == sk_wnd_height);
    char capture_path[MAX_PATH];
    const DWORD n = GetEnvironmentVariableA("HP_CAPTURE", capture_path, MAX_PATH);
    capture_path[MAX_PATH - 1] = 0;
    if (n > 0 && n < MAX_PATH)
    {
        const bool saved = sk_save_client_bmp(window, capture_path);
        printf("HP: client capture saved=%d path=%s\n", saved, capture_path);
        CHECK(saved);
    }
    {
        D3D12_HEAP_PROPERTIES upload_hp;
        memset(&upload_hp, 0, sizeof(upload_hp));
        upload_hp.Type = D3D12_HEAP_TYPE_UPLOAD;
        D3D12_HEAP_PROPERTIES readback_hp;
        memset(&readback_hp, 0, sizeof(readback_hp));
        readback_hp.Type = D3D12_HEAP_TYPE_READBACK;
        D3D12_RESOURCE_DESC buf_desc;
        memset(&buf_desc, 0, sizeof(buf_desc));
        buf_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        buf_desc.Width = 256;
        buf_desc.Height = 1;
        buf_desc.DepthOrArraySize = 1;
        buf_desc.MipLevels = 1;
        buf_desc.SampleDesc.Count = 1;
        buf_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ID3D12Resource* src = nullptr;
        ID3D12Resource* dst = nullptr;
        hr = dev->CreateCommittedResource(&upload_hp, D3D12_HEAP_FLAG_NONE, &buf_desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&src));
        CHECK(SUCCEEDED(hr) && src);
        hr = dev->CreateCommittedResource(&readback_hp, D3D12_HEAP_FLAG_NONE, &buf_desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&dst));
        CHECK(SUCCEEDED(hr) && dst);
        const UINT pattern[4] = { 0x53594e43u, 0x31323334u, 0x544f5021u, 0x424f5454u };
        if (src && dst)
        {
            void* mapped = nullptr;
            D3D12_RANGE range = { 0, 0 };
            CHECK(SUCCEEDED(src->Map(0, &range, &mapped)) && mapped);
            if (mapped)
            {
                for (UINT i = 0; i < 64; ++i)
                    static_cast<UINT*>(mapped)[i] = pattern[i & 3];
                src->Unmap(0, nullptr);
            }
            ID3D12CommandAllocator* alloc2 = nullptr;
            ID3D12GraphicsCommandList6* list2 = nullptr;
            CHECK(SUCCEEDED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc2))));
            CHECK(SUCCEEDED(dev->CreateCommandListX(&list_desc, alloc2, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&list2))));
            if (list2)
            {
                list2->SyncBottomOfPipeX(static_cast<D3D12XBOX_SYNC_FLAGS>(0x700000), D3D12XBOX_SYNC_CONTROL_FLAG_NONE, 0xffffffffffffff00ULL, 0);
                list2->CopyBufferRegion(dst, 0, src, 0, 256);
                list2->SyncTopOfPipeX(static_cast<D3D12XBOX_SYNC_FLAGS>(0xc3c0), static_cast<D3D12XBOX_SYNC_CONTROL_FLAGS>(0x80020000), 0xffffffffffffff00ULL, 0);
                list2->SyncBottomOfPipeX(static_cast<D3D12XBOX_SYNC_FLAGS>(0x100000), D3D12XBOX_SYNC_CONTROL_FLAG_NONE, 0xffffffffffffff00ULL, 0);
                CHECK(SUCCEEDED(list2->Close()));
                ID3D12CommandList* lists2[1] = { list2 };
                queue->ExecuteCommandLists(1, lists2);
                list2->Release();
            }
            if (alloc2)
                alloc2->Release();
            ID3D12Fence* fence = nullptr;
            CHECK(SUCCEEDED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&fence))));
            HANDLE ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            CHECK(SUCCEEDED(queue->Signal(fence, 1)));
            CHECK(SUCCEEDED(fence->SetEventOnCompletion(1, ev)));
            CHECK(WaitForSingleObject(ev, 30000) == WAIT_OBJECT_0);
            CloseHandle(ev);
            UINT got[64];
            memset(got, 0, sizeof(got));
            void* out = nullptr;
            D3D12_RANGE out_range = { 0, 256 };
            CHECK(SUCCEEDED(dst->Map(0, &out_range, &out)) && out);
            if (out)
            {
                memcpy(got, out, sizeof(got));
                D3D12_RANGE written = { 0, 0 };
                dst->Unmap(0, &written);
            }
            UINT ok_words = 0;
            for (UINT i = 0; i < 64; ++i)
                ok_words += got[i] == pattern[i & 3];
            printf("HP: barrier proof: copy after SyncBottom/SyncTop/SyncBottom, readback words correct %u/64\n", ok_words);
            CHECK(ok_words == 64);
            if (fence)
                fence->Release();
        }
        if (src)
            src->Release();
        if (dst)
            dst->Release();
    }
    {
        D3D12_RESOURCE_DESC1 arena_desc;
        memset(&arena_desc, 0, sizeof(arena_desc));
        arena_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        arena_desc.Width = 65536;
        arena_desc.Height = 1;
        arena_desc.DepthOrArraySize = 1;
        arena_desc.MipLevels = 1;
        arena_desc.SampleDesc.Count = 1;
        arena_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ID3D12Resource* placed = reinterpret_cast<ID3D12Resource*>(0x1);
        hr = dev->CreatePlacedResourceX1(0x1000, &arena_desc, D3D12_BARRIER_LAYOUT_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&placed));
        printf("HP: CreatePlacedResourceX1(addr outside arena) hr=0x%08lx placed=%p\n", (unsigned long)hr, placed);
        CHECK(hr == E_FAIL && placed == nullptr);
        hr = dev->CreatePlacedResourceX1(0x1000, &arena_desc, D3D12_BARRIER_LAYOUT_COMMON, nullptr, IID_ID3D12Resource, nullptr);
        printf("HP: CreatePlacedResourceX1(ppv=NULL) hr=0x%08lx\n", (unsigned long)hr);
        CHECK(hr == E_POINTER);
        hr = dev->CreatePlacedResourceX1(0x1000, nullptr, D3D12_BARRIER_LAYOUT_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&placed));
        printf("HP: CreatePlacedResourceX1(pDesc=NULL) hr=0x%08lx\n", (unsigned long)hr);
        CHECK(hr == E_INVALIDARG);
        hr = dev->CreatePlacedResourceX1(0x1000, &arena_desc, D3D12_BARRIER_LAYOUT_COMMON, nullptr, IID_ID3D12Fence, reinterpret_cast<void**>(&placed));
        printf("HP: CreatePlacedResourceX1(riid=Fence) hr=0x%08lx\n", (unsigned long)hr);
        CHECK(hr == E_NOINTERFACE);
        if (arena_base && arena_size && arena_base() && arena_size())
        {
            const ULONGLONG base = arena_base();
            const ULONGLONG size = arena_size();
            printf("HP: xmem arena base=0x%llx size=0x%llx\n", (unsigned long long)base, (unsigned long long)size);
            hr = dev->CreatePlacedResourceX1(base, &arena_desc, D3D12_BARRIER_LAYOUT_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&placed));
            printf("HP: CreatePlacedResourceX1(arena base, InitialLayout=COPY_DEST) hr=0x%08lx placed=%p\n", (unsigned long)hr, placed);
            CHECK((hr == S_OK && placed != nullptr) || (hr == E_FAIL && placed == nullptr));
            if (placed)
            {
                const ULONG placed_refs = placed->Release();
                printf("HP: CreatePlacedResourceX1 arena resource released refs=%lu\n", placed_refs);
                CHECK(placed_refs == 0);
            }
            CHECK(size > 0);
        }
        else
        {
            printf("HP: FAIL xmem arena is empty, arena path of CreatePlacedResourceX1 not exercised\n");
            ++sk_failures;
        }
    }
    if (xmem)
    {
        sk_pfn_window_at window_at = reinterpret_cast<sk_pfn_window_at>(GetProcAddress(xmem, "xmem_kit_window_at"));
        sk_pfn_window_of window_of = reinterpret_cast<sk_pfn_window_of>(GetProcAddress(xmem, "xmem_kit_window_of"));
        printf("HP: xmem window contract window_at=%d window_of=%d\n", window_of != nullptr, window_at != nullptr);
        sk_kit_window w0;
        sk_kit_window w1;
        memset(&w0, 0, sizeof(w0));
        memset(&w1, 0, sizeof(w1));
        const bool have0 = window_at && window_at(0, &w0);
        const bool have1 = window_at && window_at(1, &w1);
        printf("HP: window0 base=0x%llx size=0x%llx idx=%u | window1 base=0x%llx size=0x%llx idx=%u\n",
            (unsigned long long)w0.Base, (unsigned long long)w0.Size, w0.Index, (unsigned long long)w1.Base, (unsigned long long)w1.Size, w1.Index);
        if (have0 && have1)
        {
            MEMORY_BASIC_INFORMATION mb0;
            MEMORY_BASIC_INFORMATION mb1;
            memset(&mb0, 0, sizeof(mb0));
            memset(&mb1, 0, sizeof(mb1));
            VirtualQuery(reinterpret_cast<void*>(static_cast<uintptr_t>(w0.Base)), &mb0, sizeof(mb0));
            VirtualQuery(reinterpret_cast<void*>(static_cast<uintptr_t>(w1.Base)), &mb1, sizeof(mb1));
            printf("HP: window0 AllocationBase==Base:%d state=0x%lx protect=0x%lx | window1 AllocationBase==Base:%d state=0x%lx protect=0x%lx\n",
                reinterpret_cast<UINT64>(mb0.AllocationBase) == w0.Base, (unsigned long)mb0.State, (unsigned long)mb0.Protect,
                reinterpret_cast<UINT64>(mb1.AllocationBase) == w1.Base, (unsigned long)mb1.State, (unsigned long)mb1.Protect);
            CHECK(reinterpret_cast<UINT64>(mb0.AllocationBase) == w0.Base && mb0.State == MEM_COMMIT);
            CHECK(reinterpret_cast<UINT64>(mb1.AllocationBase) == w1.Base && mb1.State == MEM_COMMIT);
            CHECK(w1.Base >= w0.Base + w0.Size || w0.Base >= w1.Base + w1.Size);
            sk_kit_window probe;
            memset(&probe, 0, sizeof(probe));
            CHECK(window_of && window_of(w1.Base + 0x10000, &probe) && probe.Base == w1.Base && probe.Index == 1);
            CHECK(window_of && !window_of(w1.Base + w1.Size, &probe));
            CHECK(window_of && !window_of(0x10000, &probe));

            const UINT64 res_offset = 0x40000;
            const UINT res_bytes = 16384;
            D3D12_RESOURCE_DESC1 wdesc;
            memset(&wdesc, 0, sizeof(wdesc));
            wdesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            wdesc.Width = res_bytes;
            wdesc.Height = 1;
            wdesc.DepthOrArraySize = 1;
            wdesc.MipLevels = 1;
            wdesc.SampleDesc.Count = 1;
            wdesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            volatile UINT* cpu0 = reinterpret_cast<volatile UINT*>(static_cast<uintptr_t>(w0.Base + res_offset));
            volatile UINT* cpu1 = reinterpret_cast<volatile UINT*>(static_cast<uintptr_t>(w1.Base + res_offset));
            for (UINT i = 0; i < res_bytes / 4; ++i)
            {
                cpu0[i] = 0xA0000000u ^ (i * 2654435761u);
                cpu1[i] = 0xB0000000u ^ (i * 2654435761u);
            }
            ID3D12Resource* r0 = nullptr;
            ID3D12Resource* r1 = nullptr;
            volatile UINT* probe_area0 = reinterpret_cast<volatile UINT*>(static_cast<uintptr_t>(w0.Base + w0.Size - 65536));
            for (UINT i = 0; i < 16; ++i)
                probe_area0[i] = 0x67574152u ^ (i * 7919u);
            hr = dev->CreatePlacedResourceX1(w0.Base + res_offset, &wdesc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&r0));
            printf("HP: CreatePlacedResourceX1 window0 +0x%llx hr=0x%08lx\n", (unsigned long long)res_offset, (unsigned long)hr);
            CHECK(SUCCEEDED(hr) && r0);
            {
                UINT guard_ok = 0;
                for (UINT i = 0; i < 16; ++i)
                    guard_ok += probe_area0[i] == (0x67574152u ^ (i * 7919u));
                printf("HP: probe area (window0 last 64 KiB) preserved after the arena readback probe: %u/16 words\n", guard_ok);
                CHECK(guard_ok == 16);
            }
            {
                HANDLE gate = CreateEventW(nullptr, TRUE, FALSE, nullptr);
                CHECK(gate != nullptr);
                sk_race_ctx ctx[8];
                HANDLE threads[8];
                int ok = 0;
                for (UINT i = 0; i < 8; ++i)
                {
                    memset(&ctx[i], 0, sizeof(ctx[i]));
                    ctx[i].gate = gate;
                    ctx[i].dev = dev;
                    ctx[i].base = w1.Base;
                    ctx[i].offset = res_offset + (i + 1) * 0x10000;
                    ctx[i].desc = wdesc;
                    ctx[i].desc.Width = 4096;
                    threads[i] = CreateThread(nullptr, 0, sk_race_thread, &ctx[i], 0, nullptr);
                    CHECK(threads[i] != nullptr);
                }
                printf("HP: race: 8 threads call CreatePlacedResourceX1 on window1 (not opened yet) behind one gate\n");
                SetEvent(gate);
                for (UINT i = 0; i < 8; ++i)
                {
                    if (threads[i])
                    {
                        WaitForSingleObject(threads[i], 30000);
                        CloseHandle(threads[i]);
                    }
                    ok += SUCCEEDED(ctx[i].hr) && ctx[i].out != nullptr;
                    if (ctx[i].out)
                        ctx[i].out->Release();
                }
                CloseHandle(gate);
                printf("HP: race result: threads with S_OK and a resource %d/8 (window heap 1 must be logged exactly once by the shim)\n", ok);
                CHECK(ok == 8);
            }
            {
                ID3D12Resource* misaligned = reinterpret_cast<ID3D12Resource*>(0x1);
                hr = dev->CreatePlacedResourceX1(w1.Base + res_offset + 0x1000, &wdesc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&misaligned));
                printf("HP: CreatePlacedResourceX1 at a 4 KiB (not 64 KiB) aligned offset hr=0x%08lx placed=%p (must fail honestly, not return a resource)\n", (unsigned long)hr, misaligned);
                CHECK(FAILED(hr) && misaligned == nullptr);
            }
            hr = dev->CreatePlacedResourceX1(w1.Base + res_offset, &wdesc, D3D12_BARRIER_LAYOUT_COPY_SOURCE, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&r1));
            printf("HP: CreatePlacedResourceX1 window1 +0x%llx hr=0x%08lx\n", (unsigned long long)res_offset, (unsigned long)hr);
            CHECK(SUCCEEDED(hr) && r1);
            if (r0 && r1)
            {
                D3D12_HEAP_PROPERTIES rb;
                memset(&rb, 0, sizeof(rb));
                rb.Type = D3D12_HEAP_TYPE_READBACK;
                D3D12_RESOURCE_DESC rd;
                memset(&rd, 0, sizeof(rd));
                rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
                rd.Width = res_bytes;
                rd.Height = 1;
                rd.DepthOrArraySize = 1;
                rd.MipLevels = 1;
                rd.SampleDesc.Count = 1;
                rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
                ID3D12Resource* out0 = nullptr;
                ID3D12Resource* out1 = nullptr;
                CHECK(SUCCEEDED(dev->CreateCommittedResource(&rb, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&out0))));
                CHECK(SUCCEEDED(dev->CreateCommittedResource(&rb, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&out1))));
                ID3D12CommandAllocator* alloc3 = nullptr;
                ID3D12GraphicsCommandList6* list3 = nullptr;
                CHECK(SUCCEEDED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&alloc3))));
                CHECK(SUCCEEDED(dev->CreateCommandListX(&list_desc, alloc3, nullptr, IID_ID3D12GraphicsCommandList6, reinterpret_cast<void**>(&list3))));
                if (list3 && out0 && out1)
                {
                    list3->CopyBufferRegion(out0, 0, r0, 0, res_bytes);
                    list3->CopyBufferRegion(out1, 0, r1, 0, res_bytes);
                    CHECK(SUCCEEDED(list3->Close()));
                    ID3D12CommandList* lists3[1] = { list3 };
                    queue->ExecuteCommandLists(1, lists3);
                    ID3D12Fence* fence3 = nullptr;
                    CHECK(SUCCEEDED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&fence3))));
                    HANDLE ev3 = CreateEventW(nullptr, FALSE, FALSE, nullptr);
                    CHECK(SUCCEEDED(queue->Signal(fence3, 1)));
                    CHECK(SUCCEEDED(fence3->SetEventOnCompletion(1, ev3)));
                    CHECK(WaitForSingleObject(ev3, 30000) == WAIT_OBJECT_0);
                    CloseHandle(ev3);
                    UINT got0[res_bytes / 4];
                    UINT got1[res_bytes / 4];
                    memset(got0, 0, sizeof(got0));
                    memset(got1, 0, sizeof(got1));
                    void* p0 = nullptr;
                    void* p1 = nullptr;
                    D3D12_RANGE range = { 0, res_bytes };
                    CHECK(SUCCEEDED(out0->Map(0, &range, &p0)) && p0);
                    CHECK(SUCCEEDED(out1->Map(0, &range, &p1)) && p1);
                    if (p0)
                        memcpy(got0, p0, sizeof(got0));
                    if (p1)
                        memcpy(got1, p1, sizeof(got1));
                    UINT ok0 = 0;
                    UINT ok1 = 0;
                    UINT cross = 0;
                    for (UINT i = 0; i < res_bytes / 4; ++i)
                    {
                        ok0 += got0[i] == (0xA0000000u ^ (i * 2654435761u));
                        ok1 += got1[i] == (0xB0000000u ^ (i * 2654435761u));
                        cross += got1[i] == (0xA0000000u ^ (i * 2654435761u));
                    }
                    printf("HP: two-window readback: window0 words correct %u/%u, window1 words correct %u/%u, window1 readback matching window0 pattern %u (must be 0)\n", ok0, res_bytes / 4, ok1, res_bytes / 4, cross);
                    CHECK(ok0 == res_bytes / 4 && ok1 == res_bytes / 4 && cross == 0);
                    if (p0)
                    {
                        D3D12_RANGE wr = { 0, 0 };
                        out0->Unmap(0, &wr);
                    }
                    if (p1)
                    {
                        D3D12_RANGE wr = { 0, 0 };
                        out1->Unmap(0, &wr);
                    }
                    if (fence3)
                        fence3->Release();
                }
                if (list3)
                    list3->Release();
                if (alloc3)
                    alloc3->Release();
                if (out0)
                    out0->Release();
                if (out1)
                    out1->Release();
            }
            if (r0)
                r0->Release();
            if (r1)
                r1->Release();
        }
        else
        {
            printf("HP: FAIL xmem has no windows (window0=%d window1=%d)\n", have0, have1);
            ++sk_failures;
        }
    }
    {
        D3D12_DESCRIPTOR_HEAP_DESC svd;
        memset(&svd, 0, sizeof(svd));
        svd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        svd.NumDescriptors = 64;
        svd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        svd.NodeMask = 1;
        ID3D12DescriptorHeap* sv = nullptr;
        hr = dev->CreateDescriptorHeap(&svd, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&sv));
        printf("HP: two-sided heap CreateDescriptorHeap(CBV shader-visible 64) hr=0x%08lx\n", (unsigned long)hr);
        CHECK(SUCCEEDED(hr) && sv);
        if (sv)
        {
            const D3D12_CPU_DESCRIPTOR_HANDLE cpu0 = sv->GetCPUDescriptorHandleForHeapStart();
            const D3D12_GPU_DESCRIPTOR_HANDLE gpu0 = sv->GetGPUDescriptorHandleForHeapStart();
            const UINT inc = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            printf("HP: two-sided heap cpu0=0x%llx gpu0=0x%llx inc=%u (cpu0 must be the xmem block from XMemAlloc)\n", (unsigned long long)cpu0.ptr, (unsigned long long)gpu0.ptr, inc);
            CHECK(inc == 64);
            CHECK((gpu0.ptr >> 47) == 0);
            typedef void*(WINAPI* sk_pfn_xa)(size_t, uint64_t);
            HMODULE xm = GetModuleHandleA("xmem.dll");
            sk_pfn_xa xmem_alloc = xm ? reinterpret_cast<sk_pfn_xa>(GetProcAddress(xm, "XMemAlloc")) : nullptr;
            CHECK(xmem_alloc != nullptr);
            D3D12_HEAP_PROPERTIES hp;
            memset(&hp, 0, sizeof(hp));
            hp.Type = D3D12_HEAP_TYPE_DEFAULT;
            D3D12_RESOURCE_DESC ud;
            memset(&ud, 0, sizeof(ud));
            ud.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            ud.Width = 256;
            ud.Height = 1;
            ud.DepthOrArraySize = 1;
            ud.MipLevels = 1;
            ud.SampleDesc.Count = 1;
            ud.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            ud.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
            ID3D12Resource* uav = nullptr;
            hr = dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &ud, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&uav));
            printf("HP: two-sided heap UAV buffer hr=0x%08lx\n", (unsigned long)hr);
            CHECK(SUCCEEDED(hr) && uav);
            if (uav)
            {
                const UINT idx_a = 5;
                const UINT idx_b = 40;
                const D3D12_CPU_DESCRIPTOR_HANDLE cpu_a{ cpu0.ptr + static_cast<uint64_t>(idx_a) * inc };
                const D3D12_CPU_DESCRIPTOR_HANDLE cpu_b{ cpu0.ptr + static_cast<uint64_t>(idx_b) * inc };
                D3D12_UNORDERED_ACCESS_VIEW_DESC uv_a;
                memset(&uv_a, 0, sizeof(uv_a));
                uv_a.Format = DXGI_FORMAT_R32_UINT;
                uv_a.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
                uv_a.Buffer.FirstElement = 0;
                uv_a.Buffer.NumElements = 16;
                D3D12_UNORDERED_ACCESS_VIEW_DESC uv_b;
                memset(&uv_b, 0, sizeof(uv_b));
                uv_b.Format = DXGI_FORMAT_R32_UINT;
                uv_b.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
                uv_b.Buffer.FirstElement = 48;
                uv_b.Buffer.NumElements = 16;
                dev->CreateUnorderedAccessView(uav, nullptr, &uv_a, cpu_a);
                dev->CreateUnorderedAccessView(uav, nullptr, &uv_b, cpu_b);
                D3D12_DESCRIPTOR_HEAP_DESC std_hd;
                memset(&std_hd, 0, sizeof(std_hd));
                std_hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
                std_hd.NumDescriptors = 64;
                std_hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
                std_hd.NodeMask = 1;
                ID3D12DescriptorHeap* stage = nullptr;
                CHECK(SUCCEEDED(dev->CreateDescriptorHeap(&std_hd, IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&stage))) && stage);
                if (stage)
                {
                    const D3D12_CPU_DESCRIPTOR_HANDLE st0 = stage->GetCPUDescriptorHandleForHeapStart();
                    const D3D12_CPU_DESCRIPTOR_HANDLE st_slot0{ st0.ptr };
                    const D3D12_CPU_DESCRIPTOR_HANDLE st_slot1{ st0.ptr + static_cast<uint64_t>(inc) };
                    const D3D12_CPU_DESCRIPTOR_HANDLE ref_a{ st0.ptr + 2ull * inc };
                    const D3D12_CPU_DESCRIPTOR_HANDLE ref_b{ st0.ptr + 3ull * inc };
                    dev->CreateUnorderedAccessView(uav, nullptr, &uv_a, ref_a);
                    dev->CreateUnorderedAccessView(uav, nullptr, &uv_b, ref_b);
                    dev->CopyDescriptorsSimple(1, st_slot0, cpu_a, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
                    dev->CopyDescriptorsSimple(1, st_slot1, cpu_b, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
                    const unsigned char* b0 = reinterpret_cast<const unsigned char*>(st_slot0.ptr);
                    const unsigned char* b1 = reinterpret_cast<const unsigned char*>(st_slot1.ptr);
                    const unsigned char* ra = reinterpret_cast<const unsigned char*>(ref_a.ptr);
                    const unsigned char* rb = reinterpret_cast<const unsigned char*>(ref_b.ptr);
                    (void)ra; (void)rb;
                    const bool distinct = memcmp(ra, rb, inc) != 0;
                    printf("HP: two-descriptor index proof: slot5 first-byte=0x%02x slot40 first-byte=0x%02x (FirstElement 0 vs 48*4=0xC0), descriptors differ %d, refA!=refB %d\n", b0[0], b1[0], (int)(memcmp(b0, b1, inc) != 0), (int)distinct);
                    CHECK(b0[0] == 0x00 && b1[0] == 0xc0);
                    CHECK(memcmp(b0, b1, inc) != 0);
                    for (int k = 0; k < 4; ++k)
                    {
                        const unsigned char* px = k == 0 ? b0 : (k == 1 ? b1 : (k == 2 ? ra : rb));
                        printf("HP: desc %s bytes: ", k == 0 ? "slot5copy" : (k == 1 ? "slot40copy" : (k == 2 ? "refA" : "refB")));
                        for (UINT m = 0; m < inc; ++m)
                            printf("%02x", px[m]);
                        printf("\n");
                    }
                    CHECK(distinct);
                    stage->Release();
                }
                uav->Release();
            }

            sv->Release();
        }
    }
    hr = queue->SuspendX(0);
    printf("HP: SuspendX(0) hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr));
    hr = queue->ResumeX();
    printf("HP: ResumeX() hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr));
    hr = dev->ScheduleFrameEventX(D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP, 0, nullptr, D3D12XBOX_SCHEDULE_FRAME_EVENT_FLAG_NONE);
    printf("HP: ScheduleFrameEventX(DISPLAY_FLIP) after ResumeX hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr));
    hr = queue->PresentX(0, nullptr, nullptr);
    printf("HP: PresentX(PlaneCount=0, NULL, NULL) shutdown form hr=0x%08lx\n", (unsigned long)hr);
    CHECK(SUCCEEDED(hr));
    sk_pump_messages();

    list->Release();
    queue->Release();
    for (UINT i = 0; i < 4; ++i)
        compute[i]->Release();
    alloc->Release();
    target->Release();
    rtv_heap->Release();
    const ULONG dev_refs = dev->Release();
    printf("HP: Release dev refs=%lu\n", dev_refs);
    CHECK(dev_refs == 0);
    if (window)
        DestroyWindow(window);
    printf("host_present_test: %d failure(s)\n", sk_failures);
    return sk_failures == 0 ? 0 : 1;
}
