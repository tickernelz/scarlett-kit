#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

static const unsigned char sk_clzero_loop_code[] = {
    0x0f, 0x01, 0xfc,
    0x48, 0x83, 0xc0, 0x40,
    0x4c, 0x39, 0xd0,
    0x72, 0xf4,
    0xc3};

static const unsigned char sk_clzero_lines_code[] = {
    0x0f, 0x01, 0xfc,
    0x48, 0x83, 0xc0, 0x40,
    0x66, 0x90,
    0x4c, 0x39, 0xd0,
    0x72, 0xf2,
    0xc3};

static const unsigned char sk_clzero_loop_flags_code[] = {
    0x0f, 0x01, 0xfc,
    0x48, 0x83, 0xc0, 0x40,
    0x4c, 0x39, 0xd0,
    0x72, 0xf4,
    0x9c, 0x58, 0xc3};

static const unsigned char sk_clzero_lines_flags_code[] = {
    0x0f, 0x01, 0xfc,
    0x48, 0x83, 0xc0, 0x40,
    0x66, 0x90,
    0x4c, 0x39, 0xd0,
    0x72, 0xf2,
    0x9c, 0x58, 0xc3};

static const unsigned char sk_clzero_rexb_code[] = {
    0x0f, 0x01, 0xfc,
    0x48, 0x83, 0xc0, 0x40,
    0x4d, 0x39, 0xd0,
    0x72, 0xf4,
    0xc3};

struct sk_clzero_run
{
    void* code;
    unsigned char* buffer;
    unsigned long long start;
    unsigned long long bound;
};

extern "C" __attribute__((naked)) void sk_clzero_thunk(void* code, unsigned long long start, unsigned long long bound)
{
    __asm__(
        "mov %rcx, %r11\n"
        "mov %rdx, %rax\n"
        "mov %r8, %r10\n"
        "sub $0x28, %rsp\n"
        "call *%r11\n"
        "add $0x28, %rsp\n"
        "ret\n");
}

static const unsigned char sk_monitorx[] = {0x0f, 0x01, 0xfa, 0xc3};
static const unsigned char sk_mwaitx[] = {0x0f, 0x01, 0xfb, 0xc3};

static void sk_execute(const unsigned char* bytes, size_t size)
{
    void* page = VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!page)
    {
        printf("VirtualAlloc failed %lu\n", (unsigned long)GetLastError());
        ExitProcess(2);
    }
    memcpy(page, bytes, size);
    FlushInstructionCache(GetCurrentProcess(), page, size);
    typedef void (*sk_fn)(void);
    sk_fn fn = reinterpret_cast<sk_fn>(page);
    fn();
    VirtualFree(page, 0, MEM_RELEASE);
}

extern "C" __attribute__((noinline)) void sk_inline_monitorx(void)
{
    __asm__ __volatile__(".byte 0x0f,0x01,0xfa");
}

static unsigned long long qpc_us(void)
{
    LARGE_INTEGER f;
    LARGE_INTEGER c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return static_cast<unsigned long long>(c.QuadPart) * 1000000ull / static_cast<unsigned long long>(f.QuadPart);
}

extern "C" __attribute__((naked)) unsigned long long sk_clzero_flags_thunk(void* code, unsigned long long start, unsigned long long bound)
{
    __asm__(
        "mov %rcx, %r11\n"
        "mov %rdx, %rax\n"
        "mov %r8, %r10\n"
        "stc\n"
        "sub $0x28, %rsp\n"
        "call *%r11\n"
        "add $0x28, %rsp\n"
        "ret\n");
}

extern "C" __attribute__((naked)) void sk_clzero_rexb_thunk(void* code, unsigned long long start, unsigned long long bound)
{
    __asm__(
        "mov %rcx, %r11\n"
        "mov %rdx, %rax\n"
        "mov %r8, %r10\n"
        "movabs $0xffffffffffffffff, %r8\n"
        "sub $0x28, %rsp\n"
        "call *%r11\n"
        "add $0x28, %rsp\n"
        "ret\n");
}

