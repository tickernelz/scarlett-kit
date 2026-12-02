#include "sk_pso.h"
#include "../neutral/sk_topology.h"
#include "d3dcommon.h"
#include "d3d12.h"
#include <stdio.h>
#include <string.h>

struct sk_pso_shape
{
    uint32_t type;
    uint32_t payload_at;
    uint32_t payload_bytes;
    uint32_t pc_type;
};

static const sk_pso_shape sk_pso_shapes[] = {
    {0, 8, 8, 0}, {1, 8, 16, 1}, {2, 8, 16, 2}, {3, 8, 16, 3}, {4, 8, 16, 4}, {5, 8, 16, 5}, {6, 8, 16, 6},
    {7, 8, 32, 7}, {8, 4, 328, 8}, {9, 4, 4, 9}, {10, 4, 44, 10}, {11, 4, 52, 11}, {12, 8, 16, 12},
    {13, 4, 4, 13}, {14, 4, 4, 14}, {15, 4, 36, 15}, {16, 4, 4, 16}, {17, 4, 8, 17}, {18, 4, 4, 18},
    {19, 8, 16, 19}, {20, 4, 4, 20}, {21, 4, 56, 21}, {22, 8, 24, 22}, {23, 8, 16, 24}, {24, 8, 16, 25},
    {25, 4, 32, 25}, {26, 4, 24, 26}, {27, 4, 60, 27}, {28, 4, 12, 28}, {29, 4, 24, 29},
    {100, 4, 64, 100}, {101, 4, 48, 101}, {102, 4, 44, 102}
};

static const sk_pso_shape* sk_pso_shape_of(uint32_t type)
{
    for (size_t i = 0; i < sizeof(sk_pso_shapes) / sizeof(sk_pso_shapes[0]); ++i)
        if (sk_pso_shapes[i].type == type)
            return &sk_pso_shapes[i];
    return nullptr;
}

static bool sk_pso_xbox_only(uint32_t type)
{
    return type >= 25 && type <= 29;
}

static const void* sk_pso_stage_blob(const sk_pso_resolvers* r, uint32_t type, uint32_t* bytes)
{
    *bytes = 0;
    if (!r)
        return nullptr;
    switch (type)
    {
    case 1: *bytes = r->vs_bytes; return r->vs;
    case 2: *bytes = r->ps_bytes; return r->ps;
    case 3: *bytes = r->ds_bytes; return r->ds;
    case 4: *bytes = r->hs_bytes; return r->hs;
    case 5: *bytes = r->gs_bytes; return r->gs;
    case 6: *bytes = r->cs_bytes; return r->cs;
    default: return nullptr;
    }
}

static const char* sk_pso_stage_name(uint32_t type)
{
    switch (type)
    {
    case 0: return "root-signature";
    case 1: return "vs";
    case 2: return "ps";
    case 3: return "ds";
    case 4: return "hs";
    case 5: return "gs";
    case 6: return "cs";
    case 23: return "as";
    case 24: return "ms";
    case 25: return "xbox-pixel-shader-options";
    case 26: return "xbox-depth-stencil-options";
    case 27: return "xbox-graphics-shader-limits";
    case 28: return "xbox-tessellation-parameters";
    case 29: return "xbox-compute-shader-limits";
    case 100: return "depth-stencil2";
    case 101: return "rasterizer1";
    case 102: return "rasterizer2";
    default: return "state";
    }
}

static uint32_t sk_pso_align8(uint32_t value)
{
    return (value + 7u) & ~7u;
}

static_assert(offsetof(D3D12_BLEND_DESC, AlphaToCoverageEnable) == 0, "blend header layout");
static_assert(offsetof(D3D12_BLEND_DESC, IndependentBlendEnable) == 4, "blend header layout");
static_assert(sizeof(D3D12_RENDER_TARGET_BLEND_DESC) == 40, "blend entry size");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendEnable) == 0, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, LogicOpEnable) == 4, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, SrcBlend) == 8, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, DestBlend) == 12, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendOp) == 16, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, SrcBlendAlpha) == 20, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, DestBlendAlpha) == 24, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendOpAlpha) == 28, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, LogicOp) == 32, "blend entry layout");
static_assert(offsetof(D3D12_RENDER_TARGET_BLEND_DESC, RenderTargetWriteMask) == 36, "blend entry layout");

