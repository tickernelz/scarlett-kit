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

BOOL SetEnvironmentVariableA(const char *name, const char *value)
{
    if (!name)
        return FALSE;
    if (!value)
        return unsetenv(name) == 0;
    return setenv(name, value, 1) == 0;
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

static int sk_write_fd(HANDLE file)
{
    uint64_t raw = (uint64_t)(uintptr_t)file;
    sk_handle *h;
    if (raw < 4096ull || (raw >> 32) == 0xffffffffull)
        return (int)(uint32_t)raw;
    h = (sk_handle *)file;
    if (h && h->kind == 1)
        return h->fd;
    return -1;
}

BOOL WriteFile(HANDLE file, const void *buffer, DWORD bytes, DWORD *written, void *overlapped)
{
    ssize_t n;
    int fd;
    if (!buffer || !written || file == INVALID_HANDLE_VALUE)
        return FALSE;
    fd = sk_write_fd(file);
    if (fd < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    n = write(fd, buffer, bytes);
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

static char g_mutex_names[8][64];
static int g_mutex_count;

HANDLE CreateMutexA(void *attributes, BOOL initial_owner, const char *name)
{
    int i;
    (void)attributes;
    (void)initial_owner;
    if (!name) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    for (i = 0; i < g_mutex_count; ++i) {
        if (strcmp(g_mutex_names[i], name) == 0) {
            SetLastError(ERROR_ALREADY_EXISTS);
            return (HANDLE)(intptr_t)(100 + i);
        }
    }
    if (g_mutex_count >= 8) {
        SetLastError(ERROR_OUTOFMEMORY);
        return NULL;
    }
    snprintf(g_mutex_names[g_mutex_count], sizeof(g_mutex_names[0]), "%s", name);
    SetLastError(0);
    return (HANDLE)(intptr_t)(100 + g_mutex_count++);
}

DWORD GetCurrentProcessId(void)
{
    return (DWORD)getpid();
}

DWORD SetFilePointer(HANDLE file, LONG distance, LONG *high, DWORD method)
{
    int64_t offset = (int64_t)distance;
    off_t got;
    if (!file || file == INVALID_HANDLE_VALUE)
        return 0xFFFFFFFFUL;
    if (high)
        offset |= ((int64_t)(uint64_t)(uint32_t)high[0]) << 32;
    got = lseek((intptr_t)file, (off_t)offset, (int)method);
    if (got < 0)
        return 0xFFFFFFFFUL;
    if (high)
        high[0] = (LONG)((uint64_t)got >> 32);
    return (DWORD)((uint64_t)got & 0xFFFFFFFFULL);
}

USHORT RtlCaptureStackBackTrace(ULONG skip, ULONG count, PVOID *frames, PULONG hash)
{
    void *raw[64];
    ULONG total;
    ULONG i;
    ULONG used = 0;
    if (!frames || !count)
        return 0;
    total = (ULONG)backtrace(raw, 64);
    for (i = skip; i < total && used < count; i++)
        frames[used++] = raw[i];
    if (hash)
        hash[0] = used;
    return (USHORT)used;
}

DWORD GetTickCount(void)
{
    return (DWORD)GetTickCount64();
}

ULONGLONG GetTickCount64(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ULONGLONG)ts.tv_sec * 1000ULL + (ULONGLONG)ts.tv_nsec / 1000000ULL;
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
