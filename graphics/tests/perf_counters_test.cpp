#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("PF: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("PF: ok %s\n", #cond); } while (0)

static char sk_perf_log_line[8192];
static int sk_perf_log_count;

void sk_xbox_log(const char* line)
{
    if (strncmp(line, "perf ", 5) == 0)
    {
        const size_t used = strlen(sk_perf_log_line);
        strncpy(sk_perf_log_line + used, line, sizeof(sk_perf_log_line) - used - 1);
        sk_perf_log_line[sizeof(sk_perf_log_line) - 1] = 0;
        if (sk_perf_log_line[strlen(sk_perf_log_line) - 1] != '\n')
            strcat(sk_perf_log_line, "\n");
        ++sk_perf_log_count;
    }
    printf("PF: log %s\n", line);
}

static DWORDLONG sk_caller_rva(void* return_address)
{
    return reinterpret_cast<DWORDLONG>(return_address) & 0xffff;
}

enum { SK_ARENA_MAP_TEST = 2, SK_WRITE_WATCH_PAGE = 0x10000 };

struct sk_arena_map_entry
{
    bool active;
    uint64_t base;
    uint32_t page_words;
    uint32_t baseline[128];
};

static sk_arena_map_entry sk_arena_map[SK_ARENA_MAP_TEST];
static unsigned sk_arena_map_cap = SK_ARENA_MAP_TEST;
static unsigned sk_arena_map_high = SK_ARENA_MAP_TEST;

static unsigned char sk_arena_big[(size_t)99 * SK_WRITE_WATCH_PAGE];
static unsigned char sk_arena_small[(size_t)1 * SK_WRITE_WATCH_PAGE];

static uint32_t sk_page_fold(const unsigned char* page, size_t bytes)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < bytes; i += 64)
    {
        h ^= page[i];
        h *= 16777619u;
    }
    return h;
}

static volatile LONG sk_ring_mirror_tables = 160;
static volatile LONG sk_ring_mirror_descriptors = 320;
static volatile LONG sk_ring_mirror_skipped = 3;
static volatile LONG64 sk_ring_ticks;
static volatile LONG sk_ring_calls = 160;
static volatile LONG64 sk_ring_samples = 10;

#include "../xbox_side/perf_counters.inc"
#include "../xbox_side/perf_counters_late.inc"

static uint32_t sk_put_buffer[64];

static ID3D12GraphicsCommandList8 sk_list_instance()
{
    ID3D12GraphicsCommandList8 list;
    memset(&list, 0, sizeof(list));
    list.m_Putter.m_pCurrent = sk_put_buffer;
    return list;
}

static bool sk_perf_field_u64(const char* text, const char* key, uint64_t* out)
{
    const char* value = strstr(text, key);
    if (!value)
        return false;
    value += strlen(key);
    char* end = nullptr;
    const unsigned long long parsed = strtoull(value, &end, 10);
    if (end == value)
        return false;
    *out = (uint64_t)parsed;
    return true;
}

static bool sk_perf_field_f64(const char* text, const char* key, double* out)
{
    const char* value = strstr(text, key);
    if (!value)
        return false;
    value += strlen(key);
    char* end = nullptr;
    const double parsed = strtod(value, &end);
    if (end == value)
        return false;
    *out = parsed;
    return true;
}

struct sk_perf_worker_arg
{
    ID3D12GraphicsCommandList8* list;
    uint32_t iterations;
    double elapsed_us;
};

static double sk_now_us(void)
{
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000000.0 / (double)f.QuadPart;
}

static DWORD WINAPI sk_perf_worker(void* raw)
{
    sk_perf_worker_arg* arg = static_cast<sk_perf_worker_arg*>(raw);
    const double begin_us = sk_now_us();
    for (uint32_t i = 0; i < arg->iterations; ++i)
        sk_perf_list_slot(12, 0, arg->list);
    arg->elapsed_us = sk_now_us() - begin_us;
    return 0;
}

