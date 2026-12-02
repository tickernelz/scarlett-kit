#include <stdio.h>
#include <string.h>

#include "shim.h"

typedef void *(*xmem_alloc_routine)(SIZE_T, ULONGLONG);
typedef void (*xmem_free_routine)(void *, ULONGLONG);

typedef struct xmem_allocation_hooks {
    xmem_alloc_routine alloc;
    xmem_free_routine free;
} xmem_allocation_hooks;

typedef struct kit_stats {
    ULONG_PTR maps;
    ULONG_PTR fills;
    ULONG_PTR unmaps;
    ULONG_PTR alias_refused;
    ULONG_PTR outside_arena;
    ULONG_PTR pages_from_reserve;
    ULONG_PTR pages_from_pool;
    ULONG_PTR windows_activated;
    ULONG_PTR identity_maps;
    ULONG_PTR alias_mirrors;
    ULONG_PTR alias_syncs;
    ULONG_PTR alias_lazy_arms;
    ULONG_PTR alias_lazy_faults;
} kit_stats;

void *XMemAllocDefault(SIZE_T size, ULONGLONG attributes);
void XMemFreeDefault(void *address, ULONGLONG attributes);
void *XMemAlloc(SIZE_T size, ULONGLONG attributes);
void XMemFree(void *address, ULONGLONG attributes);
SIZE_T xmem_kit_page_size(void);
void *xmem_kit_arena_base(void);
SIZE_T xmem_kit_arena_size(void);
void xmem_kit_stats(kit_stats *stats);

#define ALIGN_ATTR(bits) ((ULONGLONG)(bits) << 24)

static int checks;
static int failures;

static void check(int ok, const char *name, const char *detail)
{
    checks++;
    if (!ok)
        failures++;
    printf("%s %-52s %s\n", ok ? "ok  " : "FAIL", name, detail ? detail : "");
}

static int all_zero(const unsigned char *p, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (p[i])
            return 0;
    return 1;
}

static unsigned long hook_allocs;
static unsigned long hook_frees;

static void *host_alloc(SIZE_T size, ULONGLONG attributes)
{
    hook_allocs++;
    return XMemAllocDefault(size, attributes);
}

static void host_free(void *address, ULONGLONG attributes)
{
    hook_frees++;
    XMemFreeDefault(address, attributes);
}

static xmem_allocation_hooks g_hooks = { host_alloc, host_free };

int main(void)
{
    sk_host_register_export("__XMemAllocationHooks__", &g_hooks);

    check(xmem_kit_page_size() == 0x10000, "page size is the 64 KiB console page", "");
    check(xmem_kit_arena_base() != NULL, "arena reservation exists", "");
    check(xmem_kit_arena_size() >= (64ULL << 20), "arena reservation is at least 64 MiB", "");

    sk_alloc_stats_reset();

    {
        unsigned char *p = (unsigned char *)XMemAllocDefault(100, ALIGN_ATTR(4));
        check(p != NULL, "XMemAllocDefault(100, align 16) returns memory", "");
        check(p && all_zero(p, 100), "first allocation is zero filled", "");
        check(p && ((uintptr_t)p % 16) == 0, "first allocation is 16-byte aligned", "");
        XMemFreeDefault(p, ALIGN_ATTR(4));
    }

    for (int bits = 5; bits <= 12; bits++) {
        char name[96];
        size_t align = (size_t)1 << bits;
        unsigned char *p = (unsigned char *)XMemAllocDefault(33, ALIGN_ATTR(bits));
        snprintf(name, sizeof name, "XMemAllocDefault align %zu is aligned and zero filled", align);
        check(p != NULL && ((uintptr_t)p % align) == 0 && all_zero(p, 33), name, "");
        XMemFreeDefault(p, ALIGN_ATTR(bits));
    }

    {
        void *p = XMemAllocDefault(64, ALIGN_ATTR(4) | (7ULL << 29));
        check(p == NULL, "physical allocation without mapped pages is refused", "");
        check(GetLastError() == ERROR_NOT_ENOUGH_MEMORY, "refusal carries ERROR_NOT_ENOUGH_MEMORY", "");
    }

    {
        unsigned char *p = (unsigned char *)XMemAlloc(48, ALIGN_ATTR(4));
        check(p != NULL && all_zero(p, 48), "XMemAlloc routes through the title hook", "");
        check(hook_allocs == 1, "hook saw one allocation", "");
        XMemFree(p, ALIGN_ATTR(4));
        check(hook_frees == 1, "hook saw one free", "");
    }

    {
        enum { count = 200 };
        for (int i = 0; i < count; i++) {
            void *p = XMemAllocDefault((SIZE_T)(i % 97) + 1, ALIGN_ATTR(4));
            if (p)
                XMemFreeDefault(p, ALIGN_ATTR(4));
        }
        sk_alloc_report("xmem-request", count);
    }

    {
        kit_stats stats;
        memset(&stats, 0, sizeof stats);
        xmem_kit_stats(&stats);
        printf("xmem-stats maps=%llu fills=%llu unmaps=%llu alias_refused=%llu outside_arena=%llu pages_from_reserve=%llu pages_from_pool=%llu windows=%llu identity_maps=%llu alias_mirrors=%llu alias_syncs=%llu alias_lazy_arms=%llu alias_lazy_faults=%llu\n",
               (unsigned long long)stats.maps, (unsigned long long)stats.fills, (unsigned long long)stats.unmaps,
               (unsigned long long)stats.alias_refused, (unsigned long long)stats.outside_arena,
               (unsigned long long)stats.pages_from_reserve, (unsigned long long)stats.pages_from_pool,
               (unsigned long long)stats.windows_activated, (unsigned long long)stats.identity_maps,
               (unsigned long long)stats.alias_mirrors, (unsigned long long)stats.alias_syncs,
               (unsigned long long)stats.alias_lazy_arms, (unsigned long long)stats.alias_lazy_faults);
        check(sizeof stats == 104, "kit stats layout matches the exported struct", "");
        check(stats.windows_activated == 0, "no window was activated on the host", "");
    }

    printf("xmem-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
