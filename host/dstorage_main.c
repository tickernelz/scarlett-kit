#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "shim.h"

#include "storage_dstorage_types.h"
#include "storage_dstorage_errors.h"

typedef struct DStorageFactory DStorageFactory;
typedef struct DStorageFile DStorageFile;
typedef struct DStorageStatusArray DStorageStatusArray;
typedef struct DStorageQueue DStorageQueue;

typedef struct DStorageFactoryVtbl {
    HRESULT (WINAPI *QueryInterface)(DStorageFactory *, REFIID, void **);
    ULONG (WINAPI *AddRef)(DStorageFactory *);
    ULONG (WINAPI *Release)(DStorageFactory *);
    HRESULT (WINAPI *CreateQueue)(DStorageFactory *, const DSTORAGE_QUEUE_DESC *, REFIID, void **);
    HRESULT (WINAPI *OpenFile)(DStorageFactory *, const WCHAR *, REFIID, void **);
    HRESULT (WINAPI *CreateStatusArray)(DStorageFactory *, UINT32, const CHAR *, REFIID, void **);
    HRESULT (WINAPI *SetCpuAffinity)(DStorageFactory *, UINT64);
    void (WINAPI *SetDebugFlags)(DStorageFactory *, UINT32);
    HRESULT (WINAPI *SetStagingBufferSize)(DStorageFactory *, UINT32);
    void (WINAPI *GetStats)(DStorageFactory *, DSTORAGE_STATS *);
    HRESULT (WINAPI *CreateQueue1)(DStorageFactory *, const DSTORAGE_QUEUE_DESC1 *, REFIID, void **);
} DStorageFactoryVtbl;

typedef struct DStorageFileVtbl {
    HRESULT (WINAPI *QueryInterface)(DStorageFile *, REFIID, void **);
    ULONG (WINAPI *AddRef)(DStorageFile *);
    ULONG (WINAPI *Release)(DStorageFile *);
    void (WINAPI *Close)(DStorageFile *);
    HANDLE (WINAPI *GetHandle)(DStorageFile *);
} DStorageFileVtbl;

typedef struct DStorageStatusArrayVtbl {
    HRESULT (WINAPI *QueryInterface)(DStorageStatusArray *, REFIID, void **);
    ULONG (WINAPI *AddRef)(DStorageStatusArray *);
    ULONG (WINAPI *Release)(DStorageStatusArray *);
    BOOL (WINAPI *IsComplete)(DStorageStatusArray *, UINT32);
    HRESULT (WINAPI *GetHResult)(DStorageStatusArray *, UINT32);
} DStorageStatusArrayVtbl;

typedef struct DStorageQueueVtbl {
    HRESULT (WINAPI *QueryInterface)(DStorageQueue *, REFIID, void **);
    ULONG (WINAPI *AddRef)(DStorageQueue *);
    ULONG (WINAPI *Release)(DStorageQueue *);
    void (WINAPI *EnqueueRequest)(DStorageQueue *, const DSTORAGE_REQUEST *);
    void (WINAPI *EnqueueStatus)(DStorageQueue *, DStorageStatusArray *, UINT32);
    void (WINAPI *EnqueueSignal)(DStorageQueue *, void *, UINT64);
    void (WINAPI *Submit)(DStorageQueue *);
    void (WINAPI *CancelRequestsWithTag)(DStorageQueue *, UINT64, UINT64);
    void (WINAPI *Close)(DStorageQueue *);
    HANDLE (WINAPI *GetErrorEvent)(DStorageQueue *);
    void (WINAPI *RetrieveErrorRecord)(DStorageQueue *, DSTORAGE_ERROR_RECORD *);
    void (WINAPI *Query)(DStorageQueue *, DSTORAGE_QUEUE_INFO *);
    void (WINAPI *EnqueueSetEvent)(DStorageQueue *, HANDLE);
    void (WINAPI *Query1)(DStorageQueue *, DSTORAGE_QUEUE_INFO1 *);
} DStorageQueueVtbl;

struct DStorageFactory { const DStorageFactoryVtbl *vtbl; };
struct DStorageFile { const DStorageFileVtbl *vtbl; };
struct DStorageStatusArray { const DStorageStatusArrayVtbl *vtbl; };
struct DStorageQueue { const DStorageQueueVtbl *vtbl; };

HRESULT WINAPI DStorageGetFactory(REFIID riid, void **factory);