static double sk_perf_run_list_workers(ID3D12GraphicsCommandList8* list, uint32_t threads, uint32_t iterations_per_thread, uint64_t* counted)
{
    struct sk_perf_totals before;
    sk_perf_sum(&before);
    sk_perf_worker_arg args[72];
    HANDLE handles[72];
    for (uint32_t i = 0; i < threads; ++i)
    {
        args[i].list = list;
        args[i].iterations = iterations_per_thread;
        args[i].elapsed_us = 0.0;
        handles[i] = CreateThread(nullptr, 0, sk_perf_worker, &args[i], 0, nullptr);
    }
    for (uint32_t base = 0; base < threads; base += 64)
    {
        const uint32_t chunk = threads - base < 64 ? threads - base : 64;
        WaitForMultipleObjects(chunk, handles + base, TRUE, INFINITE);
    }
    double cpu_us = 0.0;
    double max_us = 0.0;
    for (uint32_t i = 0; i < threads; ++i)
    {
        if (handles[i])
            CloseHandle(handles[i]);
        cpu_us += args[i].elapsed_us;
        if (args[i].elapsed_us > max_us)
            max_us = args[i].elapsed_us;
    }
    struct sk_perf_totals after;
    sk_perf_sum(&after);
    *counted = after.list_calls - before.list_calls;
    (void)max_us;
    return cpu_us * 1000.0 / ((double)threads * iterations_per_thread);
}

static void sk_arena_reset(void)
{
    memset(sk_arena_map, 0, sizeof(sk_arena_map));
    sk_perf_arena_entry_cursor = 0;
    sk_perf_arena_page_cursor = 0;
    sk_perf_arena_sweep_pages = 0;
    sk_perf_arena_sweep_changed = 0;
    sk_perf_arena_done_pages = 0;
    sk_perf_arena_done_changed = 0;
}

static void sk_arena_entry(int index, unsigned char* base, uint32_t pages, int changed_page)
{
    sk_arena_map_entry* e = &sk_arena_map[index];
    e->active = true;
    e->base = (uint64_t)(uintptr_t)base;
    e->page_words = pages;
    for (uint32_t page = 0; page < pages; ++page)
        e->baseline[page] = sk_page_fold(base + (size_t)page * SK_WRITE_WATCH_PAGE, SK_WRITE_WATCH_PAGE);
    if (changed_page >= 0 && (uint32_t)changed_page < pages)
        base[(size_t)changed_page * SK_WRITE_WATCH_PAGE] ^= 0xff;
}

static void sk_arena_cursor_test(void)
{
    sk_arena_reset();
    memset(sk_arena_big, 0x11, sizeof(sk_arena_big));
    memset(sk_arena_small, 0x22, sizeof(sk_arena_small));
    sk_arena_entry(0, sk_arena_big, 99, -1);
    sk_arena_entry(1, sk_arena_small, 1, 0);

    uint64_t checked = 0, changed = 0, covered = 0;
    sk_perf_arena_step(&checked, &changed, &covered);
    CHECK(checked == 64);
    CHECK(changed == 0);
    CHECK(covered == 0);
    sk_perf_arena_step(&checked, &changed, &covered);
    CHECK(checked == 36);
    CHECK(changed == 1);
    CHECK(covered == 100);
    CHECK(sk_perf_arena_entry_cursor == 0);
    CHECK(sk_perf_arena_page_cursor == 0);
    sk_perf_arena_step(&checked, &changed, &covered);
    CHECK(checked == 64);
    CHECK(changed == 1);
    CHECK(covered == 100);
    sk_perf_arena_step(&checked, &changed, &covered);
    CHECK(checked == 36);
    CHECK(changed == 1);
    CHECK(covered == 100);
    sk_perf_arena_step(&checked, &changed, &covered);
    CHECK(checked == 64);
    CHECK(changed == 1);
    CHECK(covered == 100);
}

