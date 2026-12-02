#ifndef SK_PSO_RESOLVE_H
#define SK_PSO_RESOLVE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "../neutral/sk_pso_stream.h"

struct sk_pso_resolved
{
    const void* root_signature;
    const void* vs;
    uint64_t vs_bytes;
    const void* ps;
    uint64_t ps_bytes;
};

static inline void sk_pso_resolve_payloads(const unsigned char* stream, const struct sk_pso_subobject* subobjects,
                                           size_t count, struct sk_pso_resolved* resolved)
{
    memset(resolved, 0, sizeof(*resolved));
    for (size_t i = 0; i < count; ++i)
    {
        const struct sk_pso_subobject* sub = &subobjects[i];
        const unsigned char* payload = stream + sub->offset + sub->payload_offset;
        if (sub->type == 0)
        {
            uint64_t value = 0;
            memcpy(&value, payload, sizeof value);
            resolved->root_signature = (const void*)(uintptr_t)value;
        }
        else if (sub->type == 1 || sub->type == 2)
        {
            uint64_t code = 0;
            uint64_t bytes = 0;
            memcpy(&code, payload, sizeof code);
            memcpy(&bytes, payload + sizeof code, sizeof bytes);
            if (sub->type == 1)
            {
                resolved->vs = (const void*)(uintptr_t)code;
                resolved->vs_bytes = bytes;
            }
            else
            {
                resolved->ps = (const void*)(uintptr_t)code;
                resolved->ps_bytes = bytes;
            }
        }
    }
}

#endif