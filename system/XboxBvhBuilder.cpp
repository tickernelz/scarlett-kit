#include "graphics_bvh_types.h"

extern "C" __declspec(dllimport) void* __stdcall GetModuleHandleA(const char* name);
extern "C" __declspec(dllimport) void* __stdcall LoadLibraryA(const char* name);
extern "C" __declspec(dllimport) void* __stdcall GetProcAddress(void* module, const char* name);

namespace {

typedef long (*sk_pfn_rt_prebuild)(void* device, const void* inputs, const void* stream, void* out_info);
typedef long (*sk_pfn_rt_build_batched)(void* list, unsigned count, const void* descs);
typedef long (*sk_pfn_rt_copy)(void* list, unsigned long long dst, unsigned long long src, unsigned mode);
typedef void (*sk_pfn_rt_stats)(void* out_16_u64);

constexpr unsigned long long kPrebuildUpperBound = 32ull * 1024ull * 1024ull;

struct shim_api
{
    sk_pfn_rt_prebuild prebuild;
    sk_pfn_rt_build_batched build_batched;
    sk_pfn_rt_copy copy;
    sk_pfn_rt_stats stats;
};

shim_api g_shim;
bool g_shim_tried;
unsigned g_prebuild_calls;
unsigned g_build_calls;

char* append_text(char* p, const char* text)
{
    while (*text)
        *p++ = *text++;
    return p;
}

char* append_number(char* p, unsigned long long value)
{
    char digits[24];
    int count = 0;
    do
    {
        digits[count++] = static_cast<char>('0' + static_cast<int>(value % 10ull));
        value /= 10ull;
    } while (value);
    while (count)
        *p++ = digits[--count];
    return p;
}

char* append_hex(char* p, unsigned long long value)
{
    char digits[24];
    int count = 0;
    do
    {
        const int nibble = static_cast<int>(value & 0xfull);
        digits[count++] = static_cast<char>(nibble < 10 ? '0' + nibble : 'a' + (nibble - 10));
        value >>= 4;
    } while (value);
    *p++ = '0';
    *p++ = 'x';
    while (count)
        *p++ = digits[--count];
    return p;
}

void log_line(const char* a, const char* b, const char* c, unsigned long long v0, unsigned long long v1, unsigned long long v2, bool hex_head)
{
    char line[352];
    char* p = append_text(line, "scarlett-kit: ");
    p = append_text(p, a);
    p = append_text(p, b);
    p = append_text(p, c);
    if (hex_head)
        p = append_hex(p, v0);
    else
        p = append_number(p, v0);
    p = append_text(p, " ");
    p = append_number(p, v1);
    p = append_text(p, " ");
    p = append_number(p, v2);
    p = append_text(p, "\n");
    *p = 0;
    OutputDebugStringA(line);
}

void log_plain(const char* text)
{
    OutputDebugStringA(text);
}

shim_api* resolve_shim()
{
    if (g_shim_tried)
        return g_shim.prebuild && g_shim.build_batched && g_shim.copy ? &g_shim : nullptr;
    g_shim_tried = true;
    void* module = GetModuleHandleA("d3d12_xs.dll");
    if (!module)
        module = LoadLibraryA("d3d12_xs.dll");
    if (!module)
    {
        log_plain("scarlett-kit: XboxBvhBuilder cannot reach d3d12_xs.dll, the BVH build path stays unsupported\n");
        return nullptr;
    }
    g_shim.prebuild = reinterpret_cast<sk_pfn_rt_prebuild>(GetProcAddress(module, "sk_rt_prebuild_info"));
    g_shim.build_batched = reinterpret_cast<sk_pfn_rt_build_batched>(GetProcAddress(module, "sk_rt_build_batched"));
    g_shim.copy = reinterpret_cast<sk_pfn_rt_copy>(GetProcAddress(module, "sk_rt_copy_as"));
    g_shim.stats = reinterpret_cast<sk_pfn_rt_stats>(GetProcAddress(module, "sk_rt_stats"));
    if (g_shim.prebuild && g_shim.build_batched && g_shim.copy)
        return &g_shim;
    log_plain("scarlett-kit: XboxBvhBuilder found d3d12_xs.dll but not its raytracing entry points, the BVH build path stays unsupported\n");
    return nullptr;
}

void zero_info(D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* info)
{
    info->ResultDataMaxSizeInBytes = 0;
    info->ScratchDataSizeInBytes = 0;
    info->UpdateScratchDataSizeInBytes = 0;
}

}

