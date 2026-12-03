#include "sk_fast_wait.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <tlhelp32.h>

extern void sk_xbox_log(const char* message);
extern "C" void sk_fence_wait_seen(uint64_t cell_address, uint64_t target);

#ifdef __cplusplus
extern "C" {
#endif

volatile unsigned long long sk_fast_wait_calls;
volatile unsigned long long sk_fast_wait_changed;
volatile unsigned long long sk_fast_wait_timeouts;
unsigned long long sk_fast_wait_cap = 2000000ull;
unsigned long long sk_fast_wait_back;
unsigned long long sk_fast_wait_monitor_site;
unsigned long long sk_fast_wait_mwait_site;
volatile LONG sk_cpu_clzero_emulated;
volatile LONG sk_cpu_monitorx_emulated;
volatile LONG sk_cpu_mwaitx_emulated;
volatile LONG sk_fast_wait_suspend_failed;
volatile LONG sk_fast_wait_suspended_threads;

#ifdef SK_FAST_WAIT_NOOP
unsigned long long sk_fast_wait(unsigned long long address, unsigned long long expected, unsigned long long timeout_ticks, unsigned long long extensions)
{
    (void)expected;
    (void)timeout_ticks;
    (void)extensions;
    return *reinterpret_cast<volatile const unsigned long long*>(static_cast<uintptr_t>(address));
}
#else
__attribute__((naked, used)) unsigned long long sk_fast_wait(unsigned long long address, unsigned long long expected, unsigned long long timeout_ticks, unsigned long long extensions)
{
    __asm__(
        "lock incq sk_fast_wait_calls(%rip)\n"
        "mov %rcx, %r10\n"
        "mov %rdx, %r11\n"
        "mov sk_fast_wait_cap(%rip), %rax\n"
        "cmp %rax, %r8\n"
        "cmova %rax, %r8\n"
        "test $2, %r9\n"
        "jnz 1f\n"
        "mov %rax, %r8\n"
        "1:\n"
        "test %r8, %r8\n"
        "jnz 2f\n"
        "mov %rax, %r8\n"
        "2:\n"
        "rdtsc\n"
        "shl $32, %rdx\n"
        "or %rdx, %rax\n"
        "add %r8, %rax\n"
        "mov %rax, %r8\n"
        "3:\n"
        "mov (%r10), %rax\n"
        "cmp %r11, %rax\n"
        "jne 5f\n"
        "pause\n"
        "rdtsc\n"
        "shl $32, %rdx\n"
        "or %rdx, %rax\n"
        "cmp %r8, %rax\n"
        "jb 3b\n"
        "lock incq sk_fast_wait_timeouts(%rip)\n"
        "jmp 6f\n"
        "5:\n"
        "lock incq sk_fast_wait_changed(%rip)\n"
        "6:\n"
        "mov (%r10), %rax\n"
        "ret\n");
}
#endif

__attribute__((naked, used)) void sk_fast_wait_site(void)
{
    __asm__(
        "push %rax\n"
        "push %rcx\n"
        "push %r8\n"
        "push %r9\n"
        "push %r10\n"
        "push %r11\n"
        "pushfq\n"
        "mov %ecx, %r11d\n"
        "mov %rdi, %r10\n"
        "mov (%r10), %rdx\n"
        "mov %r10, %rcx\n"
        "mov %ebx, %r8d\n"
        "mov %r11d, %r9d\n"
        "sub $0x28, %rsp\n"
        "lea sk_fast_wait(%rip), %rax\n"
        "call *%rax\n"
        "add $0x28, %rsp\n"
        "popfq\n"
        "pop %r11\n"
        "pop %r10\n"
        "pop %r9\n"
        "pop %r8\n"
        "pop %rcx\n"
        "pop %rax\n"
        "mov (%rdi), %rdx\n"
        "jmp *sk_fast_wait_back(%rip)\n");
}

static const unsigned char k_monitor[SK_FAST_WAIT_EXPECT] = {0x0f, 0x01, 0xfa, 0x48, 0x8b, 0x17};
static const unsigned char k_mwait[SK_FAST_WAIT_EXPECT] = {0x0f, 0x01, 0xfb, 0x48, 0x8b, 0x17};

int sk_fast_wait_signature(const unsigned char* bytes, int mwait)
{
    const unsigned char* want = mwait ? k_mwait : k_monitor;
    for (int i = 0; i < SK_FAST_WAIT_EXPECT; ++i)
        if (bytes[i] != want[i])
            return 0;
    return 1;
}

int sk_fast_wait_blob(unsigned char* out, unsigned long long target)
{
    out[0] = 0xff;
    out[1] = 0x25;
    out[2] = 0x00;
    out[3] = 0x00;
    out[4] = 0x00;
    out[5] = 0x00;
    for (int i = 0; i < 8; ++i)
        out[6 + i] = static_cast<unsigned char>(target >> (8 * i));
    return SK_FAST_WAIT_SITE_SIZE;
}

static bool sk_fast_wait_write(unsigned char* site, const unsigned char* bytes, size_t size)
{
    DWORD old = 0;
    if (!VirtualProtect(site, size, PAGE_EXECUTE_READWRITE, &old))
        return false;
    memcpy(site, bytes, size);
    FlushInstructionCache(GetCurrentProcess(), site, size);
    DWORD restored = 0;
    VirtualProtect(site, size, old, &restored);
    return true;
}

int sk_fast_wait_patch_sites(unsigned char* monitor, unsigned char* mwait, unsigned char* entry)
{
    if (!monitor || !mwait || !entry)
        return SK_FAST_WAIT_NO_SITE;
    if (!sk_fast_wait_signature(monitor, 0) || !sk_fast_wait_signature(mwait, 1))
        return SK_FAST_WAIT_NO_SITE;
    const long long distance = static_cast<long long>(reinterpret_cast<intptr_t>(entry) - reinterpret_cast<intptr_t>(mwait + 5));
    if (distance > 0x7ffffff0ll || distance < -0x7ffffff0ll)
        return SK_FAST_WAIT_NO_PAGE;
    sk_fast_wait_monitor_site = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(monitor));
    sk_fast_wait_mwait_site = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(mwait));
    sk_fast_wait_back = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(mwait + 6));
    unsigned char jump[SK_FAST_WAIT_EXPECT] = {0xe9, 0, 0, 0, 0, 0x90};
    const unsigned long value = static_cast<unsigned long>(static_cast<int>(distance));
    jump[1] = static_cast<unsigned char>(value & 0xff);
    jump[2] = static_cast<unsigned char>((value >> 8) & 0xff);
    jump[3] = static_cast<unsigned char>((value >> 16) & 0xff);
    jump[4] = static_cast<unsigned char>((value >> 24) & 0xff);
    const unsigned char nop[3] = {0x90, 0x90, 0x90};
    if (!sk_fast_wait_write(monitor, nop, sizeof(nop)))
        return SK_FAST_WAIT_NO_WRITE;
    if (!sk_fast_wait_write(mwait, jump, sizeof(jump)))
        return SK_FAST_WAIT_NO_WRITE;
    return SK_FAST_WAIT_PATCHED;
}

