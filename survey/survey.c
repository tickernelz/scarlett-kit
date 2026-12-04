#ifndef _WIN32
#define _GNU_SOURCE 1
#endif

#include "survey.h"

#include <windows.h>
#include <stdio.h>
#include <string.h>

#ifndef SK_SURVEY_OWNER
#define SK_SURVEY_OWNER "kit"
#endif

#ifndef EXCEPTION_BREAKPOINT
#define EXCEPTION_BREAKPOINT 0x80000003L
#endif

#ifndef OPEN_ALWAYS
#define OPEN_ALWAYS 4
#endif

#ifndef FILE_END
#define FILE_END 2
#endif

#define SK_SURVEY_SLOTS 2048
#define SK_SURVEY_SEEN_MAX 32
#define SK_SURVEY_LOG_MAX 512
#define SK_SURVEY_LABEL 320
#define SK_SURVEY_LINE 1800
#define SK_SURVEY_FRAMES 16

typedef struct {
    int kind;
    uint64_t rva;
    uint64_t hits;
    uint32_t keyhash;
    char label[SK_SURVEY_LABEL];
} sk_survey_slot;

static struct {
    volatile LONG lock;
    int state;
    HANDLE out;
    int to_stderr;
    int cap;
    int skips;
    int handled;
    int seq;
    int stopped;
    int nslots;
    int nlogs;
    int nseen;
    int dropped_log;
    int dropped_seen;
    int dropped_slots;
    DWORD started;
    DWORD rearmed;
    unsigned long seconds;
    uint64_t base;
    uint64_t span;
    sk_survey_slot slots[SK_SURVEY_SLOTS];
    PVOID veh;
    HANDLE hook_mutex;
    int hook_owner;
} g;

#ifndef _WIN32
#include <dlfcn.h>

extern char __executable_start[];
extern char _etext[];
#endif

static LONG CALLBACK sk_veh(PEXCEPTION_POINTERS p);

static int sk_enter(void)
{
    int tries;
    for (tries = 0; tries < 1000000; ++tries) {
        if (InterlockedCompareExchange(&g.lock, 1, 0) == 0)
            return 1;
        Sleep(0);
    }
    return 0;
}

static void sk_leave(void)
{
    InterlockedExchange(&g.lock, 0);
}

static unsigned long sk_number(const char *name, unsigned long fallback)
{
    char text[24];
    DWORD n = GetEnvironmentVariableA(name, text, sizeof(text));
    unsigned long value = 0;
    DWORD i;
    if (n == 0 || n >= (DWORD)sizeof(text))
        return fallback;
    for (i = 0; i < n; ++i) {
        if (text[i] < '0' || text[i] > '9')
            return fallback;
        value = value * 10 + (unsigned long)(text[i] - '0');
    }
    return value;
}

static void sk_image_range(void)
{
#ifdef _WIN32
    unsigned char *image = (unsigned char *)GetModuleHandleA(NULL);
    uint32_t nt;
    if (!image || image[0] != 'M' || image[1] != 'Z')
        return;
    nt = *(const uint32_t *)(image + 0x3c);
    if (nt < 0x40 || nt > 0x01000000)
        return;
    if (*(const uint32_t *)(image + nt) != 0x00004550)
        return;
    g.base = (uint64_t)(uintptr_t)image;
    g.span = (uint64_t)(*(const uint32_t *)(image + nt + 0x18 + 0x38));
#else
    {
        Dl_info info;
        if (dladdr((const void *)(uintptr_t)&sk_survey_note, &info) && info.dli_fbase) {
            g.base = (uint64_t)(uintptr_t)info.dli_fbase;
            g.span = (uint64_t)(uintptr_t)_etext - (uint64_t)(uintptr_t)__executable_start;
            return;
        }
    }
    g.base = (uint64_t)(uintptr_t)__executable_start;
    g.span = (uint64_t)(uintptr_t)_etext - g.base;
#endif
}

static void sk_trace(const char *what, uint64_t a, uint64_t b)
{
    char text[16];
    char line[200];
    DWORD written = 0;
    int n;
    if (GetEnvironmentVariableA("SK_SURVEY_TRACE", text, sizeof(text)) == 0)
        return;
    n = _snprintf(line, sizeof(line) - 1, "survey trace %s a=0x%llx b=0x%llx\n", what,
        (unsigned long long)a, (unsigned long long)b);
    if (n > 0)
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), line, (DWORD)n, &written, NULL);
}

