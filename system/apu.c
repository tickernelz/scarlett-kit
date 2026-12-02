#include <string.h>
#include "audio_apu_heap.h"

#define APU_PHYSICAL_BASE 0x10000000u
#define APU_GRANULARITY 0x10000u
#define APU_MAX_REGION_SIZE 0xF0000000u
#define APU_DEFAULT_CACHED_SIZE (64u << 20)
#define APU_DEFAULT_NONCACHED_SIZE 0x120000u

typedef struct ApuBlock {
    SIZE_T offset;
    SIZE_T size;
} ApuBlock;

typedef struct ApuSpan {
    UINT8* base;
    SIZE_T size;
    SIZE_T committed;
    ApuBlock* blocks;
    SIZE_T count;
    SIZE_T capacity;
} ApuSpan;

typedef struct ApuHeapState {
    UINT8* region;
    SIZE_T regionSize;
    ApuSpan cached;
    ApuSpan nonCached;
} ApuHeapState;

static SRWLOCK gApuLock = SRWLOCK_INIT;
static ApuHeapState* gApuHeap;

static SIZE_T ApuAlignUp(SIZE_T value, SIZE_T alignment)
{
    return (value + alignment - 1) & ~(alignment - 1);
}

static ApuSpan* ApuSpanForAddress(ApuHeapState* heap, const UINT8* address)
{
    if (address >= heap->cached.base && address < heap->cached.base + heap->cached.size) return &heap->cached;
    if (address >= heap->nonCached.base && address < heap->nonCached.base + heap->nonCached.size) return &heap->nonCached;
    return NULL;
}

static SIZE_T ApuBlockAtOrBefore(const ApuSpan* span, SIZE_T offset)
{
    SIZE_T low = 0;
    SIZE_T high = span->count;

    while (low < high) {
        SIZE_T middle = low + (high - low) / 2;
        if (span->blocks[middle].offset <= offset) low = middle + 1;
        else high = middle;
    }
    return low;
}

static bool ApuAddressIsAllocated(ApuHeapState* heap, const UINT8* address)
{
    ApuSpan* span = ApuSpanForAddress(heap, address);
    SIZE_T offset;
    SIZE_T index;

    if (!span) return false;
    offset = (SIZE_T)(address - span->base);
    index = ApuBlockAtOrBefore(span, offset);
    return index > 0 && offset < span->blocks[index - 1].offset + span->blocks[index - 1].size;
}

static bool ApuInsertBlock(ApuSpan* span, SIZE_T index, SIZE_T offset, SIZE_T size)
{
    if (span->count == span->capacity) {
        SIZE_T capacity = span->capacity ? span->capacity * 2 : 16;
        ApuBlock* blocks = span->blocks
            ? (ApuBlock*)HeapReAlloc(GetProcessHeap(), 0, span->blocks, capacity * sizeof(ApuBlock))
            : (ApuBlock*)HeapAlloc(GetProcessHeap(), 0, capacity * sizeof(ApuBlock));
        if (!blocks) return false;
        span->blocks = blocks;
        span->capacity = capacity;
    }
    memmove(&span->blocks[index + 1], &span->blocks[index], (span->count - index) * sizeof(ApuBlock));
    span->blocks[index].offset = offset;
    span->blocks[index].size = size;
    span->count++;
    return true;
}

static HRESULT ApuCreateHeapLocked(SIZE_T cached, SIZE_T nonCached)
{
    SIZE_T total = cached + nonCached;
    ApuHeapState* heap;
    UINT8* region;

    if (total < cached || total > APU_MAX_REGION_SIZE) {
        OutputDebugStringA("scarlett-kit: ApuCreateHeap sizes exceed the addressable APU range\n");
        return E_INVALIDARG;
    }
    if (gApuHeap) return APU_E_HEAP_ALREADY_ALLOCATED;

    heap = (ApuHeapState*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(ApuHeapState));
    if (!heap) return E_OUTOFMEMORY;
    region = (UINT8*)VirtualAlloc(NULL, total, MEM_RESERVE, PAGE_NOACCESS);
    if (!region) {
        HeapFree(GetProcessHeap(), 0, heap);
        OutputDebugStringA("scarlett-kit: ApuCreateHeap could not reserve the APU region\n");
        return E_OUTOFMEMORY;
    }

    heap->region = region;
    heap->regionSize = total;
    heap->cached.base = region;
    heap->cached.size = cached;
    heap->nonCached.base = region + cached;
    heap->nonCached.size = nonCached;
    gApuHeap = heap;
    return S_OK;
}

HRESULT WINAPI ApuCreateHeap(UINT32 cachedSizeInBytes, UINT32 nonCachedSizeInBytes)
{
    HRESULT hr;

    if (cachedSizeInBytes == 0) return E_INVALIDARG;
    if (nonCachedSizeInBytes == 0) nonCachedSizeInBytes = APU_DEFAULT_NONCACHED_SIZE;

    AcquireSRWLockExclusive(&gApuLock);
    hr = ApuCreateHeapLocked(ApuAlignUp(cachedSizeInBytes, APU_GRANULARITY), ApuAlignUp(nonCachedSizeInBytes, APU_GRANULARITY));
    ReleaseSRWLockExclusive(&gApuLock);
    return hr;
}

HRESULT ApuEnsureHeap(void)
{
    HRESULT hr = S_OK;

    AcquireSRWLockExclusive(&gApuLock);
    if (!gApuHeap) hr = ApuCreateHeapLocked(APU_DEFAULT_CACHED_SIZE, APU_DEFAULT_NONCACHED_SIZE);
    ReleaseSRWLockExclusive(&gApuLock);
    return hr;
}

