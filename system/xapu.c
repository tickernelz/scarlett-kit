#include "audio_xapu_types.h"
#include "../survey/survey.h"

#define XAPU_MAX_STREAM_COUNT 500u
#define XAPU_MAX_QUEUED_COMMANDS_PER_STREAM 16u
#define XAPU_CONNECT_KNOWN_OPTIONS 0xFu

static bool XApuOutputFrameCountIsValid(uint32_t processType, uint32_t frames)
{
    if (processType == XAPU_PROCESS_DECODE_OPUS) return frames == 0;
    return frames == 256 || frames == 480 || frames == 512 || frames == 960 || frames == 1024;
}

static bool XApuConnectParametersAreValid(const XApuConnectInputParameters* params)
{
    return params->processType >= XAPU_PROCESS_DECODE_OPUS && params->processType <= XAPU_PROCESS_CONVERT_PCM
        && params->maxStreamCount >= 1 && params->maxStreamCount <= XAPU_MAX_STREAM_COUNT
        && params->maxQueuedCommandsPerStream >= 1 && params->maxQueuedCommandsPerStream <= XAPU_MAX_QUEUED_COMMANDS_PER_STREAM
        && params->baseDataLength != 0
        && XApuOutputFrameCountIsValid(params->processType, params->maxFrameCountPerOutput)
        && (params->options & ~XAPU_CONNECT_KNOWN_OPTIONS) == 0;
}

HRESULT WINAPI XApuConnect(const XApuConnectInputParameters* params, XApuConnectOutputParameters* data, XApuHandle* handle)
{
    XApuHandle connection;

    if (!params || !data || !handle) return E_POINTER;
    *handle = NULL;
    data->baseData = NULL;
    data->resultReadyEvent = NULL;
    if (!XApuConnectParametersAreValid(params)) return E_INVALIDARG;

    connection = (XApuHandle)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(XAPU));
    if (!connection) return E_OUTOFMEMORY;

    connection->baseData = VirtualAlloc(NULL, params->baseDataLength, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!connection->baseData) {
        HeapFree(GetProcessHeap(), 0, connection);
        return E_OUTOFMEMORY;
    }

    if (params->options & XAPU_CONNECT_ENABLE_RESULT_READY_EVENT) {
        connection->resultReadyEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
        if (!connection->resultReadyEvent) {
            HRESULT hr = HRESULT_FROM_WIN32(GetLastError());
            VirtualFree(connection->baseData, 0, MEM_RELEASE);
            HeapFree(GetProcessHeap(), 0, connection);
            return hr;
        }
    }

    connection->baseDataLength = params->baseDataLength;
    data->baseData = connection->baseData;
    data->resultReadyEvent = connection->resultReadyEvent;
    *handle = connection;

    return S_OK;
}

HRESULT WINAPI XApuDisconnect(XApuHandle handle)
{
    if (!handle) return E_INVALIDARG;

    if (handle->resultReadyEvent) CloseHandle(handle->resultReadyEvent);
    VirtualFree(handle->baseData, 0, MEM_RELEASE);
    HeapFree(GetProcessHeap(), 0, handle);

    return S_OK;
}

HRESULT WINAPI XApuEnqueueCommand(XApuHandle handle, const XApuCommandId* command, uint32_t* totalCommandCount)
{
    if (!handle || !command) return E_POINTER;
    if (totalCommandCount) *totalCommandCount = (uint32_t)InterlockedIncrement(&handle->enqueuedCommands);
    return S_OK;
}

HRESULT WINAPI XApuDequeueResult(XApuHandle handle, XApuResult* commandResult)
{
    if (!handle || !commandResult) return E_POINTER;
    return XAPU_E_PENDING_RESULTS;
}

uint32_t WINAPI XApuGetResultCount(XApuHandle handle, uint32_t* totalResultCount)
{
    (void)handle;
    if (totalResultCount) *totalResultCount = 0;
    return 0;
}

__attribute__((constructor)) static void sk_survey_start(void)
{
    sk_survey_attach();
}
