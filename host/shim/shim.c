#include "windows.h"
#include "shim.h"

#include <errno.h>
#include <fcntl.h>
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

HANDLE GetCurrentProcess(void) { return (HANDLE)1; }

HANDLE GetProcessHeap(void) { return (HANDLE)1; }

HANDLE HeapCreate(DWORD flags, SIZE_T initial, SIZE_T maximum)
{
    (void)flags; (void)initial; (void)maximum;
    return (HANDLE)1;
}

BOOL HeapDestroy(HANDLE heap)
{
    (void)heap;
    return TRUE;
}

static void sk_alloc_add(int allocating, size_t bytes)
{
    pthread_mutex_lock(&g_alloc_lock);
    if (allocating) {
        g_alloc.allocs++;
        g_alloc.live_blocks++;
        g_alloc.live_bytes += bytes;
        g_alloc.total_bytes += bytes;
        if (g_alloc.live_blocks > g_alloc.peak_live_blocks)
            g_alloc.peak_live_blocks = g_alloc.live_blocks;
        if (g_alloc.live_bytes > g_alloc.peak_bytes)
            g_alloc.peak_bytes = g_alloc.live_bytes;
    } else {
        g_alloc.frees++;
        if (g_alloc.live_blocks)
            g_alloc.live_blocks--;
        if (g_alloc.live_bytes >= bytes)
            g_alloc.live_bytes -= bytes;
    }
    pthread_mutex_unlock(&g_alloc_lock);
}

void *HeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes)
{
    (void)heap;
    sk_block *block = NULL;
    if (posix_memalign((void **)&block, 16, SK_HEAP_PREFIX + bytes) != 0)
        return NULL;
    block->size = bytes;
    if (flags & HEAP_ZERO_MEMORY)
        memset((char *)block + SK_HEAP_PREFIX, 0, bytes);
    sk_alloc_add(1, bytes);
    return (char *)block + SK_HEAP_PREFIX;
}

BOOL HeapFree(HANDLE heap, DWORD flags, void *address)
{
    (void)heap; (void)flags;
    if (!address) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    sk_block *block = (sk_block *)((char *)address - SK_HEAP_PREFIX);
    sk_alloc_add(0, block->size);
    free(block);
    return TRUE;
}

void *HeapReAlloc(HANDLE heap, DWORD flags, void *address, SIZE_T bytes)
{
    (void)heap;
    if (!address)
        return HeapAlloc(heap, flags, bytes);
    sk_block *block = (sk_block *)((char *)address - SK_HEAP_PREFIX);
    size_t old = block->size;
    sk_block *next = NULL;
    if (posix_memalign((void **)&next, 16, SK_HEAP_PREFIX + bytes) != 0)
        return NULL;
    memcpy((char *)next + SK_HEAP_PREFIX, (char *)block + SK_HEAP_PREFIX, old < bytes ? old : bytes);
    next->size = bytes;
    free(block);
    pthread_mutex_lock(&g_alloc_lock);
    g_alloc.live_bytes += bytes - old;
    if (g_alloc.live_bytes > g_alloc.peak_bytes)
        g_alloc.peak_bytes = g_alloc.live_bytes;
    pthread_mutex_unlock(&g_alloc_lock);
    return (char *)next + SK_HEAP_PREFIX;
}

void sk_alloc_stats_reset(void)
{
    pthread_mutex_lock(&g_alloc_lock);
    memset(&g_alloc, 0, sizeof g_alloc);
    pthread_mutex_unlock(&g_alloc_lock);
}

void sk_alloc_stats_get(sk_alloc_stats *out)
{
    pthread_mutex_lock(&g_alloc_lock);
    out[0] = g_alloc;
    pthread_mutex_unlock(&g_alloc_lock);
}

void sk_alloc_report(const char *label, unsigned long long ops)
{
    sk_alloc_stats s;
    sk_alloc_stats_get(&s);
    printf("alloc-stats label=%s ops=%llu allocs=%llu frees=%llu live_blocks=%llu live_bytes=%llu allocs_per_op=%.3f bytes_per_op=%.3f\n",
           label, ops, s.allocs, s.frees, s.live_blocks, s.live_bytes,
           ops ? (double)s.allocs / (double)ops : 0.0,
           ops ? (double)s.total_bytes / (double)ops : 0.0);
}

