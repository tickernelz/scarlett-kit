#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#include "shim.h"
#include "neutral.h"
#include "sk_pso_stream.h"
#include "sk_topology.h"
#include "sk_frame_clock.h"
#include "sk_dxil.h"

#include <vector>

static int checks;
static int failures;

static void check(bool ok, const char *name, const char *detail)
{
    checks++;
    if (!ok)
        failures++;
    std::printf("%s %-58s %s\n", ok ? "ok  " : "FAIL", name, detail ? detail : "");
}

static void hex(const unsigned char *in, size_t bytes, char *out)
{
    static const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < bytes; ++i)
    {
        out[i * 2] = digits[in[i] >> 4];
        out[i * 2 + 1] = digits[in[i] & 15];
    }
    out[bytes * 2] = 0;
}

static int verify_file(const char *path, bool rect_gs)
{
    std::FILE *f = std::fopen(path, "rb");
    if (!f)
    {
        std::printf("error unreadable\n");
        return 2;
    }
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (size <= 0)
    {
        std::fclose(f);
        std::printf("error unreadable\n");
        return 2;
    }
    unsigned char *blob = static_cast<unsigned char *>(std::malloc(static_cast<size_t>(size)));
    if (!blob)
    {
        std::fclose(f);
        std::printf("error unreadable\n");
        return 2;
    }
    const size_t got = std::fread(blob, 1, static_cast<size_t>(size), f);
    std::fclose(f);
    if (got != static_cast<size_t>(size))
    {
        std::free(blob);
        std::printf("error unreadable\n");
        return 2;
    }
    const void *code = nullptr;
    uint32_t code_bytes = 0;
    static unsigned char source[SK_RECT_GS_SOURCE_MAX];
    const uint32_t source_bytes = rect_gs ? sk_rect_gs_source(blob, static_cast<size_t>(size), source, sizeof(source)) : 0;
    if (rect_gs && source_bytes == 0)
    {
        std::free(blob);
        std::printf("error no OSG1 chunk\n");
        return 2;
    }
    const sk_dxil_outcome outcome = rect_gs ? sk_dxil_resolve(source, source_bytes, &code, &code_bytes)
                                            : sk_dxil_resolve(blob, static_cast<uint32_t>(size), &code, &code_bytes);
    const bool found = outcome == SK_DXIL_HIT;
    if (found)
    {
        unsigned char sha[32];
        char digest[65];
        sk_sha256(code, code_bytes, sha);
        hex(sha, sizeof(sha), digest);
        std::printf("accept %u %s\n", static_cast<unsigned>(code_bytes), digest);
    }
    else
    {
        std::printf("refuse %s\n", sk_dxil_outcome_name(outcome));
    }
    std::free(blob);
    return found ? 0 : 1;
}

struct expected_topology
{
    uint32_t xs;
    uint32_t pc;
    uint32_t kind;
};

static std::vector<uint32_t> expand(uint32_t kind, uint32_t vertex_count, int *draws_out)
{
    static std::vector<uint32_t> pattern;
    if (pattern.empty())
    {
        pattern.resize(sk_topology_pattern_indices());
        sk_topology_fill_pattern(pattern.data());
    }
    sk_topology_draw draws[SK_TOPOLOGY_MAX_DRAWS];
    const int n = sk_topology_plan_draws(kind, vertex_count, draws, SK_TOPOLOGY_MAX_DRAWS);
    *draws_out = n;
    std::vector<uint32_t> vertices;
    for (int d = 0; d < n; ++d)
        for (uint32_t i = 0; i < draws[d].index_count; ++i)
            vertices.push_back(pattern.at(draws[d].start_index + i) + draws[d].vertex_offset);
    return vertices;
}

static bool same(const std::vector<uint32_t> &got, std::initializer_list<uint32_t> want)
{
    return got == std::vector<uint32_t>(want);
}

