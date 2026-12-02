
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
static int ft_test_qpc(LARGE_INTEGER* out)
{
    return QueryPerformanceCounterReal(out);
}
#else
using LONG = long;
using LONG64 = long long;
using DWORD = unsigned long;
union LARGE_INTEGER
{
    long long QuadPart;
};
#endif

static std::atomic<long long> ft_test_seq{0};
static long long ft_test_step = 100000;
static std::atomic<long long> ft_test_real_qpc{0};

static long long ft_test_next_ticks(void)
{
    return ft_test_seq.fetch_add(1) * ft_test_step;
}

#ifdef _WIN32
static int ft_test_query_counter(LARGE_INTEGER* out)
{
    if (ft_test_real_qpc.load(std::memory_order_relaxed))
        return QueryPerformanceCounter(out);
    out->QuadPart = ft_test_next_ticks();
    return 1;
}
static int ft_test_query_frequency(LARGE_INTEGER* out)
{
    if (ft_test_real_qpc.load(std::memory_order_relaxed))
        return QueryPerformanceFrequency(out);
    out->QuadPart = 10000000;
    return 1;
}
static DWORD ft_test_getenv(const char*, char*, DWORD)
{
    return 0;
}
#define QueryPerformanceCounter ft_test_query_counter
#define QueryPerformanceFrequency ft_test_query_frequency
#define GetEnvironmentVariableA ft_test_getenv
#define YieldProcessor()
#else
static LONG InterlockedCompareExchange(volatile LONG* destination, LONG exchange, LONG comparand)
{
    return __sync_val_compare_and_swap(destination, comparand, exchange);
}
static LONG InterlockedExchange(volatile LONG* destination, LONG value)
{
    return __sync_lock_test_and_set(destination, value);
}
static LONG64 InterlockedIncrement64(volatile LONG64* value)
{
    return __sync_add_and_fetch(value, 1);
}
static LONG64 InterlockedCompareExchange64(volatile LONG64* destination, LONG64 exchange, LONG64 comparand)
{
    return __sync_val_compare_and_swap(destination, comparand, exchange);
}
static int QueryPerformanceCounter(LARGE_INTEGER* out)
{
    out->QuadPart = ft_test_next_ticks();
    return 1;
}
static int QueryPerformanceFrequency(LARGE_INTEGER* out)
{
    out->QuadPart = 10000000;
    return 1;
}
static DWORD GetEnvironmentVariableA(const char*, char*, DWORD)
{
    return 0;
}
#define _TRUNCATE (-1)
#define _snprintf_s(buf, size, count, ...) snprintf(buf, size, __VA_ARGS__)
#define YieldProcessor()
#endif

static std::mutex ft_test_lines_mutex;
static std::vector<std::string> ft_test_lines;
static std::atomic<long long> ft_test_pso{0};
static std::atomic<long> ft_test_bad{0};
static long long ft_test_interval = 1000;

static void sk_ft_emit(const char* body);
static uint64_t sk_ft_pso_now(void);

#include "xbox_side/sk_frametime.inc"

static double ft_test_field(const char* line, const char* key)
{
    const char* p = strstr(line, key);
    if (!p)
        return NAN;
    p += strlen(key);
    if (*p != '=')
        return NAN;
    return strtod(p + 1, nullptr);
}

static long long ft_test_hist_sum(const char* line)
{
    const char* h = strstr(line, " h=");
    if (!h)
        return -1;
    long long sum = 0;
    const char* p = h + 3;
    while (*p && *p != ' ')
    {
        char* end = nullptr;
        const long index = strtol(p, &end, 10);
        (void)index;
        if (*end != ':')
            break;
        const long count = strtol(end + 1, &end, 10);
        sum += count;
        p = end;
        if (*p == ',')
            ++p;
    }
    return sum;
}

static void sk_ft_emit(const char* body)
{
    std::lock_guard<std::mutex> guard(ft_test_lines_mutex);
    ft_test_lines.push_back(body);
    const double win = ft_test_field(body, "win_ms");
    const double t = ft_test_field(body, "t_ms");
    const double ft_max = ft_test_field(body, "ft_max_ms");
    const double ft_n = ft_test_field(body, "ft_n");
    const double present_calls = ft_test_field(body, "present_calls");
    const double present_ok = ft_test_field(body, "present_ok");
    bool bad = false;
    if (!std::isfinite(win) || win < 0 || win >= ft_test_interval * 2)
        bad = true;
    if (!std::isfinite(t) || t < 0)
        bad = true;
    if (!std::isfinite(ft_max) || ft_max > ft_test_interval)
        bad = true;
    if (ft_n < 0 || present_ok > present_calls)
        bad = true;
    if (ft_test_hist_sum(body) != (long long)ft_n)
        bad = true;
    if (bad)
    {
        ft_test_bad.fetch_add(1);
        if (ft_test_bad.load() <= 3)
            printf("bad line: %s\n", body);
    }
}