enum { SK_PERF_TOTAL_WORDS = sizeof(struct sk_perf_totals) / sizeof(uint64_t) };

static void sk_perf_totals_words(const struct sk_perf_totals* totals, uint64_t* words)
{
    memcpy(words, totals, sizeof(*totals));
}

static bool sk_perf_totals_sane(const struct sk_perf_totals* totals)
{
    uint64_t words[SK_PERF_TOTAL_WORDS];
    sk_perf_totals_words(totals, words);
    for (int i = 0; i < SK_PERF_TOTAL_WORDS; ++i)
        if (words[i] >= (uint64_t)1 << 63)
            return false;
    return true;
}

static bool sk_perf_totals_monotonic(const struct sk_perf_totals* before, const struct sk_perf_totals* after)
{
    uint64_t a[SK_PERF_TOTAL_WORDS];
    uint64_t b[SK_PERF_TOTAL_WORDS];
    sk_perf_totals_words(before, a);
    sk_perf_totals_words(after, b);
    for (int i = 0; i < SK_PERF_TOTAL_WORDS; ++i)
        if (b[i] < a[i])
            return false;
    return true;
}

static void sk_perf_retire_test(void)
{
    const uint32_t batch_threads = 8;
    const uint32_t batch_iterations = 4000;
    const uint32_t batches = 24;
    ID3D12GraphicsCommandList8 list = sk_list_instance();
    const uint64_t retired_before = sk_perf_retired.list_calls[12];
    struct sk_perf_totals previous;
    sk_perf_sum(&previous);
    bool sane = true;
    bool monotonic = true;
    for (uint32_t batch = 0; batch < batches; ++batch)
    {
        sk_perf_worker_arg args[batch_threads];
        HANDLE handles[batch_threads];
        for (uint32_t i = 0; i < batch_threads; ++i)
        {
            args[i].list = &list;
            args[i].iterations = batch_iterations;
            args[i].elapsed_us = 0.0;
            handles[i] = CreateThread(nullptr, 0, sk_perf_worker, &args[i], 0, nullptr);
        }
        for (;;)
        {
            struct sk_perf_totals now;
            sk_perf_sum(&now);
            if (!sk_perf_totals_sane(&now))
                sane = false;
            if (!sk_perf_totals_monotonic(&previous, &now))
                monotonic = false;
            previous = now;
            if (WaitForMultipleObjects(batch_threads, handles, TRUE, 0) != WAIT_TIMEOUT)
                break;
        }
        for (uint32_t i = 0; i < batch_threads; ++i)
            CloseHandle(handles[i]);
    }
    CHECK(monotonic);
    CHECK(sane);
    CHECK(sk_perf_retired.list_calls[12] - retired_before == (uint64_t)batches * batch_threads * batch_iterations);
}

