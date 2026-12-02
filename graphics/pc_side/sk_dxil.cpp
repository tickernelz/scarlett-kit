#include "sk_dxil.h"
#include <stdio.h>
#include <string.h>

struct sk_dxil_entry
{
    uint64_t key;
    uint32_t length;
    unsigned char* code;
    uint32_t code_bytes;
};

static sk_dxil_entry sk_dxil_entries[SK_DXIL_CACHE_MAX];
static uint32_t sk_dxil_count;
static uint32_t sk_dxil_hits;
static uint32_t sk_dxil_misses;
static char sk_dxil_dir[260];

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

static bool sk_dxil_load(uint64_t key, uint32_t length, unsigned char** code, uint32_t* code_bytes)
{
    char path[340];
    const int n = _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\%016llx%08x.dxil", sk_dxil_dir, (unsigned long long)key, length);
    if (n <= 0)
        return false;
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    const long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0 || (unsigned long)size > SK_DXIL_FILE_MAX)
    {
        fclose(f);
        return false;
    }
    unsigned char* buffer = static_cast<unsigned char*>(malloc((size_t)size));
    if (!buffer)
    {
        fclose(f);
        return false;
    }
    const size_t got = fread(buffer, 1, (size_t)size, f);
    fclose(f);
    if (got != (size_t)size)
    {
        free(buffer);
        return false;
    }
    *code = buffer;
    *code_bytes = (uint32_t)size;
    return true;
}

bool sk_dxil_lookup(const void* blob, uint32_t bytes, const void** code, uint32_t* code_bytes)
{
    if (code)
        *code = nullptr;
    if (code_bytes)
        *code_bytes = 0;
    if (!blob || bytes < 32)
        return false;
    if (sk_dxil_dir[0] == 0)
    {
        const DWORD n = GetEnvironmentVariableA("SK_DXIL_CACHE", sk_dxil_dir, sizeof(sk_dxil_dir));
        if (n == 0 || n >= sizeof(sk_dxil_dir))
            strncpy(sk_dxil_dir, "dxil", sizeof(sk_dxil_dir) - 1);
    }
    uint32_t length = 0;
    const uint64_t key = sk_dxil_key(blob, bytes, &length);
    if (key == 0)
        return false;
    for (uint32_t i = 0; i < sk_dxil_count; ++i)
    {
        if (sk_dxil_entries[i].key == key && sk_dxil_entries[i].length == length)
        {
            if (code)
                *code = sk_dxil_entries[i].code;
            if (code_bytes)
                *code_bytes = sk_dxil_entries[i].code_bytes;
            ++sk_dxil_hits;
            return true;
        }
    }
    unsigned char* loaded = nullptr;
    uint32_t loaded_bytes = 0;
    if (!sk_dxil_load(key, length, &loaded, &loaded_bytes))
    {
        ++sk_dxil_misses;
        return false;
    }
    if (sk_dxil_count < SK_DXIL_CACHE_MAX)
    {
        sk_dxil_entries[sk_dxil_count].key = key;
        sk_dxil_entries[sk_dxil_count].length = length;
        sk_dxil_entries[sk_dxil_count].code = loaded;
        sk_dxil_entries[sk_dxil_count].code_bytes = loaded_bytes;
        ++sk_dxil_count;
    }
    ++sk_dxil_hits;
    if (code)
        *code = loaded;
    if (code_bytes)
        *code_bytes = loaded_bytes;
    return true;
}

void sk_dxil_stats(uint32_t* hits, uint32_t* misses, uint32_t* files)
{
    if (hits)
        *hits = sk_dxil_hits;
    if (misses)
        *misses = sk_dxil_misses;
    if (files)
        *files = sk_dxil_count;
}
