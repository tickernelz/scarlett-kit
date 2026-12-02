#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("PF: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("PF: ok %s\n", #cond); } while (0)

static char sk_perf_log_line[2048];
static int sk_perf_log_count;

void sk_xbox_log(const char* line)
{
    if (strncmp(line, "perf ", 5) == 0)
    {
        strncpy(sk_perf_log_line, line, sizeof(sk_perf_log_line) - 1);
        sk_perf_log_line[sizeof(sk_perf_log_line) - 1] = 0;
        ++sk_perf_log_count;
    }
    printf("PF: log %s\n", line);
}

static DWORDLONG sk_caller_rva(void* return_address)
{
    return reinterpret_cast<DWORDLONG>(return_address) & 0xffff;
}

#include "../xbox_side/perf_counters.inc"

static uint64_t sk_perf_arena_unseen(uint64_t* total_pages)
{
    *total_pages = 0;
    return 0;
}

static void sk_perf_ring_read(uint64_t* tables, uint64_t* descriptors, uint64_t* skipped, uint64_t* ticks)
{
    *tables = 0;
    *descriptors = 0;
    *skipped = 0;
    *ticks = 0;
}

static uint32_t sk_put_buffer[64];

static ID3D12GraphicsCommandList8 sk_list_instance()
{
    ID3D12GraphicsCommandList8 list;
    memset(&list, 0, sizeof(list));
    list.m_Putter.m_pCurrent = sk_put_buffer;
    return list;
}

static double sk_now_us(void)
{
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000000.0 / (double)f.QuadPart;
}