static void sk_pso_blend_copy(const unsigned char* src, unsigned char* dst)
{
    memcpy(&dst[offsetof(D3D12_BLEND_DESC, AlphaToCoverageEnable)], &src[offsetof(D3D12_BLEND_DESC, AlphaToCoverageEnable)], sizeof(BOOL));
    memcpy(&dst[offsetof(D3D12_BLEND_DESC, IndependentBlendEnable)], &src[offsetof(D3D12_BLEND_DESC, IndependentBlendEnable)], sizeof(BOOL));
    for (uint32_t rt = 0; rt < D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT; ++rt)
    {
        const unsigned char* from = src + offsetof(D3D12_BLEND_DESC, RenderTarget) + rt * sizeof(D3D12_RENDER_TARGET_BLEND_DESC);
        unsigned char* to = dst + offsetof(D3D12_BLEND_DESC, RenderTarget) + rt * sizeof(D3D12_RENDER_TARGET_BLEND_DESC);
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendEnable)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendEnable)], sizeof(BOOL));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, LogicOpEnable)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, LogicOpEnable)], sizeof(BOOL));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, SrcBlend)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, SrcBlend)], sizeof(D3D12_BLEND));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, DestBlend)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, DestBlend)], sizeof(D3D12_BLEND));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendOp)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendOp)], sizeof(D3D12_BLEND_OP));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, SrcBlendAlpha)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, SrcBlendAlpha)], sizeof(D3D12_BLEND));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, DestBlendAlpha)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, DestBlendAlpha)], sizeof(D3D12_BLEND));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendOpAlpha)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, BlendOpAlpha)], sizeof(D3D12_BLEND_OP));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, LogicOp)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, LogicOp)], sizeof(D3D12_LOGIC_OP));
        memcpy(&to[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, RenderTargetWriteMask)], &from[offsetof(D3D12_RENDER_TARGET_BLEND_DESC, RenderTargetWriteMask)], sizeof(UINT8));
        memset(to + offsetof(D3D12_RENDER_TARGET_BLEND_DESC, RenderTargetWriteMask) + sizeof(UINT8), 0, sizeof(D3D12_RENDER_TARGET_BLEND_DESC) - offsetof(D3D12_RENDER_TARGET_BLEND_DESC, RenderTargetWriteMask) - sizeof(UINT8));
    }
}

