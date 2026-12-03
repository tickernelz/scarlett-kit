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
static struct sigaction g_segv_previous;
static struct sigaction g_trap_previous;
static int g_vectored_installed;
static volatile sig_atomic_t g_vectored_active;

static void *sk_context_rip(void *context)
{
#if defined(__x86_64__) && defined(REG_RIP)
    return (void *)(uintptr_t)((ucontext_t *)context)->uc_mcontext.gregs[REG_RIP];
#else
    (void)context;
    return NULL;
#endif
}

static void *sk_trap_site(void *context)
{
    void *rip = sk_context_rip(context);
    return rip ? (void *)((uintptr_t)rip - 1) : NULL;
}

static struct sigaction *sk_previous(int signal_number)
{
    return signal_number == SIGTRAP ? &g_trap_previous : &g_segv_previous;
}

static void sk_vectored_signal(int signal_number, siginfo_t *info, void *context)
{
    if (g_vectored_handler && !g_vectored_active) {
        EXCEPTION_RECORD record;
        EXCEPTION_POINTERS pointers;
        memset(&record, 0, sizeof record);
        if (signal_number == SIGTRAP) {
            record.ExceptionCode = EXCEPTION_BREAKPOINT;
            record.ExceptionAddress = sk_trap_site(context);
        } else {
            record.ExceptionCode = EXCEPTION_ACCESS_VIOLATION;
            record.ExceptionAddress = sk_context_rip(context) ? sk_context_rip(context) : (info ? info->si_addr : NULL);
            record.NumberParameters = 2;
#if defined(__x86_64__) && defined(REG_ERR)
            record.ExceptionInformation[0] = (((ucontext_t *)context)->uc_mcontext.gregs[REG_ERR] & 0x2) ? 1 : 0;
#else
            record.ExceptionInformation[0] = 1;
#endif
            record.ExceptionInformation[1] = (ULONG_PTR)(info ? info->si_addr : NULL);
        }
        pointers.ExceptionRecord = &record;
        pointers.ContextRecord = context;
        g_vectored_active = 1;
        LONG result = g_vectored_handler(&pointers);
        g_vectored_active = 0;
        if (result == EXCEPTION_CONTINUE_EXECUTION)
            return;
    }
    {
        struct sigaction *previous = sk_previous(signal_number);
        if (previous->sa_flags & SA_SIGINFO) {
            if (previous->sa_sigaction) {
                previous->sa_sigaction(signal_number, info, context);
                return;
            }
        } else if (previous->sa_handler == SIG_IGN) {
            return;
        } else if (previous->sa_handler && previous->sa_handler != SIG_DFL) {
            previous->sa_handler(signal_number);
            return;
        }
        sigaction(signal_number, previous, NULL);
    }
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
        if (sigaction(SIGSEGV, &action, &g_segv_previous) != 0) {
            g_vectored_handler = NULL;
            return NULL;
        }
        if (sigaction(SIGTRAP, &action, &g_trap_previous) != 0) {
            sigaction(SIGSEGV, &g_segv_previous, NULL);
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
        sigaction(SIGSEGV, &g_segv_previous, NULL);
        sigaction(SIGTRAP, &g_trap_previous, NULL);
        g_vectored_installed = 0;
    }
    return 1;
}

BOOL IsBadWritePtr(void *address, UINT_PTR size)
{
    uintptr_t at = (uintptr_t)address;
    uintptr_t end = at + size;
    if (!size)
        return FALSE;
    if (!address || end < at)
        return TRUE;
    while (at < end) {
        MEMORY_BASIC_INFORMATION info;
        if (!VirtualQuery((const void *)at, &info, sizeof info) || info.State != MEM_COMMIT)
            return TRUE;
        if (!(info.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
            return TRUE;
        at = (uintptr_t)info.BaseAddress + info.RegionSize;
    }
    return FALSE;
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
