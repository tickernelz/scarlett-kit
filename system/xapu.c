#include "audio_xapu_types.h"

HRESULT WINAPI XApuConnect(const XApuConnectInputParameters* params, XApuConnectOutputParameters* data, XApuHandle* handle)
{
    XApuHandle connection;

    if (!params || !data || !handle) return E_POINTER;
    *handle = NULL;
    data->baseData = NULL;
    data->resultReadyEvent = NULL;
    if (params->baseDataLength == 0) return E_INVALIDARG;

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
