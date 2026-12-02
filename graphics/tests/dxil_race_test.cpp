#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../pc_side/sk_dxil.h"

struct worker
{
    const void* blob;
    uint32_t bytes;
    HANDLE barrier;
    int found;
    const void* code;
    uint32_t code_bytes;
};

static DWORD WINAPI run(LPVOID arg)
{
    worker* w = (worker*)arg;
    WaitForSingleObject(w->barrier, INFINITE);
    w->found = sk_dxil_lookup(w->blob, w->bytes, &w->code, &w->code_bytes) ? 1 : 0;
    return 0;
}

static bool read_file(const char* path, unsigned char** data, uint32_t* size)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char* buf = (unsigned char*)malloc((size_t)n);
    const size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n)
    {
        free(buf);
        return false;
    }
    *data = buf;
    *size = (uint32_t)n;
    return true;
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        printf("usage: dxil_race_test <cache_dir> <blob.dxbc>\n");
        return 2;
    }
    SetEnvironmentVariableA("SK_DXIL_CACHE", argv[1]);
    unsigned char* blob = nullptr;
    uint32_t blob_bytes = 0;
    if (!read_file(argv[2], &blob, &blob_bytes))
    {
        printf("read failed\n");
        return 2;
    }
    uint32_t length = 0;
    const uint64_t key = sk_dxil_key(blob, blob_bytes, &length);
    char path[340];
    snprintf(path, sizeof(path), "%s/%016llx%08x.dxil", argv[1], (unsigned long long)key, length);
    const char payload[8] = "RACETST";
    unsigned char header[SK_DXIL_HEADER_BYTES];
    memset(header, 0, sizeof(header));
    memcpy(header + SK_DXIL_OFF_MAGIC, SK_DXIL_MAGIC, SK_DXIL_MAGIC_BYTES);
    const uint32_t version = SK_DXIL_VERSION;
    memcpy(header + SK_DXIL_OFF_VERSION, &version, sizeof(version));
    memcpy(header + SK_DXIL_OFF_LIFTER, SK_DXIL_LIFTER_VERSION, sizeof(SK_DXIL_LIFTER_VERSION));
    sk_sha256(blob, blob_bytes, header + SK_DXIL_OFF_SHA256);
    const uint32_t payload_bytes = sizeof(payload);
    memcpy(header + SK_DXIL_OFF_PAYLOAD_BYTES, &payload_bytes, sizeof(payload_bytes));
    FILE* f = fopen(path, "wb");
    if (f)
    {
        fwrite(header, 1, sizeof(header), f);
        fwrite(payload, 1, sizeof(payload), f);
        fclose(f);
    }

    enum { THREADS = 8 };
    worker workers[THREADS];
    HANDLE handles[THREADS];
    HANDLE barrier = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    if (!barrier)
    {
        printf("barrier failed\n");
        return 2;
    }
    for (int i = 0; i < THREADS; ++i)
    {
        memset(&workers[i], 0, sizeof(worker));
        workers[i].blob = blob;
        workers[i].bytes = blob_bytes;
        workers[i].barrier = barrier;
        handles[i] = CreateThread(nullptr, 0, run, &workers[i], 0, nullptr);
    }
    SetEvent(barrier);
    WaitForMultipleObjects(THREADS, handles, TRUE, 30000);
    CloseHandle(barrier);
    int failures = 0;
    int found = 0;
    for (int i = 0; i < THREADS; ++i)
    {
        if (handles[i])
            CloseHandle(handles[i]);
        if (workers[i].found && workers[i].code_bytes == (uint32_t)sizeof(payload) &&
            memcmp(workers[i].code, payload, sizeof(payload)) == 0)
            ++found;
    }
    printf("%s cold-start threads find the existing file : %d of %d\n", found == THREADS ? "ok  " : "FAIL", found, THREADS);
    if (found != THREADS)
        ++failures;

    worker again;
    memset(&again, 0, sizeof(again));
    again.blob = blob;
    again.bytes = blob_bytes;
    run(&again);
    printf("%s the cache is not poisoned after the race : %d\n", again.found ? "ok  " : "FAIL", again.found);
    if (!again.found)
        ++failures;

    free(blob);
    DeleteFileA(path);
    printf("failures=%d\n", failures);
    return failures ? 1 : 0;
}