HRESULT WINAPI ApuAlloc(void** virtualAddress, APU_ADDRESS* physicalAddress, UINT32 sizeInBytes, UINT32 alignmentInBytes, UINT32 flags)
{
    HRESULT hr;
    ApuSpan* span;
    SIZE_T alignment = alignmentInBytes;
    SIZE_T index;
    SIZE_T start = 0;
    SIZE_T end;
    SIZE_T pageEnd;

    if (!virtualAddress) return E_INVALIDARG;
    *virtualAddress = NULL;
    if (physicalAddress) *physicalAddress = 0;
    if (sizeInBytes == 0 || alignment < 4 || (alignment & (alignment - 1))) return E_INVALIDARG;
    if (flags != APU_ALLOC_CACHED && flags != APU_ALLOC_NONCACHED) return E_INVALIDARG;
    if (alignment > APU_GRANULARITY) {
        OutputDebugStringA("scarlett-kit: ApuAlloc alignment above 64 KiB is not implemented on PC\n");
        return E_INVALIDARG;
    }

    hr = ApuEnsureHeap();
    if (FAILED(hr)) return hr;

    AcquireSRWLockExclusive(&gApuLock);
    span = flags == APU_ALLOC_NONCACHED ? &gApuHeap->nonCached : &gApuHeap->cached;
    hr = E_OUTOFMEMORY;
    for (index = 0; index <= span->count; index++) {
        SIZE_T gapStart = index ? span->blocks[index - 1].offset + span->blocks[index - 1].size : 0;
        SIZE_T gapEnd = index < span->count ? span->blocks[index].offset : span->size;
        start = ApuAlignUp(gapStart, alignment);
        if (start <= gapEnd && sizeInBytes <= gapEnd - start) {
            hr = S_OK;
            break;
        }
    }
    if (FAILED(hr)) goto done;

    end = start + sizeInBytes;
    pageEnd = ApuAlignUp(end, APU_GRANULARITY);
    if (pageEnd > span->size) pageEnd = span->size;
    if (pageEnd > span->committed) {
        if (!VirtualAlloc(span->base + span->committed, pageEnd - span->committed, MEM_COMMIT, PAGE_READWRITE)) {
            hr = E_OUTOFMEMORY;
            goto done;
        }
        span->committed = pageEnd;
    }
    if (!ApuInsertBlock(span, index, start, sizeInBytes)) {
        hr = E_OUTOFMEMORY;
        goto done;
    }

    *virtualAddress = span->base + start;
    if (physicalAddress) *physicalAddress = APU_PHYSICAL_BASE + (APU_ADDRESS)(span->base - gApuHeap->region + start);

done:
    ReleaseSRWLockExclusive(&gApuLock);
    return hr;
}

void WINAPI ApuFree(void* virtualAddress)
{
    ApuSpan* span;
    SIZE_T offset;
    SIZE_T index;
    bool freed = false;

    if (!virtualAddress) return;
    AcquireSRWLockExclusive(&gApuLock);
    span = gApuHeap ? ApuSpanForAddress(gApuHeap, (const UINT8*)virtualAddress) : NULL;
    if (span) {
        offset = (SIZE_T)((const UINT8*)virtualAddress - span->base);
        index = ApuBlockAtOrBefore(span, offset);
        if (index > 0 && span->blocks[index - 1].offset == offset) {
            memmove(&span->blocks[index - 1], &span->blocks[index], (span->count - index) * sizeof(ApuBlock));
            span->count--;
            freed = true;
        }
    }
    ReleaseSRWLockExclusive(&gApuLock);
    if (!freed) OutputDebugStringA("scarlett-kit: ApuFree ignored an address that is not the start of an APU allocation\n");
}

APU_ADDRESS WINAPI ApuMapVirtualAddress(const void* virtualAddress)
{
    APU_ADDRESS physical = 0;

    if (!virtualAddress) return 0;
    AcquireSRWLockShared(&gApuLock);
    if (gApuHeap && ApuAddressIsAllocated(gApuHeap, (const UINT8*)virtualAddress))
        physical = APU_PHYSICAL_BASE + (APU_ADDRESS)((const UINT8*)virtualAddress - gApuHeap->region);
    ReleaseSRWLockShared(&gApuLock);
    return physical;
}

void* WINAPI ApuMapApuAddress(APU_ADDRESS apuPhysicalAddress)
{
    void* virtualAddress = NULL;
    SIZE_T offset;

    if (apuPhysicalAddress < APU_PHYSICAL_BASE) return NULL;
    offset = apuPhysicalAddress - APU_PHYSICAL_BASE;
    AcquireSRWLockShared(&gApuLock);
    if (gApuHeap && offset < gApuHeap->regionSize && ApuAddressIsAllocated(gApuHeap, gApuHeap->region + offset))
        virtualAddress = gApuHeap->region + offset;
    ReleaseSRWLockShared(&gApuLock);
    return virtualAddress;
}

bool WINAPI ApuIsVirtualAddressValid(const void* virtualAddress, UINT32 physicalAlignmentInBytes)
{
    APU_ADDRESS physical = ApuMapVirtualAddress(virtualAddress);
    if (physical == 0) return false;
    if (physicalAlignmentInBytes > 1 && (physical & (physicalAlignmentInBytes - 1)) != 0) return false;
    return true;
}
