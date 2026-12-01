#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "addrinterface.h"

struct XgResourceDesc
{
    uint32_t Dimension;
    uint64_t Alignment;
    uint64_t Width;
    uint32_t Height;
    uint16_t DepthOrArraySize;
    uint16_t MipLevels;
    uint32_t Format;
    uint32_t SampleCount;
    uint32_t SampleQuality;
    uint32_t Layout;
    uint32_t MiscFlags;
};
static_assert(sizeof(XgResourceDesc) == 56, "XG_RESOURCE_DESC");

struct XgMipLayout
{
    uint64_t SizeBytes;
    uint64_t OffsetBytes;
    uint64_t Slice2DSizeBytes;
    uint32_t PitchPixels;
    uint32_t PitchBytes;
    uint32_t AlignmentBytes;
    uint32_t PaddedWidthElements;
    uint32_t PaddedHeightElements;
    uint32_t PaddedDepthOrArraySize;
    uint32_t WidthElements;
    uint32_t HeightElements;
    uint32_t WidthPixels;
    uint32_t HeightPixels;
    uint32_t DepthOrArraySize;
    uint32_t SampleCount;
    uint32_t SwizzleMode;
    uint64_t BankRotationAddressBitMask;
    uint64_t BankRotationBytesPerSlice;
    uint32_t SliceDepthElements;
    uint32_t IsMipTail;
    uint32_t MipTailOffsetElements;
};
static_assert(sizeof(XgMipLayout) == 112, "XG_MIPLEVEL_LAYOUT");

struct XgPlaneLayout
{
    uint32_t Usage;
    uint64_t SizeBytes;
    uint64_t SliceSizeBytes;
    uint64_t BaseOffsetBytes;
    uint64_t BaseAlignmentBytes;
    uint32_t BytesPerElement;
    uint32_t StandardMipCount;
    uint32_t MipTailMipCount;
    XgMipLayout MipLayout[15];
};
static_assert(sizeof(XgPlaneLayout) == 1736, "XG_PLANE_LAYOUT");

struct XgResourceLayout
{
    uint64_t SizeBytes;
    uint64_t BaseAlignmentBytes;
    uint32_t MipLevels;
    uint32_t Planes;
    XgPlaneLayout Plane[4];
    uint32_t Dimension;
};
static_assert(sizeof(XgResourceLayout) == 6976, "XG_RESOURCE_LAYOUT");

struct XgPackedMipDesc
{
    uint8_t NumStandardMips;
    uint8_t NumPackedMips;
    uint32_t NumTilesForPackedMips;
    uint32_t StartTileIndexInOverallResource;
};

struct XgTileShape
{
    uint32_t WidthInTexels;
    uint32_t HeightInTexels;
    uint32_t DepthInTexels;
};

struct XgSubresourceTiling
{
    uint32_t WidthInTiles;
    uint16_t HeightInTiles;
    uint16_t DepthInTiles;
    uint32_t StartTileIndexInOverallResource;
};

struct XgComputer
{
    virtual ULONG AddRef() = 0;
    virtual ULONG Release() = 0;
    virtual HRESULT GetResourceLayout(XgResourceLayout* layout) = 0;
    virtual UINT64 GetResourceSizeBytes() = 0;
    virtual UINT64 GetResourceBaseAlignmentBytes() = 0;
    virtual UINT64 GetMipLevelOffsetBytes(UINT32 plane, UINT32 mip) = 0;
    virtual UINT64 GetTexelElementOffsetBytes(UINT32 plane, UINT32 mip, UINT64 x, UINT32 y, UINT32 z, UINT32 sample, UINT32* bit) = 0;
    virtual HRESULT GetTexelCoordinate(UINT64 offset, UINT32* plane, UINT32* mip, UINT64* x, UINT32* y, UINT32* z, UINT32* sample) = 0;
    virtual HRESULT CopyIntoSubresource(void* tiled, UINT32 plane, UINT32 subresource, const void* linear, UINT32 rowPitch, UINT32 slicePitch) = 0;
    virtual HRESULT CopyFromSubresource(void* linear, UINT32 plane, UINT32 subresource, UINT32 sample, const void* tiled, UINT32 rowPitch, UINT32 slicePitch) = 0;
    virtual HRESULT GetResourceTiling(UINT32* tiles, XgPackedMipDesc* packed, XgTileShape* shape, UINT32* count, UINT32 first, XgSubresourceTiling* tilings) = 0;
};

