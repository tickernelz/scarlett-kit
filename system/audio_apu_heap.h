#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>

#define APU_ERROR(code) MAKE_HRESULT(SEVERITY_ERROR, 0xACA, code)
#define APU_E_HEAP_ALREADY_ALLOCATED APU_ERROR(0x001)
#define APU_E_HEAP_NOT_ALLOCATED APU_ERROR(0x002)

#define APU_ALLOC_CACHED 0x00000001u
#define APU_ALLOC_NONCACHED 0x00000002u

typedef UINT32 APU_ADDRESS;

typedef struct ApuHeapStats {
    UINT32 bytesFree;
    UINT32 bytesAllocated;
    UINT32 bytesLost;
    UINT32 maximumBlockSizeAvailable;
    UINT32 allocationCount;
} ApuHeapStats;

_Static_assert(sizeof(ApuHeapStats) == 20, "ApuHeapStats must match ApuHeapState in evidence/gdk/apu.h");

HRESULT WINAPI ApuCreateHeap(UINT32 cachedSizeInBytes, UINT32 nonCachedSizeInBytes);
HRESULT ApuEnsureHeap(void);
HRESULT WINAPI ApuAlloc(void** virtualAddress, APU_ADDRESS* physicalAddress, UINT32 sizeInBytes, UINT32 alignmentInBytes, UINT32 flags);
void WINAPI ApuFree(void* virtualAddress);
APU_ADDRESS WINAPI ApuMapVirtualAddress(const void* virtualAddress);
void* WINAPI ApuMapApuAddress(APU_ADDRESS apuPhysicalAddress);
bool WINAPI ApuIsVirtualAddressValid(const void* virtualAddress, UINT32 physicalAlignmentInBytes);