int main()
{
    CHECK(sizeof(ID3D12GraphicsCommandList8) == 1384);
    CHECK(offsetof(ID3D12GraphicsCommandList8, m_Putter) == 24);

    SetEnvironmentVariableA("SK_PERF", "1");
    sk_perf_state = -1;
    sk_perf_thread_reset();
    CHECK(sk_perf_enabled());

    ID3D12GraphicsCommandList8 list = sk_list_instance();
    ID3D12GraphicsCommandList8 empty_list;
    memset(&empty_list, 0, sizeof(empty_list));

    sk_perf_list_slot(12, 0, &list);
    sk_perf_list_slot(13, 0, &list);
    sk_perf_list_slot(14, 0, &list);
    sk_perf_list_slot(80, 1, &list);
    sk_perf_list_slot(14, 0, &empty_list);
    sk_perf_draw();
    sk_perf_draw();
    sk_perf_dispatch();

    sk_perf_view_call(SK_PERF_VIEW_CBV, reinterpret_cast<void*>(0x1110));
    sk_perf_view_call(SK_PERF_VIEW_CBV, reinterpret_cast<void*>(0x1110));
    sk_perf_view_call(SK_PERF_VIEW_SRV, reinterpret_cast<void*>(0x2220));
    sk_perf_view_call(SK_PERF_VIEW_RTV, reinterpret_cast<void*>(0x3330));

    uint64_t start = 0;
    sk_perf_translate_begin(&start);
    sk_perf_translate_end(start);

    sk_perf_indirect_begin(7, &start);
    sk_perf_indirect_end(start);

    sk_perf_bvh_call(SK_PERF_BVH_BUILD_BATCHED2, 3, 12);
    sk_perf_bvh_call(SK_PERF_BVH_REHYDRATE, 1, 0);

    sk_perf_present_call();
    sk_perf_present_call();
    sk_perf_present_call();
    sk_perf_present_result(S_OK);
    sk_perf_present_result(S_OK);
    sk_perf_present_result(E_FAIL);
    sk_perf_present_return();
    sk_perf_frame_stats_call(1);
    sk_perf_frame_stats_call(0);

    struct sk_perf_totals totals;
    sk_perf_sum(&totals);
    CHECK(totals.list_calls == 5);
    CHECK(totals.list_ext_calls == 1);
    CHECK(totals.list_putter_nonzero == 4);
    CHECK(totals.draws == 2);

    CHECK(totals.dispatches == 1);
    CHECK(totals.view_calls[SK_PERF_VIEW_CBV] == 2);
    CHECK(totals.view_calls[SK_PERF_VIEW_SRV] == 1);
    CHECK(totals.view_calls[SK_PERF_VIEW_RTV] == 1);
    CHECK(totals.translate_calls == 1);
    CHECK(totals.translate_sampled == 0);
    CHECK(totals.indirect_calls == 1);
    CHECK(totals.indirect_max_commands == 7);
    CHECK(totals.indirect_sampled == 0);
    CHECK(totals.bvh_calls == 4);
    CHECK(totals.bvh_descs == 12);
    CHECK(totals.present_calls == 3);
    CHECK(totals.present_ok == 2);
    CHECK(totals.present_fail == 1);
    CHECK(totals.frame_stats_calls == 2);
    CHECK(totals.frame_stats_ok == 1);

    const LONG64 frames_before = sk_perf_frames;
    sk_perf_frame_tick();
    sk_perf_frame_tick();
    CHECK(sk_perf_frames == frames_before + 2);
    CHECK(sk_perf_log_count == 0);
    LARGE_INTEGER back;
    QueryPerformanceCounter(&back);
    sk_perf_window.QuadPart = back.QuadPart - sk_perf_ticks_freq - 1000;
    sk_perf_frame_tick();
    CHECK(sk_perf_log_count == 1);
    {
        static const char* keys[] = {
            "perf interval_ms=", "list_calls=", "list_putter_nonzero=", "indirect=", "indirect_max_cmds=",
            "view_cbv=", "view_srv=", "view_uav=", "view_rtv=", "view_dsv=", "view_copy=", "view_placed=",
            "translate=", "translate_ns_per_call=", "translate_lock_wait=0",
            "ring_tables=", "ring_descs=", "arena_unseen_pages=", "bvh_calls=", "bvh_descs=", "bvh_kind=",
            "present=", "present_call_to_return_ms=", "frame_stats="};
        for (uint32_t k = 0; k < sizeof(keys) / sizeof(keys[0]); ++k)
            CHECK(strstr(sk_perf_log_line, keys[k]) != nullptr);
    }

    SetEnvironmentVariableA("SK_PERF", "0");
    sk_perf_state = -1;
    sk_perf_list_slot(15, 0, &list);
    sk_perf_sum(&totals);
    CHECK(totals.list_calls == 5);

    sk_perf_state = -1;
    SetEnvironmentVariableA("SK_PERF", "1");
    const uint32_t iterations = 2000000;
    const double begin_us = sk_now_us();
    for (uint32_t i = 0; i < iterations; ++i)
        sk_perf_list_slot(12, 0, &list);
    const double slot_ns = (sk_now_us() - begin_us) * 1000.0 / iterations;

    uint64_t translate_start = 0;
    const double translate_begin_us = sk_now_us();
    for (uint32_t i = 0; i < iterations; ++i)
    {
        sk_perf_translate_begin(&translate_start);
        sk_perf_translate_end(translate_start);
    }
    const double translate_ns = (sk_now_us() - translate_begin_us) * 1000.0 / iterations;

    const double view_begin_us = sk_now_us();
    for (uint32_t i = 0; i < iterations; ++i)
        sk_perf_view_call(SK_PERF_VIEW_SRV, reinterpret_cast<void*>(0x4400));
    const double view_ns = (sk_now_us() - view_begin_us) * 1000.0 / iterations;

    const double indirect_begin_us = sk_now_us();
    uint64_t indirect_start = 0;
    for (uint32_t i = 0; i < iterations; ++i)
    {
        sk_perf_indirect_begin(7, &indirect_start);
        sk_perf_indirect_end(indirect_start);
    }
    const double indirect_ns = (sk_now_us() - indirect_begin_us) * 1000.0 / iterations;

    const double tick_begin_us = sk_now_us();
    for (uint32_t i = 0; i < 10000; ++i)
        sk_perf_frame_tick();
    const double tick_ns = (sk_now_us() - tick_begin_us) * 1000.0 / 10000;

    printf("PF: cost list_slot_ns=%.2f translate_ns=%.2f view_ns=%.2f indirect_ns=%.2f frame_tick_ns=%.2f iterations=%u\n",
        slot_ns, translate_ns, view_ns, indirect_ns, tick_ns, iterations);
    printf("PF: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
