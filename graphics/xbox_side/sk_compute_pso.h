#ifndef SK_COMPUTE_PSO_H
#define SK_COMPUTE_PSO_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static inline uint32_t sk_compute_pso_u32(const unsigned char* p)
{
    uint32_t value = 0;
    memcpy(&value, p, sizeof(value));
    return value;
}

static inline bool sk_compute_numthreads(const void* blob, size_t bytes, uint32_t threads[3])
{
    if (!blob || !threads || bytes < 36 || bytes > 0xffffffffu)
        return false;
    const unsigned char* data = static_cast<const unsigned char*>(blob);
    if (memcmp(data, "DXBC", 4) != 0)
        return false;
    const uint32_t total = sk_compute_pso_u32(data + 24);
    const uint32_t count = sk_compute_pso_u32(data + 28);
    if (total != bytes || count == 0 || count > 64 || 32 + 4 * (size_t)count > bytes)
        return false;
    for (uint32_t i = 0; i < count; ++i)
    {
        const uint32_t offset = sk_compute_pso_u32(data + 32 + 4 * (size_t)i);
        if (offset > bytes || bytes - offset < 8)
            return false;
        const uint32_t size = sk_compute_pso_u32(data + offset + 4);
        if (size > bytes - offset - 8)
            return false;
        if (memcmp(data + offset, "PSV0", 4) != 0)
            continue;
        if (size < 52)
            return false;
        const unsigned char* psv = data + offset + 8;
        if (sk_compute_pso_u32(psv) < 48)
            return false;
        threads[0] = sk_compute_pso_u32(psv + 40);
        threads[1] = sk_compute_pso_u32(psv + 44);
        threads[2] = sk_compute_pso_u32(psv + 48);
        if (threads[0] == 0 || threads[0] > 1024 || threads[1] == 0 || threads[1] > 1024 || threads[2] == 0 || threads[2] > 64)
            return false;
        if (threads[0] > 1024 / threads[1] || threads[0] * threads[1] > 1024 / threads[2])
            return false;
        return true;
    }
    return false;
}

static inline uint32_t sk_compute_pc_flags(uint32_t xs_flags)
{
    return xs_flags & 0x80000000u;
}

#endif
