#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "xbox_side/sk_fast_wait.h"

static volatile unsigned long long g_cell;
static volatile LONG g_gate;
static unsigned long long g_hz;
static int g_failures;

extern "C" {
__attribute__((used)) unsigned long long g_landing[7];
__attribute__((used)) unsigned long long g_flags;
}

static unsigned long long tsc(void)
{
    unsigned lo = 0;
    unsigned hi = 0;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return (static_cast<unsigned long long>(hi) << 32) | lo;
}

static unsigned long long qpc_us(void)
{
    LARGE_INTEGER f;
    LARGE_INTEGER c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return static_cast<unsigned long long>(c.QuadPart) * 1000000ull / static_cast<unsigned long long>(f.QuadPart);
}

static void measure_hz(void)
{
    const unsigned long long t0 = tsc();
    const unsigned long long q0 = qpc_us();
    unsigned long long q1 = q0;
    while (q1 - q0 < 20000)
        q1 = qpc_us();
    g_hz = (tsc() - t0) * 1000000ull / (q1 - q0);
}

static DWORD WINAPI publisher(LPVOID)
{
    while (g_gate == 0)
        SwitchToThread();
    const unsigned long long t0 = tsc();
    while (tsc() - t0 < g_hz / 3000)
    {
    }
    g_cell = 0x2222;
    return 0;
}

static void check(const char* name, int ok, unsigned long long got, unsigned long long want, unsigned long long elapsed)
{
    if (ok)
        printf("%s: PASS (got=0x%llx us=%llu)\n", name, got, elapsed);
    else
        printf("%s: FAIL (got=0x%llx want=0x%llx us=%llu)\n", name, got, want, elapsed);
    if (!ok)
        ++g_failures;
}

extern "C" __attribute__((naked)) void sk_landing(void)
{
    __asm__(
        "mov %rax, g_landing(%rip)\n"
        "mov %rcx, g_landing+8(%rip)\n"
        "mov %rdx, g_landing+16(%rip)\n"
        "mov %r8, g_landing+24(%rip)\n"
        "mov %r9, g_landing+32(%rip)\n"
        "mov %r10, g_landing+40(%rip)\n"
        "mov %r11, g_landing+48(%rip)\n"
        "pushfq\n"
        "popq g_flags(%rip)\n"
        "ret\n");
}

extern "C" __attribute__((naked)) void sk_call_site(const volatile unsigned long long* cell, unsigned long long expected, unsigned long long timeout, unsigned long long ext)
{
    __asm__(
        "push %rbx\n"
        "push %rdi\n"
        "mov %rcx, %rdi\n"
        "mov %r8, %rbx\n"
        "mov %r9, %rcx\n"
        "movabs $0x1010101010101010, %r10\n"
        "movabs $0x1111111111111111, %r11\n"
        "movabs $0xaaaaaaaaaaaaaaaa, %rax\n"
        "sub $8, %rsp\n"
        "cmp %r11, %r11\n"
        "call sk_fast_wait_site\n"
        "add $8, %rsp\n"
        "pop %rdi\n"
        "pop %rbx\n"
        "ret\n");
}

static void site_case(const char* name, const volatile unsigned long long* cell, unsigned long long expected, unsigned long long timeout, unsigned long long ext, unsigned long long want)
{
    sk_fast_wait_back = reinterpret_cast<unsigned long long>(&sk_landing);
    memset(g_landing, 0, sizeof(g_landing));
    g_flags = 0;
    const unsigned long long t0 = qpc_us();
    sk_call_site(cell, expected, timeout, ext);
    const unsigned long long elapsed = qpc_us() - t0;
    const int regs = g_landing[0] == 0xaaaaaaaaaaaaaaaaull && g_landing[1] == ext && g_landing[3] == timeout
        && g_landing[4] == ext && g_landing[5] == 0x1010101010101010ull && g_landing[6] == 0x1111111111111111ull
        && (g_flags & 0x41) == 0x40;
    if (!regs)
        printf("%s: registers rax=0x%llx rcx=0x%llx rdx=0x%llx r8=0x%llx r9=0x%llx r10=0x%llx r11=0x%llx flags=0x%llx\n",
            name, g_landing[0], g_landing[1], g_landing[2], g_landing[3], g_landing[4], g_landing[5], g_landing[6], g_flags);
    check(name, regs && g_landing[2] == want, g_landing[2], want, elapsed);
}

int main(void)
{
    measure_hz();
    printf("tsc=%llu MHz cap=%llu ticks\n", g_hz / 1000000, sk_fast_wait_cap);

    g_cell = 0x1111;
    unsigned long long t0 = qpc_us();
    unsigned long long got = sk_fast_wait(reinterpret_cast<unsigned long long>(&g_cell), 0x1000, g_hz / 10, 2);
    unsigned long long elapsed = qpc_us() - t0;
    check("changed-before", got == 0x1111 && elapsed < 200, got, 0x1111, elapsed);

    g_cell = 0x2000;
    g_gate = 1;
    HANDLE thread = CreateThread(nullptr, 0, publisher, nullptr, 0, nullptr);
    t0 = qpc_us();
    got = sk_fast_wait(reinterpret_cast<unsigned long long>(&g_cell), 0x2000, g_hz / 2, 2);
    elapsed = qpc_us() - t0;
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    check("changed-after", got == 0x2222 && elapsed >= 100 && elapsed < 20000, got, 0x2222, elapsed);

    g_cell = 0x33;
    t0 = qpc_us();
    got = sk_fast_wait(reinterpret_cast<unsigned long long>(&g_cell), 0x33, g_hz / 1000, 2);
    elapsed = qpc_us() - t0;
    check("timeout", got == 0x33 && elapsed >= 400 && elapsed < 20000, got, 0x33, elapsed);

    g_cell = 0x44;
    t0 = qpc_us();
    got = sk_fast_wait(reinterpret_cast<unsigned long long>(&g_cell), 0x44, g_hz * 10, 0);
    elapsed = qpc_us() - t0;
    check("unarmed-cap", got == 0x44 && elapsed < 50000, got, 0x44, elapsed);

    g_cell = 0x1111;
    site_case("site-changed-before", &g_cell, 0x1000, g_hz / 10, 2, 0x1111);
    g_cell = 0x2000;
    g_gate = 2;
    thread = CreateThread(nullptr, 0, publisher, nullptr, 0, nullptr);
    g_gate = 1;
    site_case("site-changed", &g_cell, 0x2000, g_hz / 2, 2, 0x2222);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    g_cell = 0x55;
    site_case("site-timeout", &g_cell, 0x55, g_hz / 1000, 2, 0x55);

    printf("fast wait: calls=%llu changed=%llu timeout=%llu\n", sk_fast_wait_calls, sk_fast_wait_changed, sk_fast_wait_timeouts);
    printf("fast_wait_test: %d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
