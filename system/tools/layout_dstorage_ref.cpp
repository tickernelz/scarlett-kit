#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#define _Static_assert static_assert

typedef INT8 DSTORAGE_PRIORITY;
typedef UINT64 DSTORAGE_REQUEST_SOURCE_TYPE;
#pragma pack(push, 16)

struct DSTORAGE_QUEUE_DESC {
    DSTORAGE_REQUEST_SOURCE_TYPE SourceType;
    UINT16 Capacity;
    DSTORAGE_PRIORITY Priority;
    const CHAR *Name;
};
union DSTORAGE_QUEUE_OPTIONS {
    struct {
        UINT64 AutoSubmitDisabled : 1;
        UINT64 Reserved : 63;
    };
    UINT64 AsUINT64;
};
struct DSTORAGE_QUEUE_DESC1 {
    DSTORAGE_REQUEST_SOURCE_TYPE SourceType;
    UINT16 Capacity;
    DSTORAGE_PRIORITY Priority;
    const CHAR *Name;
    DSTORAGE_QUEUE_OPTIONS Options;
};
struct DSTORAGE_PRIORITY_STATS {
    UINT32 CurrentQueueCount;
    UINT32 MaxQueueCount;
    UINT32 CumulativeQueueCount;
    UINT32 TotalStatusCount;
    UINT32 TotalFenceCount;
    UINT32 PendingRequestCount;
    UINT32 TotalRequestCount;
    UINT64 TotalRequestSourceByteCount;
    UINT64 TotalRequestDestinationByteCount;
};
struct DSTORAGE_STATS
{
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
};

#pragma pack(pop)

typedef DSTORAGE_QUEUE_DESC REF_QUEUE_DESC;
typedef DSTORAGE_QUEUE_DESC1 REF_QUEUE_DESC1;
typedef DSTORAGE_PRIORITY_STATS REF_PRIORITY_STATS;
typedef DSTORAGE_STATS REF_STATS;
typedef DSTORAGE_QUEUE_OPTIONS REF_QUEUE_OPTIONS;

namespace kit {
#include "storage_dstorage_types.h"
}

#define OFF(type, field) ((int)((char*)&((type*)0)->field - (char*)0))
int main() {
    if (sizeof(REF_PRIORITY_STATS) != sizeof(kit::DSTORAGE_PRIORITY_STATS)) return 1;
    if (sizeof(REF_STATS) != sizeof(kit::DSTORAGE_STATS)) return 2;
    if (OFF(REF_STATS, ErrorCount) != offsetof(kit::DSTORAGE_STATS, ErrorCount)) return 3;
    if (OFF(REF_STATS, CurrentTitleMemoryUsageBytes) != offsetof(kit::DSTORAGE_STATS, CurrentTitleMemoryUsageBytes)) return 4;
    if (sizeof(REF_QUEUE_DESC) != sizeof(kit::DSTORAGE_QUEUE_DESC)) return 5;
    if (sizeof(REF_QUEUE_DESC1) != sizeof(kit::DSTORAGE_QUEUE_DESC1)) return 6;
    if (sizeof(REF_QUEUE_OPTIONS) != sizeof(kit::DSTORAGE_QUEUE_OPTIONS)) return 7;
    return 0;
}
