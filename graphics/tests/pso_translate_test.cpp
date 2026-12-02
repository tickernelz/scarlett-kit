#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../pc_side/sk_pso.h"

static int failures;

static void check(const char* name, bool ok, const char* detail)
{
    printf("%s %s%s%s\n", ok ? "ok  " : "FAIL", name, detail && detail[0] ? " : " : "", detail ? detail : "");
    if (!ok)
        ++failures;
}

static unsigned char* load(const char* path, size_t* len)
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return nullptr;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char* buf = (unsigned char*)malloc((size_t)n);
    const size_t got = buf ? fread(buf, 1, (size_t)n, f) : 0;
    fclose(f);
    if (!buf || got != (size_t)n)
    {
        free(buf);
        return nullptr;
    }
    *len = (size_t)n;
    return buf;
}

static uint32_t u32(const unsigned char* p, size_t at)
{
    uint32_t v = 0;
    memcpy(&v, p + at, 4);
    return v;
}

static size_t put(unsigned char* s, size_t at, uint32_t type, const void* payload, uint32_t payload_at, uint32_t bytes)
{
    memset(s + at, 0, payload_at + ((bytes + 7u) & ~7u));
    memcpy(s + at, &type, 4);
    memcpy(s + at + payload_at, payload, bytes);
    return at + ((payload_at + bytes + 7u) & ~7u);
}

static size_t topology_stream(unsigned char* s, uint32_t topology_type, int console_gs)
{
    const uint64_t root = 0x3000;
    const uint64_t vs[2] = {0x4000, 64};
    const uint64_t gs[2] = {console_gs > 0 ? 0x5000u : 0u, console_gs > 0 ? 32u : 0u};
    size_t at = put(s, 0, 0, &root, 8, 8);
    at = put(s, at, 1, vs, 8, 16);
    if (console_gs >= 0)
        at = put(s, at, 5, gs, 8, 16);
    return put(s, at, 14, &topology_type, 4, 4);
}

static void topology_checks()
{
    static unsigned char vs_fake[64];
    static unsigned char gs_fake[96];
    unsigned char stream[0x100];
    unsigned char out[SK_PSO_OUT_CAPACITY];
    sk_pso_report rep;
    size_t out_len = 0;
    char detail[256];
    sk_pso_resolvers res;
    memset(&res, 0, sizeof(res));
    res.root_signature = (void*)0x2000;
    res.vs = vs_fake;
    res.vs_bytes = sizeof(vs_fake);

    size_t len = topology_stream(stream, 19, -1);
    bool ok = sk_pso_translate(stream, len, &res, out, sizeof(out), &out_len, &rep);
    snprintf(detail, sizeof(detail), "blocked=%u first=%s", rep.blocked, rep.first_block);
    check("rect topology type without a rect GS is refused", !ok && rep.blocked == 1 && strstr(rep.first_block, "rect list") != nullptr, detail);

    res.rect_gs = gs_fake;
    res.rect_gs_bytes = sizeof(gs_fake);
    ok = sk_pso_translate(stream, len, &res, out, sizeof(out), &out_len, &rep);
    uint64_t gs_ptr = 0;
    uint64_t gs_len = 0;
    memcpy(&gs_ptr, out + len + 8, 8);
    memcpy(&gs_len, out + len + 16, 8);
    snprintf(detail, sizeof(detail), "out=0x%zx in=0x%zx topology=%u gs_type=%u first=%s", out_len, len, u32(out, len - 8 + 4), u32(out, len), rep.first_block);
    check("rect topology type becomes triangle with the rect GS appended", ok && out_len == len + 24 && u32(out, len - 8 + 4) == 3
        && u32(out, len) == 5 && gs_ptr == (uint64_t)(uintptr_t)gs_fake && gs_len == sizeof(gs_fake), detail);

    len = topology_stream(stream, 19, 0);
    ok = sk_pso_translate(stream, len, &res, out, sizeof(out), &out_len, &rep);
    memcpy(&gs_ptr, out + 0x28 + 8, 8);
    memcpy(&gs_len, out + 0x28 + 16, 8);
    snprintf(detail, sizeof(detail), "out=0x%zx in=0x%zx first=%s", out_len, len, rep.first_block);
    check("rect topology fills an empty console GS slot in place", ok && out_len == len && u32(out, 0x28) == 5
        && gs_ptr == (uint64_t)(uintptr_t)gs_fake && gs_len == sizeof(gs_fake), detail);

    len = topology_stream(stream, 19, 1);
    ok = sk_pso_translate(stream, len, &res, out, sizeof(out), &out_len, &rep);
    snprintf(detail, sizeof(detail), "blocked=%u first=%s", rep.blocked, rep.first_block);
    check("rect topology with a console GS is refused", !ok && rep.blocked >= 1 && rep.first_block[0], detail);

    len = topology_stream(stream, 32, -1);
    ok = sk_pso_translate(stream, len, &res, out, sizeof(out), &out_len, &rep);
    snprintf(detail, sizeof(detail), "out=0x%zx topology=%u first=%s", out_len, u32(out, len - 8 + 4), rep.first_block);
    check("quad topology type becomes triangle without a GS", ok && out_len == len && u32(out, len - 8 + 4) == 3, detail);

    len = topology_stream(stream, 3, -1);
    ok = sk_pso_translate(stream, len, &res, out, sizeof(out), &out_len, &rep);
    check("triangle topology type passes unchanged and gets no GS", ok && out_len == len && u32(out, len - 8 + 4) == 3, rep.first_block);

    len = topology_stream(stream, 7, -1);
    ok = sk_pso_translate(stream, len, &res, out, sizeof(out), &out_len, &rep);
    snprintf(detail, sizeof(detail), "blocked=%u first=%s", rep.blocked, rep.first_block);
    check("an unknown topology type is refused", !ok && rep.blocked == 1 && strstr(rep.first_block, "type 7") != nullptr, detail);
}