XboxBvhBuilder::XboxBvhBuilder(ID3D12Device11* device, bool flag)
    : device(device), flag(flag), morton64(false)
{
}

XboxBvhBuilder::~XboxBvhBuilder()
{
    device = nullptr;
    flag = false;
    morton64 = false;
}

void XboxBvhBuilder::Set64BitMortonCodes(bool enabled)
{
    morton64 = enabled;
}

void XboxBvhBuilder::BuildRaytracingAccelerationStructureBatched2X(ID3D12GraphicsCommandList6* list, UINT32 count, const D3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2* descs)
{
    if (!count || !descs)
        return;
    shim_api* api = resolve_shim();
    if (!api)
    {
        SCARLETT_KIT_UNSUPPORTED("XboxBvhBuilder::BuildRaytracingAccelerationStructureBatched2X");
        return;
    }
    const long hr = api->build_batched(list, count, descs);
    const unsigned call = ++g_build_calls;
    if (call == 1 || (call % 64u) == 0)
    {
        unsigned long long counters[16];
        for (int i = 0; i < 16; ++i)
            counters[i] = 0;
        if (api->stats)
            api->stats(counters);
        log_line("XboxBvhBuilder build batched: calls=", "", "", call, counters[3], counters[10], false);
        if (hr != 0)
            log_line("XboxBvhBuilder build batched returned hr=", "", " after ", static_cast<unsigned long long>(hr) & 0xffffffffull, counters[3], counters[10], true);
    }
}

void XboxBvhBuilder::CopyRaytracingAccelerationStructure(ID3D12GraphicsCommandList4* list, UINT64 dst, UINT64 src, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE mode)
{
    shim_api* api = resolve_shim();
    if (!api)
    {
        SCARLETT_KIT_UNSUPPORTED("XboxBvhBuilder::CopyRaytracingAccelerationStructure");
        return;
    }
    const long hr = api->copy(list, dst, src, static_cast<unsigned>(mode));
    if (hr != 0)
        log_line("XboxBvhBuilder copy raytracing mode=", "", " refused hr=", static_cast<unsigned long long>(mode), static_cast<unsigned long long>(hr) & 0xffffffffull, 0, false);
}

void XboxBvhBuilder::GetRaytracingAccelerationStructurePrebuildInfo(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS* inputs, const D3D12XBOX_XDXR_STREAM_DESC* stream, D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO* info)
{
    if (!info)
        return;
    zero_info(info);
    shim_api* api = resolve_shim();
    if (api)
    {
        const long hr = api->prebuild(device, inputs, stream, info);
        if (hr == 0 && (info->ResultDataMaxSizeInBytes || info->ScratchDataSizeInBytes))
        {
            const unsigned call = ++g_prebuild_calls;
            if (call <= 8 || (call % 64u) == 0)
                log_line("XboxBvhBuilder prebuild answered: calls=", "", "", call, info->ResultDataMaxSizeInBytes, info->ScratchDataSizeInBytes, false);
            return;
        }
        zero_info(info);
        log_line("XboxBvhBuilder prebuild not answered by the PC device (hr=", "", ") falling back to the 32 MiB upper bound", static_cast<unsigned long long>(hr) & 0xffffffffull, 0, 0, true);
    }
    else
    {
        log_plain("scarlett-kit: XboxBvhBuilder prebuild without a PC path, using the 32 MiB upper bound\n");
    }
    info->ResultDataMaxSizeInBytes = kPrebuildUpperBound;
    info->ScratchDataSizeInBytes = kPrebuildUpperBound;
    info->UpdateScratchDataSizeInBytes = kPrebuildUpperBound;
}

HRESULT XboxBvhBuilder::RehydrateRaytracingAccelerationStructureBatched2X(ID3D12GraphicsCommandList8* list, UINT32 count, const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC* descs, const UINT64* memory)
{
    (void)list; (void)count; (void)descs; (void)memory;
    static bool logged = false;
    if (!logged)
    {
        logged = true;
        log_plain("scarlett-kit: XboxBvhBuilder rehydrate needs the console serialized BVH format, which no PC driver can deserialize; E_NOTIMPL\n");
    }
    return E_NOTIMPL;
}