static uint64_t sk_ft_pso_now(void)
{
    return (uint64_t)ft_test_pso.fetch_add(1);
}

static void sk_ft_test_submit(int is_present, int ok)
{
#ifdef SK_FT_HOOK_TAKES_TICKS
    const uint64_t ticks = (uint64_t)ft_test_next_ticks();
    std::this_thread::sleep_for(std::chrono::microseconds(30));
    sk_ft_hook(is_present, ok, ticks);
#else
    sk_ft_hook(is_present, ok);
#endif
}

static void ft_test_wait_for_windows(size_t want)
{
    for (int i = 0; i < 4000; ++i)
    {
        std::lock_guard<std::mutex> guard(ft_test_lines_mutex);
        if (ft_test_lines.size() >= want)
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

int main(int argc, char** argv)
{
    const bool real_qpc = argc > 1 && strcmp(argv[1], "--real-qpc") == 0;
    if (real_qpc)
#ifndef _WIN32
    {
        printf("real-qpc mode needs the Windows build\n");
        return 2;
    }
#else
        ft_test_real_qpc.store(1);
#endif
    sk_ft_on();

    for (int i = 0; i < 205; ++i)
        sk_ft_test_submit(1, 1);
    ft_test_wait_for_windows(2);
    {
        std::lock_guard<std::mutex> guard(ft_test_lines_mutex);
        if (ft_test_lines.size() != 2)
        {
            printf("deterministic: expected 2 windows, got %zu\n", ft_test_lines.size());
            return 1;
        }
        const std::string& first = ft_test_lines[0];
        const double win = ft_test_field(first.c_str(), "win_ms");
        const double ok = ft_test_field(first.c_str(), "present_ok");
        const double ft_n = ft_test_field(first.c_str(), "ft_n");
        if (win < 990.0 || win > 1010.0 || ok != ft_n + 1.0 || ft_n != 100.0)
        {
            printf("deterministic: win_ms=%.3f present_ok=%.0f ft_n=%.0f\n", win, ok, ft_n);
            return 1;
        }
        printf("deterministic: win_ms=%.3f present_ok=%.0f ft_n=%.0f ok\n", win, ok, ft_n);
    }

    const int threads = 4;
    std::atomic<long long> calls{0};
    std::atomic<bool> stop{false};
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t)
    {
        pool.emplace_back([&]
        {
            long long local = 0;
            bool present = t % 2 == 0;
            while (!stop.load(std::memory_order_relaxed))
            {
                sk_ft_test_submit(present ? 1 : 0, present ? 1 : 0);
                present = !present;
                ++local;
            }
            calls.fetch_add(local);
        });
    }
    const auto t0 = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    stop.store(true);
    for (auto& th : pool)
        th.join();
    const auto t1 = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(t1 - t0).count();
    const long long total = calls.load();
    ft_test_wait_for_windows(0);
    {
        std::lock_guard<std::mutex> guard(ft_test_lines_mutex);
        printf("contended: threads=%d secs=%.2f calls=%lld ns_per_call_per_thread=%.1f lines=%zu bad=%ld\n",
            threads, seconds, total, seconds * 1e9 * threads / (double)total, ft_test_lines.size(),
            (long)ft_test_bad.load());
    }
    if (ft_test_bad.load() != 0)
    {
        printf("FAIL: %ld frametime line(s) carry a wrapped or non-monotonic tick\n", (long)ft_test_bad.load());
        return 1;
    }

    if (real_qpc)
    {
        const int n = 2000000;
        const auto q0 = std::chrono::steady_clock::now();
        for (int i = 0; i < n; ++i)
            sk_ft_test_submit(0, 0);
        const auto q1 = std::chrono::steady_clock::now();
        printf("hook cost: %d calls in %.3f s = %.1f ns/call (single thread, real QPC)\n",
            n, std::chrono::duration<double>(q1 - q0).count(),
            std::chrono::duration<double>(q1 - q0).count() * 1e9 / n);
    }
    printf("PASS lines=%zu bad=0\n", ft_test_lines.size());
    return 0;
}
