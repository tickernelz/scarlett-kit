#pragma once
#include <windows.h>
#include <stdint.h>
#include <stddef.h>

#ifndef E_PENDING
#define E_PENDING ((HRESULT)0x8000000AL)
#endif

typedef INT8 DSTORAGE_PRIORITY;
typedef UINT64 DSTORAGE_REQUEST_SOURCE_TYPE;

enum { DSTORAGE_PRIORITY_LOW = -1, DSTORAGE_PRIORITY_NORMAL = 0, DSTORAGE_PRIORITY_HIGH = 1, DSTORAGE_PRIORITY_REALTIME = 2 };
enum { DSTORAGE_MIN_QUEUE_CAPACITY = 0x80, DSTORAGE_MAX_QUEUE_CAPACITY = 0x2000, DSTORAGE_MAX_DESTINATION_SIZE = 0x2000000 };
enum { DSTORAGE_REQUEST_SOURCE_FILE = 0, DSTORAGE_REQUEST_SOURCE_MEMORY = 1 };
enum { DSTORAGE_COMMAND_TYPE_NONE = -1, DSTORAGE_COMMAND_TYPE_REQUEST = 0, DSTORAGE_COMMAND_TYPE_STATUS = 1, DSTORAGE_COMMAND_TYPE_SIGNAL = 2, DSTORAGE_COMMAND_TYPE_EVENT = 3 };
enum { DSTORAGE_REQUEST_MAX_NAME = 64 };
enum { DSTORAGE_BCPACK_MODE_NONE = 0, DSTORAGE_BCPACK_MODE_BC1 = 1, DSTORAGE_BCPACK_MODE_BC2 = 2, DSTORAGE_BCPACK_MODE_BC3 = 3, DSTORAGE_BCPACK_MODE_BC4 = 4, DSTORAGE_BCPACK_MODE_BC5 = 5, DSTORAGE_BCPACK_MODE_BC6H = 6, DSTORAGE_BCPACK_MODE_BC7 = 7 };
enum { DSTORAGE_SWIZZLE_MODE_NONE = 0, DSTORAGE_SWIZZLE_MODE_MAX = 5 };

typedef struct DSTORAGE_QUEUE_DESC {
    DSTORAGE_REQUEST_SOURCE_TYPE SourceType;
    UINT16 Capacity;
    DSTORAGE_PRIORITY Priority;
    const CHAR* Name;
} DSTORAGE_QUEUE_DESC;

typedef union DSTORAGE_QUEUE_OPTIONS {
    struct {
        UINT64 AutoSubmitDisabled : 1;
        UINT64 Reserved : 63;
    };
    UINT64 AsUINT64;
} DSTORAGE_QUEUE_OPTIONS;

typedef union DSTORAGE_REQUEST_OPTIONS {
    struct {
        UINT64 ZlibDecompress : 1;
        UINT64 BcpackMode : 4;
        UINT64 SwizzleMode : 16;
        UINT64 DestinationIsPhysicalPages : 1;
        UINT64 SourceType : 1;
        UINT64 SourceIsPhysicalPages : 1;
        UINT64 Reserved : 40;
    };
    UINT64 AsUINT64;
} DSTORAGE_REQUEST_OPTIONS;

typedef struct DSTORAGE_REQUEST {
    DSTORAGE_REQUEST_OPTIONS Options;
    union {
        void* Destination;
        struct {
            ULONG_PTR* DestinationPageArray;
            UINT16 DestinationPageOffset;
        };
    };
    UINT32 DestinationSize;
    union {
        struct {
            void* File;
            UINT64 FileOffset;
        };
        void* Source;
        struct {
            ULONG_PTR* SourcePageArray;
            UINT16 SourcePageOffset;
        };
    };
    UINT32 SourceSize;
    UINT32 IntermediateSize;
    UINT64 CancellationTag;
    const CHAR* Name;
} DSTORAGE_REQUEST;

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