int sk_fast_wait_install(unsigned char* monitor, unsigned char* mwait, unsigned char* entry)
{
    if (!monitor || !mwait || !entry)
        return SK_FAST_WAIT_NO_SITE;
    if (!sk_fast_wait_signature(monitor, 0) || !sk_fast_wait_signature(mwait, 1))
        return SK_FAST_WAIT_NO_SITE;
    const long long distance = static_cast<long long>(reinterpret_cast<intptr_t>(entry) - reinterpret_cast<intptr_t>(mwait + 5));
    if (distance > 0x7ffffff0ll || distance < -0x7ffffff0ll)
        return SK_FAST_WAIT_NO_PAGE;
#ifndef SK_FAST_WAIT_LATE_PUBLISH
    sk_fast_wait_monitor_site = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(monitor));
    sk_fast_wait_mwait_site = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(mwait));
    sk_fast_wait_back = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(mwait + 6));
#endif
    HANDLE threads[512];
    const int count = sk_fast_wait_suspend(threads, monitor, mwait);
    sk_fast_wait_suspended_threads = count;
    if (sk_fast_wait_suspend_failed)
    {
        sk_fast_wait_resume(threads, count);
        return SK_FAST_WAIT_NO_SUSPEND;
    }
#ifdef SK_FAST_WAIT_LATE_PUBLISH
    sk_fast_wait_monitor_site = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(monitor));
    sk_fast_wait_mwait_site = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(mwait));
    sk_fast_wait_back = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(mwait + 6));
