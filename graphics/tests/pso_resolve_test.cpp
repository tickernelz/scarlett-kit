#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../xbox_side/sk_pso_resolve.h"

static int failures;

static void check(const char* name, bool ok)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    if (!ok)
        ++failures;
}

static bool load(const char* path, unsigned char** out, size_t* size)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0)
    {
        fclose(f);
        return false;
    }
    unsigned char* buf = (unsigned char*)malloc((size_t)n);
    const size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n)
    {
        free(buf);
        return false;
    }
    *out = buf;
    *size = (size_t)n;
    return true;
}

int main(int argc, char** argv)
{
    int streams = 0;
    for (int a = 1; a < argc; ++a)
    {
        unsigned char* stream = nullptr;
        size_t size = 0;
        if (!load(argv[a], &stream, &size))
        {
            printf("FAIL read %s\n", argv[a]);
            ++failures;
            continue;
        }
        struct sk_pso_subobject subs[32];
        size_t count = 0;
        struct sk_pso_stream_error error;
        const int walked = sk_pso_stream_walk(stream, size, subs, 32, &count, &error);
        check("recorded stream walks", walked == SK_PSO_OK && count == 15);
        struct sk_pso_resolved resolved;
        sk_pso_resolve_payloads(stream, subs, count, &resolved);
        uint64_t rs = 0, vs = 0, vs_len = 0, ps = 0, ps_len = 0;
        memcpy(&rs, stream + 0x08, 8);
        memcpy(&vs, stream + 0x18, 8);
        memcpy(&vs_len, stream + 0x20, 8);
        memcpy(&ps, stream + 0x30, 8);
        memcpy(&ps_len, stream + 0x38, 8);
        check("root signature payload comes from the type 0 body", (uint64_t)(uintptr_t)resolved.root_signature == rs);
        check("vs payload comes from the type 1 body, not from the root signature",
              (uint64_t)(uintptr_t)resolved.vs == vs && resolved.vs_bytes == vs_len && vs != rs);
        check("ps payload comes from the type 2 body",
              (uint64_t)(uintptr_t)resolved.ps == ps && resolved.ps_bytes == ps_len);
        free(stream);
        ++streams;
    }
    printf("streams=%d failures=%d\n", streams, failures);
    return failures ? 1 : 0;
}