typedef struct DSTORAGE_ERROR_RECORD_REQUEST {
    DSTORAGE_REQUEST_OPTIONS Options;
    void* Destination;
    UINT32 DestinationSize;
    WCHAR Filename[MAX_PATH];
    UINT64 FileOffset;
    void* Source;
    UINT32 SourceSize;
    UINT64 CancellationTag;
    CHAR Name[DSTORAGE_REQUEST_MAX_NAME];
} DSTORAGE_ERROR_RECORD_REQUEST;

typedef struct DSTORAGE_ERROR_RECORD_FIRST_FAILURE {
    HRESULT HResult;
    INT32 CommandType;
    union {
        DSTORAGE_ERROR_RECORD_REQUEST Request;
        struct {
            void* StatusArray;
            UINT32 Index;
        } Status;
        struct {
            void* Fence;
            UINT64 Value;
        } Signal;
        struct {
            HANDLE Handle;
        } Event;
    };
} DSTORAGE_ERROR_RECORD_FIRST_FAILURE;

typedef struct DSTORAGE_ERROR_RECORD {
    UINT32 FailureCount;
    DSTORAGE_ERROR_RECORD_FIRST_FAILURE FirstFailure;
} DSTORAGE_ERROR_RECORD;

typedef struct DSTORAGE_QUEUE_INFO {
    DSTORAGE_QUEUE_DESC Desc;
    UINT16 EmptySlotCount;
    UINT16 RequestCountUntilAutoSubmit;
} DSTORAGE_QUEUE_INFO;

typedef struct DSTORAGE_QUEUE_INFO1 {
    DSTORAGE_QUEUE_DESC1 Desc;
    UINT16 EmptySlotCount;
    UINT16 RequestCountUntilAutoSubmit;
} DSTORAGE_QUEUE_INFO1;

_Static_assert(sizeof(DSTORAGE_PRIORITY_STATS) == 48, "DSTORAGE_PRIORITY_STATS must match evidence/gdk/dstorage_xs.h");
_Static_assert(sizeof(DSTORAGE_STATS) == 256, "DSTORAGE_STATS must match evidence/gdk/dstorage_xs.h");
_Static_assert(offsetof(DSTORAGE_STATS, ErrorCount) == 252, "DSTORAGE_STATS tail must match evidence/gdk/dstorage_xs.h");
_Static_assert(sizeof(DSTORAGE_QUEUE_DESC) == 24, "DSTORAGE_QUEUE_DESC must match evidence/gdk/dstorage_xs.h");
_Static_assert(sizeof(DSTORAGE_QUEUE_DESC1) == 32, "DSTORAGE_QUEUE_DESC1 must match evidence/gdk/dstorage_xs.h");
_Static_assert(sizeof(DSTORAGE_REQUEST) == 72, "DSTORAGE_REQUEST must be 0x48 bytes (TuxBox abi.rs:117-131, xcl dstorage.rs:11-18)");
_Static_assert(offsetof(DSTORAGE_REQUEST, DestinationSize) == 24, "DSTORAGE_REQUEST.DestinationSize must be at +0x18");
_Static_assert(offsetof(DSTORAGE_REQUEST, SourceSize) == 48, "DSTORAGE_REQUEST.SourceSize must be at +0x30");
_Static_assert(offsetof(DSTORAGE_REQUEST, CancellationTag) == 56, "DSTORAGE_REQUEST.CancellationTag must be at +0x38");
_Static_assert(offsetof(DSTORAGE_REQUEST, Name) == 64, "DSTORAGE_REQUEST.Name must be at +0x40");
_Static_assert(offsetof(DSTORAGE_REQUEST, FileOffset) == 40, "DSTORAGE_REQUEST.FileOffset must be at +0x28");
_Static_assert(sizeof(DSTORAGE_ERROR_RECORD) == 0x290, "DSTORAGE_ERROR_RECORD must be 0x290 bytes (TuxBox abi.rs:117-131)");
_Static_assert(offsetof(DSTORAGE_ERROR_RECORD, FirstFailure) == 8, "DSTORAGE_ERROR_RECORD.FirstFailure must be at +8");
_Static_assert(sizeof(DSTORAGE_QUEUE_INFO1) == 40, "DSTORAGE_QUEUE_INFO1 must be 0x28 bytes");

HRESULT WINAPI DStorageGetFactory(REFIID riid, void** ppv);