#endif
    const int rc = sk_fast_wait_patch_sites(monitor, mwait, entry);
    sk_fast_wait_resume(threads, count);
    return rc;
}

int sk_fast_wait_suspend(HANDLE* threads, unsigned char* monitor, unsigned char* mwait)
{
    int count = 0;
    int failed = 0;
    const DWORD self = GetCurrentThreadId();
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap != INVALID_HANDLE_VALUE)
    {
        THREADENTRY32 entry;
        entry.dwSize = sizeof(entry);
        if (Thread32First(snap, &entry))
        {
            do
            {
                if (entry.th32OwnerProcessID != GetCurrentProcessId() || entry.th32ThreadID == self)
                    continue;
                HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT, FALSE, entry.th32ThreadID);
                if (!thread)
                {
                    ++failed;
                    continue;
                }
                if (SuspendThread(thread) == static_cast<DWORD>(-1))
                {
                    CloseHandle(thread);
                    ++failed;
                    continue;
                }
#ifndef SK_FAST_WAIT_NO_CTXFIX
                CONTEXT context;
                memset(&context, 0, sizeof(context));
                context.ContextFlags = CONTEXT_CONTROL;
                if (GetThreadContext(thread, &context))
                {
                    const uintptr_t rip = static_cast<uintptr_t>(context.Rip);
                    const uintptr_t low = reinterpret_cast<uintptr_t>(mwait);
                    const uintptr_t high_monitor = reinterpret_cast<uintptr_t>(monitor);
                    if (mwait && rip >= low && rip < low + 6)
                    {
                        context.Rip = static_cast<DWORD64>(low);
                        SetThreadContext(thread, &context);
                    }
                    else if (monitor && rip >= high_monitor && rip < high_monitor + 3)
                    {
                        context.Rip = static_cast<DWORD64>(high_monitor + 3);
                        SetThreadContext(thread, &context);
                    }
                }
#else
                (void)monitor;
                (void)mwait;
#endif
                if (count < 512)
                    threads[count++] = thread;
                else
                {
                    ResumeThread(thread);
                    CloseHandle(thread);
                }
            } while (Thread32Next(snap, &entry));
        }
        CloseHandle(snap);
    }
    sk_fast_wait_suspend_failed = failed;
    return count;
}

void sk_fast_wait_resume(HANDLE* threads, int count)
{
    for (int i = 0; i < count; ++i)
    {
        ResumeThread(threads[i]);
        CloseHandle(threads[i]);
    }
}

static DWORDLONG sk_cpu_image_rva(const void* address)
{
    if (!address)
        return 0;
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(address, &info, sizeof(info)) != sizeof(info) || info.State != MEM_COMMIT || info.Type != MEM_IMAGE)
        return 0;
    return reinterpret_cast<DWORDLONG>(address) - reinterpret_cast<DWORDLONG>(info.AllocationBase);
}

static bool sk_cpu_peek_u64(unsigned long long address, unsigned long long* value);

