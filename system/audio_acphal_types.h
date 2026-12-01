#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include "audio_apu_heap.h"

#define ACP_ERROR(code) MAKE_HRESULT(SEVERITY_ERROR, 0xAC8, code)
#define ACP_E_ALREADY_ALLOCATED ACP_ERROR(0x001)
#define ACP_E_NOT_ALLOCATED ACP_ERROR(0x002)
#define ACP_E_QUEUE_FULL ACP_ERROR(0x003)
#define ACP_E_INVALID_COMMAND ACP_ERROR(0x004)
#define ACP_E_ALREADY_CONNECTED ACP_ERROR(0x009)
#define ACP_E_NOT_CONNECTED ACP_ERROR(0x00a)
#define ACP_E_STILL_CONNECTED ACP_ERROR(0x010)

typedef UINT32 ACP_COMMAND_TYPE;

typedef struct IAcpHal IAcpHal;

typedef struct IAcpHalVtbl {
    HRESULT (WINAPI* Connect)(IAcpHal* self, UINT32 numCommands, UINT32 numMessages);
    HRESULT (WINAPI* Disconnect)(IAcpHal* self);
    HRESULT (WINAPI* SubmitCommand)(IAcpHal* self, ACP_COMMAND_TYPE command, UINT64 commandId, UINT32 audioFrame, const void* data, APU_ADDRESS notification);
    bool (WINAPI* PopMessage)(IAcpHal* self, void* message);
    UINT32 (WINAPI* GetNumMessages)(IAcpHal* self);
    void (WINAPI* Release)(IAcpHal* self);
} IAcpHalVtbl;

struct IAcpHal {
    const IAcpHalVtbl* vtbl;
    bool connected;
};

typedef struct SHAPE_CONTEXTS {
    UINT8 opaque[256];
} SHAPE_CONTEXTS;

HRESULT WINAPI AcpHalCreate(IAcpHal** acp);
HRESULT WINAPI AcpHalAllocateShapeContexts(SHAPE_CONTEXTS* contextArrays);
HRESULT WINAPI AcpHalReleaseShapeContexts(void);
