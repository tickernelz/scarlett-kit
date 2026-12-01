#pragma once
#include <stdint.h>

static inline uint64_t kit_counter_to_microseconds(uint64_t q, uint64_t f)
{
    uint64_t freq = f ? f : 1ULL;
    return (q / freq) * 1000000ULL + (q % freq) * 1000000ULL / freq;
}
