#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "xbox_side/sk_fast_wait.h"

static volatile unsigned long long g_cell;
static volatile LONG g_gate;
static unsigned long long g_hz;
static int g_failures;

extern "C" {
__attribute__((used)) unsigned long long g_landing[7];
__attribute__((used)) unsigned long long g_flags;
}

void sk_xbox_log(const char* message)
{
    (void)message;
}

extern "C" void sk_fence_wait_seen(uint64_t cell_address, uint64_t target)
{
    (void)cell_address;
    (void)target;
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

extern "C" __attribute__((naked)) void sk_call_blob(void* blob, unsigned long long sentinel, unsigned long long tag)
{
    __asm__(
        "push %rdi\n"
        "movabs $0xbbbbbbbbbbbbbbbb, %rax\n"
        "mov %rdx, %r11\n"
        "mov %r8, %r10\n"
        "sub $8, %rsp\n"
        "call *%rcx\n"
        "add $8, %rsp\n"
        "pop %rdi\n"
        "ret\n");
}

static void site_case(const char* name, const volatile unsigned long long* cell, unsigned long long expected, unsigned long long timeout, unsigned long long ext, unsigned long long want, unsigned long long min_us)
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
    check(name, regs && g_landing[2] == want && elapsed >= min_us, g_landing[2], want, elapsed);
}