int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : ".";
    int tested = 0;
    int translated = 0;
    char detail[256];
    for (int i = 1; i <= 16; ++i)
    {
        char path[512];
        snprintf(path, sizeof(path), "%s/stream-%d.bin", dir, i);
        size_t len = 0;
        unsigned char* console = load(path, &len);
        if (!console)
        {
            snprintf(detail, sizeof(detail), "%s missing", path);
            check("stream present", false, detail);
            continue;
        }
        ++tested;
        unsigned char out[SK_PSO_OUT_CAPACITY];
        sk_pso_report report;
        size_t out_len = 0;
        const bool ok = sk_pso_translate(console, len, nullptr, out, sizeof(out), &out_len, &report);
        snprintf(detail, sizeof(detail), "len=%zu blocked=%u first=%s", len, report.blocked, report.first_block);
        check("unresolved stream refuses honestly", !ok && report.blocked > 0 && report.first_block[0], detail);

        sk_pso_resolvers res;
        memset(&res, 0, sizeof(res));
        static unsigned char vs_fake[64];
        static unsigned char ps_fake[64];
        memset(vs_fake, 0x11, sizeof(vs_fake));
        memset(ps_fake, 0x22, sizeof(ps_fake));
        res.root_signature = (void*)0x1234;
        res.vs = vs_fake;
        res.vs_bytes = sizeof(vs_fake);
        res.ps = ps_fake;
        res.ps_bytes = sizeof(ps_fake);
        memset(out, 0xcc, sizeof(out));
        const bool done = sk_pso_translate(console, len, &res, out, sizeof(out), &out_len, &report);
        snprintf(detail, sizeof(detail), "out=0x%zx kept=%u renumbered=%u replaced=%u dropped=%u blocked=%u first=%s",
            out_len, report.kept, report.renumbered, report.replaced, report.dropped, report.blocked, report.first_block);
        check("resolved stream translates complete", done && report.complete == 1 && report.blocked == 0 && out_len == 0x2b0, detail);
        if (!done)
        {
            free(console);
            continue;
        }
        ++translated;
        static const uint32_t expect_types[] = {0, 1, 2, 3, 4, 5, 8, 9, 10, 21, 17, 12, 14, 15, 16};
        const uint32_t out_types[15] = {u32(out, 0x0), u32(out, 0x10), u32(out, 0x28), u32(out, 0x40), u32(out, 0x58),
            u32(out, 0x70), u32(out, 0x88), u32(out, 0x1d8), u32(out, 0x1e0), u32(out, 0x210), u32(out, 0x250),
            u32(out, 0x260), u32(out, 0x278), u32(out, 0x280), u32(out, 0x2a8)};
        bool same = true;
        for (int k = 0; k < 15; ++k)
            if (out_types[k] != expect_types[k])
                same = false;
        check("pc subobject order matches the proven map", same, "");
        uint64_t rs = 0;
        memcpy(&rs, out + 0x8, 8);
        check("root signature replaced by the PC object", rs == 0x1234ull, "");
        uint64_t vs_ptr = 0;
        uint64_t vs_len = 0;
        memcpy(&vs_ptr, out + 0x18, 8);
        memcpy(&vs_len, out + 0x20, 8);
        uint64_t ps_ptr = 0;
        uint64_t ps_len = 0;
        memcpy(&ps_ptr, out + 0x30, 8);
        memcpy(&ps_len, out + 0x38, 8);
        check("shader bytecodes replaced by translated blobs", vs_ptr == (uint64_t)(uintptr_t)vs_fake && vs_len == 64 && ps_ptr == (uint64_t)(uintptr_t)ps_fake && ps_len == 64, "");
        bool states_same = true;
        const uint32_t state_offsets[] = {0x1e0, 0x210, 0x280};
        const uint32_t state_bytes[] = {0x30, 0x40, 0x28};
        for (int k = 0; k < 3; ++k)
            if (memcmp(out + state_offsets[k] + 4, console + state_offsets[k] + 4, state_bytes[k]) != 0)
                states_same = false;
        check("rasterizer/depth-stencil/rt-format payloads are byte-identical", states_same, "");
        bool blend_fields = true;
        for (uint32_t rt = 0; rt < 8; ++rt)
        {
            const size_t entry = 0x94 + rt * 40;
            for (size_t field = 0; field < 9; ++field)
                if (u32(out, entry + field * 4) != u32(console, entry + field * 4))
                    blend_fields = false;
            if (out[entry + 36] != console[entry + 36])
                blend_fields = false;
            if (out[entry + 37] != 0 || out[entry + 38] != 0 || out[entry + 39] != 0)
                blend_fields = false;
        }
        check("blend copied field by field for every render target, padding zeroed", blend_fields, "");
        bool console_only = false;
        for (int k = 0; k < 15; ++k)
            if (out_types[k] >= 25 && out_types[k] <= 29)
                console_only = true;
        check("no console-only subobject survives", !console_only, "");
        free(console);
    }

    unsigned char synth[0x120];
    memset(synth, 0, sizeof(synth));
    uint32_t t0 = 0;
    memcpy(synth + 0x0, &t0, 4);
    uint32_t t25 = 25;
    memcpy(synth + 0x10, &t25, 4);
    sk_pso_report rep;
    size_t out_len = 0;
    unsigned char out[SK_PSO_OUT_CAPACITY];
    sk_pso_resolvers res;
    memset(&res, 0, sizeof(res));
    res.root_signature = (void*)0x2000;
    const bool sres = sk_pso_translate(synth, 0x10 + 4 + 32, &res, out, sizeof(out), &out_len, &rep);
    snprintf(detail, sizeof(detail), "blocked=%u first=%s", rep.blocked, rep.first_block);
    check("xbox-only type 25 is refused by its name", !sres && rep.blocked == 1 && strstr(rep.first_block, "xbox-pixel-shader-options") != nullptr, detail);

    topology_checks();

    printf("streams=%d translated=%d failures=%d\n", tested, translated, failures);
    return failures ? 1 : 0;
}
