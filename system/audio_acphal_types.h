#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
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

enum {
    SHAPE_CONTEXT_SRC,
    SHAPE_CONTEXT_EQCOMP,
    SHAPE_CONTEXT_FILTVOL,
    SHAPE_CONTEXT_DMA,
    SHAPE_CONTEXT_XMA,
    SHAPE_CONTEXT_PCM,
    SHAPE_CONTEXT_TYPE_COUNT
};

typedef struct SHAPE_CONTEXTS {
    UINT32 numContexts[SHAPE_CONTEXT_TYPE_COUNT];
    void* contextArray[SHAPE_CONTEXT_TYPE_COUNT];
    APU_ADDRESS apuContextArray[SHAPE_CONTEXT_TYPE_COUNT];
} SHAPE_CONTEXTS;

_Static_assert(sizeof(SHAPE_CONTEXTS) == 0x60, "SHAPE_CONTEXTS must match evidence/gdk/acphal.h");
_Static_assert(offsetof(SHAPE_CONTEXTS, contextArray) == 0x18, "SHAPE_CONTEXTS array pointers must match evidence/gdk/acphal.h");
_Static_assert(offsetof(SHAPE_CONTEXTS, apuContextArray) == 0x48, "SHAPE_CONTEXTS APU addresses must match evidence/gdk/acphal.h");

HRESULT WINAPI AcpHalCreate(IAcpHal** acp);
HRESULT WINAPI AcpHalAllocateShapeContexts(SHAPE_CONTEXTS* contextArrays);
HRESULT WINAPI AcpHalReleaseShapeContexts(void);
