#define _GNU_SOURCE 1

#include "windows.h"
#include "shim.h"

#include <dirent.h>
#include <execinfo.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <ucontext.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define SK_MAX_REGIONS 16384
#define SK_MAX_EXPORTS 128
#define SK_HEAP_PREFIX 16

typedef struct sk_region {
    uintptr_t base;
    size_t size;
    DWORD state;
    DWORD protect;
    DWORD alloc_protect;
    uintptr_t alloc_base;
    int placeholder;
    int used;
} sk_region;

static sk_region g_regions[SK_MAX_REGIONS];
static size_t g_region_count;

typedef struct sk_handle {
    int kind;
    int fd;
    pthread_t thread;
    int signaled;
    int manual;
    pthread_mutex_t lock;
    pthread_cond_t cond;
    int ready;
} sk_handle;

typedef struct sk_block {
    size_t size;
} sk_block;

static sk_alloc_stats g_alloc;
static pthread_mutex_t g_alloc_lock = PTHREAD_MUTEX_INITIALIZER;

static void sk_host_fail(const char *what)
{
    fprintf(stderr, "shim: %s failed: %s\n", what, strerror(errno));
    abort();
}

static void sk_region_insert(uintptr_t base, size_t size, DWORD state, DWORD protect, DWORD alloc_protect, uintptr_t alloc_base, int placeholder)
{
    if (g_region_count == SK_MAX_REGIONS)
        sk_host_fail("region table full");
    sk_region *r = &g_regions[g_region_count++];
    r->base = base;
    r->size = size;
    r->state = state;
    r->protect = protect;
    r->alloc_protect = alloc_protect;
    r->alloc_base = alloc_base;
    r->placeholder = placeholder;
    r->used = 1;
}

static void sk_region_remove(sk_region *r)
{
    r[0] = g_regions[g_region_count - 1];
    g_region_count--;
}

static sk_region *sk_region_at(uintptr_t addr)
{
    for (size_t i = 0; i < g_region_count; i++) {
        sk_region *r = &g_regions[i];
        if (addr >= r->base && addr < r->base + r->size)
            return r;
    }
    return NULL;
}

static sk_region *sk_region_exact(uintptr_t base)
{
    for (size_t i = 0; i < g_region_count; i++) {
        sk_region *r = &g_regions[i];
        if (r->base == base)
            return r;
    }
    return NULL;
}

static int sk_protect_to_posix(DWORD protect)
{
    switch (protect & 0xFF) {
    case PAGE_NOACCESS: return PROT_NONE;
    case PAGE_READONLY: return PROT_READ;
    case PAGE_READWRITE: return PROT_READ | PROT_WRITE;
    case PAGE_WRITECOPY: return PROT_READ | PROT_WRITE;
    case PAGE_EXECUTE: return PROT_READ | PROT_EXEC;
    case PAGE_EXECUTE_READ: return PROT_READ | PROT_EXEC;
    case PAGE_EXECUTE_READWRITE: return PROT_READ | PROT_WRITE | PROT_EXEC;
    default: return PROT_READ | PROT_WRITE;
    }
}

void InitializeConditionVariable(CONDITION_VARIABLE *cv)
{
    pthread_cond_init(&cv->cond, NULL);
    cv->ready = 1;
}

BOOL SleepConditionVariableCS(CONDITION_VARIABLE *cv, CRITICAL_SECTION *cs, DWORD milliseconds)
{
    if (!cv->ready)
        InitializeConditionVariable(cv);
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    if (milliseconds != INFINITE) {
        deadline.tv_sec += (time_t)(milliseconds / 1000);
        deadline.tv_nsec += (long)(milliseconds % 1000) * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec++;
            deadline.tv_nsec -= 1000000000L;
        }
    }
    int rc = milliseconds == INFINITE
        ? pthread_cond_wait(&cv->cond, &cs->mutex)
        : pthread_cond_timedwait(&cv->cond, &cs->mutex, &deadline);
    if (rc == ETIMEDOUT) {
        SetLastError(ERROR_TIMEOUT_VALUE);
        return FALSE;
    }
    return TRUE;
}

void WakeConditionVariable(CONDITION_VARIABLE *cv)
{
    if (cv->ready)
        pthread_cond_signal(&cv->cond);
}

