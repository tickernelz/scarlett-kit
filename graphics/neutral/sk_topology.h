#ifndef SK_TOPOLOGY_H
#define SK_TOPOLOGY_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define SK_XS_TOPOLOGY_TRIANGLEFAN 6u
#define SK_XS_TOPOLOGY_RECTLIST 17u
#define SK_XS_TOPOLOGY_LINELOOP 18u
#define SK_XS_TOPOLOGY_QUADLIST 19u
#define SK_XS_TOPOLOGY_QUADSTRIP 20u
#define SK_XS_TOPOLOGY_TYPE_RECT 19u
#define SK_XS_TOPOLOGY_TYPE_QUAD 32u

#define SK_PC_TOPOLOGY_LINELIST 2u
#define SK_PC_TOPOLOGY_TRIANGLELIST 4u
#define SK_PC_TOPOLOGY_TYPE_PATCH 4u
#define SK_PC_TOPOLOGY_TYPE_TRIANGLE 3u

#define SK_TOPOLOGY_PATTERN_PRIMITIVES 16384u
#define SK_TOPOLOGY_MAX_DRAWS 64u
#define SK_RECT_GS_TAG "SKRECTGS"
#define SK_RECT_GS_TAG_BYTES 8u
#define SK_RECT_GS_SOURCE_MAX 4096u

enum sk_topology_kind
{
    SK_TOPOLOGY_NATIVE = 0,
    SK_TOPOLOGY_RECT = 1,
    SK_TOPOLOGY_QUAD_LIST = 2,
    SK_TOPOLOGY_QUAD_STRIP = 3,
    SK_TOPOLOGY_LINE_LOOP = 4,
    SK_TOPOLOGY_REJECTED = 5
};

enum sk_topology_section
{
    SK_TOPOLOGY_SECTION_QUAD_LIST = 0,
    SK_TOPOLOGY_SECTION_QUAD_STRIP = 1,
    SK_TOPOLOGY_SECTION_LINE_SEGMENTS = 2,
    SK_TOPOLOGY_SECTION_LINE_CLOSE = 3,
    SK_TOPOLOGY_SECTIONS = 4
};

struct sk_topology_map
{
    uint32_t pc_topology;
    uint32_t kind;
};

struct sk_topology_draw
{
    uint32_t index_count;
    uint32_t start_index;
    uint32_t vertex_offset;
};

static inline int sk_topology_is_pc(uint32_t topology)
{
    return topology <= 6u || (topology >= 10u && topology <= 13u) || (topology >= 33u && topology <= 64u);
}

static inline struct sk_topology_map sk_topology_map_xs(uint32_t xs_topology)
{
    struct sk_topology_map m;
    m.pc_topology = xs_topology;
    m.kind = SK_TOPOLOGY_NATIVE;
    if (sk_topology_is_pc(xs_topology))
        return m;
    m.pc_topology = SK_PC_TOPOLOGY_TRIANGLELIST;
    switch (xs_topology)
    {
    case SK_XS_TOPOLOGY_RECTLIST:
        m.kind = SK_TOPOLOGY_RECT;
        break;
    case SK_XS_TOPOLOGY_QUADLIST:
        m.kind = SK_TOPOLOGY_QUAD_LIST;
        break;
    case SK_XS_TOPOLOGY_QUADSTRIP:
        m.kind = SK_TOPOLOGY_QUAD_STRIP;
        break;
    case SK_XS_TOPOLOGY_LINELOOP:
        m.pc_topology = SK_PC_TOPOLOGY_LINELIST;
        m.kind = SK_TOPOLOGY_LINE_LOOP;
        break;
    default:
        m.pc_topology = 0;
        m.kind = SK_TOPOLOGY_REJECTED;
        break;
    }
    return m;
}

static inline const char* sk_topology_xs_name(uint32_t xs_topology)
{
    switch (xs_topology)
    {
    case SK_XS_TOPOLOGY_TRIANGLEFAN: return "TRIANGLEFAN";
    case SK_XS_TOPOLOGY_RECTLIST: return "RECTLIST";
    case SK_XS_TOPOLOGY_LINELOOP: return "LINELOOP";
    case SK_XS_TOPOLOGY_QUADLIST: return "QUADLIST";
    case SK_XS_TOPOLOGY_QUADSTRIP: return "QUADSTRIP";
    default: return sk_topology_is_pc(xs_topology) ? "pc" : "unknown";
    }
}

static inline int sk_topology_needs_indices(uint32_t kind)
{
    return kind == SK_TOPOLOGY_QUAD_LIST || kind == SK_TOPOLOGY_QUAD_STRIP || kind == SK_TOPOLOGY_LINE_LOOP;
}

static inline int sk_topology_type_map_xs(uint32_t xs_type, uint32_t* pc_type, int* needs_rect_gs)
{
    *needs_rect_gs = 0;
    if (xs_type <= SK_PC_TOPOLOGY_TYPE_PATCH)
    {
        *pc_type = xs_type;
        return 1;
    }
    if (xs_type == SK_XS_TOPOLOGY_TYPE_RECT || xs_type == SK_XS_TOPOLOGY_TYPE_QUAD)
    {
        *pc_type = SK_PC_TOPOLOGY_TYPE_TRIANGLE;
        *needs_rect_gs = xs_type == SK_XS_TOPOLOGY_TYPE_RECT;
        return 1;
    }
    *pc_type = 0;
    return 0;
}

static inline uint32_t sk_topology_section_indices(uint32_t section)
{
    return section == SK_TOPOLOGY_SECTION_QUAD_LIST || section == SK_TOPOLOGY_SECTION_QUAD_STRIP ? 6u : 2u;
}

