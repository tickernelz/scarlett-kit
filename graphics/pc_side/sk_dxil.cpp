#include "sk_dxil.h"
#include <stdio.h>
#include <string.h>

enum { SK_DXIL_SLOTS = 32768 };

struct sk_dxil_entry
{
    uint64_t key;
    uint32_t length;
    uint32_t code_bytes;
    unsigned char* code;
    sk_dxil_outcome outcome;
};

static sk_dxil_entry sk_dxil_slots[SK_DXIL_SLOTS];
static SRWLOCK sk_dxil_lock = SRWLOCK_INIT;
static uint32_t sk_dxil_hits;
static uint32_t sk_dxil_misses;
static uint32_t sk_dxil_negatives;
static uint32_t sk_dxil_loaded;
static volatile LONG sk_dxil_full;
static char sk_dxil_dir[260];
static INIT_ONCE sk_dxil_dir_once_state = INIT_ONCE_STATIC_INIT;

static_assert(sizeof(SK_DXIL_MAGIC) - 1 == SK_DXIL_MAGIC_BYTES, "the magic defines must agree");
static_assert(sizeof(SK_DXIL_LIFTER_VERSION) <= SK_DXIL_LIFTER_CHARS, "the lifter version must fit the header");
static_assert(SK_DXIL_OFF_VERSION == SK_DXIL_OFF_MAGIC + SK_DXIL_MAGIC_BYTES, "the layout must not overlap");
static_assert(SK_DXIL_OFF_LIFTER == SK_DXIL_OFF_VERSION + 4u, "the layout must not overlap");
static_assert(SK_DXIL_OFF_SHA256 == SK_DXIL_OFF_LIFTER + SK_DXIL_LIFTER_CHARS, "the layout must not overlap");
static_assert(SK_DXIL_OFF_PAYLOAD_BYTES == SK_DXIL_OFF_SHA256 + 32u, "the layout must not overlap");
static_assert(SK_DXIL_OFF_RESERVED == SK_DXIL_OFF_PAYLOAD_BYTES + 4u, "the layout must not overlap");
static_assert(SK_DXIL_HEADER_BYTES == SK_DXIL_OFF_RESERVED + 4u, "the header must end after the reserved word");

static const uint32_t sk_sha256_round[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
};