static const IID g_iid_factory_x = {0xfb3b54ac, 0xbf82, 0x463a, {0xb7, 0x77, 0x73, 0x19, 0x58, 0x37, 0x86, 0x4d}};
static const IID g_iid_factory_x2 = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};
static const IID g_iid_file_x = {0x43704f9f, 0x27c6, 0x4a9f, {0x88, 0x15, 0xd1, 0x65, 0x27, 0x89, 0x4d, 0xf4}};
static const IID g_iid_status_array_x = {0xcd66d752, 0x2786, 0x44f7, {0x90, 0x70, 0xe2, 0xa6, 0xfd, 0xad, 0x3f, 0x1b}};
static const IID g_iid_queue_x = {0xa3f6649a, 0x8c2c, 0x4b3a, {0x8b, 0x6e, 0x10, 0x18, 0x6a, 0x04, 0xb9, 0xbc}};
static const IID g_iid_bogus = {0x11223344, 0x5566, 0x7788, {0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00}};

static int checks;
static int failures;

static void check(int ok, const char *name, const char *detail)
{
    checks++;
    if (!ok)
        failures++;
    printf("%s %-62s %s\n", ok ? "ok  " : "FAIL", name, detail ? detail : "");
}

static BOOL wait_complete(DStorageStatusArray *sa, UINT32 index, DWORD ms)
{
    DWORD start = GetTickCount();
    while (!sa->vtbl->IsComplete(sa, index)) {
        if (GetTickCount() - start > ms)
            return FALSE;
        Sleep(1);
    }
    return TRUE;
}

static void ascii_to_wide(const char *text, WCHAR *out, size_t capacity)
{
    size_t i = 0;
    while (text[i] && i + 1 < capacity) {
        out[i] = (WCHAR)(unsigned char)text[i];
        i++;
    }
    out[i] = 0;
}

