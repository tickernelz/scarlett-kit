#include "windows.h"
#include <stdio.h>
#include "../../xbox_side/descriptor_lookup.h"

int main()
{
    sk_descriptor_span spans[2];
    memset(spans, 0, sizeof(spans));
    spans[0].arena_base = 0x10000000ull;
    spans[0].arena_end = 0x10000100ull;
    spans[0].pc_cpu0 = 0x20000000ull;
    spans[0].pc_gpu0 = 0x300000000ull;
    spans[1].arena_base = 0x10000200ull;
    spans[1].arena_end = 0x10000300ull;
    spans[1].pc_cpu0 = 0x20001000ull;
    spans[1].pc_gpu0 = 0x300000400ull;
    sk_descriptor_lookup l;
    memset(&l, 0, sizeof(l));
    sk_descriptor_lookup_publish(&l, spans, 2);
    const uint64_t a = sk_descriptor_lookup_translate(&l, 0x10000080ull);
    const uint64_t b = sk_descriptor_lookup_translate(&l, 0x10000280ull);
    const uint64_t c = sk_descriptor_lookup_translate(&l, 0x10000300ull);
    printf("ASAN: translated 0x%llx 0x%llx 0x%llx\n", (unsigned long long)a, (unsigned long long)b, (unsigned long long)c);
    return (a == 0x20000080ull && b == 0x20001080ull && c == 0x10000300ull) ? 0 : 1;
}
