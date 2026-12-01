#ifndef SK_HOST_SHIM_H
#define SK_HOST_SHIM_H
#include "windows.h"
typedef struct {
    unsigned long long allocs;
    unsigned long long frees;
    unsigned long long live_blocks;
    unsigned long long peak_live_blocks;
    unsigned long long live_bytes;
    unsigned long long total_bytes;
    unsigned long long peak_bytes;
} sk_alloc_stats;
void sk_alloc_stats_reset(void);
void sk_alloc_stats_get(sk_alloc_stats *out);
void sk_alloc_report(const char *label, unsigned long long ops);
#endif