static DWORD g_sk_last_error;

DWORD GetLastError(void) { return g_sk_last_error; }

void SetLastError(DWORD error) { g_sk_last_error = error; }

DWORD GetEnvironmentVariableA(const char *name, char *buffer, DWORD size)
{
    const char *value = getenv(name);
    if (!value) {
        if (buffer && size)
            buffer[0] = 0;
        return 0;
    }
    size_t len = strlen(value);
    if (size < len + 1)
        return (DWORD)(len + 1);
    memcpy(buffer, value, len + 1);
    return (DWORD)len;
}

DWORD GetEnvironmentVariableW(const WCHAR *name, WCHAR *buffer, DWORD size)
{
    char narrow_name[256];
    size_t used = 0;
    for (const WCHAR *p = name; *p && used + 1 < sizeof narrow_name; p++)
        narrow_name[used++] = (char)*p;
    narrow_name[used] = 0;
    const char *value = getenv(narrow_name);
    if (!value) {
        if (buffer && size)
            buffer[0] = 0;
        return 0;
    }
    size_t len = strlen(value);
    if (size < len + 1)
        return (DWORD)(len + 1);
    for (size_t i = 0; i < len; i++)
        buffer[i] = (WCHAR)(unsigned char)value[i];
    buffer[len] = 0;
    return (DWORD)len;
}

void OutputDebugStringA(const char *text)
{
    if (getenv("SK_HOST_TRACE"))
        fputs(text, stderr);
}

HANDLE GetStdHandle(DWORD which)
{
    if (which == STD_INPUT_HANDLE || which == STD_OUTPUT_HANDLE || which == STD_ERROR_HANDLE)
        return (HANDLE)(intptr_t)(-(intptr_t)which - 10);
    return INVALID_HANDLE_VALUE;
}

SIZE_T lstrlenA(const char *text)
{
    return text ? strlen(text) : 0;
}

BOOL WriteFile(HANDLE file, const void *buffer, DWORD bytes, DWORD *written, void *overlapped)
{
    ssize_t n;
    if (!buffer || !written || file == INVALID_HANDLE_VALUE)
        return FALSE;
    n = write((intptr_t)file, buffer, bytes);
    if (n < 0)
        return FALSE;
    *written = (DWORD)n;
    return TRUE;
}

BOOL TerminateProcess(HANDLE process, UINT exit_code)
{
    if (process != GetCurrentProcess())
        return FALSE;
    exit((int)exit_code);
}

void Sleep(DWORD milliseconds)
{
    usleep((useconds_t)milliseconds * 1000);
}

BOOL SwitchToThread(void)
{
    sched_yield();
    return TRUE;
}

BOOL DisableThreadLibraryCalls(HMODULE module)
{
    (void)module;
    return TRUE;
}

void InitializeCriticalSection(CRITICAL_SECTION *cs)
{
    pthread_mutex_init(&cs->mutex, NULL);
    cs->ready = 1;
}

void EnterCriticalSection(CRITICAL_SECTION *cs)
{
    if (!cs->ready)
        InitializeCriticalSection(cs);
    pthread_mutex_lock(&cs->mutex);
}

void LeaveCriticalSection(CRITICAL_SECTION *cs)
{
    pthread_mutex_unlock(&cs->mutex);
}

void DeleteCriticalSection(CRITICAL_SECTION *cs)
{
    if (cs->ready) {
        pthread_mutex_destroy(&cs->mutex);
        cs->ready = 0;
    }
}

LONG InterlockedIncrement(LONG volatile *value)
{
    return __atomic_add_fetch(value, 1, __ATOMIC_SEQ_CST);
}

LONG InterlockedDecrement(LONG volatile *value)
{
    return __atomic_sub_fetch(value, 1, __ATOMIC_SEQ_CST);
}

LONG InterlockedExchange(LONG volatile *target, LONG value)
{
    return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
}