static int sk_cpu_caller_chain(const CONTEXT* context, DWORDLONG* rvas, int max)
{
    if (!context)
        return 0;
    CONTEXT frame = *context;
    int n = 0;
    while (n < max)
    {
        DWORD64 image_base = 0;
        const PRUNTIME_FUNCTION entry = RtlLookupFunctionEntry(frame.Rip, &image_base, nullptr);
        if (!entry)
            break;
        PVOID handler_data = nullptr;
        DWORD64 establisher_frame = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, frame.Rip, entry, &frame, &handler_data, &establisher_frame, nullptr);
        if (!frame.Rip)
            break;
        rvas[n++] = sk_cpu_image_rva(reinterpret_cast<const void*>(static_cast<uintptr_t>(frame.Rip)));
    }
    return n;
}

static DWORDLONG sk_cpu_caller_rva(const CONTEXT* context)
{
    DWORDLONG rva = 0;
    sk_cpu_caller_chain(context, &rva, 1);
    return rva;
}

static void sk_cpu_report_fence_wait(const CONTEXT* context, LONG spins)
{
    static volatile LONG64 last_ms;
    static volatile LONG last_spins;
    const LONG64 now = static_cast<LONG64>(GetTickCount64());
    const LONG64 last = InterlockedCompareExchange64(&last_ms, 0, 0);
    if (last && now - last < 1000)
        return;
    if (InterlockedCompareExchange64(&last_ms, now, last) != last)
        return;
    const LONG spun = spins - InterlockedExchange(&last_spins, spins);
    const unsigned long long target = static_cast<unsigned long long>(context->Rax);
    unsigned long long cell = 0;
    char cell_text[32] = "unreadable";
    if (sk_cpu_peek_u64(target, &cell))
        _snprintf_s(cell_text, sizeof(cell_text), _TRUNCATE, "0x%llx", cell);
    DWORDLONG chain[4] = {};
    sk_cpu_caller_chain(context, chain, 4);
    char line[320];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: monitorx wait target=0x%llx cell=%s rsi=0x%llx spins=%ld rva=0x%llx callers 0x%llx<-0x%llx<-0x%llx<-0x%llx",
        target, cell_text, static_cast<unsigned long long>(context->Rsi), spun, sk_cpu_image_rva(reinterpret_cast<const void*>(static_cast<uintptr_t>(context->Rip))),
        chain[0], chain[1], chain[2], chain[3]);
    if (n > 0)
        sk_xbox_log(line);
}

static bool sk_cpu_peek_u64(unsigned long long address, unsigned long long* value)
{
    MEMORY_BASIC_INFORMATION info;
    if (!address || VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(address)), &info, sizeof(info)) != sizeof(info))
        return false;
    if (info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return false;
    if (address + sizeof(unsigned long long) > reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize)
        return false;
    (*value) = *reinterpret_cast<volatile const unsigned long long*>(static_cast<uintptr_t>(address));
    return true;
}

static bool sk_cpu_should_log(LONG seen)
{
    if (seen <= 3)
        return true;
    for (LONG mark = 10; mark <= 1000000; mark *= 10)
        if (seen == mark)
            return true;
    return false;
}

#define SK_CPU_CLZERO_LINE 0x40ull
#define SK_CPU_CLZERO_BATCH_CAP (16ull << 20)

volatile LONG sk_cpu_clzero_batched;
volatile LONG sk_cpu_illegal_rejected;
volatile LONG sk_cpu_clzero_unmapped;

struct sk_cpu_clzero_batch
{
    unsigned long long final_rax;
    unsigned long long bound;
    unsigned long long zero_begin;
    unsigned long long zero_end;
};

static unsigned long long sk_cpu_register(const CONTEXT* context, int index)
{
    switch (index)
    {
    case 0: return context->Rax;
    case 1: return context->Rcx;
    case 2: return context->Rdx;
    case 3: return context->Rbx;
    case 4: return context->Rsp;
    case 5: return context->Rbp;
    case 6: return context->Rsi;
    case 7: return context->Rdi;
    case 8: return context->R8;
    case 9: return context->R9;
    case 10: return context->R10;
    case 11: return context->R11;
    case 12: return context->R12;
    case 13: return context->R13;
    case 14: return context->R14;
    case 15: return context->R15;
    default: return 0;
    }
}