static void topology_checks()
{
    static const expected_topology table[] = {
        {0, 0, SK_TOPOLOGY_NATIVE}, {1, 1, SK_TOPOLOGY_NATIVE}, {2, 2, SK_TOPOLOGY_NATIVE}, {3, 3, SK_TOPOLOGY_NATIVE},
        {4, 4, SK_TOPOLOGY_NATIVE}, {5, 5, SK_TOPOLOGY_NATIVE}, {6, 6, SK_TOPOLOGY_NATIVE}, {7, 0, SK_TOPOLOGY_REJECTED},
        {9, 0, SK_TOPOLOGY_REJECTED}, {10, 10, SK_TOPOLOGY_NATIVE}, {13, 13, SK_TOPOLOGY_NATIVE}, {14, 0, SK_TOPOLOGY_REJECTED},
        {16, 0, SK_TOPOLOGY_REJECTED}, {17, 4, SK_TOPOLOGY_RECT}, {18, 2, SK_TOPOLOGY_LINE_LOOP}, {19, 4, SK_TOPOLOGY_QUAD_LIST},
        {20, 4, SK_TOPOLOGY_QUAD_STRIP}, {21, 0, SK_TOPOLOGY_REJECTED}, {32, 0, SK_TOPOLOGY_REJECTED}, {33, 33, SK_TOPOLOGY_NATIVE},
        {64, 64, SK_TOPOLOGY_NATIVE}, {65, 0, SK_TOPOLOGY_REJECTED}, {0xffffffffu, 0, SK_TOPOLOGY_REJECTED},
    };
    for (const expected_topology &e : table)
    {
        const sk_topology_map m = sk_topology_map_xs(e.xs);
        char detail[64];
        std::snprintf(detail, sizeof detail, "xs=%u -> pc=%u kind=%u", e.xs, m.pc_topology, m.kind);
        check(m.pc_topology == e.pc && m.kind == e.kind, "console primitive topology maps to its PC path", detail);
    }

    static const uint32_t pso_ok[][3] = {{0, 0, 0}, {1, 1, 0}, {2, 2, 0}, {3, 3, 0}, {4, 4, 0}, {19, 3, 1}, {32, 3, 0}};
    for (const auto &e : pso_ok)
    {
        uint32_t pc = 99;
        int rect = -1;
        const int ok = sk_topology_type_map_xs(e[0], &pc, &rect);
        char detail[64];
        std::snprintf(detail, sizeof detail, "xs=%u -> pc=%u rect=%d", e[0], pc, rect);
        check(ok && pc == e[1] && rect == (int)e[2], "console PSO topology type maps to its PC type", detail);
    }
    static const uint32_t pso_bad[] = {5, 17, 18, 20, 31, 33, 0xffffffffu};
    for (uint32_t t : pso_bad)
    {
        uint32_t pc = 99;
        int rect = -1;
        char detail[32];
        std::snprintf(detail, sizeof detail, "xs=%u", t);
        check(!sk_topology_type_map_xs(t, &pc, &rect) && pc == 0, "an unknown PSO topology type is refused", detail);
    }

    int draws = 0;
    check(same(expand(SK_TOPOLOGY_QUAD_LIST, 8, &draws), {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7}) && draws == 1,
          "quad list: two quads become triangles 012 023 per quad", "");
    check(same(expand(SK_TOPOLOGY_QUAD_LIST, 10, &draws), {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7}),
          "quad list: trailing vertices of an incomplete quad are dropped", "");
    check(expand(SK_TOPOLOGY_QUAD_LIST, 3, &draws).empty() && draws == 0, "quad list: three vertices draw nothing", "");
    check(same(expand(SK_TOPOLOGY_QUAD_STRIP, 6, &draws), {0, 1, 3, 0, 3, 2, 2, 3, 5, 2, 5, 4}) && draws == 1,
          "quad strip: quads share an edge, triangles 013 032 per quad", "");
    check(same(expand(SK_TOPOLOGY_QUAD_STRIP, 7, &draws), {0, 1, 3, 0, 3, 2, 2, 3, 5, 2, 5, 4}),
          "quad strip: an odd trailing vertex is dropped", "");
    check(expand(SK_TOPOLOGY_QUAD_STRIP, 3, &draws).empty(), "quad strip: three vertices draw nothing", "");
    check(same(expand(SK_TOPOLOGY_LINE_LOOP, 4, &draws), {0, 1, 1, 2, 2, 3, 3, 0}) && draws == 2,
          "line loop: segments then the closing segment back to vertex 0", "");
    check(expand(SK_TOPOLOGY_LINE_LOOP, 1, &draws).empty(), "line loop: one vertex draws nothing", "");

    const uint32_t P = SK_TOPOLOGY_PATTERN_PRIMITIVES;
    std::vector<uint32_t> big = expand(SK_TOPOLOGY_QUAD_LIST, 4 * (P + 3), &draws);
    bool ok = draws == 2 && big.size() == 6u * (P + 3);
    static const uint32_t quad[6] = {0, 1, 2, 0, 2, 3};
    for (uint32_t q = 0; ok && q < P + 3; ++q)
        for (uint32_t k = 0; k < 6; ++k)
            ok = ok && big[6 * q + k] == 4 * q + quad[k];
    check(ok, "quad list past the pattern size splits into draws with the same vertex order", "");
    big = expand(SK_TOPOLOGY_QUAD_STRIP, 2 * (P + 5) + 2, &draws);
    ok = draws == 2 && big.size() == 6u * (P + 5);
    static const uint32_t strip[6] = {0, 1, 3, 0, 3, 2};
    for (uint32_t q = 0; ok && q < P + 5; ++q)
        for (uint32_t k = 0; k < 6; ++k)
            ok = ok && big[6 * q + k] == 2 * q + strip[k];
    check(ok, "quad strip past the pattern size splits into draws with the same vertex order", "");
    big = expand(SK_TOPOLOGY_LINE_LOOP, P + 1, &draws);
    check(draws == 2 && big.size() == 2u * (P + 1) && big[2 * P] == P && big[2 * P + 1] == 0,
          "the longest line loop the pattern covers closes back to vertex 0", "");
    check(expand(SK_TOPOLOGY_LINE_LOOP, P + 2, &draws).empty() && draws == -1, "a line loop longer than the pattern is refused", "");
    check(expand(SK_TOPOLOGY_QUAD_LIST, 4 * P * (SK_TOPOLOGY_MAX_DRAWS + 1), &draws).empty() && draws == -1,
          "a quad draw needing more than the draw budget is refused", "");
    check(expand(SK_TOPOLOGY_RECT, 3, &draws).empty() && draws == -1, "rect lists are not index-expanded", "");
    check(expand(SK_TOPOLOGY_NATIVE, 3, &draws).empty() && draws == -1, "native topologies are not index-expanded", "");

    unsigned char dxbc[64] = {'D', 'X', 'B', 'C'};
    const uint32_t count = 1, at = 36, size = 12;
    std::memcpy(dxbc + 28, &count, 4);
    std::memcpy(dxbc + 32, &at, 4);
    std::memcpy(dxbc + 36, "OSG1", 4);
    std::memcpy(dxbc + 40, &size, 4);
    std::memcpy(dxbc + 44, "signature-12", 12);
    unsigned char source[64];
    const uint32_t got = sk_rect_gs_source(dxbc, 56, source, sizeof source);
    check(got == 20 && std::memcmp(source, "SKRECTGS", 8) == 0 && std::memcmp(source + 8, "signature-12", 12) == 0,
          "rect GS source is the tag followed by the VS OSG1 chunk", "");
    check(sk_rect_gs_source(dxbc, 50, source, sizeof source) == 0, "an OSG1 chunk running past the container is refused", "");
    check(sk_rect_gs_source(dxbc, 56, source, 19) == 0, "a rect GS source larger than the buffer is refused", "");
    std::memcpy(dxbc + 36, "ISG1", 4);
    check(sk_rect_gs_source(dxbc, 56, source, sizeof source) == 0, "a container without OSG1 has no rect GS source", "");
}

