#include <cstdio>
#include <cstring>

#include "shim.h"

#include "../../graphics/xbox_side/arena_map_store.h"

static int checks;
static int failures;

static void check(bool ok, const char *name)
{
    checks++;
    if (!ok)
        failures++;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", name);
}

struct entry
{
    unsigned long long words[8];
};

static entry *legacy_array;
static unsigned legacy_cap;

static bool legacy_grow(unsigned next)
{
    if (next <= legacy_cap)
        return true;
    entry *fresh = static_cast<entry *>(VirtualAlloc(nullptr, (size_t)next * sizeof(entry), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!fresh)
        return false;
    if (legacy_array && legacy_cap)
        std::memcpy(fresh, legacy_array, (size_t)legacy_cap * sizeof(entry));
    if (legacy_array)
        VirtualFree(legacy_array, 0, MEM_RELEASE);
    legacy_array = fresh;
    legacy_cap = next;
    return true;
}

int main()
{
    sk_arena_store store = { nullptr, 0, 1024, sizeof(entry) };
    check(sk_arena_store_open(&store, 128), "store: the first open succeeds");
    unsigned long long *entry0 = static_cast<unsigned long long *>(store.base);
    entry0[0] = 0x1122334455667788ull;
    check(sk_arena_store_open(&store, 256) && store.base == entry0, "store: a later open keeps the entry address");
    check(sk_arena_store_open(&store, 1024) && store.base == entry0, "store: the ceiling open keeps the entry address");
    check(entry0[0] == 0x1122334455667788ull, "store: the entry content survives every open");
    check(store.cap == 1024, "store: the published capacity is the ceiling");
    check(!sk_arena_store_open(&store, 2048), "store: a request past the ceiling is refused");

    check(legacy_grow(128), "legacy control: the first allocate succeeds");
    entry *old0 = legacy_array;
    check(legacy_grow(256) && legacy_grow(1024), "legacy control: the reallocating grow succeeds");
    check(legacy_array != old0, "legacy control: the address moves, which is the defect this store removes");
    if (legacy_array)
        VirtualFree(legacy_array, 0, MEM_RELEASE);

    std::printf("arena-map-store-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
