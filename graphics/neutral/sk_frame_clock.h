#ifndef SK_FRAME_CLOCK_H
#define SK_FRAME_CLOCK_H

#include <stdint.h>

#define SK_FRAME_EVENT_TYPES 3u
#define SK_FRAME_PERIOD_MAX 4u

struct sk_frame_grid
{
    int64_t freq;
    int64_t origin;
    int64_t interval;
    int64_t offset[SK_FRAME_EVENT_TYPES];
    int64_t last_fired[SK_FRAME_EVENT_TYPES];
};

static inline int64_t sk_frame_floor_div(int64_t a, int64_t b)
{
    const int64_t q = a / b;
    return (a % b != 0 && a < 0) ? q - 1 : q;
}

static inline int64_t sk_frame_us_to_ticks(uint32_t us, int64_t freq)
{
    return (int64_t)us * freq / 1000000;
}

static inline int sk_frame_interval_valid(uint32_t length_us, uint32_t period)
{
    return length_us != 0 && period != 0 && period <= SK_FRAME_PERIOD_MAX;
}

static inline int64_t sk_frame_interval_ticks(uint32_t length_us, uint32_t period, int64_t freq)
{
    if (!sk_frame_interval_valid(length_us, period) || freq <= 0)
        return 0;
    return sk_frame_us_to_ticks(length_us, freq);
}

static inline void sk_frame_grid_start(struct sk_frame_grid* g, int64_t freq, int64_t now, int64_t interval)
{
    g->freq = freq;
    g->origin = now;
    g->interval = interval;
    for (uint32_t t = 0; t < SK_FRAME_EVENT_TYPES; ++t)
    {
        g->offset[t] = 0;
        g->last_fired[t] = INT64_MIN;
    }
}

static inline void sk_frame_grid_set_interval(struct sk_frame_grid* g, int64_t interval, int64_t now)
{
    if (interval <= 0 || interval == g->interval)
        return;
    g->interval = interval;
    g->origin = now;
}

static inline void sk_frame_grid_schedule(struct sk_frame_grid* g, uint32_t type, uint32_t offset_us)
{
    g->offset[type] = sk_frame_us_to_ticks(offset_us, g->freq);
}

static inline int64_t sk_frame_grid_tick_at_or_before(const struct sk_frame_grid* g, uint32_t type, int64_t t)
{
    const int64_t base = g->origin + g->offset[type];
    return base + sk_frame_floor_div(t - base, g->interval) * g->interval;
}

static inline int sk_frame_grid_poll(struct sk_frame_grid* g, uint32_t type, int64_t now, int64_t* next)
{
    const int64_t tick = sk_frame_grid_tick_at_or_before(g, type, now);
    if (tick > g->last_fired[type])
    {
        g->last_fired[type] = tick;
        return 1;
    }
    (*next) = sk_frame_grid_tick_at_or_before(g, type, g->last_fired[type]) + g->interval;
    return 0;
}

#endif