static unsigned char* page_near(unsigned char* hint)
{
    const uintptr_t target = reinterpret_cast<uintptr_t>(hint);
    for (uintptr_t step = 0x10000; step <= 0x40000000ull; step += 0x10000)
    {
        void* below = VirtualAlloc(reinterpret_cast<void*>(target - step), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (below)
            return static_cast<unsigned char*>(below);
        void* above = VirtualAlloc(reinterpret_cast<void*>(target + step), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (above)
            return static_cast<unsigned char*>(above);
    }
    return nullptr;
}

static const unsigned char k_spin[] = {
    0x48, 0x89, 0xf8,
    0x31, 0xc9,
    0x31, 0xd2,
    0x0f, 0x01, 0xfa,
    0x48, 0x8b, 0x17,
    0x48, 0x39, 0xf2,
    0x73, 0x1c,
    0xb9, 0x02, 0x00, 0x00, 0x00,
    0x31, 0xc0,
    0x0f, 0x01, 0xfb,
    0x48, 0x8b, 0x17,
    0x48, 0x39, 0xf2,
    0x73, 0x0a,
    0xf3, 0x90,
    0xeb, 0xdf,
    0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
    0xc3};

#define SK_SPIN_MONITOR 0x07
#define SK_SPIN_MWAIT 0x19
#define SK_SPIN_BACK 0x1f

struct sk_spin_args
{
    void* code;
    unsigned long long* cell;
    unsigned long long target;
};

extern "C" __attribute__((naked)) DWORD WINAPI sk_spin_thunk(LPVOID)
{
    __asm__(
        "mov %rcx, %r11\n"
        "mov 0x0(%r11), %rax\n"
        "mov 0x8(%r11), %rdi\n"
        "mov 0x10(%r11), %rsi\n"
        "jmp *%rax\n");
}

static int patch_stress(int rounds)
{
    AddVectoredExceptionHandler(1, sk_cpu_illegal_instruction);
    unsigned long long cell = 0;
    sk_spin_args args;
    int ok = 0;
    for (int round = 0; round < rounds; ++round)
    {
        unsigned char* page = page_near(reinterpret_cast<unsigned char*>(&sk_fast_wait_site));
        if (!page)
        {
            printf("stress: no page near the stub\n");
            break;
        }
        memcpy(page, k_spin, sizeof(k_spin));
        FlushInstructionCache(GetCurrentProcess(), page, sizeof(k_spin));
        sk_fast_wait_monitor_site = 0;
        sk_fast_wait_mwait_site = 0;
        cell = 0;
        args.code = page;
        args.cell = &cell;
        args.target = static_cast<unsigned long long>(round % 3 + 1);
        HANDLE thread = CreateThread(nullptr, 0, sk_spin_thunk, &args, 0, nullptr);
        if (!thread)
        {
            printf("stress: CreateThread failed\n");
            VirtualFree(page, 0, MEM_RELEASE);
            break;
        }
        Sleep(static_cast<DWORD>(round % 3));
        const int patched = sk_fast_wait_install(page + SK_SPIN_MONITOR, page + SK_SPIN_MWAIT, reinterpret_cast<unsigned char*>(&sk_fast_wait_site));
        cell = 1000;
        const DWORD wait = WaitForSingleObject(thread, 5000);
        CloseHandle(thread);
        VirtualFree(page, 0, MEM_RELEASE);
        if (patched != SK_FAST_WAIT_PATCHED || wait != WAIT_OBJECT_0)
        {
            printf("stress: round %d patched=%d wait=%lu\n", round, patched, static_cast<unsigned long>(wait));
            break;
        }
        ok = round + 1;
    }
    return ok;
}

static void handler_case(const char* name, unsigned char* page, unsigned long long rdi, unsigned long long want_delta, unsigned long long want_rdx)
{
    CONTEXT context;
    memset(&context, 0, sizeof(context));
    context.ContextFlags = CONTEXT_CONTROL;
    context.Rip = static_cast<DWORD64>(reinterpret_cast<uintptr_t>(page + SK_SPIN_MWAIT));
    context.Rdi = rdi;
    context.Rdx = 0x1234;
    EXCEPTION_RECORD record;
    memset(&record, 0, sizeof(record));
    record.ExceptionCode = EXCEPTION_ILLEGAL_INSTRUCTION;
    record.ExceptionAddress = page + SK_SPIN_MWAIT;
    EXCEPTION_POINTERS info;
    info.ExceptionRecord = &record;
    info.ContextRecord = &context;
    const LONG result = sk_cpu_illegal_instruction(&info);
    const unsigned long long got = static_cast<unsigned long long>(context.Rip - static_cast<DWORD64>(reinterpret_cast<uintptr_t>(page + SK_SPIN_MWAIT)));
    check(name, result == EXCEPTION_CONTINUE_EXECUTION && got == want_delta && context.Rdx == want_rdx, got, want_delta, 0);
}

int main(int argc, char** argv)
{
    if (argc > 1 && strcmp(argv[1], "--stress") == 0)
    {
        const int rounds = argc > 2 ? atoi(argv[2]) : 300;
        const int ok = patch_stress(rounds);
        printf("patch stress: %d/%d rounds\n", ok, rounds);
        return ok == rounds ? 0 : 1;
    }
    measure_hz();
    printf("tsc=%llu MHz cap=%llu ticks\n", g_hz / 1000000, sk_fast_wait_cap);
    sk_fast_wait_cap = g_hz;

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

    sk_fast_wait_cap = 2000000ull;
    g_cell = 0x44;
    t0 = qpc_us();
    got = sk_fast_wait(reinterpret_cast<unsigned long long>(&g_cell), 0x44, g_hz * 10, 0);
    elapsed = qpc_us() - t0;
    check("unarmed-cap", got == 0x44 && elapsed >= 300 && elapsed < 50000, got, 0x44, elapsed);

    sk_fast_wait_cap = g_hz;
    g_cell = 0x1111;
    site_case("site-cap-timeout", &g_cell, 0x1000, g_hz / 10, 2, 0x1111, 400);
    g_cell = 0x2000;
    g_gate = 2;
    thread = CreateThread(nullptr, 0, publisher, nullptr, 0, nullptr);
    g_gate = 1;
    site_case("site-changed", &g_cell, 0x2000, g_hz / 2, 2, 0x2222, 0);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    g_cell = 0x55;
    site_case("site-timeout", &g_cell, 0x55, g_hz / 1000, 2, 0x55, 400);

    unsigned char* page = page_near(reinterpret_cast<unsigned char*>(&sk_fast_wait_site));
    if (!page)
    {
        check("blob", 0, 0, 0, 0);
    }
    else
    {
        sk_fast_wait_blob(page, reinterpret_cast<unsigned long long>(&sk_landing));
        FlushInstructionCache(GetCurrentProcess(), page, SK_FAST_WAIT_SITE_SIZE);
        memset(g_landing, 0, sizeof(g_landing));
        sk_fast_wait_back = 0;
        sk_call_blob(page, 0x1234, 0x5678);
        const int blob_ok = g_landing[0] == 0xbbbbbbbbbbbbbbbbull && g_landing[2] == 0x1234 && g_landing[5] == 0x5678 && g_landing[6] == 0x1234;
        check("blob-jump", blob_ok, g_landing[0], 0xbbbbbbbbbbbbbbbbull, 0);
        VirtualFree(page, 0, MEM_RELEASE);
    }

    page = page_near(reinterpret_cast<unsigned char*>(&sk_fast_wait_site));
    if (!page)
    {
        check("handler-unreadable", 0, 0, 0, 0);
    }
    else
    {
        memcpy(page, k_spin, sizeof(k_spin));
        FlushInstructionCache(GetCurrentProcess(), page, sizeof(k_spin));
        sk_fast_wait_monitor_site = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(page + SK_SPIN_MONITOR));
        sk_fast_wait_mwait_site = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(page + SK_SPIN_MWAIT));
        unsigned long long readable_cell = 0x99;
        handler_case("handler-unreadable-unpatched", page, 0x1000, 3, 0x1234);
        handler_case("handler-readable-unpatched", page, static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&readable_cell)), 6, 0x99ull);
        sk_fast_wait_install(page + SK_SPIN_MONITOR, page + SK_SPIN_MWAIT, reinterpret_cast<unsigned char*>(&sk_fast_wait_site));
        handler_case("handler-unreadable-patched", page, 0x1000, 6, 0x1234);
        handler_case("handler-readable-patched", page, static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&readable_cell)), 6, 0x99ull);
        sk_fast_wait_monitor_site = 0;
        sk_fast_wait_mwait_site = 0;
        VirtualFree(page, 0, MEM_RELEASE);
    }

    printf("fast wait: calls=%llu changed=%llu timeout=%llu\n", sk_fast_wait_calls, sk_fast_wait_changed, sk_fast_wait_timeouts);
    printf("fast_wait_test: %d failure(s)\n", g_failures);
    return g_failures ? 1 : 0;
}
