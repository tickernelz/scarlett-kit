#include <windows.h>
#include <stdint.h>

typedef struct _KIT_WINDOW
{
    UINT64 Base;
    UINT64 Size;
    UINT32 Index;
    UINT32 Reserved;
} KIT_WINDOW;

enum { FAKE_WINDOWS = 2, FAKE_WINDOW_BYTES = 16u * 1024u * 1024u };

static KIT_WINDOW g_windows[FAKE_WINDOWS];
static UINT32 g_window_count;

static void fa_ensure_windows(void)
{
    if (g_window_count)
        return;
    for (UINT32 i = 0; i < FAKE_WINDOWS; ++i)
    {
        void* mem = VirtualAlloc(NULL, FAKE_WINDOW_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!mem)
            return;
        g_windows[i].Base = (UINT64)(uintptr_t)mem;
        g_windows[i].Size = FAKE_WINDOW_BYTES;
        g_windows[i].Index = i;
        g_window_count = i + 1;
    }
}

static BOOL fa_window_of(UINT64 address, KIT_WINDOW* out)
{
    if (!out)
        return FALSE;
    memset(out, 0, sizeof(*out));
    fa_ensure_windows();
    for (UINT32 i = 0; i < g_window_count; ++i)
    {
        if (address >= g_windows[i].Base && address < g_windows[i].Base + g_windows[i].Size)
        {
            *out = g_windows[i];
            return TRUE;
        }
    }
    return FALSE;
}

__declspec(dllexport) PVOID WINAPI xmem_kit_arena_base(VOID)
{
    fa_ensure_windows();
    return g_window_count ? (PVOID)(uintptr_t)g_windows[0].Base : NULL;
}

__declspec(dllexport) SIZE_T WINAPI xmem_kit_arena_size(VOID)
{
    fa_ensure_windows();
    return g_window_count ? (SIZE_T)g_windows[0].Size : 0;
}

__declspec(dllexport) BOOL WINAPI xmem_kit_is_physical_address(PVOID address)
{
    KIT_WINDOW w;
    return fa_window_of((UINT64)(uintptr_t)address, &w);
}

__declspec(dllexport) ULONG_PTR WINAPI xmem_kit_page_of_address(PVOID address)
{
    KIT_WINDOW w;
    return fa_window_of((UINT64)(uintptr_t)address, &w) ? 1 : 0;
}

__declspec(dllexport) SIZE_T WINAPI xmem_kit_page_size(VOID)
{
    return 64u * 1024u;
}

__declspec(dllexport) PVOID WINAPI xmem_kit_resolve(ULONG_PTR page_number)
{
    fa_ensure_windows();
    return (page_number == 1 && g_window_count) ? (PVOID)(uintptr_t)g_windows[0].Base : NULL;
}

__declspec(dllexport) VOID WINAPI xmem_kit_stats(void* stats)
{
    (void)stats;
}

__declspec(dllexport) UINT32 WINAPI xmem_kit_window_count(VOID)
{
    fa_ensure_windows();
    return g_window_count;
}

static UINT32 g_block_window;
static UINT64 g_block_offset;

__declspec(dllexport) PVOID WINAPI XMemAlloc(SIZE_T size, ULONGLONG attributes)
{
    fa_ensure_windows();
    const UINT32 index = attributes == 0x04800004ull ? 1 : 0;
    if (index >= g_window_count || g_windows[index].Size < size + 4096)
        return NULL;
    g_block_window = index;
    g_block_offset = 0;
    return (PVOID)(uintptr_t)g_windows[index].Base;
}

__declspec(dllexport) VOID WINAPI XMemFree(PVOID address, ULONGLONG attributes)
{
    (void)address;
    (void)attributes;
    g_block_window = 0;
    g_block_offset = 0;
}

__declspec(dllexport) BOOL WINAPI xmem_kit_window_at(UINT32 index, KIT_WINDOW* out)
{
    fa_ensure_windows();
    if (!out || index >= g_window_count)
        return FALSE;
    *out = g_windows[index];
    return TRUE;
}

__declspec(dllexport) BOOL WINAPI xmem_kit_window_of(UINT64 address, KIT_WINDOW* out)
{
    return fa_window_of(address, out);
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(instance);
        fa_ensure_windows();
    }
    return TRUE;
}
