#pragma once
#include <windows.h>
#include <stdint.h>
#include <stddef.h>

typedef INT8 DSTORAGE_PRIORITY;
typedef UINT64 DSTORAGE_REQUEST_SOURCE_TYPE;

typedef union DSTORAGE_QUEUE_OPTIONS {
    struct {
        UINT64 DisableAutomaticRequests : 1;
        UINT64 Reserved : 63;
    };
    UINT64 AsUINT64;
} DSTORAGE_QUEUE_OPTIONS;

typedef struct DSTORAGE_QUEUE_DESC {
    DSTORAGE_REQUEST_SOURCE_TYPE SourceType;
    UINT16 Capacity;
    DSTORAGE_PRIORITY Priority;
    const CHAR* Name;
} DSTORAGE_QUEUE_DESC;

typedef struct DSTORAGE_QUEUE_DESC1 {
    DSTORAGE_REQUEST_SOURCE_TYPE SourceType;
    UINT16 Capacity;
    DSTORAGE_PRIORITY Priority;
    const CHAR* Name;
    DSTORAGE_QUEUE_OPTIONS Options;
} DSTORAGE_QUEUE_DESC1;

typedef struct DSTORAGE_PRIORITY_STATS {
    UINT32 CurrentQueueCount;
    UINT32 MaxQueueCount;
    UINT32 CumulativeQueueCount;
    UINT32 TotalStatusCount;
    UINT32 TotalFenceCount;
    UINT32 PendingRequestCount;
    UINT32 TotalRequestCount;
    UINT64 TotalRequestSourceByteCount;
    UINT64 TotalRequestDestinationByteCount;
} DSTORAGE_PRIORITY_STATS;

typedef struct DSTORAGE_STATS {
    DSTORAGE_PRIORITY_STATS LowPriorityStats;
    DSTORAGE_PRIORITY_STATS NormalPriorityStats;
    DSTORAGE_PRIORITY_STATS HighPriorityStats;
    DSTORAGE_PRIORITY_STATS RealtimePriorityStats;
    UINT8 CurrentOpenVirtualDiskCount;
    UINT8 MaxOpenVirtualDiskCount;
    UINT32 CumulativeOpenVirtualDiskCount;
    UINT32 PendingStorageRequestCount;
    UINT32 TotalStorageRequestCount;
    UINT32 StorageRetries;
    UINT32 StorageErrors;
    UINT32 PendingDecompressionRequestCount;
    UINT32 TotalDecompressionRequestCount;
    UINT32 DecompressionErrors;
    UINT32 StagingBufferStallCount;
    UINT32 CurrentOpenFileCount;
    UINT32 MaxOpenFileCount;
    UINT32 CumulativeOpenFileCount;
    UINT32 CurrentTitleMemoryUsageBytes;
    UINT32 MaxTitleMemoryUsageBytes;
    UINT32 ErrorCount;
} DSTORAGE_STATS;

_Static_assert(sizeof(DSTORAGE_PRIORITY_STATS) == 48, "DSTORAGE_PRIORITY_STATS must match evidence/gdk/dstorage_xs.h");
_Static_assert(sizeof(DSTORAGE_STATS) == 256, "DSTORAGE_STATS must match evidence/gdk/dstorage_xs.h");
_Static_assert(offsetof(DSTORAGE_STATS, ErrorCount) == 252, "DSTORAGE_STATS tail must match evidence/gdk/dstorage_xs.h");
_Static_assert(sizeof(DSTORAGE_QUEUE_DESC) == 24, "DSTORAGE_QUEUE_DESC must match evidence/gdk/dstorage_xs.h");
_Static_assert(sizeof(DSTORAGE_QUEUE_DESC1) == 32, "DSTORAGE_QUEUE_DESC1 must match evidence/gdk/dstorage_xs.h");

HRESULT WINAPI DStorageGetFactory(REFIID riid, void** ppv);
