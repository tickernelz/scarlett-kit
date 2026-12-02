#ifndef SK_RING_HOOK_INC
#define SK_RING_HOOK_INC

struct sk_ring_target
{
    uint32_t rva_entry;
    uint32_t addend;
    uint32_t rva_continuation;
};

struct sk_ring_hook
{
    void* entry;
    void* trampoline;
    bool installed;
};

static void sk_ring_write_jump(uint8_t* at, const void* target)
{
    at[0] = 0x48;
    at[1] = 0xB8;
    memcpy(at + 2, &target, 8);
    at[10] = 0xFF;
    at[11] = 0xE0;
}

static bool sk_ring_range_readable(const uint8_t* begin, size_t bytes)
{
    const uint8_t* cursor = begin;
    const uint8_t* end = begin + bytes;
    while (cursor < end)
    {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery(cursor, &mbi, sizeof(mbi)))
            return false;
        if (mbi.State != MEM_COMMIT || mbi.Protect == PAGE_NOACCESS || (mbi.Protect & PAGE_GUARD))
            return false;
        const uint8_t* next = static_cast<const uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
        if (next <= cursor)
            return false;
        cursor = next;
    }
    return true;
}

static bool sk_ring_image_covers(uint64_t image, uint32_t rva)
{
    const IMAGE_DOS_HEADER* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return false;
    const IMAGE_NT_HEADERS* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return false;
    return nt->OptionalHeader.SizeOfImage >= rva + 12u;
}

static bool sk_ring_hook_install(uint64_t image_base, const sk_ring_target* t, void* handler, sk_ring_hook* out)
{
    out->installed = false;
    uint8_t* entry = reinterpret_cast<uint8_t*>(image_base + t->rva_entry);
    static const uint8_t tail[5] = { 0xE9, 0x04, 0x00, 0x00, 0x00 };
    if (!sk_ring_range_readable(entry, 12))
    {
        SK_RING_LOG("ring hook: the filler entry is not mapped, not patched");
        return false;
    }
    uint32_t addend = 0;
    memcpy(&addend, entry + 3, 4);
    if (entry[0] != 0x48 || entry[1] != 0x81 || entry[2] != 0xC1 || addend != t->addend || memcmp(entry + 7, tail, sizeof(tail)) != 0)
    {
        SK_RING_LOG("ring hook: the filler prologue does not match the recorded bytes, not patched");
        return false;
    }
    uint8_t* trampoline = reinterpret_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!trampoline)
    {
        SK_RING_LOG("ring hook: VirtualAlloc for the trampoline failed, not patched");
        return false;
    }
    memcpy(trampoline, entry, 7);
    void* continuation = reinterpret_cast<void*>(image_base + t->rva_continuation);
    sk_ring_write_jump(trampoline + 7, continuation);
    DWORD old = 0;
    if (!VirtualProtect(entry, 12, PAGE_EXECUTE_READWRITE, &old))
    {
        VirtualFree(trampoline, 0, MEM_RELEASE);
        SK_RING_LOG("ring hook: VirtualProtect on the filler failed, not patched");
        return false;
    }
    sk_ring_write_jump(entry, handler);
    VirtualProtect(entry, 12, old, &old);
    FlushInstructionCache(GetCurrentProcess(), entry, 12);
    FlushInstructionCache(GetCurrentProcess(), trampoline, 19);
    out->entry = entry;
    out->trampoline = trampoline;
    out->installed = true;
    return true;
}

static void sk_ring_hook_remove(sk_ring_hook* h)
{
    if (!h->installed)
        return;
    uint8_t saved[12];
    memcpy(saved, h->trampoline, 7);
    static const uint8_t tail[5] = { 0xE9, 0x04, 0x00, 0x00, 0x00 };
    memcpy(saved + 7, tail, sizeof(tail));
    DWORD old = 0;
    VirtualProtect(h->entry, 12, PAGE_EXECUTE_READWRITE, &old);
    memcpy(h->entry, saved, 12);
    VirtualProtect(h->entry, 12, old, &old);
    FlushInstructionCache(GetCurrentProcess(), h->entry, 12);
    VirtualFree(h->trampoline, 0, MEM_RELEASE);
    h->installed = false;
}

struct sk_ring_section
{
    uint32_t count_offset;
    uint32_t table_offset;
    uint32_t view_field;
};

static const sk_ring_section sk_ring_sections[3] =
{
    { 0x0b, 0x0040, 0x18 },
    { 0x0d, 0x39c0, 0x18 },
    { 0x0f, 0x0540, 0x38 },
};

typedef void (*sk_ring_visit)(uint32_t section, uint32_t index, uint32_t entry, uint32_t dest_offset, uint64_t source, void* context);

static uint64_t sk_ring_walk_view(const uint8_t* base, const sk_ring_section* section, uint32_t entry)
{
    const uint32_t index = entry & 0x7ffu;
    return *reinterpret_cast<const uint64_t*>(base + section->table_offset + (uint64_t)index * 8);
}

static uint32_t sk_ring_walk(const uint8_t* base, const uint8_t* table, sk_ring_visit visit, void* context)
{
    uint32_t records = 0;
    uint32_t cursor = 0;
    const uint32_t* entries = reinterpret_cast<const uint32_t*>(table + 0x18);
    for (int s = 0; s < 3; ++s)
    {
        const sk_ring_section* section = &sk_ring_sections[s];
        const uint32_t count = table[section->count_offset];
        if (!count)
            continue;
        uint64_t view = sk_ring_walk_view(base, section, entries[cursor]);
        uint64_t source = 0;
        if (view)
            memcpy(&source, reinterpret_cast<const void*>(view + section->view_field), 8);
        for (uint32_t i = 0; i < count; ++i, ++cursor)
        {
            const uint32_t entry = entries[cursor];
            uint64_t next_source = 0;
            if (i + 1 < count)
            {
                const uint64_t next_view = sk_ring_walk_view(base, section, entries[cursor + 1]);
                if (next_view)
                {
                    memcpy(&next_source, reinterpret_cast<const void*>(next_view + section->view_field), 8);
                    if (next_source)
                        __builtin_prefetch(reinterpret_cast<const void*>(next_source), 0, 2);
                }
            }
            if (source)
            {
                ++records;
                visit(s, cursor, entry, (entry >> 11) & 0x7fe0u, source, context);
            }
            source = next_source;
        }
    }
    return records;
}

#endif
