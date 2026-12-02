#include <string.h>
#include "audio_acphal_types.h"

#define SHAPE_CONTEXT_ALIGNMENT 64u

static const UINT32 gShapeContextSize[SHAPE_CONTEXT_TYPE_COUNT] = {32, 160, 32, 16, 64, 32};
static const UINT32 gShapeContextMaximum[SHAPE_CONTEXT_TYPE_COUNT] = {4096, 4096, 4096, 4096, 512, 3584};

static SRWLOCK gAcpLock = SRWLOCK_INIT;
static bool gAcpShapeContextsAllocated;
static void* gAcpShapeArrays[SHAPE_CONTEXT_TYPE_COUNT];
static volatile LONG gAcpConnections;

static HRESULT WINAPI AcpHalConnect(IAcpHal* self, UINT32 numCommands, UINT32 numMessages)
{
    (void)numMessages;
    if (numCommands == 0) return E_INVALIDARG;
    if (self->connected) return ACP_E_ALREADY_CONNECTED;
    self->connected = true;
    InterlockedIncrement(&gAcpConnections);
    return S_OK;
}

static HRESULT WINAPI AcpHalDisconnect(IAcpHal* self)
{
    if (!self->connected) return ACP_E_NOT_CONNECTED;
    self->connected = false;
    InterlockedDecrement(&gAcpConnections);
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
    if (self->connected) InterlockedDecrement(&gAcpConnections);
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

static void AcpFreeShapeArrays(void** arrays)
{
    for (int i = 0; i < SHAPE_CONTEXT_TYPE_COUNT; i++) {
        if (arrays[i]) ApuFree(arrays[i]);
        arrays[i] = NULL;
    }
}

HRESULT WINAPI AcpHalAllocateShapeContexts(SHAPE_CONTEXTS* contextArrays)
{
    const UINT32* counts;
    void* arrays[SHAPE_CONTEXT_TYPE_COUNT] = {0};
    APU_ADDRESS addresses[SHAPE_CONTEXT_TYPE_COUNT] = {0};
    HRESULT hr;

    if (!contextArrays) return E_INVALIDARG;
    counts = contextArrays->numContexts;
    for (int i = 0; i < SHAPE_CONTEXT_TYPE_COUNT; i++)
        if (counts[i] > gShapeContextMaximum[i]) return E_INVALIDARG;
    if ((counts[SHAPE_CONTEXT_SRC] || counts[SHAPE_CONTEXT_PCM]) && counts[SHAPE_CONTEXT_SRC] != counts[SHAPE_CONTEXT_XMA] + counts[SHAPE_CONTEXT_PCM])
        return E_INVALIDARG;

    hr = ApuEnsureHeap();
    if (FAILED(hr)) return hr;

    AcquireSRWLockExclusive(&gAcpLock);
    if (gAcpShapeContextsAllocated) {
        hr = ACP_E_ALREADY_ALLOCATED;
        goto done;
    }
    for (int i = 0; i < SHAPE_CONTEXT_TYPE_COUNT; i++) {
        UINT32 bytes = counts[i] * gShapeContextSize[i];
        if (bytes == 0) continue;
        hr = ApuAlloc(&arrays[i], &addresses[i], bytes, SHAPE_CONTEXT_ALIGNMENT, APU_ALLOC_NONCACHED);
        if (FAILED(hr)) {
            AcpFreeShapeArrays(arrays);
            memset(addresses, 0, sizeof addresses);
            break;
        }
        memset(arrays[i], 0, bytes);
    }
    if (SUCCEEDED(hr)) {
        memcpy(gAcpShapeArrays, arrays, sizeof arrays);
        gAcpShapeContextsAllocated = true;
    }
    memcpy(contextArrays->contextArray, arrays, sizeof arrays);
    memcpy(contextArrays->apuContextArray, addresses, sizeof addresses);

done:
    ReleaseSRWLockExclusive(&gAcpLock);
    return hr;
}

HRESULT WINAPI AcpHalReleaseShapeContexts(void)
{
    HRESULT hr = S_OK;

    AcquireSRWLockExclusive(&gAcpLock);
    if (!gAcpShapeContextsAllocated) hr = ACP_E_NOT_ALLOCATED;
    else if (InterlockedCompareExchange(&gAcpConnections, 0, 0) > 0) hr = ACP_E_STILL_CONNECTED;
    else {
        AcpFreeShapeArrays(gAcpShapeArrays);
        gAcpShapeContextsAllocated = false;
    }
    ReleaseSRWLockExclusive(&gAcpLock);
    return hr;
}
