#ifndef SK_DXIL_H
#define SK_DXIL_H

#include <windows.h>
#include <stdint.h>

#define SK_DXIL_CACHE_MAX 256
#define SK_DXIL_FILE_MAX (1u << 20)

uint64_t sk_dxil_key(const void* blob, uint32_t bytes, uint32_t* length);
bool sk_dxil_lookup(const void* blob, uint32_t bytes, const void** code, uint32_t* code_bytes);
void sk_dxil_stats(uint32_t* hits, uint32_t* misses, uint32_t* files);

#endif
