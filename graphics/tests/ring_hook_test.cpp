#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static int sk_failures;

#define CHECK(cond) do { if (!(cond)) { printf("RH: FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++sk_failures; } else printf("RH: ok %s\n", #cond); } while (0)

#define SK_RING_LOG(msg) do { printf("RH: log %s\n", msg); } while (0)
#include "../xbox_side/ring_hook.inc"

static volatile LONG sk_handler_calls;

static sk_ring_hook sk_test_hook;

struct sk_walk_record
{
    uint32_t section;
    uint32_t cursor;
    uint32_t entry;
    uint32_t offset;
    uint64_t source;
};

static sk_walk_record sk_records[16];
static uint32_t sk_record_count;

static void sk_record_visit(uint32_t section, uint32_t cursor, uint32_t entry, uint32_t offset, uint64_t source, void* context)
{
    if (sk_record_count < 16)
    {
        sk_walk_record* r = &sk_records[sk_record_count];
        r->section = section;
        r->cursor = cursor;
        r->entry = entry;
        r->offset = offset;
        r->source = source;
    }
    ++sk_record_count;
    (void)context;
}

static void sk_write_prologue(uint8_t* at, uint32_t addend)
{
    at[0] = 0x48;
    at[1] = 0x81;
    at[2] = 0xC1;
    memcpy(at + 3, &addend, 4);
    at[7] = 0xE9;
    at[8] = 0x04;
    at[9] = 0x00;
    at[10] = 0x00;
    at[11] = 0x00;
}

static void sk_emit_store(uint8_t* at, uint64_t* target, int rex, int modrm)
{
    at[0] = static_cast<uint8_t>(rex);
    at[1] = 0x89;
    at[2] = static_cast<uint8_t>(modrm);
    int32_t rip = (int32_t)(reinterpret_cast<uint8_t*>(target) - (at + 7));
    memcpy(at + 3, &rip, 4);
}

static uint8_t* sk_build_image(void)
{
    uint8_t* page = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!page)
        return nullptr;
    sk_write_prologue(page + 0x100, 0x40);
    uint8_t* c = page + 0x110;
    uint64_t* seen = reinterpret_cast<uint64_t*>(page + 0x800);
    sk_emit_store(c, &seen[0], 0x48, 0x0D);
    sk_emit_store(c + 7, &seen[1], 0x48, 0x15);
    sk_emit_store(c + 14, &seen[2], 0x4C, 0x05);
    c[21] = 0xC3;
    FlushInstructionCache(GetCurrentProcess(), page, 4096);
    return page;
}

static void sk_test_handler(void* base, void* table, void* dest)
{
    InterlockedIncrement(&sk_handler_calls);
    reinterpret_cast<void(*)(void*, void*, void*)>(sk_test_hook.trampoline)(base, table, dest);
}

static void sk_build_descriptor_set(uint8_t* arena, uint8_t* table, uint8_t* dest)
{
    memset(arena, 0, 0x10000);
    memset(table, 0, 0x100);
    memset(dest, 0, 0x8000);
    uint64_t* views_a = reinterpret_cast<uint64_t*>(arena + 0x40);
    uint64_t* views_c = reinterpret_cast<uint64_t*>(arena + 0x39c0);
    uint64_t* views_b = reinterpret_cast<uint64_t*>(arena + 0x540);
    views_a[1] = reinterpret_cast<uint64_t>(arena + 0x1000);
    views_c[2] = reinterpret_cast<uint64_t>(arena + 0x1100);
    views_b[3] = reinterpret_cast<uint64_t>(arena + 0x1200);
    uint64_t source = 0x200000000ull;
    memcpy(reinterpret_cast<void*>(arena + 0x1000 + 0x18), &source, 8);
    source = 0x200000040ull;
    memcpy(reinterpret_cast<void*>(arena + 0x1100 + 0x18), &source, 8);
    source = 0x200000080ull;
    memcpy(reinterpret_cast<void*>(arena + 0x1200 + 0x38), &source, 8);
    uint32_t* entries = reinterpret_cast<uint32_t*>(table + 0x18);
    entries[0] = 1u;
    entries[1] = 2u | (0x1800u << 11);
    entries[2] = 3u | (0x2800u << 11);
    table[0x0b] = 1;
    table[0x0d] = 1;
    table[0x0f] = 1;
}

int main()
{
    uint8_t* image = sk_build_image();
    if (!image)
        return 2;
    uint8_t* arena = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    uint8_t* table = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x100, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    uint8_t* dest = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x8000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    sk_build_descriptor_set(arena, table, dest);

    const sk_ring_target target = { 0x100u, 0x40u, 0x110u };
    const uint64_t image_base = reinterpret_cast<uint64_t>(image);
    CHECK(sk_ring_hook_install(image_base, &target, reinterpret_cast<void*>(&sk_test_handler), &sk_test_hook));
    CHECK(sk_test_hook.installed);
    typedef void(*sk_filler)(void*, void*, void*);
    sk_filler filler = reinterpret_cast<sk_filler>(image + 0x100);
    uint64_t* seen = reinterpret_cast<uint64_t*>(image + 0x800);
    filler(arena, table, dest);
    CHECK(InterlockedCompareExchange(&sk_handler_calls, 0, 0) == 1);
    CHECK(seen[0] == reinterpret_cast<uint64_t>(arena) + 0x40);
    CHECK(seen[1] == reinterpret_cast<uint64_t>(table));
    CHECK(seen[2] == reinterpret_cast<uint64_t>(dest));

    sk_record_count = 0;
    const uint32_t records = sk_ring_walk(arena, table, sk_record_visit, nullptr);
    CHECK(records == 3);
    CHECK(sk_record_count == 3);
    CHECK(sk_records[0].section == 0 && sk_records[0].offset == 0 && sk_records[0].source == 0x200000000ull);
    CHECK(sk_records[1].section == 1 && sk_records[1].cursor == 1 && sk_records[1].offset == 0x1800 && sk_records[1].source == 0x200000040ull);
    CHECK(sk_records[2].section == 2 && sk_records[2].cursor == 2 && sk_records[2].offset == 0x2800 && sk_records[2].source == 0x200000080ull);

    sk_ring_hook_remove(&sk_test_hook);
    CHECK(!sk_test_hook.installed);
    filler(arena, table, dest);
    CHECK(InterlockedCompareExchange(&sk_handler_calls, 0, 0) == 1);
    CHECK(seen[0] == reinterpret_cast<uint64_t>(arena) + 0x40);

    const sk_ring_target wrong = { 0x100u, 0x41u, 0x110u };
    CHECK(!sk_ring_hook_install(image_base, &wrong, reinterpret_cast<void*>(&sk_test_handler), &sk_test_hook));
    CHECK(!sk_test_hook.installed);

    printf("RH: failures=%d\n", sk_failures);
    return sk_failures ? 1 : 0;
}
