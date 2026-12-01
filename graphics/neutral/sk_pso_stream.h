#ifndef SK_PSO_STREAM_H
#define SK_PSO_STREAM_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

enum sk_pso_stream_result
{
    SK_PSO_OK = 0,
    SK_PSO_ERROR_UNKNOWN_TYPE = 1,
    SK_PSO_ERROR_TRUNCATED = 2,
    SK_PSO_ERROR_ROOT_SIGNATURE_OFFSET = 3,
    SK_PSO_ERROR_TRAILING_BYTES = 4
};

enum { SK_PSO_MAX_SUBOBJECTS = 64 };

struct sk_pso_subobject
{
    uint32_t offset;
    uint32_t type;
    uint32_t payload_offset;
    uint32_t payload_bytes;
    uint32_t extent;
};

struct sk_pso_stream_error
{
    int code;
    uint32_t offset;
    uint32_t type;
    uint32_t payload_bytes;
};

struct sk_pso_subobject_shape
{
    uint32_t type;
    uint32_t payload_bytes;
    uint32_t payload_offset;
};

static inline const struct sk_pso_subobject_shape *sk_pso_shape(uint32_t type)
{
    static const struct sk_pso_subobject_shape shapes[] = {
        {0, 8, 8},    {1, 16, 8},   {2, 16, 8},   {3, 16, 8},   {4, 16, 8},   {5, 16, 8},   {6, 16, 8},
        {7, 32, 8},   {8, 328, 4},  {9, 4, 4},    {10, 44, 4},  {11, 52, 4},  {12, 16, 8},  {13, 4, 4},
        {14, 4, 4},   {15, 36, 4},  {16, 4, 4},   {17, 8, 4},   {18, 4, 4},   {19, 16, 8},  {20, 4, 4},
        {21, 56, 4},  {22, 24, 8},  {23, 16, 8},  {24, 16, 8},  {25, 32, 4},  {26, 24, 4},  {27, 60, 4},
        {28, 12, 4},  {29, 24, 4},  {100, 64, 4}, {101, 48, 4}, {102, 44, 4}
    };
    for (size_t i = 0; i < sizeof(shapes) / sizeof(shapes[0]); i++)
        if (shapes[i].type == type)
            return &shapes[i];
    return NULL;
}

static inline int sk_pso_stream_walk(const void *bytes, size_t len, struct sk_pso_subobject *out, size_t capacity,
                                     size_t *count, struct sk_pso_stream_error *error)
{
    const unsigned char *p = (const unsigned char *)bytes;
    size_t off = 0;
    size_t n = 0;
    if (error)
    {
        error->code = SK_PSO_OK;
        error->offset = 0;
        error->type = 0;
        error->payload_bytes = 0;
    }
    if (count)
        count[0] = 0;
    if (!p && len)
        return SK_PSO_ERROR_TRUNCATED;
    while (off < len)
    {
        if (len - off < 4)
        {
            if (error)
            {
                error->code = SK_PSO_ERROR_TRAILING_BYTES;
                error->offset = (uint32_t)off;
            }
            return SK_PSO_ERROR_TRAILING_BYTES;
        }
        uint32_t type;
        memcpy(&type, p + off, sizeof type);
        if (type == 0 && off != 0)
        {
            if (error)
            {
                error->code = SK_PSO_ERROR_ROOT_SIGNATURE_OFFSET;
                error->offset = (uint32_t)off;
                error->type = type;
            }
            return SK_PSO_ERROR_ROOT_SIGNATURE_OFFSET;
        }
        const struct sk_pso_subobject_shape *shape = sk_pso_shape(type);
        if (!shape)
        {
            if (error)
            {
                error->code = SK_PSO_ERROR_UNKNOWN_TYPE;
                error->offset = (uint32_t)off;
                error->type = type;
            }
            return SK_PSO_ERROR_UNKNOWN_TYPE;
        }
        if (len - off < shape->payload_offset)
        {
            if (error)
            {
                error->code = SK_PSO_ERROR_TRUNCATED;
                error->offset = (uint32_t)off;
                error->type = type;
                error->payload_bytes = shape->payload_bytes;
            }
            return SK_PSO_ERROR_TRUNCATED;
        }
        const size_t payload_at = off + shape->payload_offset;
        if (len - payload_at < shape->payload_bytes)
        {
            if (error)
            {
                error->code = SK_PSO_ERROR_TRUNCATED;
                error->offset = (uint32_t)off;
                error->type = type;
                error->payload_bytes = shape->payload_bytes;
            }
            return SK_PSO_ERROR_TRUNCATED;
        }
        const size_t extent = (payload_at + shape->payload_bytes + 7) & ~(size_t)7;
        if (extent > len)
        {
            if (error)
            {
                error->code = SK_PSO_ERROR_TRAILING_BYTES;
                error->offset = (uint32_t)off;
                error->type = type;
                error->payload_bytes = shape->payload_bytes;
            }
            return SK_PSO_ERROR_TRAILING_BYTES;
        }
        if (out && n < capacity)
        {
            out[n].offset = (uint32_t)off;
            out[n].type = type;
            out[n].payload_offset = shape->payload_offset;
            out[n].payload_bytes = shape->payload_bytes;
            out[n].extent = (uint32_t)(extent - off);
        }
        n++;
        off = extent;
        if (!out || n >= capacity)
            break;
    }
    if (count)
        count[0] = n;
    return SK_PSO_OK;
}

#ifdef __cplusplus
}
#endif

#endif