typedef HRESULT (*CreateTextureComputerFn)(const XgResourceDesc*, XgComputer**);
typedef HRESULT (*SuggestSwizzleModeFn)(const XgResourceDesc*, UINT32, UINT32*);

struct Format
{
    uint32_t dxgi;
    uint32_t bytes;
    const char* name;
};

struct Extent
{
    uint32_t width;
    uint32_t height;
    uint32_t slices;
    uint32_t mips;
};

struct GpuRecord
{
    uint32_t magic;
    uint32_t width;
    uint32_t height;
    uint32_t bytes;
    uint32_t dxgi;
    uint32_t layout;
    uint32_t rowPitchBytes;
    uint32_t reserved;
    uint64_t sizeBytes;
};

static void* ADDR_API sysAlloc(const ADDR_ALLOCSYSMEM_INPUT* in)
{
    return std::malloc(in->sizeInBytes);
}

static ADDR_E_RETURNCODE ADDR_API sysFree(const ADDR_FREESYSMEM_INPUT* in)
{
    std::free(in->pVirtAddr);
    return ADDR_OK;
}

static uint32_t fullMips(uint32_t w, uint32_t h)
{
    uint32_t m = 1;
    while (w > 1 || h > 1)
    {
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
        ++m;
    }
    return m;
}

static uint8_t texelByte(uint32_t slice, uint32_t mip, uint32_t x, uint32_t y, uint32_t b)
{
    uint64_t v = (static_cast<uint64_t>(slice) << 56) ^ (static_cast<uint64_t>(mip) << 48) ^ (static_cast<uint64_t>(y) << 24) ^ x ^ (static_cast<uint64_t>(b) << 60);
    v ^= v >> 33;
    v *= 0xff51afd7ed558ccdull;
    v ^= v >> 29;
    v *= 0xc4ceb9fe1a85ec53ull;
    v ^= v >> 32;
    return static_cast<uint8_t>(v);
}

struct Totals
{
    unsigned cases = 0;
    unsigned layoutEqual = 0;
    unsigned layoutDiffer = 0;
    unsigned xgRejects = 0;
    unsigned addrRejects = 0;
    unsigned bothReject = 0;
    unsigned texelCases = 0;
    unsigned texelEqual = 0;
    uint64_t texels = 0;
    uint64_t texelMismatch = 0;
    unsigned roundTripEqual = 0;
    unsigned tilingConsistent = 0;
    unsigned releaseZero = 0;
    unsigned gpuDumps = 0;
};

