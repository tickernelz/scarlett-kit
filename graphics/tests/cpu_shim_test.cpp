#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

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

static int sk_child(const char* which)
{
    const HMODULE mod = LoadLibraryA("d3d12_xs.dll");
    if (!mod)
    {
        printf("child: d3d12_xs.dll load failed %lu\n", (unsigned long)GetLastError());
        return 3;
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
    } cases[] = {{"--monitorx", "monitorx"}, {"--mwaitx", "mwaitx"}, {"--inline", "monitorx inline"}};

    int failures = 0;
    for (int i = 0; i < 3; ++i)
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
    printf("cpu_shim_test: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