int main()
{
    CHECK(sizeof(ID3D12GraphicsCommandList8) == 1384);
    CHECK(offsetof(ID3D12GraphicsCommandList8, m_Putter) == 24);

    SetEnvironmentVariableA("SK_PERF", "1");
    SetEnvironmentVariableA("SK_PERF_ARENA", "1");
    SetStdHandle(STD_ERROR_HANDLE, INVALID_HANDLE_VALUE);
    sk_perf_state = -1;
    sk_perf_thread_reset();
    CHECK(sk_perf_enabled());
    sk_ring_ticks = (LONG64)(sk_perf_ticks_freq / 100);

    ID3D12GraphicsCommandList8 list = sk_list_instance();
    ID3D12GraphicsCommandList8 empty_list;
    memset(&empty_list, 0, sizeof(empty_list));

    sk_perf_list_slot(12, 0, &list);
    sk_perf_list_slot(13, 0, &list);
    sk_perf_list_slot(14, 0, &list);
    sk_perf_list_slot(80, 1, &list);
    sk_perf_list_slot(14, 0, &empty_list);

    for (int slot = 0; slot < SK_PERF_VIEW_SLOTS; ++slot)
    {
        const uint32_t calls = 11u + (uint32_t)slot;
        for (uint32_t i = 0; i < calls; ++i)
        {
            const uintptr_t offset = slot == SK_PERF_VIEW_PLACED && i < 10 ? i * 0x10u : 0u;
            sk_perf_view_call(slot, reinterpret_cast<void*>(0x1000u + (uintptr_t)slot * 0x100u + offset));
        }
    }

    uint64_t start = 0;
    for (uint32_t i = 0; i < 300; ++i)
    {
        sk_perf_thread* perf_thread = sk_perf_translate_begin(&start);
        sk_perf_translate_end(perf_thread, start);
    }

    for (uint32_t i = 0; i < 33; ++i)
    {
        sk_perf_thread* perf_thread = sk_perf_indirect_begin(33, &start);
        sk_perf_indirect_end(perf_thread, start);
    }

    for (int kind = 0; kind < SK_PERF_BVH_SLOTS; ++kind)
        sk_perf_bvh_call(kind, 11u + (uint32_t)kind, 21u + (uint32_t)kind);

    sk_perf_frame_stats_call(1);
    sk_perf_frame_stats_call(0);
    uint64_t present_start = sk_perf_present_call();
    Sleep(1);
    sk_perf_present_finish(present_start, S_OK);
    present_start = sk_perf_present_call();

    struct sk_perf_totals totals;
    sk_perf_sum(&totals);
    CHECK(totals.list_calls == 5);
    CHECK(totals.list_ext_calls == 1);
    CHECK(totals.list_putter_nonzero == 4);
    CHECK(totals.draws == 2);

    CHECK(totals.dispatches == 3);
    CHECK(totals.view_calls[SK_PERF_VIEW_CBV] == 11);
    CHECK(totals.view_calls[SK_PERF_VIEW_SRV] == 12);
    CHECK(totals.view_calls[SK_PERF_VIEW_UAV] == 13);
    CHECK(totals.view_calls[SK_PERF_VIEW_RTV] == 14);
    CHECK(totals.view_calls[SK_PERF_VIEW_DSV] == 15);
    CHECK(totals.view_calls[SK_PERF_VIEW_COPY] == 16);
    CHECK(totals.view_calls[SK_PERF_VIEW_PLACED] == 17);
    CHECK(totals.translate_calls == 300);
    CHECK(totals.translate_sampled == 1);
    CHECK(totals.indirect_calls == 33);
    CHECK(totals.indirect_max_commands == 33);
    CHECK(totals.indirect_sampled == 1);
    CHECK(totals.bvh_calls == 98);
    CHECK(totals.bvh_descs == 168);
    CHECK(totals.present_calls == 2);
    CHECK(totals.present_ok == 1);
    CHECK(totals.present_fail == 0);
    CHECK(totals.frame_stats_calls == 2);
    CHECK(totals.frame_stats_ok == 1);

    const LONG64 frames_before = sk_perf_frames;
    sk_perf_frame_tick();
    sk_perf_frame_tick();
    CHECK(sk_perf_frames == frames_before + 2);
    CHECK(sk_perf_log_count == 0);
    sk_arena_cursor_test();
    LARGE_INTEGER back;
    QueryPerformanceCounter(&back);
    sk_perf_window.QuadPart = back.QuadPart - sk_perf_ticks_freq - 1000;
    sk_perf_frame_tick();
    CHECK(sk_perf_log_count == 1);
    {
        uint64_t value = 0;
        double number = 0.0;
        CHECK(sk_perf_field_u64(sk_perf_log_line, "perf interval_ms=", &value) && value >= 1000);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "frames=", &value) && value == 3);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "list_calls=", &value) && value == 5);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "list_putter_nonzero=", &value) && value == 4);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "list_ext_calls=", &value) && value == 1);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "draw=", &value) && value == 2);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "dispatch=", &value) && value == 3);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "indirect=", &value) && value == 33);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "indirect_max_cmds_total=", &value) && value == 33);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "view_cbv=", &value) && value == 11);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "view_srv=", &value) && value == 12);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "view_uav=", &value) && value == 13);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "view_rtv=", &value) && value == 14);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "view_dsv=", &value) && value == 15);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "view_copy=", &value) && value == 16);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "view_placed=", &value) && value == 17);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "translate=", &value) && value == 300);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "ring_tables=", &value) && value == 160);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "ring_descs=", &value) && value == 320);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "ring_skipped=", &value) && value == 3);
        CHECK(sk_perf_field_f64(sk_perf_log_line, "ring_ms=", &number) && number > 159.0 && number < 161.0);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "arena_guard=", &value) && value == 1);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "arena_checked=", &value) && value == 36);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "arena_unseen_pages=", &value) && value == 1);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "arena_pages=", &value) && value == 100);
        CHECK(sk_perf_field_f64(sk_perf_log_line, "emit_us_prev=", &number) && number >= 0.0 && number < 100000.0);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "bvh_calls=", &value) && value == 98);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "bvh_descs=", &value) && value == 168);
        CHECK(strstr(sk_perf_log_line, "bvh_kind=11/12/13/14/15/16/17") != nullptr);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "present=", &value) && value == 2);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "ok=", &value) && value == 1);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "fail=", &value) && value == 0);
        CHECK(sk_perf_field_f64(sk_perf_log_line, "present_ms_avg=", &number) && number >= 0.5 && number < 1000.0);
        double present_avg_ms = number;
        CHECK(sk_perf_field_f64(sk_perf_log_line, "present_ms_max=", &number) && number >= present_avg_ms && number < 1000.0);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "frame_stats=", &value) && value == 2);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "caller_drops=", &value) && value == 2);
        CHECK(strstr(sk_perf_log_line, "translate_lock_wait") == nullptr);
    }

    sk_perf_log_count = 0;
    sk_perf_log_line[0] = 0;
    sk_perf_present_finish(present_start, E_FAIL);
    present_start = sk_perf_present_call();
    sk_perf_present_finish(present_start, S_OK);
    sk_perf_frame_stats_call(1);
    QueryPerformanceCounter(&back);
    sk_perf_window.QuadPart = back.QuadPart - sk_perf_ticks_freq - 1000;
    sk_perf_frame_tick();
    CHECK(sk_perf_log_count >= 1);
    {
        uint64_t value = 0;
        double number = 0.0;
        CHECK(sk_perf_field_u64(sk_perf_log_line, "frames=", &value) && value == 1);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "list_calls=", &value) && value == 0);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "present=", &value) && value == 1);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "ok=", &value) && value == 1);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "fail=", &value) && value == 1);
        CHECK(sk_perf_field_u64(sk_perf_log_line, "frame_stats=", &value) && value == 1);
        CHECK(sk_perf_field_f64(sk_perf_log_line, "present_ms_avg=", &number) && number >= 0.0 && number < 1000.0);
        const double present_avg_ms = number;
        CHECK(sk_perf_field_f64(sk_perf_log_line, "present_ms_max=", &number) && number >= present_avg_ms && number < 1000.0);
        CHECK(strstr(sk_perf_log_line, "bvh_kind=0/0/0/0/0/0/0") != nullptr);
    }

    SetEnvironmentVariableA("SK_PERF", "0");
    sk_perf_state = -1;
    sk_perf_list_slot(15, 0, &list);
    sk_perf_sum(&totals);
    CHECK(totals.list_calls == 5);

    sk_perf_state = -1;
    SetEnvironmentVariableA("SK_PERF", "1");
    const uint32_t iterations = 2000000;
    double slot_ns = 1e30;
    for (uint32_t repeat = 0; repeat < 3; ++repeat)
    {
        const double begin_us = sk_now_us();
        for (uint32_t i = 0; i < iterations; ++i)
            sk_perf_list_slot(12, 0, &list);
        const double candidate_ns = (sk_now_us() - begin_us) * 1000.0 / iterations;
        if (candidate_ns < slot_ns)
            slot_ns = candidate_ns;
    }

    double translate_ns = 1e30;
    for (uint32_t repeat = 0; repeat < 3; ++repeat)
    {
        uint64_t translate_start = 0;
        const double translate_begin_us = sk_now_us();
        for (uint32_t i = 0; i < iterations; ++i)
        {
            sk_perf_thread* perf_thread = sk_perf_translate_begin(&translate_start);
            sk_perf_translate_end(perf_thread, translate_start);
        }
        const double candidate_ns = (sk_now_us() - translate_begin_us) * 1000.0 / iterations;
        if (candidate_ns < translate_ns)
            translate_ns = candidate_ns;
    }

    double view_ns = 1e30;
    for (uint32_t repeat = 0; repeat < 3; ++repeat)
    {
        const double view_begin_us = sk_now_us();
        for (uint32_t i = 0; i < iterations; ++i)
            sk_perf_view_call(SK_PERF_VIEW_SRV, reinterpret_cast<void*>(0x4400));
        const double candidate_ns = (sk_now_us() - view_begin_us) * 1000.0 / iterations;
        if (candidate_ns < view_ns)
            view_ns = candidate_ns;
    }

    double indirect_ns = 1e30;
    for (uint32_t repeat = 0; repeat < 3; ++repeat)
    {
        uint64_t indirect_start = 0;
        const double indirect_begin_us = sk_now_us();
        for (uint32_t i = 0; i < iterations; ++i)
        {
            sk_perf_thread* perf_thread = sk_perf_indirect_begin(7, &indirect_start);
            sk_perf_indirect_end(perf_thread, indirect_start);
        }
        const double candidate_ns = (sk_now_us() - indirect_begin_us) * 1000.0 / iterations;
        if (candidate_ns < indirect_ns)
            indirect_ns = candidate_ns;
    }

    const double tick_begin_us = sk_now_us();
    for (uint32_t i = 0; i < 10000; ++i)
        sk_perf_frame_tick();
    const double tick_ns = (sk_now_us() - tick_begin_us) * 1000.0 / 10000;

    uint64_t workers_counted = 0;
    double workers8_ns = 1e30;
    for (uint32_t repeat = 0; repeat < 3; ++repeat)
    {
        const double candidate_ns = sk_perf_run_list_workers(&list, 8, 250000, &workers_counted);
        CHECK(workers_counted == 2000000);
        if (candidate_ns < workers8_ns)
            workers8_ns = candidate_ns;
    }
    const double workers72_ns = sk_perf_run_list_workers(&list, 72, 10000, &workers_counted);
    CHECK(workers_counted == 720000);
    CHECK(sk_perf_overflow.shared);
    const double workers72_ns_b = sk_perf_run_list_workers(&list, 72, 10000, &workers_counted);
    CHECK(workers_counted == 720000);
    const double projected_us = (slot_ns * 52000.0 + translate_ns * 10000.0 + view_ns * 10000.0) / 1000.0;
    printf("PF: cost list_slot_ns=%.2f translate_ns=%.2f view_ns=%.2f indirect_ns=%.2f frame_tick_ns=%.2f workers8_ns=%.2f workers72_ns=%.2f workers72_ns_b=%.2f projected_frame_us=%.2f iterations=%u\n",
        slot_ns, translate_ns, view_ns, indirect_ns, tick_ns, workers8_ns, workers72_ns, workers72_ns_b, projected_us, iterations);
    sk_perf_retire_test();
    CHECK(slot_ns < 10.0);
    CHECK(workers8_ns < 20.0);
    CHECK(projected_us < 500.0);
    printf("PF: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