void WakeAllConditionVariable(CONDITION_VARIABLE *cv)
{
    if (cv->ready)
        pthread_cond_broadcast(&cv->cond);
}

BOOL InitOnceExecuteOnce(INIT_ONCE *once, PINIT_ONCE_FN callback, void *parameter, void **context)
{
    pthread_mutex_lock(&once->mutex);
    if (!once->done) {
        once->done = callback(once, parameter, context) ? 1 : 0;
    }
    pthread_mutex_unlock(&once->mutex);
    return once->done ? TRUE : FALSE;
}

void InitializeSRWLock(SRWLOCK *lock)
{
    pthread_mutex_init(&lock->mutex, NULL);
    lock->ready = 1;
}

void AcquireSRWLockExclusive(SRWLOCK *lock)
{
    if (!lock->ready)
        InitializeSRWLock(lock);
    pthread_mutex_lock(&lock->mutex);
}

void ReleaseSRWLockExclusive(SRWLOCK *lock)
{
    pthread_mutex_unlock(&lock->mutex);
}

void AcquireSRWLockShared(SRWLOCK *lock)
{
    AcquireSRWLockExclusive(lock);
}

void ReleaseSRWLockShared(SRWLOCK *lock)
{
    ReleaseSRWLockExclusive(lock);
}

int IsEqualGUID(REFGUID a, REFGUID b)
{
    return a && b && memcmp(a, b, sizeof(GUID)) == 0;
}

typedef struct sk_named_export {
    const char *name;
    void *address;
} sk_named_export;

static sk_named_export g_exports[SK_MAX_EXPORTS];
static size_t g_export_count;

void sk_host_register_export(const char *name, void *address)
{
    if (g_export_count == SK_MAX_EXPORTS)
        sk_host_fail("export table full");
    g_exports[g_export_count].name = name;
    g_exports[g_export_count].address = address;
    g_export_count++;
}

void *sk_host_lookup_export(const char *name)
{
    for (size_t i = 0; i < g_export_count; i++)
        if (strcmp(g_exports[i].name, name) == 0)
            return g_exports[i].address;
    return NULL;
}

HMODULE LoadLibraryA(const char *name)
{
    (void)name;
    return (HMODULE)2;
}

int lstrcmpA(const char *a, const char *b)
{
    return strcmp(a ? a : "", b ? b : "");
}

int lstrcmpiA(const char *a, const char *b)
{
    return strcasecmp(a ? a : "", b ? b : "");
}

HMODULE LoadLibraryW(const WCHAR *name)
{
    (void)name;
    return (HMODULE)2;
}

HMODULE GetModuleHandleA(const char *name)
{
    (void)name;
    return (HMODULE)1;
}

HMODULE GetModuleHandleW(const WCHAR *name)
{
    (void)name;
    return (HMODULE)1;
}

BOOL GetModuleHandleExA(DWORD flags, const char *name, HMODULE *module)
{
    (void)flags;
    (void)name;
    if (!module) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    module[0] = (HMODULE)1;
    return TRUE;
}

DWORD GetModuleBaseNameA(HANDLE process, HMODULE module, char *name, DWORD size)
{
    const char *base = "host";
    size_t len = strlen(base);
    (void)process;
    (void)module;
    if (!name || !size)
        return 0;
    size_t copied = len < size - 1 ? len : size - 1;
    memcpy(name, base, copied);
    name[copied] = 0;
    return (DWORD)copied;
}

void *GetProcAddress(HMODULE module, const char *name)
{
    void *found = sk_host_lookup_export(name);
    (void)module;
    if (found)
        return found;
    if (strcmp(name, "VirtualAlloc2") == 0)
        return (void *)(uintptr_t)VirtualAlloc2;
    if (strcmp(name, "VirtualAlloc") == 0)
        return (void *)(uintptr_t)VirtualAlloc;
    if (strcmp(name, "VirtualFree") == 0)
        return (void *)(uintptr_t)VirtualFree;
    if (strcmp(name, "VirtualQuery") == 0)
        return (void *)(uintptr_t)VirtualQuery;
    return NULL;
}

#include "shim_process.inc"
#include "shim_memory.inc"
#include "shim_io.inc"
