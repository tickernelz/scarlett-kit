#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"

typedef HRESULT(D3DAPI* sk_pfn_create_device)(IGraphicsUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);

static double sk_now_ns()
{
    static LARGE_INTEGER frequency;
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1e9 / (double)frequency.QuadPart;
}

int main()
{
    HMODULE mod = LoadLibraryA("d3d12_xs.dll");
    if (!mod)
    {
        printf("bench: d3d12_xs.dll not loadable: %lu\n", (unsigned long)GetLastError());
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(mod, "D3D12XboxCreateDevice"));
    if (!create_device)
    {
        printf("bench: no D3D12XboxCreateDevice\n");
        return 1;
    }
    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = D3D12_SDK_VERSION;
    ID3D12Device* dev = nullptr;
    HRESULT hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(&dev));
    if (FAILED(hr) || !dev)
    {
        printf("bench: device hr=0x%08lx\n", (unsigned long)hr);
        return 1;
    }
    D3D12_COMMAND_QUEUE_DESC qdesc;
    memset(&qdesc, 0, sizeof(qdesc));
    qdesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    ID3D12CommandQueue* queue = nullptr;
    hr = dev->CreateCommandQueue(&qdesc, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&queue));
    ID3D12Fence* fence = nullptr;
    if (SUCCEEDED(hr))
        hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&fence));
    if (FAILED(hr) || !queue || !fence)
    {
        printf("bench: queue/fence hr=0x%08lx queue=%p fence=%p\n", (unsigned long)hr, static_cast<void*>(queue), static_cast<void*>(fence));
        return 1;
    }

    volatile uint64_t sink = 0;
    for (int i = 0; i < 1000; ++i)
        sink += fence->GetCompletedValue();

    const int get_completed = 1000000;
    const int query_interface = 1000000;
    const int queue_signal = 20000;

    double start = sk_now_ns();
    for (int i = 0; i < get_completed; ++i)
        sink += fence->GetCompletedValue();
    double elapsed = sk_now_ns() - start;
    printf("bench GetCompletedValue iterations=%d total_ns=%.0f ns_per_call=%.1f\n", get_completed, elapsed, elapsed / get_completed);

    start = sk_now_ns();
    for (int i = 0; i < query_interface; ++i)
    {
        ID3D12Fence* out = nullptr;
        if (SUCCEEDED(fence->QueryInterface(IID_ID3D12Fence, reinterpret_cast<void**>(&out))) && out)
            out->Release();
    }
    elapsed = sk_now_ns() - start;
    printf("bench QueryInterface iterations=%d total_ns=%.0f ns_per_call=%.1f\n", query_interface, elapsed, elapsed / query_interface);

    start = sk_now_ns();
    for (int i = 0; i < queue_signal; ++i)
        hr = queue->Signal(fence, 1);
    elapsed = sk_now_ns() - start;
    printf("bench QueueSignal iterations=%d total_ns=%.0f ns_per_call=%.1f hr=0x%08lx\n", queue_signal, elapsed, elapsed / queue_signal, (unsigned long)hr);

    start = sk_now_ns();
    for (int i = 0; i < queue_signal; ++i)
        hr = queue->Signal(fence, 2 + static_cast<UINT64>(i));
    elapsed = sk_now_ns() - start;
    printf("bench QueueSignalRising iterations=%d total_ns=%.0f ns_per_call=%.1f hr=0x%08lx\n", queue_signal, elapsed, elapsed / queue_signal, (unsigned long)hr);

    printf("bench sink=%llu\n", (unsigned long long)sink);
    return 0;
}
