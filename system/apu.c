#include "audio_apu_heap.h"

#define APU_PHYSICAL_BASE 0x10000000u
#define APU_GRANULARITY 0x10000u
#define APU_MAX_REGION_SIZE 0xF0000000u

typedef struct ApuSpan {
    UINT8* base;
    SIZE_T size;
    SIZE_T used;
} ApuSpan;

typedef struct ApuHeapState {
    UINT8* region;
    SIZE_T regionSize;
    ApuSpan cached;
    ApuSpan nonCached;
} ApuHeapState;

static SRWLOCK gApuLock = SRWLOCK_INIT;
static ApuHeapState* volatile gApuHeap;

static SIZE_T ApuAlignUp(SIZE_T value, SIZE_T alignment)
{
    return (value + alignment - 1) & ~(alignment - 1);
}

static ApuHeapState* ApuHeapAcquire(void)
{
    return (ApuHeapState*)InterlockedCompareExchangePointer((void* volatile*)&gApuHeap, NULL, NULL);
}

static ApuSpan* ApuSpanForFlags(ApuHeapState* heap, UINT32 flags)
{
    return (flags & APU_ALLOC_NONCACHED) ? &heap->nonCached : &heap->cached;
}

static ApuSpan* ApuSpanForOffset(ApuHeapState* heap, SIZE_T offset)
{
    if (offset < heap->cached.size) return &heap->cached;
    offset -= heap->cached.size;
    if (offset < heap->nonCached.size) return &heap->nonCached;
    return NULL;
}

static bool ApuOffsetIsAllocated(ApuHeapState* heap, SIZE_T offset)
{
    ApuSpan* span = ApuSpanForOffset(heap, offset);
    if (!span) return false;
    return offset < (SIZE_T)(span->base - heap->region) + span->used;
}

HRESULT WINAPI ApuCreateHeap(UINT32 cachedSizeInBytes, UINT32 nonCachedSizeInBytes)
{
    HRESULT hr = S_OK;
    SIZE_T cached = ApuAlignUp(cachedSizeInBytes, APU_GRANULARITY);
    SIZE_T nonCached = ApuAlignUp(nonCachedSizeInBytes, APU_GRANULARITY);
    SIZE_T total = cached + nonCached;
    ApuHeapState* heap = NULL;
    UINT8* region = NULL;

    if (total == 0 || total < cached || total > APU_MAX_REGION_SIZE) {
        OutputDebugStringA("scarlett-kit: ApuCreateHeap sizes exceed the addressable APU range\n");
        return E_INVALIDARG;
    }

    AcquireSRWLockExclusive(&gApuLock);
    if (gApuHeap) {
        hr = APU_E_HEAP_ALREADY_ALLOCATED;
        goto done;
    }

    heap = (ApuHeapState*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(ApuHeapState));
    if (!heap) {
        hr = E_OUTOFMEMORY;
        goto done;
    }
    region = (UINT8*)VirtualAlloc(NULL, total, MEM_RESERVE, PAGE_NOACCESS);
    if (!region) {
        hr = E_OUTOFMEMORY;
        OutputDebugStringA("scarlett-kit: ApuCreateHeap could not reserve the APU region\n");
        goto done;
    }

    heap->region = region;
    heap->regionSize = total;
    heap->cached.base = region;
    heap->cached.size = cached;
    heap->nonCached.base = region + cached;
    heap->nonCached.size = nonCached;
    InterlockedExchangePointer((void* volatile*)&gApuHeap, heap);
    heap = NULL;

done:
    if (region && heap) VirtualFree(region, 0, MEM_RELEASE);
    if (heap) HeapFree(GetProcessHeap(), 0, heap);
    ReleaseSRWLockExclusive(&gApuLock);
    return hr;
}

