#include "audio_xdsp_types.h"
#include <stdbool.h>

static bool XDspOutputInRange(XDSPStream* stream, const float* output, uint32_t floats)
{
    const UINT8* begin = (const UINT8*)stream->client->baseBuffer;
    const UINT8* end = begin + stream->client->baseBufferLength;
    const UINT8* first = (const UINT8*)output;
    const UINT8* last = first + (SIZE_T)floats * sizeof(float);
    return first >= begin && last <= end && last >= first;
}

HRESULT WINAPI XDspConnectWithMaximumStreamLimit(float* baseBuffer, uint32_t baseBufferLength, uint32_t aggregateImpulseResponseInSeconds, uint32_t maximumStreamCount, uint32_t maximumChannelCount, XDspClientHandle* handle)
{
    XDspClientHandle client;

    (void)aggregateImpulseResponseInSeconds;
    (void)maximumChannelCount;
    if (!handle) return E_POINTER;
    *handle = NULL;
    if (!baseBuffer || baseBufferLength == 0 || maximumStreamCount == 0) return E_INVALIDARG;

    client = (XDspClientHandle)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(XDSPClient));
    if (!client) return E_OUTOFMEMORY;

    client->baseBuffer = baseBuffer;
    client->baseBufferLength = baseBufferLength;
    client->maximumStreamCount = maximumStreamCount;

    *handle = client;
    return S_OK;
}

HRESULT WINAPI XDspActivate(XDspClientHandle clientHandle, const XDspActivationParameters* params, XDspStatus** status, XDspStreamHandle* streamHandle)
{
    XDspStreamHandle stream;

    if (!status || !streamHandle) return E_POINTER;
    *status = NULL;
    *streamHandle = NULL;
    if (!clientHandle || !params) return E_INVALIDARG;
    if (clientHandle->activeStreamCount >= clientHandle->maximumStreamCount) return XDSP_E_NO_DEVICE_RESOURCES;

    stream = (XDspStreamHandle)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(XDSPStream));
    if (!stream) return E_OUTOFMEMORY;

    stream->client = clientHandle;
    stream->blockFrameCount = params->blockFrameCount;
    stream->channelCount = params->channelCount;
    clientHandle->activeStreamCount++;

    *status = &stream->status;
    *streamHandle = stream;
    return S_OK;
}

HRESULT WINAPI XDspSubmitCommand(XDspStreamHandle handle, const XDspCommand* command, uint32_t* commandSequence)
{
    if (!handle) return E_INVALIDARG;
    handle->status.lastSubmittedCommandSequence++;
    if (commandSequence) *commandSequence = handle->status.lastSubmittedCommandSequence;
    if (command && command->outputBlockBuffer) {
        uint32_t floats = handle->blockFrameCount * handle->channelCount;
        uint32_t i;
        if (XDspOutputInRange(handle, command->outputBlockBuffer, floats)) {
            for (i = 0; i < floats; i++) command->outputBlockBuffer[i] = 0.0f;
        } else {
            OutputDebugStringA("scarlett-kit: XDspSubmitCommand output block lies outside the registered buffer; left untouched\n");
        }
    }
    return S_OK;
}

HRESULT WINAPI XDspDeactivate(XDspStreamHandle handle)
{
    if (!handle) return E_INVALIDARG;
    if (handle->client) handle->client->activeStreamCount--;
    HeapFree(GetProcessHeap(), 0, handle);
    return S_OK;
}

HRESULT WINAPI XDspDisconnect(XDspClientHandle handle)
{
    if (!handle) return E_INVALIDARG;
    if (handle->activeStreamCount != 0) return XDSP_E_NOT_ALL_HANDLES_DEACTIVATED;
    HeapFree(GetProcessHeap(), 0, handle);
    return S_OK;
}