uint64_t sk_dxil_key(const void* blob, uint32_t bytes, uint32_t* length)
{
    if (length)
        *length = bytes;
    if (!blob || !bytes)
        return 0;
    const unsigned char* p = static_cast<const unsigned char*>(blob);
    uint64_t h = 0xcbf29ce484222325ull;
    for (uint32_t i = 0; i < bytes; ++i)
    {
        h ^= p[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

static uint32_t sk_dxil_slot(uint64_t key)
{
    return (uint32_t)((key ^ (key >> 32)) % SK_DXIL_SLOTS);
}

static uint32_t sk_sha256_ror(uint32_t v, uint32_t n)
{
    return (v >> n) | (v << (32 - n));
}

static void sk_sha256_block(uint32_t h[8], const unsigned char* block)
{
    uint32_t w[64];
    for (uint32_t i = 0; i < 16; ++i)
        w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) | (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
               (static_cast<uint32_t>(block[i * 4 + 2]) << 8) | static_cast<uint32_t>(block[i * 4 + 3]);
    for (uint32_t i = 16; i < 64; ++i)
    {
        const uint32_t s0 = sk_sha256_ror(w[i - 15], 7) ^ sk_sha256_ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const uint32_t s1 = sk_sha256_ror(w[i - 2], 17) ^ sk_sha256_ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], k = h[7];
    for (uint32_t i = 0; i < 64; ++i)
    {
        const uint32_t big_s1 = sk_sha256_ror(e, 6) ^ sk_sha256_ror(e, 11) ^ sk_sha256_ror(e, 25);
        const uint32_t choose = (e & f) ^ (~e & g);
        const uint32_t t1 = k + big_s1 + choose + sk_sha256_round[i] + w[i];
        const uint32_t big_s0 = sk_sha256_ror(a, 2) ^ sk_sha256_ror(a, 13) ^ sk_sha256_ror(a, 22);
        const uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t t2 = big_s0 + majority;
        k = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
    h[5] += f;
    h[6] += g;
    h[7] += k;
}

void sk_sha256(const void* data, uint32_t bytes, unsigned char out[32])
{
    static const uint32_t seed[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                                     0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    uint32_t h[8];
    memcpy(h, seed, sizeof(h));
    const unsigned char* p = static_cast<const unsigned char*>(data);
    uint32_t left = bytes;
    while (left >= 64)
    {
        sk_sha256_block(h, p);
        p += 64;
        left -= 64;
    }
    unsigned char tail[128];
    memset(tail, 0, sizeof(tail));
    if (left)
        memcpy(tail, p, left);
    tail[left] = 0x80u;
    const uint32_t tail_bytes = (left + 9 <= 64) ? 64u : 128u;
    const uint64_t bits = static_cast<uint64_t>(bytes) * 8u;
    for (uint32_t i = 0; i < 8; ++i)
        tail[tail_bytes - 1 - i] = static_cast<unsigned char>(bits >> (i * 8));
    sk_sha256_block(h, tail);
    if (tail_bytes == 128)
        sk_sha256_block(h, tail + 64);
    for (uint32_t i = 0; i < 8; ++i)
    {
        out[i * 4] = static_cast<unsigned char>(h[i] >> 24);
        out[i * 4 + 1] = static_cast<unsigned char>(h[i] >> 16);
        out[i * 4 + 2] = static_cast<unsigned char>(h[i] >> 8);
        out[i * 4 + 3] = static_cast<unsigned char>(h[i]);
    }
}

static uint32_t sk_dxil_u32(const unsigned char* p)
{
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

static uint32_t sk_dxil_count(const char* suffix)
{
    char pattern[300];
    if (_snprintf_s(pattern, sizeof(pattern), _TRUNCATE, "%s/*%s", sk_dxil_dir, suffix) <= 0)
        return 0;
    WIN32_FIND_DATAA found;
    HANDLE find = FindFirstFileA(pattern, &found);
    if (find == INVALID_HANDLE_VALUE)
        return 0;
    uint32_t files = 0;
    do
    {
        if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
            ++files;
    } while (FindNextFileA(find, &found));
    FindClose(find);
    return files;
}

static BOOL CALLBACK sk_dxil_dir_init(PINIT_ONCE once, PVOID parameter, PVOID* context)
{
    (void)once;
    (void)parameter;
    (void)context;
    const DWORD n = GetEnvironmentVariableA("SK_DXIL_CACHE", sk_dxil_dir, sizeof(sk_dxil_dir));
    const bool from_env = n > 0 && n < sizeof(sk_dxil_dir);
    if (!from_env)
        strncpy(sk_dxil_dir, "dxil", sizeof(sk_dxil_dir) - 1);
    char source[160] = "SK_DXIL_CACHE";
    if (n >= sizeof(sk_dxil_dir))
        _snprintf_s(source, sizeof(source), _TRUNCATE,
                    "default, relative to the working directory: SK_DXIL_CACHE is %lu characters, longer than the %u the kit holds",
                    (unsigned long)(n - 1), (unsigned)(sizeof(sk_dxil_dir) - 1));
    else if (!from_env)
        strncpy(source, "default, relative to the working directory", sizeof(source) - 1);
    const DWORD attributes = GetFileAttributesA(sk_dxil_dir);
    const bool exists = attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    const uint32_t files = exists ? sk_dxil_count(".dxil") : 0;
    const uint32_t not_lifted = exists ? sk_dxil_count(SK_DXIL_NOT_LIFTED_SUFFIX) : 0;
    const char* warning = "";
    if (!exists)
        warning = " WARNING: the directory does not exist, every shader lookup will be a cache_miss (tools/launcher.sh build "
                  "creates the cache and run exports SK_DXIL_CACHE)";
    else if (files == 0)
        warning = " WARNING: the directory holds no .dxil file, every shader lookup will be a cache_miss or not_lifted "
                  "(rebuild the cache with graphics/tools/dxil_cache.py)";
    char line[720];
    if (_snprintf_s(line, sizeof(line), _TRUNCATE, "scarlett-kit d3d12_xs: dxil cache: dir=%s files=%u lifter=%s not_lifted=%u source=%s%s\n",
                    sk_dxil_dir, files, SK_DXIL_LIFTER_VERSION, not_lifted, source, warning) > 0)
        OutputDebugStringA(line);
    return TRUE;
}

const char* sk_dxil_outcome_name(sk_dxil_outcome outcome)
{
    switch (outcome)
    {
    case SK_DXIL_HIT:
        return "hit";
    case SK_DXIL_CACHE_MISS:
        return "cache_miss";
    case SK_DXIL_NOT_LIFTED:
        return "not_lifted";
    case SK_DXIL_REFUSED:
        return "dxil_refused";
    case SK_DXIL_TABLE_FULL:
        return "table_full";
    case SK_DXIL_BAD_BLOB:
        return "bad_blob";
    }
    return "unknown";
}

static void sk_dxil_dir_once(void)
{
    InitOnceExecuteOnce(&sk_dxil_dir_once_state, sk_dxil_dir_init, nullptr, nullptr);
}

void sk_dxil_init(void)
{
    sk_dxil_dir_once();
}

static void sk_dxil_refuse(uint64_t key, const char* reason)
{
    char line[160];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                              "dxil cache refused: %s (rebuild the cache with graphics/tools/dxil_cache.py) key=%016llx\n", reason,
                              (unsigned long long)key);
    if (n > 0)
        OutputDebugStringA(line);
}

static const char* sk_dxil_accept(const void* blob, uint32_t bytes, const unsigned char* file, uint32_t file_bytes,
                                  uint32_t* payload_bytes)
{
    if (file_bytes < SK_DXIL_HEADER_BYTES + 1)
        return "short";
    if (memcmp(file + SK_DXIL_OFF_MAGIC, SK_DXIL_MAGIC, SK_DXIL_MAGIC_BYTES) != 0)
        return "magic";
    if (sk_dxil_u32(file + SK_DXIL_OFF_VERSION) != SK_DXIL_VERSION)
        return "version";
    unsigned char lifter[SK_DXIL_LIFTER_CHARS];
    memset(lifter, 0, sizeof(lifter));
    memcpy(lifter, SK_DXIL_LIFTER_VERSION, sizeof(SK_DXIL_LIFTER_VERSION));
    if (memcmp(file + SK_DXIL_OFF_LIFTER, lifter, SK_DXIL_LIFTER_CHARS) != 0)
        return "lifter";
    unsigned char sha[32];
    sk_sha256(blob, bytes, sha);
    if (memcmp(file + SK_DXIL_OFF_SHA256, sha, sizeof(sha)) != 0)
        return "sha256";
    const uint32_t n = sk_dxil_u32(file + SK_DXIL_OFF_PAYLOAD_BYTES);
    if (n == 0 || n != file_bytes - SK_DXIL_HEADER_BYTES)
        return "length";
    *payload_bytes = n;
    return nullptr;
}

static sk_dxil_outcome sk_dxil_absent(uint64_t key, uint32_t bytes)
{
    char path[340];
    if (_snprintf_s(path, sizeof(path), _TRUNCATE, "%s/%016llx%08x%s", sk_dxil_dir, (unsigned long long)key, bytes,
                    SK_DXIL_NOT_LIFTED_SUFFIX) <= 0)
        return SK_DXIL_CACHE_MISS;
    FILE* marker = fopen(path, "rb");
    if (!marker)
        return SK_DXIL_CACHE_MISS;
    fclose(marker);
    return SK_DXIL_NOT_LIFTED;
}

static sk_dxil_outcome sk_dxil_refused(FILE* f, uint64_t key, const char* reason)
{
    sk_dxil_refuse(key, reason);
    fclose(f);
    return SK_DXIL_REFUSED;
}

static sk_dxil_outcome sk_dxil_load(uint64_t key, const void* blob, uint32_t bytes, unsigned char** code, uint32_t* code_bytes)
{
    *code = nullptr;
    *code_bytes = 0;
    char path[340];
    const int n = _snprintf_s(path, sizeof(path), _TRUNCATE, "%s/%016llx%08x.dxil", sk_dxil_dir, (unsigned long long)key, bytes);
    if (n <= 0)
        return SK_DXIL_CACHE_MISS;
    FILE* f = fopen(path, "rb");
    if (!f)
        return sk_dxil_absent(key, bytes);
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < (long)(SK_DXIL_HEADER_BYTES + 1))
        return sk_dxil_refused(f, key, "short");
    if ((unsigned long)size > SK_DXIL_FILE_MAX)
        return sk_dxil_refused(f, key, "size");
    unsigned char header[SK_DXIL_HEADER_BYTES];
    if (fread(header, 1, sizeof(header), f) != sizeof(header))
        return sk_dxil_refused(f, key, "read");
    uint32_t payload_bytes = 0;
    const char* reason = sk_dxil_accept(blob, bytes, header, static_cast<uint32_t>(size), &payload_bytes);
    if (reason)
        return sk_dxil_refused(f, key, reason);
    unsigned char* payload = static_cast<unsigned char*>(malloc(payload_bytes));
    if (!payload)
        return sk_dxil_refused(f, key, "memory");
    if (fread(payload, 1, payload_bytes, f) != payload_bytes)
    {
        free(payload);
        return sk_dxil_refused(f, key, "read");
    }
    fclose(f);
    *code = payload;
    *code_bytes = payload_bytes;
    return SK_DXIL_HIT;
}

sk_dxil_outcome sk_dxil_resolve(const void* blob, uint32_t bytes, const void** code, uint32_t* code_bytes)
{
    if (code)
        *code = nullptr;
    if (code_bytes)
        *code_bytes = 0;
    if (!blob || bytes < 32)
        return SK_DXIL_BAD_BLOB;
    sk_dxil_dir_once();
    uint32_t length = 0;
    const uint64_t key = sk_dxil_key(blob, bytes, &length);
    if (key == 0)
        return SK_DXIL_BAD_BLOB;
    AcquireSRWLockShared(&sk_dxil_lock);
    for (uint32_t i = 0; i < SK_DXIL_SLOTS; ++i)
    {
        const sk_dxil_entry& slot = sk_dxil_slots[(sk_dxil_slot(key) + i) % SK_DXIL_SLOTS];
        if (slot.key == 0)
            break;
        if (slot.key != key || slot.length != length)
            continue;
        const sk_dxil_outcome outcome = slot.outcome;
        if (outcome == SK_DXIL_HIT)
        {
            if (code)
                *code = slot.code;
            if (code_bytes)
                *code_bytes = slot.code_bytes;
            InterlockedIncrement((volatile LONG*)&sk_dxil_hits);
        }
        else
        {
            InterlockedIncrement((volatile LONG*)&sk_dxil_negatives);
        }
        ReleaseSRWLockShared(&sk_dxil_lock);
        return outcome;
    }
    ReleaseSRWLockShared(&sk_dxil_lock);
    unsigned char* loaded = nullptr;
    uint32_t loaded_bytes = 0;
    const sk_dxil_outcome load = sk_dxil_load(key, blob, bytes, &loaded, &loaded_bytes);
    AcquireSRWLockExclusive(&sk_dxil_lock);
    uint32_t free_slot = SK_DXIL_SLOTS;
    for (uint32_t i = 0; i < SK_DXIL_SLOTS; ++i)
    {
        const uint32_t at = (sk_dxil_slot(key) + i) % SK_DXIL_SLOTS;
        sk_dxil_entry& slot = sk_dxil_slots[at];
        if (slot.key == key && slot.length == length)
        {
            if (slot.outcome != SK_DXIL_HIT && load == SK_DXIL_HIT)
            {
                slot.code = loaded;
                slot.code_bytes = loaded_bytes;
                slot.outcome = SK_DXIL_HIT;
                ++sk_dxil_loaded;
                loaded = nullptr;
            }
            const sk_dxil_outcome outcome = slot.outcome;
            if (outcome == SK_DXIL_HIT)
            {
                if (code)
                    *code = slot.code;
                if (code_bytes)
                    *code_bytes = slot.code_bytes;
                InterlockedIncrement((volatile LONG*)&sk_dxil_hits);
            }
            else
            {
                InterlockedIncrement((volatile LONG*)&sk_dxil_negatives);
            }
            ReleaseSRWLockExclusive(&sk_dxil_lock);
            if (loaded)
                free(loaded);
            return outcome;
        }
        if (slot.key == 0)
        {
            if (free_slot == SK_DXIL_SLOTS)
                free_slot = at;
            break;
        }
    }
    if (free_slot == SK_DXIL_SLOTS)
    {
        InterlockedIncrement(&sk_dxil_full);
        ReleaseSRWLockExclusive(&sk_dxil_lock);
        if (loaded)
            free(loaded);
        InterlockedIncrement((volatile LONG*)&sk_dxil_misses);
        return SK_DXIL_TABLE_FULL;
    }
    sk_dxil_entry& slot = sk_dxil_slots[free_slot];
    slot.key = key;
    slot.length = length;
    slot.outcome = load;
    if (load == SK_DXIL_HIT)
    {
        slot.code = loaded;
        slot.code_bytes = loaded_bytes;
        ++sk_dxil_loaded;
    }
    else
    {
        slot.code = nullptr;
        slot.code_bytes = 0;
        InterlockedIncrement((volatile LONG*)&sk_dxil_misses);
    }
    if (code)
        *code = slot.code;
    if (code_bytes)
        *code_bytes = slot.code_bytes;
    ReleaseSRWLockExclusive(&sk_dxil_lock);
    return load;
}

bool sk_dxil_lookup(const void* blob, uint32_t bytes, const void** code, uint32_t* code_bytes)
{
    return sk_dxil_resolve(blob, bytes, code, code_bytes) == SK_DXIL_HIT;
}

void sk_dxil_stats(uint32_t* hits, uint32_t* misses, uint32_t* files)
{
    AcquireSRWLockShared(&sk_dxil_lock);
    if (hits)
        *hits = sk_dxil_hits;
    if (misses)
        *misses = sk_dxil_misses;
    if (files)
        *files = sk_dxil_loaded;
    ReleaseSRWLockShared(&sk_dxil_lock);
}
