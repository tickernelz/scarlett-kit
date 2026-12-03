#include <stdio.h>
#include <string.h>
#include <windows.h>

typedef void (*ctor_fn)(void* self, void* device, unsigned char driver_only);
typedef void (*dtor_fn)(void* self);
typedef void (*morton_fn)(void* self, unsigned char enabled);

static const char* names[] = {
    "??0XboxBvhBuilder@@QEAA@PEAUID3D12Device11@@_N@Z",
    "??1XboxBvhBuilder@@QEAA@XZ",
    "?BuildRaytracingAccelerationStructureBatched2X@XboxBvhBuilder@@QEAAXPEAUID3D12GraphicsCommandList6@@IPEBUD3D12XBOX_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_BATCHED_DESC2@@@Z",
    "?CopyRaytracingAccelerationStructure@XboxBvhBuilder@@QEAAXPEAUID3D12GraphicsCommandList4@@_K1W4D3D12_RAYTRACING_ACCELERATION_STRUCTURE_COPY_MODE@@@Z",
    "?GetRaytracingAccelerationStructurePrebuildInfo@XboxBvhBuilder@@QEAAXPEBUD3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS@@PEBUD3D12XBOX_XDXR_STREAM_DESC@@PEAUD3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO@@@Z",
    "?RehydrateRaytracingAccelerationStructureBatched2X@XboxBvhBuilder@@QEAAJPEAUID3D12GraphicsCommandList8@@IPEBUD3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC@@PEB_K@Z",
    "?Set64BitMortonCodes@XboxBvhBuilder@@QEAAX_N@Z",
};

int main(int argc, char** argv)
{
    HMODULE dll = LoadLibraryA(argc > 1 ? argv[1] : "XboxBvhBuilder.dll");
    int bad = 0;
    if (!dll) {
        printf("FAIL load err=%lu\n", GetLastError());
        return 1;
    }
    void* fn[7];
    for (int i = 0; i < 7; i++) {
        fn[i] = (void*)GetProcAddress(dll, names[i]);
        if (!fn[i]) {
            printf("FAIL missing %s\n", names[i]);
            bad = 1;
        }
    }
    if (bad)
        return 1;

    unsigned char block[32];
    memset(block, 0xA5, sizeof block);
    void* const device = (void*)(size_t)0x1122334455667788ULL;
    ((ctor_fn)fn[0])(block, device, 1);
    if (*(void**)block != device) { printf("FAIL device not stored\n"); bad = 1; }
    if (block[8] != 0) { printf("FAIL morton64 not clear after ctor\n"); bad = 1; }
    for (int i = 9; i < 24; i++)
        if (block[i] != 0) { printf("FAIL reserved[%d]=%02x not zero\n", i - 9, block[i]); bad = 1; }
    for (int i = 24; i < 32; i++)
        if (block[i] != 0xA5) { printf("FAIL canary at %d damaged\n", i); bad = 1; }

    ((morton_fn)fn[6])(block, 1);
    if (block[8] != 1) { printf("FAIL Set64BitMortonCodes(true) left %02x\n", block[8]); bad = 1; }
    ((morton_fn)fn[6])(block, 0);
    if (block[8] != 0) { printf("FAIL Set64BitMortonCodes(false) left %02x\n", block[8]); bad = 1; }
    ((morton_fn)fn[6])(block, 1);
    for (int i = 24; i < 32; i++)
        if (block[i] != 0xA5) { printf("FAIL canary at %d damaged after Set64BitMortonCodes\n", i); bad = 1; }

    {
        struct { unsigned long long result, scratch, update; } info;
        typedef void (*prebuild_fn)(void* self, const void* inputs, const void* stream, void* info);
        memset(&info, 0, sizeof info);
        ((prebuild_fn)fn[4])(block, NULL, NULL, &info);
        if (info.result == 0 || info.scratch == 0 || info.update == 0) {
            printf("FAIL prebuild sizes must be non-zero, got %llu %llu %llu\n", info.result, info.scratch, info.update);
            bad = 1;
        }
        ((prebuild_fn)fn[4])(block, NULL, NULL, NULL);
    }

    ((dtor_fn)fn[1])(block);
    if (*(void**)block != NULL || block[8] != 0) { printf("FAIL dtor left device/morton64 set\n"); bad = 1; }

    printf("%s: 7 exports, Set64BitMortonCodes stores the flag at offset 8, bytes 9..23 stay zero, 24-byte object, canary intact\n", bad ? "FAIL" : "OK");
    FreeLibrary(dll);
    return bad;
}