int main(int argc, char** argv)
{
    const char* dllPath = argc > 1 ? argv[1] : "xg_xs.dll";
    const char* gpuDir = argc > 2 ? argv[2] : nullptr;
    HMODULE dll = LoadLibraryA(dllPath);
    if (!dll)
    {
        std::printf("cannot load %s (error %lu)\n", dllPath, GetLastError());
        return 2;
    }
    auto create = reinterpret_cast<CreateTextureComputerFn>(GetProcAddress(dll, "XGCreateTextureComputer"));
    auto suggest = reinterpret_cast<SuggestSwizzleModeFn>(GetProcAddress(dll, "XGSuggestSwizzleMode"));
    if (!create || !suggest)
    {
        std::printf("missing export: XGCreateTextureComputer=%p XGSuggestSwizzleMode=%p\n", reinterpret_cast<void*>(create), reinterpret_cast<void*>(suggest));
        return 2;
    }

    ADDR_CREATE_INPUT ci = {};
    ADDR_CREATE_OUTPUT co = {};
    ci.size = sizeof(ci);
    co.size = sizeof(co);
    ci.chipEngine = 0xD;
    ci.chipFamily = 143;
    ci.chipRevision = 41;
    ci.callbacks.allocSysMem = sysAlloc;
    ci.callbacks.freeSysMem = sysFree;
    ci.regValue.gbAddrConfig = 0x444;
    if (AddrCreate(&ci, &co) != ADDR_OK)
    {
        std::printf("AddrCreate failed\n");
        return 2;
    }
    ADDR_HANDLE addr = co.hLib;

    const Format formats[] = {
        {61, 1, "R8_UNORM"},
        {49, 2, "R8G8_UNORM"},
        {28, 4, "R8G8B8A8_UNORM"},
        {10, 8, "R16G16B16A16_FLOAT"},
        {2, 16, "R32G32B32A32_FLOAT"},
    };
    const Extent extents[] = {
        {256, 128, 1, 1},
        {3840, 2160, 1, 1},
        {1, 1, 1, 1},
        {100, 60, 1, 0},
        {257, 129, 1, 0},
        {1024, 1024, 1, 0},
        {64, 64, 6, 0},
        {512, 256, 4, 1},
    };
    const uint32_t layouts[] = {0x100, 0x101, 0x102, 0x105, 0x106, 0x109, 0x10a};

    Totals t;
    for (const Format& f : formats)
    {
        for (const Extent& e : extents)
        {
            uint32_t mips = e.mips ? e.mips : fullMips(e.width, e.height);
            XgResourceDesc probe = {};
            probe.Dimension = 3;
            probe.Width = e.width;
            probe.Height = e.height;
            probe.DepthOrArraySize = static_cast<uint16_t>(e.slices);
            probe.MipLevels = static_cast<uint16_t>(mips);
            probe.Format = f.dxgi;
            probe.SampleCount = 1;
            UINT32 suggested = 0;
            HRESULT sh = suggest(&probe, 0, &suggested);
            std::printf("suggest %s %ux%ux%u mips=%u -> hr=0x%08lx layout=0x%x\n", f.name, e.width, e.height, e.slices, mips, static_cast<unsigned long>(sh), suggested);
            for (uint32_t layout : layouts)
            {
                ++t.cases;
                XgResourceDesc d = probe;
                d.Layout = layout;
                XgComputer* c = nullptr;
                HRESULT hr = create(&d, &c);

                ADDR2_COMPUTE_SURFACE_INFO_INPUT ai = {};
                ADDR2_COMPUTE_SURFACE_INFO_OUTPUT ao = {};
                ADDR2_MIP_INFO mipInfo[16] = {};
                ai.size = sizeof(ai);
                ao.size = sizeof(ao);
                ai.flags.texture = 1;
                ai.swizzleMode = static_cast<AddrSwizzleMode>(layout & 0x1f);
                ai.resourceType = ADDR_RSRC_TEX_2D;
                ai.format = ADDR_FMT_INVALID;
                ai.bpp = f.bytes * 8;
                ai.width = e.width;
                ai.height = e.height;
                ai.numSlices = e.slices;
                ai.numMipLevels = mips;
                ai.numSamples = 1;
                ai.numFrags = 1;
                ao.pMipInfo = mipInfo;
                ADDR_E_RETURNCODE ar = Addr2ComputeSurfaceInfo(addr, &ai, &ao);

                char label[128];
                std::snprintf(label, sizeof(label), "%s %ux%ux%u mips=%u layout=0x%x", f.name, e.width, e.height, e.slices, mips, layout);
                if (FAILED(hr) || !c)
                {
                    if (ar != ADDR_OK)
                    {
                        ++t.bothReject;
                        std::printf("both-reject %s xg=0x%08lx addrlib=%d\n", label, static_cast<unsigned long>(hr), static_cast<int>(ar));
                    }
                    else
                    {
                        ++t.xgRejects;
                        std::printf("xg-rejects %s xg=0x%08lx addrlib-size=%llu\n", label, static_cast<unsigned long>(hr), static_cast<unsigned long long>(ao.surfSize));
                    }
                    continue;
                }
                if (ar != ADDR_OK)
                {
                    ++t.addrRejects;
                    std::printf("addrlib-rejects %s addrlib=%d xg-size=%llu\n", label, static_cast<int>(ar), static_cast<unsigned long long>(c->GetResourceSizeBytes()));
                    c->Release();
                    continue;
                }

                XgResourceLayout* xl = static_cast<XgResourceLayout*>(std::calloc(1, sizeof(XgResourceLayout)));
                HRESULT lh = c->GetResourceLayout(xl);
                const XgPlaneLayout& p = xl->Plane[0];
                std::string diff;
                auto field = [&](const char* name, uint64_t xg, uint64_t al) {
                    if (xg != al)
                    {
                        char b[160];
                        std::snprintf(b, sizeof(b), " %s xg=%llu addrlib=%llu", name, static_cast<unsigned long long>(xg), static_cast<unsigned long long>(al));
                        diff += b;
                    }
                };
                if (FAILED(lh))
                    diff += " GetResourceLayout-failed";
                field("size", xl->SizeBytes, ao.surfSize);
                field("align", xl->BaseAlignmentBytes, ao.baseAlign);
                field("slice", p.SliceSizeBytes, ao.sliceSize);
                field("bpe", p.BytesPerElement, f.bytes);
                field("mips", xl->MipLevels, mips);
                field("sizeSlot", c->GetResourceSizeBytes(), ao.surfSize);
                field("alignSlot", c->GetResourceBaseAlignmentBytes(), ao.baseAlign);
                for (uint32_t m = 0; m < mips; ++m)
                {
                    char n[48];
                    std::snprintf(n, sizeof(n), "mip%u.pitch", m);
                    field(n, p.MipLayout[m].PaddedWidthElements, mipInfo[m].pitch);
                    std::snprintf(n, sizeof(n), "mip%u.height", m);
                    field(n, p.MipLayout[m].PaddedHeightElements, mipInfo[m].height);
                    if (m < ao.firstMipIdInTail)
                    {
                        std::snprintf(n, sizeof(n), "mip%u.offset", m);
                        field(n, p.MipLayout[m].OffsetBytes, mipInfo[m].offset);
                    }
                }
                if (diff.empty())
                    ++t.layoutEqual;
                else
                {
                    ++t.layoutDiffer;
                    std::printf("layout-differs %s:%s\n", label, diff.c_str());
                }

                uint64_t size = c->GetResourceSizeBytes();
                bool doTexels = size <= (uint64_t(256) << 20);
                if (doTexels)
                {
                    ++t.texelCases;
                    std::vector<uint8_t> tiled(size, 0);
                    uint64_t mismatched = 0;
                    uint64_t count = 0;
                    bool roundTrip = true;
                    std::vector<uint8_t> mip0Linear;
                    for (uint32_t s = 0; s < e.slices; ++s)
                    {
                        for (uint32_t m = 0; m < mips; ++m)
                        {
                            uint32_t w = e.width >> m ? e.width >> m : 1;
                            uint32_t h = e.height >> m ? e.height >> m : 1;
                            uint32_t row = w * f.bytes;
                            std::vector<uint8_t> lin(static_cast<size_t>(row) * h);
                            for (uint32_t y = 0; y < h; ++y)
                                for (uint32_t x = 0; x < w; ++x)
                                    for (uint32_t b = 0; b < f.bytes; ++b)
                                        lin[static_cast<size_t>(y) * row + x * f.bytes + b] = texelByte(s, m, x, y, b);
                            UINT32 sub = m + s * mips;
                            HRESULT ch = c->CopyIntoSubresource(tiled.data(), 0, sub, lin.data(), row, row * h);
                            if (FAILED(ch))
                            {
                                std::printf("copy-into-failed %s sub=%u hr=0x%08lx\n", label, sub, static_cast<unsigned long>(ch));
                                mismatched += static_cast<uint64_t>(w) * h;
                                count += static_cast<uint64_t>(w) * h;
                                roundTrip = false;
                                continue;
                            }
                            if (s == 0 && m == 0)
                                mip0Linear = lin;
                            std::vector<uint8_t> back(lin.size(), 0);
                            HRESULT fh = c->CopyFromSubresource(back.data(), 0, sub, 0, tiled.data(), row, row * h);
                            if (FAILED(fh) || back != lin)
                                roundTrip = false;
                        }
                    }
                    for (uint32_t s = 0; s < e.slices; ++s)
                    {
                        for (uint32_t m = 0; m < mips; ++m)
                        {
                            uint32_t w = e.width >> m ? e.width >> m : 1;
                            uint32_t h = e.height >> m ? e.height >> m : 1;
                            for (uint32_t y = 0; y < h; ++y)
                            {
                                for (uint32_t x = 0; x < w; ++x)
                                {
                                    ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_INPUT ci2 = {};
                                    ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_OUTPUT co2 = {};
                                    ci2.size = sizeof(ci2);
                                    co2.size = sizeof(co2);
                                    ci2.x = x;
                                    ci2.y = y;
                                    ci2.slice = s;
                                    ci2.mipId = m;
                                    ci2.swizzleMode = ai.swizzleMode;
                                    ci2.flags.texture = 1;
                                    ci2.resourceType = ADDR_RSRC_TEX_2D;
                                    ci2.bpp = f.bytes * 8;
                                    ci2.unalignedWidth = e.width;
                                    ci2.unalignedHeight = e.height;
                                    ci2.numSlices = e.slices;
                                    ci2.numMipLevels = mips;
                                    ci2.numSamples = 1;
                                    ci2.numFrags = 1;
                                    ++count;
                                    bool same = Addr2ComputeSurfaceAddrFromCoord(addr, &ci2, &co2) == ADDR_OK && co2.addr + f.bytes <= size;
                                    for (uint32_t b = 0; same && b < f.bytes; ++b)
                                        same = tiled[co2.addr + b] == texelByte(s, m, x, y, b);
                                    if (!same)
                                        ++mismatched;
                                }
                            }
                        }
                    }
                    t.texels += count;
                    t.texelMismatch += mismatched;
                    if (mismatched == 0)
                        ++t.texelEqual;
                    else
                        std::printf("texel-differs %s: %llu of %llu elements at a different address\n", label, static_cast<unsigned long long>(mismatched), static_cast<unsigned long long>(count));
                    if (roundTrip)
                        ++t.roundTripEqual;
                    else
                        std::printf("round-trip-differs %s\n", label);

                    bool gpuMode = layout == 0x100 || layout == 0x109 || layout == 0x10a;
                    if (gpuDir && gpuMode && e.slices == 1 && mips == 1 && (f.bytes == 1 || f.bytes == 4) && !mip0Linear.empty())
                    {
                        char path[MAX_PATH];
                        std::snprintf(path, sizeof(path), "%s\\xg_%u_%ux%u_%x.bin", gpuDir, f.dxgi, e.width, e.height, layout);
                        FILE* out = std::fopen(path, "wb");
                        if (out)
                        {
                            GpuRecord rec = {0x31475858u, e.width, e.height, f.bytes, f.dxgi, layout, p.MipLayout[0].PitchBytes, 0, size};
                            std::fwrite(&rec, sizeof(rec), 1, out);
                            std::fwrite(tiled.data(), 1, size, out);
                            std::fwrite(mip0Linear.data(), 1, mip0Linear.size(), out);
                            std::fclose(out);
                            ++t.gpuDumps;
                        }
                    }
                }

                UINT32 tiles = 0;
                XgPackedMipDesc packed = {};
                XgTileShape shape = {};
                UINT32 subCount = 0;
                HRESULT th = c->GetResourceTiling(&tiles, &packed, &shape, &subCount, 0, nullptr);
                if (SUCCEEDED(th) && tiles == (size + 0xffff) / 0x10000)
                    ++t.tilingConsistent;
                else
                    std::printf("tiling %s hr=0x%08lx tiles=%u size=%llu\n", label, static_cast<unsigned long>(th), tiles, static_cast<unsigned long long>(size));
                if (c->Release() == 0)
                    ++t.releaseZero;
                std::free(xl);
            }
        }
    }
    AddrDestroy(addr);
    unsigned placed = t.cases - t.xgRejects - t.addrRejects - t.bothReject;
    std::printf("summary cases=%u placed-by-both=%u layout-equal=%u layout-differ=%u xg-rejects=%u addrlib-rejects=%u both-reject=%u\n",
        t.cases, placed, t.layoutEqual, t.layoutDiffer, t.xgRejects, t.addrRejects, t.bothReject);
    std::printf("summary texel-cases=%u texel-equal=%u elements=%llu elements-at-other-address=%llu round-trip-equal=%u tiling-consistent=%u release-zero=%u gpu-dumps=%u\n",
        t.texelCases, t.texelEqual, static_cast<unsigned long long>(t.texels), static_cast<unsigned long long>(t.texelMismatch), t.roundTripEqual, t.tilingConsistent, t.releaseZero, t.gpuDumps);
    return (t.layoutDiffer == 0 && t.texelMismatch == 0 && t.xgRejects == 0 && t.addrRejects == 0) ? 0 : 1;
}
