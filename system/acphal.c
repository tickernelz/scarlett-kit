#include "audio_acphal_types.h"

static bool gAcpShapeContextsAllocated;

static HRESULT WINAPI AcpHalConnect(IAcpHal* self, UINT32 numCommands, UINT32 numMessages)
{
    (void)numMessages;
    if (numCommands == 0) return E_INVALIDARG;
    if (self->connected) return ACP_E_ALREADY_CONNECTED;
    self->connected = true;
    return S_OK;
}

static HRESULT WINAPI AcpHalDisconnect(IAcpHal* self)
{
    if (!self->connected) return ACP_E_NOT_CONNECTED;
    self->connected = false;
    return S_OK;
}

static HRESULT WINAPI AcpHalSubmitCommand(IAcpHal* self, ACP_COMMAND_TYPE command, UINT64 commandId, UINT32 audioFrame, const void* data, APU_ADDRESS notification)
{
    (void)command; (void)commandId; (void)audioFrame; (void)data; (void)notification;
    if (!self->connected) return ACP_E_NOT_CONNECTED;
    return S_OK;
}

static bool WINAPI AcpHalPopMessage(IAcpHal* self, void* message)
{
    (void)self; (void)message;
    return false;
}

static UINT32 WINAPI AcpHalGetNumMessages(IAcpHal* self)
{
    (void)self;
    return 0;
}

static void WINAPI AcpHalRelease(IAcpHal* self)
{
    HeapFree(GetProcessHeap(), 0, self);
}

static const IAcpHalVtbl gAcpHalVtbl = {
    AcpHalConnect, AcpHalDisconnect, AcpHalSubmitCommand, AcpHalPopMessage, AcpHalGetNumMessages, AcpHalRelease
};

HRESULT WINAPI AcpHalCreate(IAcpHal** acp)
{
    IAcpHal* hal;

    if (!acp) return E_POINTER;
    *acp = NULL;

    hal = (IAcpHal*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(IAcpHal));
    if (!hal) return E_OUTOFMEMORY;
    hal->vtbl = &gAcpHalVtbl;
    *acp = hal;
    return S_OK;
}

HRESULT WINAPI AcpHalAllocateShapeContexts(SHAPE_CONTEXTS* contextArrays)
{
    if (!contextArrays) return E_INVALIDARG;
    OutputDebugStringA("scarlett-kit: AcpHalAllocateShapeContexts is not implemented on PC\n");
    return E_NOTIMPL;
}

HRESULT WINAPI AcpHalReleaseShapeContexts(void)
{
    if (!gAcpShapeContextsAllocated) return ACP_E_NOT_ALLOCATED;
    gAcpShapeContextsAllocated = false;
    return S_OK;
}