static unsigned char* sk_clzero_page(void)
{
    return static_cast<unsigned char*>(VirtualAlloc(nullptr, 0x200000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
}

static unsigned char* sk_clzero_code(const unsigned char* bytes, size_t size)
{
    unsigned char* page = static_cast<unsigned char*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    if (!page)
        return nullptr;
    memcpy(page, bytes, size);
    FlushInstructionCache(GetCurrentProcess(), page, size);
    return page;
}

static void sk_clzero_reference(unsigned char* buffer, unsigned long long start, unsigned long long bound)
{
    unsigned long long at = start;
    do
    {
        memset(buffer + (at & ~0x3full), 0, 64);
        at += 0x40;
    } while (at < bound);
}

static int sk_clzero_failures;

static void sk_clzero_check(const char* name, int ok)
{
    printf("clzero %s: %s\n", name, ok ? "PASS" : "FAIL");
    if (!ok)
        ++sk_clzero_failures;
}

static int sk_clzero_case(const char* name, unsigned long long start, unsigned long long bound)
{
    unsigned char* loop_page = sk_clzero_code(sk_clzero_loop_code, sizeof(sk_clzero_loop_code));
    unsigned char* line_page = sk_clzero_code(sk_clzero_lines_code, sizeof(sk_clzero_lines_code));
    unsigned char* loop_buf = sk_clzero_page();
    unsigned char* line_buf = sk_clzero_page();
    unsigned char* want_buf = sk_clzero_page();
    if (!loop_page || !line_page || !loop_buf || !line_buf || !want_buf)
    {
        printf("clzero %s: allocation failed\n", name);
        ++sk_clzero_failures;
        return 0;
    }
    memset(loop_buf, 0xaa, 0x200000);
    memset(line_buf, 0xaa, 0x200000);
    memset(want_buf, 0xaa, 0x200000);
    sk_clzero_reference(want_buf, start, bound);
    const unsigned long long loop_t0 = qpc_us();
    sk_clzero_thunk(loop_page, reinterpret_cast<unsigned long long>(loop_buf) + start, reinterpret_cast<unsigned long long>(loop_buf) + bound);
    const unsigned long long loop_us = qpc_us() - loop_t0;
    sk_clzero_thunk(line_page, reinterpret_cast<unsigned long long>(line_buf) + start, reinterpret_cast<unsigned long long>(line_buf) + bound);
    const int same_want = memcmp(loop_buf, want_buf, 0x200000) == 0;
    const int same_lines = memcmp(loop_buf, line_buf, 0x200000) == 0;
    if (!same_want || !same_lines)
    {
        unsigned long long first = 0x200000;
        for (unsigned long long i = 0; i < 0x200000; ++i)
            if (loop_buf[i] != want_buf[i] || loop_buf[i] != line_buf[i])
            {
                first = i;
                break;
            }
        printf("clzero %s: first difference at +0x%llx loop=0x%02x want=0x%02x lines=0x%02x\n",
            name, first, loop_buf[first], want_buf[first], line_buf[first]);
    }
    sk_clzero_check(name, same_want && same_lines);
    printf("clzero %s: batched %llu us\n", name, loop_us);
    VirtualFree(loop_page, 0, MEM_RELEASE);
    VirtualFree(line_page, 0, MEM_RELEASE);
    VirtualFree(loop_buf, 0, MEM_RELEASE);
    VirtualFree(line_buf, 0, MEM_RELEASE);
    VirtualFree(want_buf, 0, MEM_RELEASE);
    return 1;
}

static void sk_clzero_crossing(void)
{
    unsigned char* loop_page = sk_clzero_code(sk_clzero_loop_code, sizeof(sk_clzero_loop_code));
    unsigned char* line_page = sk_clzero_code(sk_clzero_lines_code, sizeof(sk_clzero_lines_code));
    unsigned char* buffer = sk_clzero_page();
    unsigned char* lines = sk_clzero_page();
    if (!loop_page || !line_page || !buffer || !lines)
    {
        printf("clzero crossing: allocation failed\n");
        ++sk_clzero_failures;
        return;
    }
    const unsigned long long start = 0xffec0ull;
    const unsigned long long bound = 0x100400ull;
    memset(buffer, 0xaa, 0x200000);
    memset(lines, 0xaa, 0x200000);
    DWORD old = 0;
    VirtualProtect(buffer + 0x100000, 0x100000, PAGE_READONLY, &old);
    VirtualProtect(lines + 0x100000, 0x100000, PAGE_READONLY, &old);
    sk_clzero_thunk(loop_page, reinterpret_cast<unsigned long long>(buffer) + start, reinterpret_cast<unsigned long long>(buffer) + bound);
    sk_clzero_thunk(line_page, reinterpret_cast<unsigned long long>(lines) + start, reinterpret_cast<unsigned long long>(lines) + bound);
    int before_zero = 1;
    for (unsigned long long i = (start & ~0x3full); i < 0x100000; ++i)
        if (buffer[i] != 0 || lines[i] != 0)
            before_zero = 0;
    int after_kept = 1;
    for (unsigned long long i = 0x100000; i < 0x100400; ++i)
        if (buffer[i] != 0xaa || lines[i] != 0xaa)
            after_kept = 0;
    sk_clzero_check("crossing writable part zeroed", before_zero);
    sk_clzero_check("crossing read-only part kept", after_kept);
    sk_clzero_check("crossing bytes equal", memcmp(buffer, lines, 0x100400) == 0);
    VirtualFree(loop_page, 0, MEM_RELEASE);
    VirtualFree(line_page, 0, MEM_RELEASE);
    VirtualFree(buffer, 0, MEM_RELEASE);
    VirtualFree(lines, 0, MEM_RELEASE);
}

static void sk_clzero_timing(void)
{
    unsigned char* loop_page = sk_clzero_code(sk_clzero_loop_code, sizeof(sk_clzero_loop_code));
    unsigned char* line_page = sk_clzero_code(sk_clzero_lines_code, sizeof(sk_clzero_lines_code));
    unsigned char* loop_buf = sk_clzero_page();
    unsigned char* line_buf = sk_clzero_page();
    if (!loop_page || !line_page || !loop_buf || !line_buf)
    {
        printf("clzero timing: allocation failed\n");
        ++sk_clzero_failures;
        return;
    }
    const unsigned long long start = 0x100;
    const unsigned long long bound = 0x40100;
    memset(loop_buf, 0xaa, 0x200000);
    memset(line_buf, 0xaa, 0x200000);
    unsigned long long t0 = qpc_us();
    sk_clzero_thunk(loop_page, reinterpret_cast<unsigned long long>(loop_buf) + start, reinterpret_cast<unsigned long long>(loop_buf) + bound);
    const unsigned long long batch_us = qpc_us() - t0;
    t0 = qpc_us();
    sk_clzero_thunk(line_page, reinterpret_cast<unsigned long long>(line_buf) + start, reinterpret_cast<unsigned long long>(line_buf) + bound);
    const unsigned long long line_us = qpc_us() - t0;
    printf("clzero timing: 0x40000 bytes batched %llu us, per line %llu us, ratio %llu\n", batch_us, line_us, batch_us ? line_us / batch_us : 0);
    sk_clzero_check("timing bytes equal", memcmp(loop_buf, line_buf, 0x200000) == 0);
    sk_clzero_check("timing batch path used", batch_us * 8 <= line_us);
    VirtualFree(loop_page, 0, MEM_RELEASE);
    VirtualFree(line_page, 0, MEM_RELEASE);
    VirtualFree(loop_buf, 0, MEM_RELEASE);
    VirtualFree(line_buf, 0, MEM_RELEASE);
}

static void sk_clzero_flags(void)
{
    unsigned char* loop_page = sk_clzero_code(sk_clzero_loop_flags_code, sizeof(sk_clzero_loop_flags_code));
    unsigned char* line_page = sk_clzero_code(sk_clzero_lines_flags_code, sizeof(sk_clzero_lines_flags_code));
    unsigned char* loop_buf = sk_clzero_page();
    unsigned char* line_buf = sk_clzero_page();
    if (!loop_page || !line_page || !loop_buf || !line_buf)
    {
        printf("clzero flags: allocation failed\n");
        ++sk_clzero_failures;
        return;
    }
    static const unsigned long long ranges[][2] = {{0x100, 0x400}, {0x108, 0x388}, {0x140, 0x1c0}, {0x100, 0x430}};
    for (int i = 0; i < 4; ++i)
    {
        const unsigned long long start = ranges[i][0];
        const unsigned long long bound = ranges[i][1];
        memset(loop_buf, 0xaa, 0x200000);
        memset(line_buf, 0xaa, 0x200000);
        const unsigned long long batch = sk_clzero_flags_thunk(loop_page, reinterpret_cast<unsigned long long>(loop_buf) + start, reinterpret_cast<unsigned long long>(loop_buf) + bound) & 0x8d5ull;
        const unsigned long long lines = sk_clzero_flags_thunk(line_page, reinterpret_cast<unsigned long long>(line_buf) + start, reinterpret_cast<unsigned long long>(line_buf) + bound) & 0x8d5ull;
        char name[64];
        snprintf(name, sizeof(name), "flags 0x%llx-0x%llx", start, bound);
        if (batch != lines)
            printf("clzero %s: batched flags 0x%llx, per line 0x%llx\n", name, batch, lines);
        sk_clzero_check(name, batch == lines && memcmp(loop_buf, line_buf, 0x200000) == 0);
    }
    VirtualFree(loop_page, 0, MEM_RELEASE);
    VirtualFree(line_page, 0, MEM_RELEASE);
    VirtualFree(loop_buf, 0, MEM_RELEASE);
    VirtualFree(line_buf, 0, MEM_RELEASE);
}

static void sk_clzero_rexb(void)
{
    unsigned char* page = sk_clzero_code(sk_clzero_rexb_code, sizeof(sk_clzero_rexb_code));
    unsigned char* buffer = sk_clzero_page();
    if (!page || !buffer)
    {
        printf("clzero rexb: allocation failed\n");
        ++sk_clzero_failures;
        return;
    }
    memset(buffer, 0xaa, 0x200000);
    sk_clzero_rexb_thunk(page, reinterpret_cast<unsigned long long>(buffer) + 0x100, reinterpret_cast<unsigned long long>(buffer) + 0x101000);
    unsigned long long zeroed = 0;
    unsigned long long first = 0x200000;
    for (unsigned long long i = 0; i < 0x200000; ++i)
        if (buffer[i] == 0)
        {
            ++zeroed;
            if (first == 0x200000)
                first = i;
        }
    if (zeroed != 64 || first != 0x100)
        printf("clzero rexb: zeroed %llu bytes from 0x%llx, wanted 64 from 0x100\n", zeroed, first);
    sk_clzero_check("rex.b fallback one line", zeroed == 64 && first == 0x100);
    VirtualFree(page, 0, MEM_RELEASE);
    VirtualFree(buffer, 0, MEM_RELEASE);
}

static int sk_clzero_suite(void)
{
    sk_clzero_failures = 0;
    sk_clzero_case("aligned", 0x100, 0x400);
    sk_clzero_case("unaligned", 0x108, 0x388);
    sk_clzero_case("one line", 0x200, 0x200);
    sk_clzero_case("short", 0x140, 0x1c0);
    sk_clzero_crossing();
    sk_clzero_flags();
    sk_clzero_rexb();
    sk_clzero_timing();
    printf("clzero suite: %d failure(s)\n", sk_clzero_failures);
    return sk_clzero_failures;
}

static int sk_child(const char* which)
{
    if (strcmp(which, "--clzero-noshim") == 0)
        SetEnvironmentVariableA("SK_CPU_SHIM", "0");
    const HMODULE mod = LoadLibraryA("d3d12_xs.dll");
    if (!mod)
    {
        printf("child: d3d12_xs.dll load failed %lu\n", (unsigned long)GetLastError());
        return 3;
    }
    if (strcmp(which, "--clzero") == 0)
        return sk_clzero_suite();
    if (strcmp(which, "--clzero-noshim") == 0)
    {
        sk_execute(sk_clzero_loop_code, sizeof(sk_clzero_loop_code));
        printf("child: clzero-noshim returned\n");
        return 0;
    }
    if (strcmp(which, "--monitorx") == 0)
        sk_execute(sk_monitorx, sizeof(sk_monitorx));
    else if (strcmp(which, "--inline") == 0)
        sk_inline_monitorx();
    else
        sk_execute(sk_mwaitx, sizeof(sk_mwaitx));
    FreeLibrary(mod);
    printf("child: %s returned\n", which + 2);
    return 0;
}

static unsigned long sk_run_child(const char* self, const char* which)
{
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "\"%s\" %s", self, which);
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));
    if (!CreateProcessA(nullptr, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
    {
        printf("CreateProcess failed %lu\n", (unsigned long)GetLastError());
        return 0xfffffffful;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (unsigned long)code;
}

static void sk_child_environment(void)
{
    char overrides[512] = {};
    const DWORD have = GetEnvironmentVariableA("WINEDLLOVERRIDES", overrides, sizeof(overrides));
    char combined[640] = {};
    if (have > 0 && have < sizeof(overrides))
        snprintf(combined, sizeof(combined), "%s;winedbg.exe=d", overrides);
    else
        snprintf(combined, sizeof(combined), "winedbg.exe=d");
    SetEnvironmentVariableA("WINEDLLOVERRIDES", combined);
}

int main(int argc, char** argv)
{
    if (argc > 1)
        return sk_child(argv[1]);
    sk_child_environment();

    char self[MAX_PATH];
    if (!GetModuleFileNameA(nullptr, self, sizeof(self)))
        return 2;

    static const struct
    {
        const char* flag;
        const char* name;
    } cases[] = {{"--monitorx", "monitorx"}, {"--mwaitx", "mwaitx"}, {"--inline", "monitorx inline"}, {"--clzero", "clzero loop"}};

    int failures = 0;
    for (int i = 0; i < 4; ++i)
    {
        const unsigned long code = sk_run_child(self, cases[i].flag);
        if (code == 0)
            printf("%s: exit=0 (emulated) PASS\n", cases[i].name);
        else
        {
            printf("%s: exit=0x%08lx (not emulated) FAIL\n", cases[i].name, code);
            ++failures;
        }
    }
    const unsigned long noshim = sk_run_child(self, "--clzero-noshim");
    if (noshim == 0xc000001d)
        printf("clzero negative control: exit=0x%08lx (unhandled without the shim) PASS\n", noshim);
    else
    {
        printf("clzero negative control: exit=0 (the shim was not disabled) FAIL\n");
        ++failures;
    }
    printf("cpu_shim_test: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