bool sk_pso_translate(const void* console, size_t len, const sk_pso_resolvers* resolvers, void* out, size_t out_capacity, size_t* out_len, sk_pso_report* report)
{
    if (out_len)
        *out_len = 0;
    if (!report)
        return false;
    memset(report, 0, sizeof(*report));
    if (!console || !out || len < 4)
    {
        strncpy(report->first_block, "stream or output buffer missing", sizeof(report->first_block) - 1);
        return false;
    }
    const unsigned char* in = static_cast<const unsigned char*>(console);
    unsigned char* dst = static_cast<unsigned char*>(out);
    uint32_t off_in = 0;
    uint32_t off_out = 0;
    uint32_t gs_out_at = UINT32_MAX;
    bool gs_console = false;
    bool rect_gs_needed = false;
    while (off_in + 4 <= len)
    {
        uint32_t type = 0;
        memcpy(&type, in + off_in, 4);
        const sk_pso_shape* shape = sk_pso_shape_of(type);
        if (!shape)
        {
            if (report->components < SK_PSO_MAX_COMPONENTS)
            {
                sk_pso_component* entry = &report->list[report->components];
                memset(entry, 0, sizeof(*entry));
                entry->type = type;
                entry->pc_type = type;
                entry->action = SK_PSO_BLOCKED;
                snprintf(entry->note, sizeof(entry->note), "console-only type %u", type);
            }
            ++report->components;
            ++report->blocked;
            snprintf(report->first_block, sizeof(report->first_block), "console type %u at 0x%x has no proven shape", type, off_in);
            return false;
        }
        const uint32_t payload_bytes = shape->payload_bytes;
        const uint32_t in_end = sk_pso_align8(off_in + shape->payload_at + payload_bytes);
        if (off_in + shape->payload_at + payload_bytes > len)
        {
            snprintf(report->first_block, sizeof(report->first_block), "console type %u payload runs past 0x%zx", type, len);
            return false;
        }
        sk_pso_component* entry = nullptr;
        if (report->components < SK_PSO_MAX_COMPONENTS)
            entry = &report->list[report->components];
        if (entry)
        {
            memset(entry, 0, sizeof(*entry));
            entry->type = type;
            entry->pc_type = type;
            entry->payload_at = shape->payload_at;
            entry->payload_bytes = payload_bytes;
        }
        ++report->components;

        if (type == 19)
        {
            if (entry)
            {
                entry->action = SK_PSO_DROPPED;
                strncpy(entry->note, "CACHED_PSO emptied", sizeof(entry->note) - 1);
            }
            ++report->dropped;
            off_in = in_end;
            continue;
        }
        if (sk_pso_xbox_only(type) || type == 100 || type == 101 || type == 102)
        {
            if (entry)
            {
                entry->action = SK_PSO_BLOCKED;
                snprintf(entry->note, sizeof(entry->note), "console-only type %u has no proven PC payload", type);
            }
            ++report->blocked;
            if (report->first_block[0] == 0)
                snprintf(report->first_block, sizeof(report->first_block), "%s: console-only type %u", sk_pso_stage_name(type), type);
            off_in = in_end;
            continue;
        }
        uint32_t topology_in = 0;
        uint32_t topology_pc = 0;
        if (type == 14)
        {
            memcpy(&topology_in, in + off_in + shape->payload_at, 4);
            int rect = 0;
            const char* refused = nullptr;
            if (!sk_topology_type_map_xs(topology_in, &topology_pc, &rect))
                refused = "has no PC equivalent";
            else if (rect && (!resolvers || !resolvers->rect_gs))
                refused = "is a rect list and the DXIL cache has no rect geometry shader for the VS output signature";
            if (refused)
            {
                if (entry)
                {
                    entry->action = SK_PSO_BLOCKED;
                    snprintf(entry->note, sizeof(entry->note), "primitive topology type %u %s", topology_in, refused);
                }
                ++report->blocked;
                if (report->first_block[0] == 0)
                    snprintf(report->first_block, sizeof(report->first_block), "primitive topology type %u %s", topology_in, refused);
                off_in = in_end;
                continue;
            }
            rect_gs_needed = rect != 0;
        }

        const uint32_t out_at = off_out;
        const uint32_t need = sk_pso_align8(out_at + shape->payload_at + payload_bytes);
        if (need > out_capacity)
        {
            snprintf(report->first_block, sizeof(report->first_block), "pc stream needs 0x%x bytes, capacity 0x%zx", need, out_capacity);
            return false;
        }
        memset(dst + out_at, 0, need - out_at);
        const uint32_t pc_type = shape->pc_type;
        memcpy(dst + out_at, &pc_type, 4);
        uint64_t console_ptr = 0;
        uint64_t console_len = 0;
        if (type == 0 || (type >= 1 && type <= 6) || type == 23 || type == 24)
        {
            memcpy(&console_ptr, in + off_in + shape->payload_at, 8);
            if (type != 0)
                memcpy(&console_len, in + off_in + shape->payload_at + 8, 8);
        }
        if (type == 5 && (console_ptr != 0 || console_len != 0))
            gs_console = true;
        if (type != 0 && (type >= 1 && type <= 6) && console_ptr == 0 && console_len == 0)
        {
            if (type == 5)
                gs_out_at = out_at;
            memcpy(dst + out_at + shape->payload_at, in + off_in + shape->payload_at, payload_bytes);
            if (entry)
            {
                entry->action = SK_PSO_KEPT;
                strncpy(entry->note, "stage unused, empty bytecode kept", sizeof(entry->note) - 1);
            }
            ++report->kept;
            off_out = sk_pso_align8(out_at + shape->payload_at + payload_bytes);
            off_in = in_end;
            continue;
        }
        if (type == 0 || (type >= 1 && type <= 6) || type == 23 || type == 24)
        {
            const void* blob = nullptr;
            uint32_t blob_bytes = 0;
            if (type == 23 || type == 24)
            {
                if (console_ptr == 0 && console_len == 0)
                {
                    memcpy(dst + out_at + shape->payload_at, in + off_in + shape->payload_at, payload_bytes);
                    if (entry)
                    {
                        entry->action = SK_PSO_RENUMBERED;
                        snprintf(entry->note, sizeof(entry->note), "console %u -> pc %u (unused stage)", type, pc_type);
                    }
                    ++report->renumbered;
                    off_out = sk_pso_align8(out_at + shape->payload_at + payload_bytes);
                    off_in = in_end;
                    continue;
                }
                if (entry)
                {
                    entry->action = SK_PSO_BLOCKED;
                    snprintf(entry->note, sizeof(entry->note), "%s bytecode has no DXIL resolver", sk_pso_stage_name(type));
                }
                ++report->blocked;
                if (report->first_block[0] == 0)
                    snprintf(report->first_block, sizeof(report->first_block), "%s bytecode has no DXIL resolver", sk_pso_stage_name(type));
                off_in = in_end;
                continue;
            }
            if (type == 0)
            {
                blob = resolvers ? resolvers->root_signature : nullptr;
                blob_bytes = 8;
            }
            else
            {
                blob = sk_pso_stage_blob(resolvers, type, &blob_bytes);
            }
            if (!blob)
            {
                if (entry)
                {
                    entry->action = SK_PSO_BLOCKED;
                    snprintf(entry->note, sizeof(entry->note), "%s not resolved to a PC object", sk_pso_stage_name(type));
                }
                ++report->blocked;
                if (report->first_block[0] == 0)
                    snprintf(report->first_block, sizeof(report->first_block), "%s not resolved to a PC object", sk_pso_stage_name(type));
                off_in = in_end;
                continue;
            }
            memcpy(dst + out_at + shape->payload_at, &blob, 8);
            if (type == 0)
            {
                if (entry)
                {
                    entry->action = SK_PSO_REPLACED;
                    strncpy(entry->note, "root signature object replaced", sizeof(entry->note) - 1);
                }
                ++report->replaced;
            }
            else
            {
                uint64_t size64 = blob_bytes;
                memcpy(dst + out_at + shape->payload_at + 8, &size64, 8);
                if (entry)
                {
                    entry->action = SK_PSO_REPLACED;
                    snprintf(entry->note, sizeof(entry->note), "%s bytecode replaced (%u bytes)", sk_pso_stage_name(type), blob_bytes);
                }
                ++report->replaced;
            }
        }
        else
        {
            if (type == 8)
            {
                sk_pso_blend_copy(in + off_in + shape->payload_at, dst + out_at + shape->payload_at);
                if (entry)
                {
                    entry->action = SK_PSO_REPLACED;
                    strncpy(entry->note, "blend copied field by field, padding zeroed", sizeof(entry->note) - 1);
                }
                ++report->replaced;
                off_out = sk_pso_align8(out_at + shape->payload_at + payload_bytes);
                off_in = in_end;
                continue;
            }
            memcpy(dst + out_at + shape->payload_at, in + off_in + shape->payload_at, payload_bytes);
            if (type == 14 && topology_pc != topology_in)
            {
                memcpy(dst + out_at + shape->payload_at, &topology_pc, 4);
                if (entry)
                {
                    entry->action = SK_PSO_REPLACED;
                    snprintf(entry->note, sizeof(entry->note), "console topology type %u -> pc %u", topology_in, topology_pc);
                }
                ++report->replaced;
                off_out = sk_pso_align8(out_at + shape->payload_at + payload_bytes);
                off_in = in_end;
                continue;
            }
            if (entry)
            {
                if (pc_type != type)
                {
                    entry->action = SK_PSO_RENUMBERED;
                    snprintf(entry->note, sizeof(entry->note), "console %u -> pc %u", type, pc_type);
                }
                else
                {
                    entry->action = SK_PSO_KEPT;
                    strncpy(entry->note, "payload field-identical", sizeof(entry->note) - 1);
                }
            }
            if (pc_type != type)
                ++report->renumbered;
            else
                ++report->kept;
        }
        off_out = sk_pso_align8(out_at + shape->payload_at + payload_bytes);
        off_in = in_end;
    }
    if (rect_gs_needed && report->blocked == 0)
    {
        sk_pso_component* entry = report->components < SK_PSO_MAX_COMPONENTS ? &report->list[report->components] : nullptr;
        ++report->components;
        if (entry)
        {
            memset(entry, 0, sizeof(*entry));
            entry->type = 5;
            entry->pc_type = 5;
        }
        if (gs_console)
        {
            if (entry)
            {
                entry->action = SK_PSO_BLOCKED;
                strncpy(entry->note, "rect list with a console geometry shader has no PC equivalent", sizeof(entry->note) - 1);
            }
            ++report->blocked;
            strncpy(report->first_block, "rect list with a console geometry shader has no PC equivalent", sizeof(report->first_block) - 1);
        }
        else
        {
            const sk_pso_shape* gs = sk_pso_shape_of(5);
            uint32_t at = gs_out_at;
            if (at == UINT32_MAX)
            {
                at = off_out;
                const uint32_t need = sk_pso_align8(at + gs->payload_at + gs->payload_bytes);
                if (need > out_capacity)
                {
                    snprintf(report->first_block, sizeof(report->first_block), "pc stream needs 0x%x bytes for the rect geometry shader, capacity 0x%zx", need, out_capacity);
                    return false;
                }
                memset(dst + at, 0, need - at);
                const uint32_t gs_type = gs->pc_type;
                memcpy(dst + at, &gs_type, 4);
                off_out = need;
            }
            const uint64_t gs_bytes = resolvers->rect_gs_bytes;
            memcpy(dst + at + gs->payload_at, &resolvers->rect_gs, 8);
            memcpy(dst + at + gs->payload_at + 8, &gs_bytes, 8);
            if (entry)
            {
                entry->action = SK_PSO_REPLACED;
                entry->payload_at = gs->payload_at;
                entry->payload_bytes = gs->payload_bytes;
                snprintf(entry->note, sizeof(entry->note), "rect geometry shader added (%u bytes)", resolvers->rect_gs_bytes);
            }
            ++report->replaced;
        }
    }
    report->in_bytes = (uint32_t)len;
    report->out_bytes = off_out;
    report->complete = report->blocked == 0 && off_out != 0 ? 1u : 0u;
    if (out_len)
        *out_len = off_out;
    return report->complete != 0;
}
