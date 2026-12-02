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
    int negative;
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

static BOOL CALLBACK sk_dxil_dir_init(PINIT_ONCE once, PVOID parameter, PVOID* context)
{
    (void)once;
    (void)parameter;
    (void)context;
    const DWORD n = GetEnvironmentVariableA("SK_DXIL_CACHE", sk_dxil_dir, sizeof(sk_dxil_dir));
    if (n == 0 || n >= sizeof(sk_dxil_dir))
        strncpy(sk_dxil_dir, "dxil", sizeof(sk_dxil_dir) - 1);
    return TRUE;
}

static void sk_dxil_dir_once(void)
{
    InitOnceExecuteOnce(&sk_dxil_dir_once_state, sk_dxil_dir_init, nullptr, nullptr);
}

static unsigned char* sk_dxil_load(uint64_t key, uint32_t length, uint32_t* code_bytes)
{
    char path[340];
    const int n = _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\%016llx%08x.dxil", sk_dxil_dir, (unsigned long long)key, length);
    if (n <= 0)
        return nullptr;
    FILE* f = fopen(path, "rb");
    if (!f)
        return nullptr;
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0 || (unsigned long)size > SK_DXIL_FILE_MAX)
    {
        fclose(f);
        return nullptr;
    }
    unsigned char* buffer = static_cast<unsigned char*>(malloc((size_t)size));
    if (!buffer)
    {
        fclose(f);
        return nullptr;
    }
    const size_t got = fread(buffer, 1, (size_t)size, f);
    fclose(f);
    if (got != (size_t)size)
    {
        free(buffer);
        return nullptr;
    }
    *code_bytes = (uint32_t)size;
    return buffer;
}

bool sk_dxil_lookup(const void* blob, uint32_t bytes, const void** code, uint32_t* code_bytes)
{
    if (code)
        *code = nullptr;
    if (code_bytes)
        *code_bytes = 0;
    if (!blob || bytes < 32)
        return false;
    sk_dxil_dir_once();
    uint32_t length = 0;
    const uint64_t key = sk_dxil_key(blob, bytes, &length);
    if (key == 0)
        return false;
    AcquireSRWLockShared(&sk_dxil_lock);
    for (uint32_t i = 0; i < SK_DXIL_SLOTS; ++i)
    {
        const sk_dxil_entry& slot = sk_dxil_slots[(sk_dxil_slot(key) + i) % SK_DXIL_SLOTS];
        if (slot.key == 0)
            break;
        if (slot.key != key || slot.length != length)
            continue;
        const bool found = slot.negative == 0;
        if (found)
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
        return found;
    }
    ReleaseSRWLockShared(&sk_dxil_lock);
    uint32_t loaded_bytes = 0;
    unsigned char* loaded = sk_dxil_load(key, length, &loaded_bytes);
    AcquireSRWLockExclusive(&sk_dxil_lock);
    uint32_t free_slot = SK_DXIL_SLOTS;
    for (uint32_t i = 0; i < SK_DXIL_SLOTS; ++i)
    {
        const uint32_t at = (sk_dxil_slot(key) + i) % SK_DXIL_SLOTS;
        sk_dxil_entry& slot = sk_dxil_slots[at];
        if (slot.key == key && slot.length == length)
        {
            if (slot.negative != 0 && loaded)
            {
                slot.code = loaded;
                slot.code_bytes = loaded_bytes;
                slot.negative = 0;
                ++sk_dxil_loaded;
                loaded = nullptr;
            }
            const bool found = slot.negative == 0;
            if (found)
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
            return found;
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
        return false;
    }
    sk_dxil_entry& slot = sk_dxil_slots[free_slot];
    slot.key = key;
    slot.length = length;
    if (loaded)
    {
        slot.code = loaded;
        slot.code_bytes = loaded_bytes;
        slot.negative = 0;
        ++sk_dxil_loaded;
    }
    else
    {
        slot.code = nullptr;
        slot.code_bytes = 0;
        slot.negative = 1;
        InterlockedIncrement((volatile LONG*)&sk_dxil_misses);
    }
    if (code)
        *code = slot.code;
    if (code_bytes)
        *code_bytes = slot.code_bytes;
    ReleaseSRWLockExclusive(&sk_dxil_lock);
    return loaded != nullptr;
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