static bool origin_spacing(uint32_t length_us, uint32_t period, uint32_t offset_us, int64_t *spacing, int64_t *phase)
{
    const int64_t freq = 10000000;
    sk_frame_grid g;
    sk_frame_grid_start(&g, freq, 1000, sk_frame_us_to_ticks(16666, freq));
    sk_frame_grid_set_interval(&g, sk_frame_interval_ticks(length_us, period, freq), 5000);
    sk_frame_grid_schedule(&g, 0, offset_us);
    sk_frame_grid_schedule(&g, 0, offset_us);
    int64_t fired[8];
    int n = 0;
    int64_t now = 5000;
    while (n < 8)
    {
        int64_t next = 0;
        if (sk_frame_grid_poll(&g, 0, now, &next))
            fired[n++] = g.last_fired[0];
        else
            now = next;
    }
    *spacing = fired[1] - fired[0];
    *phase = ((fired[0] - 5000) % *spacing + *spacing) % *spacing;
    for (int i = 2; i < n; ++i)
        if (fired[i] - fired[i - 1] != *spacing)
            return false;
    return true;
}

static void frame_clock_checks()
{
    const int64_t freq = 10000000;
    static const uint32_t lengths[4] = {8333, 16667, 25000, 33333};
    for (uint32_t li = 0; li < 4; ++li)
        for (uint32_t period = 1; period <= SK_FRAME_PERIOD_MAX; ++period)
        {
            char detail[64];
            std::snprintf(detail, sizeof detail, "length=%u period=%u", lengths[li], period);
            int64_t spacing = 0;
            int64_t phase = 0;
            const bool even = origin_spacing(lengths[li], period, 0, &spacing, &phase);
            check(sk_frame_interval_ticks(lengths[li], period, freq) == (int64_t)lengths[li] * 10 && even && spacing == (int64_t)lengths[li] * 10,
                  "the frame interval is the length, the period is pipeline depth", detail);
        }
    check(sk_frame_interval_ticks(33333, 0, freq) == 0, "period 0 is refused", "");
    check(sk_frame_interval_ticks(33333, SK_FRAME_PERIOD_MAX + 1, freq) == 0, "period above 4 is refused", "");
    check(sk_frame_interval_ticks(0, 1, freq) == 0, "length 0 is refused", "");
    int64_t spacing = 0;
    int64_t phase = 0;
    const bool even = origin_spacing(33333, 3, 16666, &spacing, &phase);
    check(even && spacing == 333330 && phase == 166660, "a repeated origin offset is a phase, not a running sum", "length=33333 period=3 offset=16666");
}

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    if (argc == 3 && std::strcmp(argv[1], "--dxil-verify") == 0)
        return verify_file(argv[2], false);
    if (argc == 3 && std::strcmp(argv[1], "--rect-gs-verify") == 0)
        return verify_file(argv[2], true);
    if (argc != 1)
    {
        std::printf("usage: graphics_host_test [--dxil-verify <blob.dxbc> | --rect-gs-verify <vs.dxil>]\n");
        return 2;
    }

    check(sizeof(sk_guid) == 16, "sk_guid is 16 bytes", "");
    check(sizeof(sk_cpu_descriptor_handle) == 8, "cpu descriptor handle is one pointer", "");
    check(sizeof(sk_gpu_descriptor_handle) == 8, "gpu descriptor handle is one 64-bit value", "");

    check(SK_LAYOUT_GRAPHICS_PSO_DESC == 656, "graphics PSO desc layout matches the stream subobject total", "");
    check(SK_LAYOUT_COMPUTE_PSO_DESC == 56, "compute PSO desc layout", "");
    check(SK_LAYOUT_BLEND_DESC == 328, "blend desc layout matches the PSO subobject table", "");
    check(SK_LAYOUT_RASTERIZER_DESC == 44, "rasterizer desc layout matches the PSO subobject table", "");
    check(SK_LAYOUT_DEPTH_STENCIL_DESC == 52, "depth stencil desc layout matches the PSO subobject table", "");
    check(SK_LAYOUT_SAMPLER_DESC == 52, "sampler desc layout", "");
    check(SK_LAYOUT_RESOURCE_DESC == 56, "resource desc layout", "");
    check(SK_LAYOUT_D3D12_HEAP_DESC == 48, "heap desc layout", "");
    check(SK_LAYOUT_STATIC_SAMPLER == 52, "static sampler layout", "");
    check(SK_LAYOUT_INPUT_ELEMENT_DESC == 32, "input element layout", "");

    {
        unsigned char short_shader[16] = {1, 0, 0, 0};
        sk_pso_subobject subobjects[SK_PSO_MAX_SUBOBJECTS];
        size_t count = 0;
        sk_pso_stream_error error;
        const int result = sk_pso_stream_walk(short_shader, sizeof short_shader, subobjects, SK_PSO_MAX_SUBOBJECTS, &count, &error);
        check(result == SK_PSO_ERROR_TRUNCATED && count == 0, "a shader subobject whose payload runs past the stream is refused", "");
    }

    {
        unsigned char topology[8] = {14, 0, 0, 0, 3, 0, 0, 0};
        sk_pso_subobject subobjects[SK_PSO_MAX_SUBOBJECTS];
        size_t count = 0;
        sk_pso_stream_error error;
        const int result = sk_pso_stream_walk(topology, sizeof topology, subobjects, SK_PSO_MAX_SUBOBJECTS, &count, &error);
        check(result == SK_PSO_OK && count == 1 && subobjects[0].type == 14 && subobjects[0].extent == 8,
              "an eight-byte primitive-topology subobject walks to the end", "");
    }

    {
        static const char empty_digest[] = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
        static const char abc_digest[] = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
        unsigned char sha[32];
        char digest[65];
        sk_sha256("", 0, sha);
        hex(sha, sizeof(sha), digest);
        check(std::strcmp(digest, empty_digest) == 0, "sha256 of the empty input matches the reference", digest);
        sk_sha256("abc", 3, sha);
        hex(sha, sizeof(sha), digest);
        check(std::strcmp(digest, abc_digest) == 0, "sha256 of abc matches the reference", digest);
    }

    topology_checks();
    frame_clock_checks();

    std::printf("graphics-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