HRESULT WINAPI ApuAlloc(void** virtualAddress, APU_ADDRESS* physicalAddress, UINT32 sizeInBytes, UINT32 alignmentInBytes, UINT32 flags)
{
    HRESULT hr = S_OK;
    ApuHeapState* heap;
    ApuSpan* span;
    SIZE_T alignment = alignmentInBytes ? alignmentInBytes : 4;
    SIZE_T start;
    SIZE_T end;
    SIZE_T pageStart;
    SIZE_T pageEnd;

    if (!virtualAddress) return E_POINTER;
    *virtualAddress = NULL;
    if (physicalAddress) *physicalAddress = 0;
    if (sizeInBytes == 0) return E_INVALIDARG;
    if (alignment & (alignment - 1)) return E_INVALIDARG;
    if (alignment > APU_GRANULARITY) {
        OutputDebugStringA("scarlett-kit: ApuAlloc alignment above 64 KiB is not implemented on PC\n");
        return E_INVALIDARG;
    }

    AcquireSRWLockExclusive(&gApuLock);
    heap = ApuHeapAcquire();
    if (!heap) {
        hr = APU_E_HEAP_NOT_ALLOCATED;
        goto done;
    }

    span = ApuSpanForFlags(heap, flags);
    if (span->size == 0) {
        hr = E_OUTOFMEMORY;
        goto done;
    }

    start = ApuAlignUp(span->used, alignment);
    if (start > span->size || sizeInBytes > span->size - start) {
        hr = E_OUTOFMEMORY;
        goto done;
    }
    end = start + sizeInBytes;

    pageStart = start & ~(APU_GRANULARITY - 1);
    pageEnd = ApuAlignUp(end, APU_GRANULARITY);
    if (pageEnd > span->size) pageEnd = span->size;
    if (!VirtualAlloc(span->base + pageStart, pageEnd - pageStart, MEM_COMMIT, PAGE_READWRITE)) {
        hr = E_OUTOFMEMORY;
        goto done;
    }

    span->used = end;
    *virtualAddress = span->base + start;
    if (physicalAddress) *physicalAddress = APU_PHYSICAL_BASE + (APU_ADDRESS)(span->base - heap->region + start);

done:
    ReleaseSRWLockExclusive(&gApuLock);
    return hr;
}

void WINAPI ApuFree(void* virtualAddress)
{
    if (!virtualAddress) return;
    OutputDebugStringA("scarlett-kit: ApuFree ignored; the kit APU heap never reuses freed blocks\n");
}

static bool ApuResolveVirtual(const void* virtualAddress, ApuHeapState** heapOut, SIZE_T* offsetOut)
{
    ApuHeapState* heap = ApuHeapAcquire();
    SIZE_T offset;

    if (!heap || !virtualAddress) return false;
    offset = (SIZE_T)((const UINT8*)virtualAddress - heap->region);
    if (offset >= heap->regionSize || !ApuOffsetIsAllocated(heap, offset)) return false;

    *heapOut = heap;
    *offsetOut = offset;
    return true;
}

APU_ADDRESS WINAPI ApuMapVirtualAddress(const void* virtualAddress)
{
    ApuHeapState* heap;
    SIZE_T offset;
    if (!ApuResolveVirtual(virtualAddress, &heap, &offset)) return 0;
    return APU_PHYSICAL_BASE + (APU_ADDRESS)offset;
}

void* WINAPI ApuMapApuAddress(APU_ADDRESS apuPhysicalAddress)
{
    ApuHeapState* heap = ApuHeapAcquire();
    SIZE_T offset;

    if (!heap || apuPhysicalAddress < APU_PHYSICAL_BASE) return NULL;
    offset = apuPhysicalAddress - APU_PHYSICAL_BASE;
    if (offset >= heap->regionSize || !ApuOffsetIsAllocated(heap, offset)) return NULL;
    return heap->region + offset;
}

bool WINAPI ApuIsVirtualAddressValid(const void* virtualAddress, UINT32 physicalAlignmentInBytes)
{
    APU_ADDRESS physical = ApuMapVirtualAddress(virtualAddress);
    if (physical == 0) return false;
    if (physicalAlignmentInBytes > 1 && (physical & (physicalAlignmentInBytes - 1)) != 0) return false;
    return true;
}