LONG InterlockedCompareExchange(LONG volatile *dest, LONG exchange, LONG comparand)
{
    __atomic_compare_exchange_n(dest, &comparand, exchange, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return comparand;
}

LONG64 InterlockedIncrement64(LONG64 volatile *value)
{
    return __atomic_add_fetch(value, 1, __ATOMIC_SEQ_CST);
}

LONG64 InterlockedDecrement64(LONG64 volatile *value)
{
    return __atomic_sub_fetch(value, 1, __ATOMIC_SEQ_CST);
}

LONG64 InterlockedExchange64(LONG64 volatile *target, LONG64 value)
{
    return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
}

LONG64 InterlockedCompareExchange64(LONG64 volatile *dest, LONG64 exchange, LONG64 comparand)
{
    __atomic_compare_exchange_n(dest, &comparand, exchange, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return comparand;
}

LONG64 InterlockedExchangeAdd64(LONG64 volatile *target, LONG64 value)
{
    return __atomic_fetch_add(target, value, __ATOMIC_SEQ_CST);
}

LONG InterlockedExchangeAdd(LONG volatile *target, LONG value)
{
    return __atomic_fetch_add(target, value, __ATOMIC_SEQ_CST);
}

void *InterlockedCompareExchangePointer(void *volatile *dest, void *exchange, void *comparand)
{
    __atomic_compare_exchange_n(dest, &comparand, exchange, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return comparand;
}

void *InterlockedExchangePointer(void *volatile *target, void *value)
{
    return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
}

DWORD GetTickCount(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (DWORD)((unsigned long long)ts.tv_sec * 1000ULL + (unsigned long long)ts.tv_nsec / 1000000ULL);
}

BOOL QueryPerformanceCounter(LARGE_INTEGER *counter)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    counter->QuadPart = (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
    return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER *frequency)
{
    frequency->QuadPart = 1000000000LL;
    return TRUE;
}

static void *sk_shim_mmap(SIZE_T size, DWORD protect)
{
    void *base = mmap(NULL, size, sk_protect_to_posix(protect), MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (base == MAP_FAILED)
        return NULL;
    return base;
}

static void *sk_shim_virtual_alloc(void *address, SIZE_T size, DWORD allocation_type, DWORD protect)
{
    void *base = NULL;
    sk_region *at = NULL;

    if (address) {
        at = sk_region_at((uintptr_t)address);
        if (!at || (uintptr_t)address + size > at->base + at->size)
            return NULL;
        base = address;
    }

    if (allocation_type & MEM_RELEASE) {
        if (!at || at->base != (uintptr_t)address)
            return NULL;
        munmap((void *)at->base, at->size);
        sk_region_remove(at);
        return base;
    }

    if (allocation_type & MEM_COMMIT) {
        if (at) {
            uintptr_t start = (uintptr_t)address;
            uintptr_t finish = start + size;
            uintptr_t region_end = at->base + at->size;
            if (at->state != MEM_RESERVE || start < at->base || finish > region_end)
                return NULL;
            if (mprotect((void *)start, size, sk_protect_to_posix(protect)) != 0)
                return NULL;
            if (start == at->base && finish == region_end) {
                at->state = MEM_COMMIT;
                at->protect = protect;
                return (void *)at->base;
            }
            uintptr_t tail_base = finish;
            size_t tail_size = (size_t)(region_end - finish);
            uintptr_t head_base = at->base;
            size_t head_size = (size_t)(start - head_base);
            if (tail_size) {
                sk_region_insert(tail_base, tail_size, MEM_RESERVE, at->protect, at->alloc_protect, at->alloc_base, at->placeholder);
            }
            if (head_size) {
                at->size = head_size;
                sk_region_insert(start, size, MEM_COMMIT, protect, at->alloc_protect, at->alloc_base, 0);
            } else {
                at->base = start;
                at->size = size;
                at->state = MEM_COMMIT;
                at->protect = protect;
            }
            return (void *)start;
        }
        base = sk_shim_mmap(size, protect);
        if (!base)
            return NULL;
        sk_region_insert((uintptr_t)base, size, MEM_COMMIT, protect, protect, (uintptr_t)base, 0);
        return base;
    }

    if (allocation_type & MEM_RESERVE) {
        if (at)
            return NULL;
        base = sk_shim_mmap(size, PAGE_NOACCESS);
        if (!base)
            return NULL;
        sk_region_insert((uintptr_t)base, size, MEM_RESERVE, protect, protect, (uintptr_t)base, 0);
        return base;
    }

    return NULL;
}

void *VirtualAlloc(void *address, SIZE_T size, DWORD allocation_type, DWORD protect)
{
    return sk_shim_virtual_alloc(address, size, allocation_type, protect);
}

void *VirtualAlloc2(HANDLE process, void *address, SIZE_T size, DWORD allocation_type,
                    DWORD protect, MEM_EXTENDED_PARAMETER *parameters, DWORD count)
{
    void *base = sk_shim_virtual_alloc(address, size, allocation_type, protect);
    (void)process; (void)parameters; (void)count;
    if (base && (allocation_type & MEM_RESERVE_PLACEHOLDER)) {
        sk_region *r = sk_region_exact((uintptr_t)base);
        if (r)
            r->placeholder = 1;
    }
    return base;
}

BOOL VirtualFree(void *address, SIZE_T size, DWORD free_type)
{
    sk_region *at = sk_region_exact((uintptr_t)address);
    (void)size;
    if (!at) {
        SetLastError(ERROR_INVALID_ADDRESS);
        return FALSE;
    }
    if (free_type & MEM_RELEASE) {
        munmap((void *)at->base, at->size);
        sk_region_remove(at);
        return TRUE;
    }
    if (free_type & MEM_DECOMMIT) {
        mprotect((void *)at->base, at->size, PROT_NONE);
        at->state = MEM_RESERVE;
        return TRUE;
    }
    SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}

static int sk_maps_lookup(uintptr_t addr, uintptr_t *start, uintptr_t *end, DWORD *protect)
{
    FILE *f = fopen("/proc/self/maps", "r");
    char line[512];
    if (!f)
        return 0;
    while (fgets(line, sizeof line, f)) {
        unsigned long long lo = 0;
        unsigned long long hi = 0;
        char perms[8] = {0};
        if (sscanf(line, "%llx-%llx %7s", &lo, &hi, perms) != 3)
            continue;
        if (addr < lo || addr >= hi)
            continue;
        fclose(f);
        start[0] = (uintptr_t)lo;
        end[0] = (uintptr_t)hi;
        DWORD protection = PAGE_NOACCESS;
        if (perms[0] == 'r' && perms[1] == 'w')
            protection = PAGE_READWRITE;
        else if (perms[0] == 'r' && perms[2] == 'x')
            protection = PAGE_EXECUTE_READ;
        else if (perms[0] == 'r')
            protection = PAGE_READONLY;
        protect[0] = protection;
        return 1;
    }
    fclose(f);
    return 0;
}

SIZE_T VirtualQuery(const void *address, MEMORY_BASIC_INFORMATION *info, SIZE_T length)
{
    memset(info, 0, sizeof *info);
    if (length < sizeof *info)
        return 0;
    uintptr_t at = (uintptr_t)address;
    sk_region *r = sk_region_at(at);
    if (!r) {
        uintptr_t next = 0;
        uintptr_t map_start = 0;
        uintptr_t map_end = 0;
        DWORD map_protect = PAGE_NOACCESS;
        if (sk_maps_lookup(at, &map_start, &map_end, &map_protect)) {
            info->BaseAddress = (void *)map_start;
            info->AllocationBase = (void *)map_start;
            info->AllocationProtect = map_protect;
            info->RegionSize = (SIZE_T)(map_end - map_start);
            info->State = MEM_COMMIT;
            info->Protect = map_protect;
            info->Type = MEM_PRIVATE;
            return sizeof *info;
        }
        for (size_t i = 0; i < g_region_count; i++) {
            if (g_regions[i].base > at && (next == 0 || g_regions[i].base < next))
                next = g_regions[i].base;
        }
        info->BaseAddress = (void *)(at & ~(SIZE_T)0xFFFF);
        info->AllocationBase = NULL;
        info->AllocationProtect = PAGE_NOACCESS;
        info->RegionSize = (next ? next : 0x100000000ULL) - at;
        info->State = MEM_FREE;
        info->Protect = PAGE_NOACCESS;
        info->Type = 0;
        return sizeof *info;
    }
    info->BaseAddress = (void *)r->base;
    info->AllocationBase = (void *)r->alloc_base;
    info->AllocationProtect = r->alloc_protect;
    info->RegionSize = r->size;
    info->State = r->state;
    info->Protect = r->state == MEM_COMMIT ? r->protect : PAGE_NOACCESS;
    info->Type = MEM_PRIVATE;
    return sizeof *info;
}

BOOL VirtualProtect(void *address, SIZE_T size, DWORD new_protect, DWORD *old_protect)
{
    if (!address || !size) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    uintptr_t start = (uintptr_t)address;
    uintptr_t finish = start + size;
    sk_region *at = sk_region_at(start);
    DWORD previous = PAGE_READWRITE;
    if (at) {
        if (finish > at->base + at->size) {
            SetLastError(ERROR_INVALID_ADDRESS);
            return FALSE;
        }
        previous = at->protect;
    } else {
        uintptr_t map_start = 0;
        uintptr_t map_end = 0;
        DWORD map_protect = PAGE_NOACCESS;
        if (sk_maps_lookup(start, &map_start, &map_end, &map_protect))
            previous = map_protect;
    }
    if (old_protect)
        old_protect[0] = previous;
    if (mprotect(address, size, sk_protect_to_posix(new_protect)) != 0) {
        SetLastError(ERROR_INVALID_ADDRESS);
        return FALSE;
    }
    if (!at)
        return TRUE;
    if (start == at->base && finish == at->base + at->size) {
        at->protect = new_protect;
        return TRUE;
    }
    uintptr_t region_end = at->base + at->size;
    DWORD state = at->state;
    DWORD alloc_protect = at->alloc_protect;
    uintptr_t alloc_base = at->alloc_base;
    int placeholder = at->placeholder;
    if (finish < region_end)
        sk_region_insert(finish, (size_t)(region_end - finish), state, previous, alloc_protect, alloc_base, placeholder);
    if (start > at->base) {
        at->size = (size_t)(start - at->base);
        sk_region_insert(start, size, state, new_protect, alloc_protect, alloc_base, 0);
    } else {
        at->base = start;
        at->size = size;
        at->protect = new_protect;
    }
    return TRUE;
}

static PVECTORED_EXCEPTION_HANDLER g_vectored_handler;
static struct sigaction g_vectored_previous;
static int g_vectored_installed;
static volatile sig_atomic_t g_vectored_active;

static void sk_vectored_signal(int signal_number, siginfo_t *info, void *context)
{
    if (g_vectored_handler && !g_vectored_active) {
        EXCEPTION_RECORD record;
        EXCEPTION_POINTERS pointers;
        memset(&record, 0, sizeof record);
        record.ExceptionCode = EXCEPTION_ACCESS_VIOLATION;
        record.ExceptionAddress = info ? info->si_addr : NULL;
        record.NumberParameters = 2;
#if defined(__x86_64__) && defined(REG_ERR)
        record.ExceptionInformation[0] = (((ucontext_t *)context)->uc_mcontext.gregs[REG_ERR] & 0x2) ? 1 : 0;
#else
        record.ExceptionInformation[0] = 1;
#endif
        record.ExceptionInformation[1] = (ULONG_PTR)(info ? info->si_addr : NULL);
        pointers.ExceptionRecord = &record;
        pointers.ContextRecord = context;
        g_vectored_active = 1;
        LONG result = g_vectored_handler(&pointers);
        g_vectored_active = 0;
        if (result == EXCEPTION_CONTINUE_EXECUTION)
            return;
    }
    if (g_vectored_previous.sa_flags & SA_SIGINFO) {
        if (g_vectored_previous.sa_sigaction) {
            g_vectored_previous.sa_sigaction(signal_number, info, context);
            return;
        }
    } else if (g_vectored_previous.sa_handler == SIG_IGN) {
        return;
    } else if (g_vectored_previous.sa_handler && g_vectored_previous.sa_handler != SIG_DFL) {
        g_vectored_previous.sa_handler(signal_number);
        return;
    }
    sigaction(SIGSEGV, &g_vectored_previous, NULL);
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, signal_number);
    pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    raise(signal_number);
    _exit(128 + signal_number);
}

PVOID AddVectoredExceptionHandler(ULONG first, PVECTORED_EXCEPTION_HANDLER handler)
{
    (void)first;
    if (!handler)
        return NULL;
    g_vectored_handler = handler;
    if (!g_vectored_installed) {
        struct sigaction action;
        memset(&action, 0, sizeof action);
        action.sa_sigaction = sk_vectored_signal;
        sigemptyset(&action.sa_mask);
        action.sa_flags = SA_SIGINFO;
        if (sigaction(SIGSEGV, &action, &g_vectored_previous) != 0) {
            g_vectored_handler = NULL;
            return NULL;
        }
        g_vectored_installed = 1;
    }
    return (PVOID)handler;
}

ULONG RemoveVectoredExceptionHandler(PVOID handle)
{
    if (!handle || handle != (PVOID)g_vectored_handler)
        return 0;
    g_vectored_handler = NULL;
    if (g_vectored_installed) {
        sigaction(SIGSEGV, &g_vectored_previous, NULL);
        g_vectored_installed = 0;
    }
    return 1;
}

BOOL FlushInstructionCache(HANDLE process, const void *address, SIZE_T size)
{
    (void)process; (void)address; (void)size;
    return TRUE;
}

void GetSystemInfo(SYSTEM_INFO *info)
{
    memset(info, 0, sizeof *info);
    info->dwPageSize = (DWORD)sysconf(_SC_PAGESIZE);
    info->dwNumberOfProcessors = (DWORD)sysconf(_SC_NPROCESSORS_ONLN);
    info->dwAllocationGranularity = 0x10000;
}

void GetNativeSystemInfo(SYSTEM_INFO *info)
{
    GetSystemInfo(info);
}

BOOL GlobalMemoryStatusEx(MEMORYSTATUSEX *status)
{
    long pages = sysconf(_SC_PHYS_PAGES);
    long page = sysconf(_SC_PAGESIZE);
    memset(status, 0, sizeof *status);
    status->dwLength = sizeof *status;
    status->ullTotalPhys = (DWORD64)(pages > 0 && page > 0 ? (unsigned long long)pages * (unsigned long long)page : (1ULL << 30));
    status->ullAvailPhys = status->ullTotalPhys / 2;
    return TRUE;
}

BOOL GetPerformanceInfo(PERFORMANCE_INFORMATION *info, DWORD size)
{
    long pages = sysconf(_SC_PHYS_PAGES);
    long page = sysconf(_SC_PAGESIZE);
    if (size < sizeof *info)
        return FALSE;
    memset(info, 0, sizeof *info);
    info->cb = sizeof *info;
    info->PageSize = (SIZE_T)(page > 0 ? page : 4096);
    info->PhysicalTotal = (SIZE_T)(pages > 0 ? pages : (1 << 18));
    info->ProcessCount = 1;
    info->ThreadCount = 1;
    return TRUE;
}

BOOL GetProcessMemoryInfo(HANDLE process, PROCESS_MEMORY_COUNTERS *counters, DWORD size)
{
    (void)process;
    if (size < sizeof *counters)
        return FALSE;
    memset(counters, 0, sizeof *counters);
    counters->cb = sizeof *counters;
    counters->WorkingSetSize = (SIZE_T)(1 << 20);
    counters->PeakWorkingSetSize = counters->WorkingSetSize;
    return TRUE;
}

static size_t sk_wide_to_utf8(const WCHAR *wide, char *out, size_t capacity)
{
    size_t used = 0;
    for (const WCHAR *p = wide; *p; p++) {
        unsigned long cp = (unsigned long)*p;
        char encoded[4];
        size_t n;
        if (cp < 0x80) {
            encoded[0] = (char)cp;
            n = 1;
        } else if (cp < 0x800) {
            encoded[0] = (char)(0xC0 | (cp >> 6));
            encoded[1] = (char)(0x80 | (cp & 0x3F));
            n = 2;
        } else {
            encoded[0] = (char)(0xE0 | (cp >> 12));
            encoded[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
            encoded[2] = (char)(0x80 | (cp & 0x3F));
            n = 3;
        }
        if (used + n >= capacity)
            return 0;
        memcpy(out + used, encoded, n);
        used += n;
    }
    out[used] = 0;
    return used;
}

typedef struct sk_thread_arg {
    LPTHREAD_START_ROUTINE start;
    void *parameter;
} sk_thread_arg;

static void *sk_thread_trampoline(void *arg)
{
    sk_thread_arg *thread_arg = (sk_thread_arg *)arg;
    LPTHREAD_START_ROUTINE start = thread_arg->start;
    void *parameter = thread_arg->parameter;
    free(thread_arg);
    start(parameter);
    return NULL;
}

HANDLE CreateThread(void *attributes, SIZE_T stack_size, LPTHREAD_START_ROUTINE start, void *parameter, DWORD flags, DWORD *thread_id)
{
    (void)attributes; (void)stack_size; (void)flags; (void)thread_id;
    sk_handle *h = (sk_handle *)calloc(1, sizeof *h);
    sk_thread_arg *thread_arg = (sk_thread_arg *)malloc(sizeof *thread_arg);
    if (!h || !thread_arg) {
        free(h);
        free(thread_arg);
        SetLastError(ERROR_OUTOFMEMORY);
        return INVALID_HANDLE_VALUE;
    }
    thread_arg->start = start;
    thread_arg->parameter = parameter;
    h->kind = 3;
    if (pthread_create(&h->thread, NULL, sk_thread_trampoline, thread_arg) != 0) {
        free(h);
        free(thread_arg);
        SetLastError(ERROR_OUTOFMEMORY);
        return INVALID_HANDLE_VALUE;
    }
    return (HANDLE)h;
}

DWORD GetModuleFileNameW(HMODULE module, WCHAR *buffer, DWORD capacity)
{
    char path[PATH_MAX];
    (void)module;
    ssize_t got = readlink("/proc/self/exe", path, sizeof path - 1);
    if (got <= 0) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return 0;
    }
    path[got] = 0;
    DWORD used = 0;
    for (ssize_t i = 0; i < got && used + 1 < capacity; i++)
        buffer[used++] = (WCHAR)(unsigned char)path[i];
    buffer[used] = 0;
    return used;
}

static HANDLE sk_handle_new_file(int fd)
{
    sk_handle *h = (sk_handle *)calloc(1, sizeof *h);
    if (!h) {
        close(fd);
        SetLastError(ERROR_OUTOFMEMORY);
        return INVALID_HANDLE_VALUE;
    }
    h->kind = 1;
    h->fd = fd;
    return (HANDLE)h;
}

static HANDLE sk_handle_new_event(BOOL manual_reset, BOOL initial_state)
{
    sk_handle *h = (sk_handle *)calloc(1, sizeof *h);
    if (!h) {
        SetLastError(ERROR_OUTOFMEMORY);
        return INVALID_HANDLE_VALUE;
    }
    h->kind = 2;
    h->manual = manual_reset ? 1 : 0;
    h->signaled = initial_state ? 1 : 0;
    pthread_mutex_init(&h->lock, NULL);
    pthread_cond_init(&h->cond, NULL);
    h->ready = 1;
    return (HANDLE)h;
}

static HANDLE sk_open_path(const char *path, DWORD access, DWORD disposition)
{
    int flags = O_RDONLY;
    if (access & GENERIC_WRITE)
        flags = O_RDWR | O_CREAT;
    if (access & GENERIC_READ)
        flags |= O_RDONLY;
    if (disposition == CREATE_ALWAYS)
        flags |= O_TRUNC;
    int fd = open(path, flags, 0644);
    if (fd < 0) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    return sk_handle_new_file(fd);
}

HANDLE CreateFileW(const WCHAR *name, DWORD access, DWORD share, void *security,
                   DWORD disposition, DWORD flags, HANDLE template_file)
{
    char path[PATH_MAX];
    (void)share; (void)security; (void)flags; (void)template_file;
    if (!sk_wide_to_utf8(name, path, sizeof path)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    return sk_open_path(path, access, disposition);
}

HANDLE CreateFileA(const char *name, DWORD access, DWORD share, void *security,
                   DWORD disposition, DWORD flags, HANDLE template_file)
{
    (void)share; (void)security; (void)flags; (void)template_file;
    if (!name) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    return sk_open_path(name, access, disposition);
}

BOOL ReadFile(HANDLE file, void *buffer, DWORD bytes, DWORD *bytes_read, OVERLAPPED *overlapped)
{
    if (!file || file == INVALID_HANDLE_VALUE) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    sk_handle *h = (sk_handle *)file;
    ssize_t got;
    if (overlapped) {
        off_t offset = (off_t)((unsigned long long)overlapped->Offset | ((unsigned long long)overlapped->OffsetHigh << 32));
        got = pread(h->fd, buffer, bytes, offset);
        overlapped->Internal = 0;
        overlapped->InternalHigh = (ULONG_PTR)(got > 0 ? got : 0);
    } else {
        got = read(h->fd, buffer, bytes);
    }
    if (got < 0) {
        SetLastError(ERROR_IO_PENDING);
        return FALSE;
    }
    if (bytes_read)
        bytes_read[0] = (DWORD)got;
    return TRUE;
}

BOOL GetOverlappedResult(HANDLE file, OVERLAPPED *overlapped, DWORD *transferred, BOOL wait)
{
    (void)file; (void)wait;
    if (transferred)
        transferred[0] = (DWORD)overlapped->InternalHigh;
    return TRUE;
}

BOOL GetFileSizeEx(HANDLE file, LARGE_INTEGER *size)
{
    sk_handle *h = (sk_handle *)file;
    if (!h || h->kind != 1) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    off_t end = lseek(h->fd, 0, SEEK_END);
    if (end < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    size->QuadPart = (long long)end;
    return TRUE;
}

HANDLE CreateEventW(void *attributes, BOOL manual_reset, BOOL initial_state, const WCHAR *name)
{
    (void)attributes; (void)name;
    return sk_handle_new_event(manual_reset, initial_state);
}

BOOL SetEvent(HANDLE event)
{
    sk_handle *h = (sk_handle *)event;
    if (!h || h->kind != 2)
        return FALSE;
    pthread_mutex_lock(&h->lock);
    h->signaled = 1;
    pthread_cond_broadcast(&h->cond);
    pthread_mutex_unlock(&h->lock);
    return TRUE;
}

BOOL ResetEvent(HANDLE event)
{
    sk_handle *h = (sk_handle *)event;
    if (!h || h->kind != 2)
        return FALSE;
    pthread_mutex_lock(&h->lock);
    h->signaled = 0;
    pthread_mutex_unlock(&h->lock);
    return TRUE;
}

DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds)
{
    sk_handle *h = (sk_handle *)handle;
    if (!h)
        return WAIT_FAILED;
    if (h->kind != 2)
        return WAIT_OBJECT_0;
    pthread_mutex_lock(&h->lock);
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
    int rc = 0;
    while (!h->signaled && rc == 0) {
        if (milliseconds == INFINITE)
            rc = pthread_cond_wait(&h->cond, &h->lock);
        else
            rc = pthread_cond_timedwait(&h->cond, &h->lock, &deadline);
    }
    int result = h->signaled ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
    if (h->signaled && !h->manual)
        h->signaled = 0;
    pthread_mutex_unlock(&h->lock);
    return result;
}

BOOL CloseHandle(HANDLE handle)
{
    sk_handle *h = (sk_handle *)handle;
    if (!h || h == INVALID_HANDLE_VALUE)
        return TRUE;
    if (h->kind == 1) {
        close(h->fd);
    } else if (h->kind == 3) {
        pthread_join(h->thread, NULL);
    } else if (h->kind == 2 && h->ready) {
        pthread_mutex_destroy(&h->lock);
        pthread_cond_destroy(&h->cond);
    }
    free(h);
    return TRUE;
}

int _snprintf(char *buffer, size_t count, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer, count, format, args);
    va_end(args);
    return written;
}

int wsprintfA(char *buffer, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer, 1024, format, args);
    va_end(args);
    return written;
}

int _snprintf_s(char *buffer, size_t sizeOfBuffer, size_t count, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer, sizeOfBuffer ? sizeOfBuffer - 1 : 0, format, args);
    va_end(args);
    (void)count;
    return written;
}
