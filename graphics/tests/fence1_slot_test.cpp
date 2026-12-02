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

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } } while (0)

static bool sk_open_device(sk_pfn_create_device create_device, ID3D12Device** out)
{
    D3D12XBOX_CREATE_DEVICE_PARAMETERS params;
    memset(&params, 0, sizeof(params));
    params.Version = D3D12_SDK_VERSION;
    (*out) = nullptr;
    const HRESULT hr = create_device(nullptr, &params, IID_ID3D12Device11, reinterpret_cast<void**>(out));
    printf("D3D12XboxCreateDevice hr=0x%08lx dev=%p\n", (unsigned long)hr, static_cast<void*>(*out));
    CHECK(SUCCEEDED(hr));
    CHECK(*out != nullptr);
    return *out != nullptr;
}

int main()
{
    HMODULE mod = LoadLibraryA("d3d12_xs.dll");
    CHECK(mod != nullptr);
    if (!mod)
    {
        printf("d3d12_xs.dll not loadable: %lu\n", (unsigned long)GetLastError());
        return 1;
    }
    sk_pfn_create_device create_device = reinterpret_cast<sk_pfn_create_device>(GetProcAddress(mod, "D3D12XboxCreateDevice"));
    CHECK(create_device != nullptr);
    if (!create_device)
        return 1;

    ID3D12Device* dev = nullptr;
    if (!sk_open_device(create_device, &dev))
        return 1;

    ID3D12Fence1* fence1 = nullptr;
    HRESULT hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence1, reinterpret_cast<void**>(&fence1));
    printf("CreateFence(IID_ID3D12Fence1) hr=0x%08lx fence1=%p\n", (unsigned long)hr, static_cast<void*>(fence1));
    CHECK(SUCCEEDED(hr));
    CHECK(fence1 != nullptr);
    if (!fence1)
        return 1;

    CHECK(fence1->Fence1Function() == reinterpret_cast<D3D12Fence1_Function_Table*>(fence1->m_pFunction));
    CHECK(fence1->GetCreationFlags() == D3D12_FENCE_FLAG_NONE);

    const D3D12_GPU_VIRTUAL_ADDRESS address = fence1->GetGpuAddressX();
    printf("GetGpuAddressX=0x%llx\n", (unsigned long long)address);
    CHECK(address != 0);
    if (address)
    {
        volatile uint64_t* cell = reinterpret_cast<volatile uint64_t*>(static_cast<uintptr_t>(address));
        CHECK(*cell == 0);
        CHECK(SUCCEEDED(fence1->Signal(5)));
        CHECK(*cell == 5);
        CHECK(fence1->GetCompletedValue() == 5);
    }

    ID3D12Fence* plain = nullptr;
    hr = dev->CreateFence(7, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&plain));
    printf("CreateFence(IID_ID3D12Fence) hr=0x%08lx fence=%p\n", (unsigned long)hr, static_cast<void*>(plain));
    CHECK(SUCCEEDED(hr));
    CHECK(plain != nullptr);
    if (plain)
    {
        ID3D12Fence1* upgraded = nullptr;
        CHECK(SUCCEEDED(plain->QueryInterface(IID_ID3D12Fence1, reinterpret_cast<void**>(&upgraded))));
        CHECK(upgraded != nullptr);
        if (upgraded)
        {
            const D3D12_GPU_VIRTUAL_ADDRESS plain_address = upgraded->GetGpuAddressX();
            printf("plain fence GetGpuAddressX=0x%llx\n", (unsigned long long)plain_address);
            CHECK(plain_address != 0);
            if (plain_address)
                CHECK(*reinterpret_cast<volatile uint64_t*>(static_cast<uintptr_t>(plain_address)) == 7);
            CHECK(upgraded->GetCreationFlags() == D3D12_FENCE_FLAG_NONE);
        }
    }

    ID3D12CommandQueue* queue = nullptr;
    D3D12_COMMAND_QUEUE_DESC queue_desc;
    memset(&queue_desc, 0, sizeof(queue_desc));
    queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    hr = dev->CreateCommandQueue(&queue_desc, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&queue));
    printf("CreateCommandQueue hr=0x%08lx queue=%p\n", (unsigned long)hr, static_cast<void*>(queue));
    CHECK(SUCCEEDED(hr));
    CHECK(queue != nullptr);

    enum { SK_CHURN = 200 };
    ID3D12Fence* churn[SK_CHURN];
    memset(churn, 0, sizeof(churn));
    for (int i = 0; i < SK_CHURN; ++i)
    {
        if (FAILED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&churn[i]))) || !churn[i])
        {
            CHECK(false);
            break;
        }
    }

    ID3D12Fence* churned = nullptr;
    hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&churned));
    CHECK(SUCCEEDED(hr));
    CHECK(churned != nullptr);
    ID3D12Fence1* churned1 = nullptr;
    if (churned)
        CHECK(SUCCEEDED(churned->QueryInterface(IID_ID3D12Fence1, reinterpret_cast<void**>(&churned1))));
    if (churned && churned1 && queue)
    {
        const D3D12_GPU_VIRTUAL_ADDRESS churn_address = churned1->GetGpuAddressX();
        printf("churn GetGpuAddressX=0x%llx\n", (unsigned long long)churn_address);
        CHECK(churn_address != 0);
        if (churn_address)
        {
            volatile uint64_t* churn_cell = reinterpret_cast<volatile uint64_t*>(static_cast<uintptr_t>(churn_address));
            CHECK(*churn_cell == 0);
            CHECK(SUCCEEDED(queue->Signal(churned, 41)));
            HANDLE event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
            CHECK(event != nullptr);
            if (event)
            {
                CHECK(SUCCEEDED(churned->SetEventOnCompletion(41, event)));
                CHECK(WaitForSingleObject(event, 5000) == WAIT_OBJECT_0);
                CHECK(churned1->GetCompletedValue() == 41);
                CHECK(*churn_cell == 41);
                CHECK(SUCCEEDED(queue->Wait(churned, 41)));
                CloseHandle(event);
            }
        }
    }

    for (int i = 0; i < SK_CHURN; ++i)
        if (churn[i])
            churn[i]->Release();

    printf("fence1_slot_test: %d failure(s)\n", sk_failures);
    return sk_failures ? 1 : 0;
}