static bool sk_cpu_peek_bytes(unsigned long long address, unsigned char* out, size_t size)
{
    MEMORY_BASIC_INFORMATION info;
    if (!address || VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(address)), &info, sizeof(info)) != sizeof(info))
        return false;
    if (info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return false;
    const DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    if (!(info.Protect & readable))
        return false;
    if (address + size < address || address + size > reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize)
        return false;
    memcpy(out, reinterpret_cast<const void*>(static_cast<uintptr_t>(address)), size);
    return true;
}

static void sk_cpu_zero_range(unsigned long long begin, unsigned long long end)
{
    unsigned long long at = begin;
    while (at < end)
    {
        MEMORY_BASIC_INFORMATION info;
        if (VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(at)), &info, sizeof(info)) != sizeof(info))
            return;
        const unsigned long long base = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(info.BaseAddress));
        const unsigned long long limit = base + info.RegionSize;
        if (limit <= at)
            return;
        const unsigned long long span_end = limit < end ? limit : end;
        if (info.State == MEM_COMMIT
            && (info.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))
            && !(info.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
            memset(reinterpret_cast<void*>(static_cast<uintptr_t>(at)), 0, static_cast<size_t>(span_end - at));
        else
        {
            const LONG bad = InterlockedIncrement(&sk_cpu_clzero_unmapped);
            if (bad <= 3)
            {
                char line[224];
                const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: clzero at unmapped address 0x%llx skipped (not committed writable), count=%ld", at, bad);
                if (n > 0)
                    sk_xbox_log(line);
            }
        }
        at = span_end;
    }
}

static bool sk_cpu_parity_even(unsigned char value)
{
    value ^= static_cast<unsigned char>(value >> 4);
    value ^= static_cast<unsigned char>(value >> 2);
    value ^= static_cast<unsigned char>(value >> 1);
    return (value & 1) == 0;
}

static bool sk_cpu_clzero_loop(const unsigned char* ip, const CONTEXT* context, sk_cpu_clzero_batch* batch)
{
    unsigned char code[12];
    if (!sk_cpu_peek_bytes(static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(ip)), code, sizeof(code)))
        return false;
    if (code[0] != 0x0f || code[1] != 0x01 || code[2] != 0xfc)
        return false;
    if (code[3] != 0x48 || code[4] != 0x83 || code[5] != 0xc0 || code[6] != SK_CPU_CLZERO_LINE)
        return false;
    if ((code[7] & 0xf9) != 0x48 || code[8] != 0x39 || (code[9] & 0xc7) != 0xc0)
        return false;
    if (code[10] != 0x72 || static_cast<signed char>(code[11]) != -12)
        return false;
    const int reg = ((code[7] & 0x04) ? 8 : 0) | ((code[9] >> 3) & 7);
    const unsigned long long start = static_cast<unsigned long long>(context->Rax);
    const unsigned long long bound = sk_cpu_register(context, reg);
    if (!start || !bound || bound <= start || bound - start > SK_CPU_CLZERO_BATCH_CAP)
        return false;
    const unsigned long long count = (bound - start + SK_CPU_CLZERO_LINE - 1) / SK_CPU_CLZERO_LINE;
    const unsigned long long final_rax = start + count * SK_CPU_CLZERO_LINE;
    batch->final_rax = final_rax;
    batch->bound = bound;
    batch->zero_begin = start & ~(SK_CPU_CLZERO_LINE - 1);
    batch->zero_end = ((final_rax - SK_CPU_CLZERO_LINE) & ~(SK_CPU_CLZERO_LINE - 1)) + SK_CPU_CLZERO_LINE;
    return true;
}

