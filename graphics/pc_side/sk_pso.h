#ifndef SK_PSO_H
#define SK_PSO_H

#include <windows.h>
#include <stdint.h>

#define SK_PSO_MAX_COMPONENTS 24
#define SK_PSO_OUT_CAPACITY 0x800

enum sk_pso_action
{
    SK_PSO_KEPT = 0,
    SK_PSO_RENUMBERED = 1,
    SK_PSO_DROPPED = 2,
    SK_PSO_REPLACED = 3,
    SK_PSO_BLOCKED = 4
};

struct sk_pso_component
{
    uint32_t type;
    uint32_t pc_type;
    uint32_t payload_at;
    uint32_t payload_bytes;
    int action;
    char note[96];
};

struct sk_pso_report
{
    uint32_t in_bytes;
    uint32_t out_bytes;
    uint32_t components;
    uint32_t kept;
    uint32_t renumbered;
    uint32_t dropped;
    uint32_t replaced;
    uint32_t blocked;
    uint32_t complete;
    char first_block[128];
    sk_pso_component list[SK_PSO_MAX_COMPONENTS];
};

struct sk_pso_resolvers
{
    void* root_signature;
    const void* vs;
    uint32_t vs_bytes;
    const void* ps;
    uint32_t ps_bytes;
    const void* ds;
    uint32_t ds_bytes;
    const void* hs;
    uint32_t hs_bytes;
    const void* gs;
    uint32_t gs_bytes;
    const void* cs;
    uint32_t cs_bytes;
    const void* rect_gs;
    uint32_t rect_gs_bytes;
};

bool sk_pso_translate(const void* console, size_t len, const sk_pso_resolvers* resolvers, void* out, size_t out_capacity, size_t* out_len, sk_pso_report* report);

#endif