static int read_fixture(const char *name, unsigned char *out, size_t capacity, size_t *got)
{
    FILE *f = fopen(name, "rb");
    if (!f)
        return 0;
    got[0] = fread(out, 1, capacity, f);
    fclose(f);
    return 1;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    unsigned char compressed[4096];
    unsigned char expected[8192];
    unsigned char inflated[8192];
    size_t compressed_len = 0;
    size_t expected_len = 0;
    DStorageFactory *factory = NULL;
    DStorageQueue *queue = NULL;
    DStorageStatusArray *status = NULL;
    DSTORAGE_QUEUE_DESC1 desc;
    DSTORAGE_REQUEST request;
    DSTORAGE_STATS stats;
    HRESULT hr;
    UINT32 i;

    if (!read_fixture("zlib_record0_xbch.z", compressed, sizeof compressed, &compressed_len) ||
        !read_fixture("zlib_record0_xbch.bin", expected, sizeof expected, &expected_len)) {
        printf("FAIL cannot read zlib_record0_xbch fixtures from the working directory\n");
        return 1;
    }
    check(compressed_len == 1521 && expected_len == 6722, "fixtures are the 1521-to-6722 byte record", "");

    check(DStorageGetFactory(&g_iid_bogus, (void **)&factory) == E_NOINTERFACE && factory == NULL, "unknown factory IID is refused", "");
    check(DStorageGetFactory(&g_iid_factory_x, NULL) == E_POINTER, "null factory output is refused", "");
    hr = DStorageGetFactory(&g_iid_factory_x, (void **)&factory);
    check(hr == S_OK && factory != NULL, "factory is created for IDStorageFactoryX", "");
    {
        DStorageFactory *second = NULL;
        check(DStorageGetFactory(&g_iid_factory_x2, (void **)&second) == S_OK && second == factory, "second request returns the same singleton", "");
    }

    memset(&desc, 0, sizeof desc);
    desc.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
    desc.Capacity = 128;
    desc.Priority = DSTORAGE_PRIORITY_REALTIME;
    desc.Name = "host";
    desc.Options.AutoSubmitDisabled = 1;
    check(factory->vtbl->CreateStatusArray(factory, 2, "host", &g_iid_bogus, (void **)&status) == E_NOINTERFACE, "status array refuses a wrong IID", "");
    hr = factory->vtbl->CreateStatusArray(factory, 2, "host", &g_iid_status_array_x, (void **)&status);
    check(hr == S_OK && status != NULL, "status array is created", "");
    check(factory->vtbl->CreateQueue1(factory, &desc, &g_iid_bogus, (void **)&queue) == E_NOINTERFACE, "queue refuses a wrong IID", "");
    hr = factory->vtbl->CreateQueue1(factory, &desc, &g_iid_queue_x, (void **)&queue);
    check(hr == S_OK && queue != NULL, "queue is created", "");

    memset(&request, 0, sizeof request);
    request.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
    request.Options.ZlibDecompress = 1;
    request.Destination = inflated;
    request.DestinationSize = (UINT32)expected_len;
    request.Source = compressed;
    request.SourceSize = (UINT32)compressed_len;
    memset(inflated, 0, sizeof inflated);
    queue->vtbl->EnqueueRequest(queue, &request);
    queue->vtbl->EnqueueStatus(queue, status, 0);
    check(wait_complete(status, 0, 2000) == FALSE && status->vtbl->GetHResult(status, 0) == E_PENDING, "status slot is pending before submit", "");
    queue->vtbl->Submit(queue);
    check(wait_complete(status, 0, 15000), "zlib record request completes", "");
    {
        char detail[64];
        snprintf(detail, sizeof detail, "hr=0x%08x", (unsigned)status->vtbl->GetHResult(status, 0));
        check(status->vtbl->GetHResult(status, 0) == S_OK, "zlib record request succeeds", detail);
        if (status->vtbl->GetHResult(status, 0) != S_OK) {
            DSTORAGE_ERROR_RECORD record;
            memset(&record, 0, sizeof record);
            queue->vtbl->RetrieveErrorRecord(queue, &record);
            printf("error record count=%u hr=0x%08x type=%d\n", record.FailureCount, (unsigned)record.FirstFailure.HResult, record.FirstFailure.CommandType);
        }
    }
    check(memcmp(inflated, expected, expected_len) == 0, "inflated bytes match zlib_record0_xbch.bin", "");

    sk_alloc_stats_reset();
    for (i = 0; i < 100; i++) {
        memset(&request, 0, sizeof request);
        request.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
        request.Options.ZlibDecompress = 1;
        request.Destination = inflated;
        request.DestinationSize = (UINT32)expected_len;
        request.Source = compressed;
        request.SourceSize = (UINT32)compressed_len;
        queue->vtbl->EnqueueRequest(queue, &request);
        queue->vtbl->EnqueueStatus(queue, status, 0);
        queue->vtbl->Submit(queue);
        if (!wait_complete(status, 0, 15000) || status->vtbl->GetHResult(status, 0) != S_OK)
            break;
        if (memcmp(inflated, expected, expected_len) != 0)
            break;
    }
    check(i == 100, "100 streaming zlib requests complete with matching bytes", "");
    sk_alloc_report("dstorage-request", 100);

    memset(&request, 0, sizeof request);
    request.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
    request.Options.ZlibDecompress = 1;
    request.Destination = inflated;
    request.DestinationSize = 64;
    request.Source = compressed;
    request.SourceSize = 16;
    queue->vtbl->EnqueueRequest(queue, &request);
    queue->vtbl->EnqueueStatus(queue, status, 0);
    queue->vtbl->Submit(queue);
    check(wait_complete(status, 0, 15000), "truncated zlib request completes", "");
    check(FAILED(status->vtbl->GetHResult(status, 0)), "truncated zlib request reports a failure", "");

    {
        DSTORAGE_QUEUE_DESC1 auto_desc = desc;
        DStorageQueue *auto_queue = NULL;
        auto_desc.Options.AutoSubmitDisabled = 0;
        hr = factory->vtbl->CreateQueue1(factory, &auto_desc, &g_iid_queue_x, (void **)&auto_queue);
        check(hr == S_OK && auto_queue != NULL, "auto-submit queue is created", "");
        if (auto_queue) {
            memset(&request, 0, sizeof request);
            request.Options.SourceType = DSTORAGE_REQUEST_SOURCE_MEMORY;
            request.Options.ZlibDecompress = 1;
            request.Destination = inflated;
            request.DestinationSize = (UINT32)expected_len;
            request.Source = compressed;
            request.SourceSize = (UINT32)compressed_len;
            auto_queue->vtbl->EnqueueRequest(auto_queue, &request);
            auto_queue->vtbl->EnqueueStatus(auto_queue, status, 1);
            check(wait_complete(status, 1, 15000), "auto-submit queue completes the request without Submit", "");
            check(memcmp(inflated, expected, expected_len) == 0, "auto-submit queue writes the record bytes", "");
            auto_queue->vtbl->Release(auto_queue);
        }
    }

    factory->vtbl->GetStats(factory, &stats);
    check(stats.ErrorCount > 0, "factory error counter records the failed request", "");
    check(stats.MaxOpenFileCount >= 0 && stats.CurrentOpenFileCount == 0, "no file is left open", "");

    {
        WCHAR wide_path[256];
        DStorageFile *file = NULL;
        ascii_to_wide("zlib_record0_xbch.z", wide_path, 256);
        hr = factory->vtbl->OpenFile(factory, wide_path, &g_iid_file_x, (void **)&file);
        check(hr == S_OK && file != NULL, "OpenFile opens the fixture from the executable directory", "");
        if (file) {
            LARGE_INTEGER size;
            HANDLE own = file->vtbl->GetHandle(file);
            check(GetFileSizeEx(own, &size) && size.QuadPart == 1521, "opened file is 1521 bytes", "");
            check(own && CloseHandle(own), "the caller closes its GetHandle handle", "");
            file->vtbl->Release(file);
        }
    }

    queue->vtbl->Release(queue);
    status->vtbl->Release(status);
    factory->vtbl->Release(factory);
    printf("dstorage-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