LONG CALLBACK sk_cpu_illegal_instruction(EXCEPTION_POINTERS* info)
{
    if (!info || !info->ExceptionRecord || !info->ContextRecord)
        return EXCEPTION_CONTINUE_SEARCH;
    if (info->ExceptionRecord->ExceptionCode != EXCEPTION_ILLEGAL_INSTRUCTION)
        return EXCEPTION_CONTINUE_SEARCH;
    const unsigned char* ip = reinterpret_cast<const unsigned char*>(static_cast<uintptr_t>(info->ContextRecord->Rip));
    if (!ip)
        return EXCEPTION_CONTINUE_SEARCH;
#ifndef SK_FAST_WAIT_LEGACY
    const unsigned long long at = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(ip));
    if (sk_fast_wait_mwait_site && at == sk_fast_wait_mwait_site)
    {
        unsigned long long cell = 0;
        const bool readable = sk_cpu_peek_u64(static_cast<unsigned long long>(info->ContextRecord->Rdi), &cell);
        const LONG seen = InterlockedIncrement(&sk_cpu_mwaitx_emulated);
        if (sk_cpu_should_log(seen))
        {
            char line[320];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: mwaitx emulated hint=0x%llx ecx=0x%llx ebx=0x%llx rva=0x%llx [caller rva 0x%llx] count=%ld",
                static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rax)),
                static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rcx)),
                static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rbx)),
                sk_cpu_image_rva(ip), sk_cpu_caller_rva(info->ContextRecord), seen);
            if (n > 0)
                sk_xbox_log(line);
        }
        if (!readable)
        {
            if (ip[0] == 0x0f && ip[1] == 0x01 && ip[2] == 0xfb)
                info->ContextRecord->Rip += 3;
            else
                info->ContextRecord->Rip = sk_fast_wait_mwait_site + 6;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        info->ContextRecord->Rdx = cell;
        info->ContextRecord->Rip = sk_fast_wait_mwait_site + 6;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (sk_fast_wait_monitor_site && at == sk_fast_wait_monitor_site)
    {
        const LONG seen = InterlockedIncrement(&sk_cpu_monitorx_emulated);
        if (sk_cpu_should_log(seen))
        {
            unsigned long long cell = 0;
            char cell_text[32] = "unreadable";
            if (sk_cpu_peek_u64(static_cast<unsigned long long>(info->ContextRecord->Rax), &cell))
                _snprintf_s(cell_text, sizeof(cell_text), _TRUNCATE, "0x%llx", cell);
            char line[320];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: monitorx emulated target=0x%llx cell=%s rva=0x%llx [caller rva 0x%llx] count=%ld",
                static_cast<unsigned long long>(info->ContextRecord->Rax), cell_text, sk_cpu_image_rva(ip), sk_cpu_caller_rva(info->ContextRecord), seen);
            if (n > 0)
                sk_xbox_log(line);
        }
        info->ContextRecord->Rip += 3;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
#endif
    if (ip[0] != 0x0f || ip[1] != 0x01)
        return EXCEPTION_CONTINUE_SEARCH;
    if (ip[2] == 0xfa || ip[2] == 0xfb)
    {
        const bool is_mwaitx = ip[2] == 0xfb;
        const LONG seen = InterlockedIncrement(is_mwaitx ? &sk_cpu_mwaitx_emulated : &sk_cpu_monitorx_emulated);
        if (!is_mwaitx)
        {
            sk_fence_wait_seen(static_cast<uint64_t>(info->ContextRecord->Rax), static_cast<uint64_t>(info->ContextRecord->Rsi));
            sk_cpu_report_fence_wait(info->ContextRecord, seen);
        }
        if (sk_cpu_should_log(seen))
        {
            char line[288];
            int n;
            if (is_mwaitx)
                n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: mwaitx emulated hint=0x%llx ecx=0x%llx ebx=0x%llx rva=0x%llx [caller rva 0x%llx] count=%ld",
                    static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rax)),
                    static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rcx)),
                    static_cast<unsigned long long>(static_cast<unsigned long>(info->ContextRecord->Rbx)),
                    sk_cpu_image_rva(ip), sk_cpu_caller_rva(info->ContextRecord), seen);
            else
            {
                unsigned long long cell = 0;
                char cell_text[32] = "unreadable";
                if (sk_cpu_peek_u64(static_cast<unsigned long long>(info->ContextRecord->Rax), &cell))
                    _snprintf_s(cell_text, sizeof(cell_text), _TRUNCATE, "0x%llx", cell);
                n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: monitorx emulated target=0x%llx cell=%s rva=0x%llx [caller rva 0x%llx] count=%ld",
                    static_cast<unsigned long long>(info->ContextRecord->Rax), cell_text, sk_cpu_image_rva(ip), sk_cpu_caller_rva(info->ContextRecord), seen);
            }
            if (n > 0)
                sk_xbox_log(line);
        }
        info->ContextRecord->Rip += 3;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (ip[2] != 0xfc)
    {
        const LONG rejected = InterlockedIncrement(&sk_cpu_illegal_rejected);
        if (sk_cpu_should_log(rejected))
        {
            char line[224];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: illegal instruction not emulated bytes=%02x%02x%02x rva=0x%llx [caller rva 0x%llx] count=%ld",
                ip[0], ip[1], ip[2], sk_cpu_image_rva(ip), sk_cpu_caller_rva(info->ContextRecord), rejected);
            if (n > 0)
                sk_xbox_log(line);
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const unsigned long long target = static_cast<unsigned long long>(info->ContextRecord->Rax);
    sk_cpu_clzero_batch batch;
    const bool looped = sk_cpu_clzero_loop(ip, info->ContextRecord, &batch);
    if (looped)
    {
        const unsigned long long delta = batch.final_rax - batch.bound;
        unsigned long long flags = static_cast<unsigned long long>(info->ContextRecord->EFlags) & ~0x8d5ull;
        if (delta == 0)
            flags |= 0x40;
        if (delta >> 63)
            flags |= 0x80;
        if (((batch.final_rax ^ batch.bound) & (batch.final_rax ^ delta)) >> 63)
            flags |= 0x800;
        if (sk_cpu_parity_even(static_cast<unsigned char>(delta)))
            flags |= 0x4;
        if (((batch.final_rax ^ batch.bound ^ delta) >> 4) & 1)
            flags |= 0x10;
        info->ContextRecord->EFlags = static_cast<DWORD>(flags);
        info->ContextRecord->Rip = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(ip)) + 12;
        info->ContextRecord->Rax = batch.final_rax;
        sk_cpu_zero_range(batch.zero_begin, batch.zero_end);
        InterlockedIncrement(&sk_cpu_clzero_batched);
    }
    else
    {
        info->ContextRecord->Rip += 3;
        const unsigned long long line_begin = target & ~(SK_CPU_CLZERO_LINE - 1);
        sk_cpu_zero_range(line_begin, line_begin + SK_CPU_CLZERO_LINE);
    }
    const LONG seen = InterlockedIncrement(&sk_cpu_clzero_emulated);
    if (sk_cpu_should_log(seen))
    {
        char line[224];
        int n;
        if (looped)
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: clzero loop batched (zeroed 0x%llx bytes at 0x%llx-0x%llx, rax=0x%llx->0x%llx, count=%ld)",
                batch.zero_end - batch.zero_begin, batch.zero_begin, batch.zero_end, target, batch.final_rax, seen);
        else
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "cpu shim: clzero emulated (zeroed 64 bytes at 0x%llx, count=%ld)", target & ~(SK_CPU_CLZERO_LINE - 1), seen);
        if (n > 0)
            sk_xbox_log(line);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

#ifdef __cplusplus
}
#endif
