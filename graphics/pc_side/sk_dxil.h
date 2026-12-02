#ifndef SK_DXIL_H
#define SK_DXIL_H

#include <windows.h>
#include <stdint.h>

#define SK_DXIL_MAGIC "SKDX"
#define SK_DXIL_MAGIC_BYTES 4u
#define SK_DXIL_VERSION 1u
#define SK_DXIL_HEADER_BYTES 64u
#define SK_DXIL_LIFTER_CHARS 16u
#define SK_DXIL_LIFTER_VERSION "lifter-20261202"
#define SK_DXIL_OFF_MAGIC 0u
#define SK_DXIL_OFF_VERSION 4u
#define SK_DXIL_OFF_LIFTER 8u
#define SK_DXIL_OFF_SHA256 24u
#define SK_DXIL_OFF_PAYLOAD_BYTES 56u
#define SK_DXIL_OFF_RESERVED 60u
#define SK_DXIL_FILE_MAX (1u << 20)
#define SK_DXIL_NOT_LIFTED_SUFFIX ".notlifted"

enum sk_dxil_outcome
{
    SK_DXIL_HIT = 0,
    SK_DXIL_CACHE_MISS,
    SK_DXIL_NOT_LIFTED,
    SK_DXIL_REFUSED,
    SK_DXIL_TABLE_FULL,
    SK_DXIL_BAD_BLOB,
};

uint64_t sk_dxil_key(const void* blob, uint32_t bytes, uint32_t* length);
void sk_dxil_init(void);
const char* sk_dxil_outcome_name(sk_dxil_outcome outcome);
sk_dxil_outcome sk_dxil_resolve(const void* blob, uint32_t bytes, const void** code, uint32_t* code_bytes);
bool sk_dxil_lookup(const void* blob, uint32_t bytes, const void** code, uint32_t* code_bytes);
void sk_dxil_stats(uint32_t* hits, uint32_t* misses, uint32_t* files);
void sk_sha256(const void* data, uint32_t bytes, unsigned char out[32]);

#endif