static void sk_write(const char *line, int length)
{
    DWORD written = 0;
    if (length <= 0)
        return;
    if (g.out != NULL && g.out != INVALID_HANDLE_VALUE) {
        SetFilePointer(g.out, 0, NULL, FILE_END);
        WriteFile(g.out, line, (DWORD)length, &written, NULL);
        return;
    }
    if (g.to_stderr)
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), line, (DWORD)length, &written, NULL);
}

#ifdef _WIN32
static void (WINAPI *g_real_ods)(const char *);

static void WINAPI sk_ods_hook(const char *text)
{
    if (text)
        sk_survey_note(SK_SURVEY_LOG, text, 0, 0);
    if (g_real_ods)
        g_real_ods(text);
}

static void sk_patch_iat(HMODULE module)
{
    unsigned char *base = (unsigned char *)module;
    IMAGE_DOS_HEADER *dos;
    IMAGE_NT_HEADERS *nt;
    IMAGE_IMPORT_DESCRIPTOR *imp;
    DWORD size = 0;
    if (!module)
        return;
    dos = (IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return;
    nt = (IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return;
    size = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].Size;
    if (!size)
        return;
    imp = (IMAGE_IMPORT_DESCRIPTOR *)(base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; imp->Name; ++imp) {
        IMAGE_THUNK_DATA *iat;
        IMAGE_THUNK_DATA *names;
        if (!imp->OriginalFirstThunk || !imp->FirstThunk)
            continue;
        names = (IMAGE_THUNK_DATA *)(base + imp->OriginalFirstThunk);
        iat = (IMAGE_THUNK_DATA *)(base + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++iat) {
            IMAGE_IMPORT_BY_NAME *by_name;
            DWORD old = 0;
            if (names->u1.Ordinal & IMAGE_ORDINAL_FLAG)
                continue;
            by_name = (IMAGE_IMPORT_BY_NAME *)(base + names->u1.AddressOfData);
            if (strcmp((const char *)by_name->Name, "OutputDebugStringA") != 0)
                continue;
            if (iat->u1.Function == (ULONG_PTR)(uintptr_t)&sk_ods_hook)
                continue;
            if (!VirtualProtect(&iat->u1.Function, sizeof(void *), PAGE_READWRITE, &old))
                continue;
            if (!g_real_ods)
                g_real_ods = (void (WINAPI *)(const char *))(uintptr_t)iat->u1.Function;
            iat->u1.Function = (ULONG_PTR)(uintptr_t)&sk_ods_hook;
            VirtualProtect(&iat->u1.Function, sizeof(void *), old, &old);
        }
    }
}

static void sk_hook_logs(void)
{
    static const char *names[] = {"xapu.dll", "d3d12_xs.dll", "xmem.dll", "chad.dll", "xgameruntime.dll",
                                  "GameInput.dll", "XCRDAPI.dll", "xg_xs.dll", "XboxBvhBuilder.dll", "AcpHal.dll"};
    size_t i;
    if (!g.hook_owner)
        return;
    for (i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        sk_patch_iat(GetModuleHandleA(names[i]));
}
#else
static void sk_hook_logs(void)
{
}
#endif

static void sk_start_locked(void)
{
    char line[SK_SURVEY_LINE];
    char path[400];
    char mutex_name[64];
    DWORD pid = GetCurrentProcessId();
    int n;
    g.state = 2;
    if (sk_number("SK_SURVEY", 0) == 0)
        return;
    g.state = 1;
    g.cap = (int)sk_number("SK_SURVEY_MAX", 40);
    g.skips = (int)sk_number("SK_SURVEY_SKIPS", 2);
    g.seconds = sk_number("SK_SURVEY_SECONDS", 600);
    g.started = GetTickCount();
    g.rearmed = g.started;
    sk_image_range();
    if (GetEnvironmentVariableA("SK_SURVEY_OUT", path, sizeof(path)) > 0) {
        g.out = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
        if (g.out == INVALID_HANDLE_VALUE) {
            g.out = NULL;
            g.to_stderr = 1;
        }
    } else {
        g.to_stderr = 1;
    }
    g.veh = AddVectoredExceptionHandler(1, sk_veh);
    _snprintf(mutex_name, sizeof(mutex_name) - 1, "sk-survey-log-hook-owner-%lu", (unsigned long)pid);
    mutex_name[sizeof(mutex_name) - 1] = 0;
    g.hook_mutex = CreateMutexA(NULL, FALSE, mutex_name);
    g.hook_owner = g.hook_mutex != NULL && GetLastError() != ERROR_ALREADY_EXISTS;
    sk_hook_logs();
    n = _snprintf(line, sizeof(line) - 1,
        "survey start owner=" SK_SURVEY_OWNER " pid=%lu base=0x%llx span=0x%llx cap=%d seconds=%lu skips=%d veh=%d out=%s\n",
        (unsigned long)pid, (unsigned long long)g.base, (unsigned long long)g.span, g.cap, g.seconds, g.skips,
        g.veh ? 1 : 0, g.out ? path : "stderr");
    if (n > 0)
        sk_write(line, n);
}

static int sk_ready(void)
{
    int state;
    state = g.state;
    if (state != 0)
        return state == 1;
    if (!sk_enter())
        return 0;
    if (g.state == 0)
        sk_start_locked();
    state = g.state;
    sk_leave();
    return state == 1;
}

static int sk_budget_left(void)
{
    if (g.stopped)
        return 0;
    if (g.handled >= g.cap || (unsigned long)(GetTickCount() - g.started) > g.seconds * 1000UL) {
        char line[160];
        int n;
        g.stopped = 1;
        n = _snprintf(line, sizeof(line) - 1, "survey stop reason=%s handled=%d cap=%d\n",
            g.handled >= g.cap ? "events" : "seconds", g.handled, g.cap);
        if (n > 0)
            sk_write(line, n);
        return 0;
    }
    return 1;
}

static uint32_t sk_hash(const char *text)
{
    uint32_t hash = 2166136261u;
    const char *p = text ? text : "";
    while (*p) {
        const char *start = p;
        int digits = 0;
        while (*p) {
            unsigned char c = (unsigned char)*p;
            int hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
            if (!hex)
                break;
            if (c >= '0' && c <= '9')
                digits = 1;
            ++p;
        }
        if (p > start && digits) {
            hash = (hash ^ '#') * 16777619u;
        } else {
            for (; start < p; ++start)
                hash = (hash ^ (unsigned char)*start) * 16777619u;
        }
        if (*p) {
            hash = (hash ^ (unsigned char)*p) * 16777619u;
            ++p;
        }
    }
    return hash;
}

static sk_survey_slot *sk_slot_locked(int kind, uint64_t rva, const char *label)
{
    int i;
    uint32_t keyhash = kind == SK_SURVEY_LOG ? sk_hash(label) : 0;
    for (i = 0; i < g.nslots; ++i) {
        sk_survey_slot *s = &g.slots[i];
        if (s->kind != kind || s->rva != rva)
            continue;
        if (kind == SK_SURVEY_LOG) {
            if (s->keyhash != keyhash)
                continue;
        } else if ((kind == SK_SURVEY_REFUSE || kind == SK_SURVEY_FASTFAIL) && strcmp(s->label, label ? label : "") != 0) {
            continue;
        }
        return s;
    }
    if (g.nslots >= SK_SURVEY_SLOTS)
        return NULL;
    if (kind == SK_SURVEY_LOG && g.nlogs >= SK_SURVEY_LOG_MAX)
        return NULL;
    if (kind == SK_SURVEY_SEEN && g.nseen >= SK_SURVEY_SEEN_MAX)
        return NULL;
    {
        sk_survey_slot *s = &g.slots[g.nslots++];
        int used = 0;
        s->kind = kind;
        s->rva = rva;
        s->hits = 0;
        s->keyhash = keyhash;
        s->label[0] = 0;
        if (kind == SK_SURVEY_LOG)
            ++g.nlogs;
        else if (kind == SK_SURVEY_SEEN)
            ++g.nseen;
        if (label && (kind == SK_SURVEY_REFUSE || kind == SK_SURVEY_FASTFAIL || kind == SK_SURVEY_LOG)) {
            used = _snprintf(s->label, sizeof(s->label) - 1, "%s", label);
            if (used <= 0)
                s->label[0] = 0;
        }
        return s;
    }
}

static void sk_emit_locked(sk_survey_slot *s, const char *extra)
{
    char line[SK_SURVEY_LINE];
    int n;
    g.seq += 1;
    n = _snprintf(line, sizeof(line) - 1, "survey note kind=%s owner=" SK_SURVEY_OWNER " seq=%d rva=0x%llx hits=%llu",
        s->kind == SK_SURVEY_ASSERT ? "assert" : (s->kind == SK_SURVEY_FASTFAIL ? "failfast" : (s->kind == SK_SURVEY_FAULT ? "fault" : (s->kind == SK_SURVEY_SEEN ? "seen" : (s->kind == SK_SURVEY_LOG ? "log" : "refuse")))),
        g.seq, (unsigned long long)s->rva, (unsigned long long)s->hits);
    if (n <= 0)
        return;
    if (s->kind != SK_SURVEY_ASSERT && s->kind != SK_SURVEY_FAULT && s->kind != SK_SURVEY_SEEN && s->label[0]) {
        int m = _snprintf(line + n, sizeof(line) - 1 - (size_t)n, " label=%s", s->label);
        if (m > 0)
            n += m;
    }
    if (extra && extra[0]) {
        int m = _snprintf(line + n, sizeof(line) - 1 - (size_t)n, " %s", extra);
        if (m > 0)
            n += m;
    }
    {
        int m = _snprintf(line + n, sizeof(line) - 1 - (size_t)n, "\n");
        if (m > 0)
            n += m;
    }
    sk_write(line, n);
}

static void sk_frames(char *text, size_t size)
{
    void *frames[SK_SURVEY_FRAMES];
    USHORT count;
    size_t used = 0;
    int i;
    text[0] = 0;
    count = RtlCaptureStackBackTrace(2, SK_SURVEY_FRAMES, frames, NULL);
    used += (size_t)_snprintf(text, size - 1, "frames=%u stack=", (unsigned)count);
    for (i = 0; i < (int)count && used + 24 < size; ++i) {
        uint64_t at = (uint64_t)(uintptr_t)frames[i];
        int n;
        if (at >= g.base && at < g.base + g.span)
            n = _snprintf(text + used, size - 1 - used, "%s+0x%llx", i ? "," : "", (unsigned long long)(at - g.base));
        else
            n = _snprintf(text + used, size - 1 - used, "%s0x%llx", i ? "," : "", (unsigned long long)at);
        if (n <= 0)
            break;
        used += (size_t)n;
    }
    if (count == 0 && used + 8 < size)
        text[used] = 0;
}

static void sk_registers(char *text, size_t size, PEXCEPTION_POINTERS p)
{
    text[0] = 0;
#ifdef _WIN32
    {
        CONTEXT *c = (CONTEXT *)p->ContextRecord;
        if (!c) {
            _snprintf(text, size - 1, "regs=none");
            return;
        }
        _snprintf(text, size - 1,
            "regs=rax:0x%llx rbx:0x%llx rcx:0x%llx rdx:0x%llx rsi:0x%llx rdi:0x%llx rbp:0x%llx rsp:0x%llx"
            " r8:0x%llx r9:0x%llx r10:0x%llx r11:0x%llx r12:0x%llx r13:0x%llx r14:0x%llx r15:0x%llx eflags:0x%lx",
            (unsigned long long)c->Rax, (unsigned long long)c->Rbx, (unsigned long long)c->Rcx,
            (unsigned long long)c->Rdx, (unsigned long long)c->Rsi, (unsigned long long)c->Rdi,
            (unsigned long long)c->Rbp, (unsigned long long)c->Rsp, (unsigned long long)c->R8,
            (unsigned long long)c->R9, (unsigned long long)c->R10, (unsigned long long)c->R11,
            (unsigned long long)c->R12, (unsigned long long)c->R13, (unsigned long long)c->R14,
            (unsigned long long)c->R15, (unsigned long)c->EFlags);
    }
#else
    (void)p;
    _snprintf(text, size - 1, "regs=none");
#endif
}

static void sk_record_fault(uint64_t site, uint64_t address)
{
    sk_survey_slot *s;
    char extra[SK_SURVEY_LINE];
    char frames[520];
    int n;
    if (!sk_enter())
        return;
    s = sk_slot_locked(SK_SURVEY_FAULT, site - g.base, NULL);
    if (s) {
        s->hits += 1;
        if (s->hits == 1 || (s->hits & (s->hits - 1)) == 0) {
            sk_frames(frames, sizeof(frames));
            n = _snprintf(extra, sizeof(extra) - 1, "site=0x%llx fault=0x%llx %s", (unsigned long long)site,
                (unsigned long long)address, frames);
            if (n <= 0)
                extra[0] = 0;
            sk_emit_locked(s, extra);
        }
    }
    sk_leave();
}

static int sk_record_assert(uint64_t site, PEXCEPTION_POINTERS p)
{
    sk_survey_slot *s;
    char extra[SK_SURVEY_LINE];
    char frames[520];
    char regs[520];
    int n;
    if (!sk_enter())
        return 0;
    if (!sk_budget_left()) {
        sk_leave();
        return 0;
    }
    s = sk_slot_locked(SK_SURVEY_ASSERT, site - g.base, NULL);
    if (!s) {
        if (!g.dropped_slots) {
            char line[128];
            int m;
            g.dropped_slots = 1;
            m = _snprintf(line, sizeof(line) - 1, "survey drop kind=assert reason=slots max=%d\n", SK_SURVEY_SLOTS);
            if (m > 0)
                sk_write(line, m);
        }
        sk_leave();
        return 0;
    }
    s->hits += 1;
    if (s->hits > (uint64_t)g.skips) {
        sk_leave();
        return 0;
    }
    g.handled += 1;
    sk_frames(frames, sizeof(frames));
    sk_registers(regs, sizeof(regs), p);
    n = _snprintf(extra, sizeof(extra) - 1, "site=0x%llx bytes=%02x %s %s",
        (unsigned long long)site, (unsigned)(((const unsigned char *)site)[0]), frames, regs);
    if (n <= 0)
        extra[0] = 0;
    sk_emit_locked(s, extra);
    sk_leave();
    return 1;
}

static LONG CALLBACK sk_veh(PEXCEPTION_POINTERS p)
{
    EXCEPTION_RECORD *r;
    uint64_t site;
    if (!sk_ready())
        return EXCEPTION_CONTINUE_SEARCH;
    r = p->ExceptionRecord;
    sk_trace("code", r ? (uint64_t)r->ExceptionCode : 0, (uint64_t)(r ? (uintptr_t)r->ExceptionAddress : 0));
    if (!r)
        return EXCEPTION_CONTINUE_SEARCH;
    if (r->ExceptionCode != EXCEPTION_BREAKPOINT) {
        uint64_t at = (uint64_t)(uintptr_t)r->ExceptionAddress;
        if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION) {
            if (at >= g.base && at < g.base + g.span)
                sk_record_fault(at, r->NumberParameters > 1 ? (uint64_t)r->ExceptionInformation[1] : 0);
        } else if (r->ExceptionCode != 0xe06d7363u && (r->ExceptionCode & 0xffff0000u) != 0x40010000u
                   && at >= g.base && at < g.base + g.span) {
            sk_survey_note(SK_SURVEY_SEEN, "exception in the image", at - g.base, r->ExceptionCode);
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    site = (uint64_t)(uintptr_t)r->ExceptionAddress;
    sk_trace("site", site, g.base + g.span);
    if (site < g.base || site >= g.base + g.span)
        return EXCEPTION_CONTINUE_SEARCH;
    if ((site & 0xFFFu) != 0 && ((const unsigned char *)site)[0] != 0xCC && ((const unsigned char *)site)[-1] == 0xCC)
        site -= 1;
    if (!sk_record_assert(site, p)) {
        sk_trace("record-refused", site, g.base);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    sk_trace("skipped", site, g.handled);
#ifdef _WIN32
    if (p->ContextRecord)
        ((CONTEXT *)p->ContextRecord)->Rip = site + 1;
#endif
    return EXCEPTION_CONTINUE_EXECUTION;
}

int sk_survey_attach(void)
{
    return sk_ready() ? 1 : 0;
}

int sk_survey_active(void)
{
    return sk_ready() ? 1 : 0;
}

static void sk_drop_locked(int *flag, const char *kind, int max)
{
    char line[128];
    int m;
    if (*flag)
        return;
    *flag = 1;
    m = _snprintf(line, sizeof(line) - 1, "survey drop kind=%s reason=slots max=%d\n", kind, max);
    if (m > 0)
        sk_write(line, m);
}

void sk_survey_note(int kind, const char *label, uint64_t caller_rva, uint64_t value)
{
    sk_survey_slot *s;
    char extra[160];
    int n;
    if (!sk_ready())
        return;
    {
        DWORD now = GetTickCount();
        if ((DWORD)(now - g.rearmed) >= 1000) {
            g.rearmed = now;
            sk_hook_logs();
        }
    }
    if (!sk_enter())
        return;
    s = sk_slot_locked(kind, caller_rva, label);
    if (!s) {
        if (kind == SK_SURVEY_LOG && g.nlogs >= SK_SURVEY_LOG_MAX)
            sk_drop_locked(&g.dropped_log, "log", SK_SURVEY_LOG_MAX);
        else if (kind == SK_SURVEY_SEEN && g.nseen >= SK_SURVEY_SEEN_MAX)
            sk_drop_locked(&g.dropped_seen, "seen", SK_SURVEY_SEEN_MAX);
    } else {
        s->hits += 1;
        if (s->hits == 1 || (s->hits & (s->hits - 1)) == 0) {
            n = _snprintf(extra, sizeof(extra) - 1, "value=0x%llx", (unsigned long long)value);
            if (n <= 0)
                extra[0] = 0;
            sk_emit_locked(s, extra);
        }
    }
    sk_leave();
}
