#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

#include "shim.h"
#include "sk_dxil.h"

struct job
{
    const unsigned char *blob;
    uint32_t bytes;
    const unsigned char *payload;
    uint32_t payload_bytes;
    int found;
};

static volatile LONG g_arrived;
static int g_threads;

static DWORD WINAPI lookup_one(LPVOID param)
{
    job *j = static_cast<job *>(param);
    InterlockedIncrement(&g_arrived);
    while (g_arrived < g_threads)
    {
    }
    const void *code = nullptr;
    uint32_t code_bytes = 0;
    const bool found = sk_dxil_lookup(j->blob, j->bytes, &code, &code_bytes);
    j->found = found && code_bytes == j->payload_bytes && std::memcmp(code, j->payload, j->payload_bytes) == 0;
    return 0;
}

static void write_cache(const char *path, const unsigned char *blob, uint32_t bytes, const unsigned char *payload,
                        uint32_t payload_bytes)
{
    unsigned char header[SK_DXIL_HEADER_BYTES];
    std::memset(header, 0, sizeof(header));
    std::memcpy(header + SK_DXIL_OFF_MAGIC, SK_DXIL_MAGIC, SK_DXIL_MAGIC_BYTES);
    const uint32_t version = SK_DXIL_VERSION;
    std::memcpy(header + SK_DXIL_OFF_VERSION, &version, sizeof(version));
    std::memcpy(header + SK_DXIL_OFF_LIFTER, SK_DXIL_LIFTER_VERSION, sizeof(SK_DXIL_LIFTER_VERSION));
    sk_sha256(blob, bytes, header + SK_DXIL_OFF_SHA256);
    std::memcpy(header + SK_DXIL_OFF_PAYLOAD_BYTES, &payload_bytes, sizeof(payload_bytes));
    std::FILE *f = std::fopen(path, "wb");
    if (!f)
        return;
    std::fwrite(header, 1, sizeof(header), f);
    std::fwrite(payload, 1, payload_bytes, f);
    std::fclose(f);
}

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char *dir = argc > 1 ? argv[1] : ".";
    int keys = argc > 2 ? std::atoi(argv[2]) : 64;
    g_threads = argc > 3 ? std::atoi(argv[3]) : 8;
    if (keys < 1)
        keys = 1;
    if (keys > 512)
        keys = 512;
    if (g_threads < 2)
        g_threads = 2;
    if (g_threads > 64)
        g_threads = 64;
    if (!SetEnvironmentVariableA("SK_DXIL_CACHE", dir))
    {
        std::printf("cannot set SK_DXIL_CACHE\n");
        return 2;
    }
    unsigned char payload[64];
    std::memset(payload, 0xc3, sizeof(payload));
    job jobs[64];
    HANDLE handles[64];
    int failures = 0;
    int lookups = 0;
    int hits = 0;
    for (int k = 0; k < keys; ++k)
    {
        unsigned char blob[40];
        std::memset(blob, 0xa5, sizeof(blob));
        blob[0] = static_cast<unsigned char>(k);
        blob[1] = static_cast<unsigned char>(k >> 8);
        uint32_t length = 0;
        const uint64_t key = sk_dxil_key(blob, sizeof(blob), &length);
        char path[340];
        std::snprintf(path, sizeof(path), "%s/%016llx%08x.dxil", dir, static_cast<unsigned long long>(key), length);
        write_cache(path, blob, sizeof(blob), payload, sizeof(payload));
        g_arrived = 0;
        std::memset(jobs, 0, sizeof(jobs));
        std::memset(handles, 0, sizeof(handles));
        for (int i = 0; i < g_threads; ++i)
        {
            jobs[i].blob = blob;
            jobs[i].bytes = sizeof(blob);
            jobs[i].payload = payload;
            jobs[i].payload_bytes = sizeof(payload);
            handles[i] = CreateThread(nullptr, 0, lookup_one, &jobs[i], 0, nullptr);
        }
        for (int i = 0; i < g_threads; ++i)
        {
            if (handles[i])
                WaitForSingleObject(handles[i], 30000);
            if (handles[i])
                CloseHandle(handles[i]);
        }
        for (int i = 0; i < g_threads; ++i)
        {
            ++lookups;
            if (jobs[i].found)
                ++hits;
            else
            {
                std::printf("FAIL key=%016llx thread=%d did not read the cached payload\n",
                            static_cast<unsigned long long>(key), i);
                ++failures;
            }
        }
    }
    std::printf("%s concurrent lookups find the cached payload : %d of %d\n", failures ? "FAIL" : "ok  ", hits, lookups);
    std::printf("failures=%d\n", failures);
    return failures ? 1 : 0;
}