static inline uint32_t sk_topology_section_start(uint32_t section)
{
    uint32_t start = 0;
    for (uint32_t s = 0; s < section; ++s)
        start += sk_topology_section_indices(s) * SK_TOPOLOGY_PATTERN_PRIMITIVES;
    return start;
}

static inline uint32_t sk_topology_pattern_indices(void)
{
    return sk_topology_section_start(SK_TOPOLOGY_SECTIONS);
}

static inline void sk_topology_fill_pattern(uint32_t* out)
{
    static const uint32_t quad_list[6] = { 0, 1, 2, 0, 2, 3 };
    static const uint32_t quad_strip[6] = { 0, 1, 3, 0, 3, 2 };
    uint32_t* p = out;
    for (uint32_t q = 0; q < SK_TOPOLOGY_PATTERN_PRIMITIVES; ++q)
        for (uint32_t k = 0; k < 6; ++k)
            *p++ = 4u * q + quad_list[k];
    for (uint32_t q = 0; q < SK_TOPOLOGY_PATTERN_PRIMITIVES; ++q)
        for (uint32_t k = 0; k < 6; ++k)
            *p++ = 2u * q + quad_strip[k];
    for (uint32_t s = 0; s < SK_TOPOLOGY_PATTERN_PRIMITIVES; ++s)
    {
        *p++ = s;
        *p++ = s + 1u;
    }
    for (uint32_t s = 0; s < SK_TOPOLOGY_PATTERN_PRIMITIVES; ++s)
    {
        *p++ = s + 1u;
        *p++ = 0;
    }
}

static inline int sk_topology_plan_draws(uint32_t kind, uint32_t vertex_count, struct sk_topology_draw* out, uint32_t capacity)
{
    uint32_t primitives = 0;
    uint32_t section = 0;
    uint32_t stride = 0;
    switch (kind)
    {
    case SK_TOPOLOGY_QUAD_LIST:
        primitives = vertex_count / 4u;
        section = SK_TOPOLOGY_SECTION_QUAD_LIST;
        stride = 4u;
        break;
    case SK_TOPOLOGY_QUAD_STRIP:
        primitives = vertex_count >= 4u ? (vertex_count - 2u) / 2u : 0u;
        section = SK_TOPOLOGY_SECTION_QUAD_STRIP;
        stride = 2u;
        break;
    case SK_TOPOLOGY_LINE_LOOP:
        primitives = vertex_count >= 2u ? vertex_count - 1u : 0u;
        section = SK_TOPOLOGY_SECTION_LINE_SEGMENTS;
        stride = 1u;
        break;
    default:
        return -1;
    }
    if (kind == SK_TOPOLOGY_LINE_LOOP && primitives > SK_TOPOLOGY_PATTERN_PRIMITIVES)
        return -1;
    uint32_t n = 0;
    for (uint32_t first = 0; first < primitives; first += SK_TOPOLOGY_PATTERN_PRIMITIVES)
    {
        const uint32_t count = primitives - first < SK_TOPOLOGY_PATTERN_PRIMITIVES ? primitives - first : SK_TOPOLOGY_PATTERN_PRIMITIVES;
        if (n == capacity)
            return -1;
        out[n].index_count = count * sk_topology_section_indices(section);
        out[n].start_index = sk_topology_section_start(section);
        out[n].vertex_offset = first * stride;
        ++n;
    }
    if (kind == SK_TOPOLOGY_LINE_LOOP && primitives > 0)
    {
        if (n == capacity)
            return -1;
        out[n].index_count = 2u;
        out[n].start_index = sk_topology_section_start(SK_TOPOLOGY_SECTION_LINE_CLOSE) + 2u * (primitives - 1u);
        out[n].vertex_offset = 0;
        ++n;
    }
    return (int)n;
}

static inline const unsigned char* sk_dxbc_chunk(const void* container, size_t bytes, const char fourcc[4], uint32_t* chunk_bytes)
{
    const unsigned char* p = (const unsigned char*)container;
    *chunk_bytes = 0;
    if (!p || bytes < 32 || memcmp(p, "DXBC", 4) != 0)
        return NULL;
    uint32_t count = 0;
    memcpy(&count, p + 28, 4);
    if (count > (bytes - 32) / 4)
        return NULL;
    for (uint32_t i = 0; i < count; ++i)
    {
        uint32_t at = 0;
        uint32_t size = 0;
        memcpy(&at, p + 32 + 4 * i, 4);
        if (at > bytes || bytes - at < 8)
            return NULL;
        memcpy(&size, p + at + 4, 4);
        if (size > bytes - at - 8)
            return NULL;
        if (memcmp(p + at, fourcc, 4) == 0)
        {
            *chunk_bytes = size;
            return p + at + 8;
        }
    }
    return NULL;
}

static inline uint32_t sk_rect_gs_source(const void* vs_dxil, size_t bytes, unsigned char* out, uint32_t capacity)
{
    uint32_t osg1_bytes = 0;
    const unsigned char* osg1 = sk_dxbc_chunk(vs_dxil, bytes, "OSG1", &osg1_bytes);
    if (!osg1 || osg1_bytes == 0 || capacity < SK_RECT_GS_TAG_BYTES || osg1_bytes > capacity - SK_RECT_GS_TAG_BYTES)
        return 0;
    memcpy(out, SK_RECT_GS_TAG, SK_RECT_GS_TAG_BYTES);
    memcpy(out + SK_RECT_GS_TAG_BYTES, osg1, osg1_bytes);
    return SK_RECT_GS_TAG_BYTES + osg1_bytes;
}

#endif
