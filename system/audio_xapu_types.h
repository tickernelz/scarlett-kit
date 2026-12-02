#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#pragma pack(push, 1)

#define XAPU_ERROR(code) MAKE_HRESULT(SEVERITY_ERROR, 0xAC8, code)
#define XAPU_E_QUEUE_FULL XAPU_ERROR(0x1000)
#define XAPU_E_PENDING_RESULTS XAPU_ERROR(0x1001)
#define XAPU_E_INVALID_COMMAND XAPU_ERROR(0x1002)
#define XAPU_E_INVALID_STREAM_INDEX XAPU_ERROR(0x1003)
#define XAPU_E_NO_DEVICE_RESOURCES XAPU_ERROR(0x1004)
#define XAPU_E_ALREADY_ACTIVE XAPU_ERROR(0x1005)
#define XAPU_E_BUFFER_TOO_SMALL XAPU_ERROR(0x1006)
#define XAPU_E_PROCESSING_ERROR XAPU_ERROR(0x1007)
#define XAPU_E_BAD_OPUS_PACKET XAPU_ERROR(0x1008)
#define XAPU_E_DEVICE_FAULT XAPU_ERROR(0x1050)
#define XAPU_E_DEVICE_TIMEOUT XAPU_ERROR(0x1051)
#define XAPU_E_DEVICE_FATAL_ERROR XAPU_ERROR(0x1052)

#define XAPU_PROCESS_DECODE_OPUS 1u
#define XAPU_PROCESS_DECODE_CONVERT_OPUS 2u
#define XAPU_PROCESS_CONVERT_PCM 3u

#define XAPU_CONNECT_DISABLE_FIFO_ORDERING 0x1u
#define XAPU_CONNECT_DEINTERLEAVED_INPUT 0x2u
#define XAPU_CONNECT_DEINTERLEAVED_OUTPUT 0x4u
#define XAPU_CONNECT_ENABLE_RESULT_READY_EVENT 0x8u

typedef struct XAPU {
    void* baseData;
    uint32_t baseDataLength;
    HANDLE resultReadyEvent;
    volatile LONG enqueuedCommands;
} XAPU;

typedef XAPU* XApuHandle;

typedef struct XApuConnectInputParameters {
    uint32_t processType;
    uint32_t maxStreamCount;
    uint32_t maxQueuedCommandsPerStream;
    uint32_t baseDataLength;
    uint32_t maxFrameCountPerOutput;
    uint32_t options;
} XApuConnectInputParameters;

typedef struct XApuConnectOutputParameters {
    void* baseData;
    HANDLE resultReadyEvent;
} XApuConnectOutputParameters;

typedef struct XApuCommandId {
    uint32_t type;
    uint32_t streamIndex;
    uint32_t sequence;
    uint32_t options;
    void* context;
} XApuCommandId;

typedef struct XApuResult {
    XApuCommandId id;
    uint32_t state;
    uint64_t stateData;
    uint64_t totalExecutionTime;
    HRESULT errorCode;
    uint32_t outputFrameCount;
    uint32_t outputDataLength;
    void* outputData;
    float currentPitch;
    uint32_t inputDataLength;
    void* inputData;
} XApuResult;

_Static_assert(sizeof(XApuCommandId) == 24, "XApuCommandId must match evidence/gdk/xapu.h");
_Static_assert(sizeof(XApuResult) == 80, "XApuResult must match evidence/gdk/xapu.h");
_Static_assert(offsetof(XApuResult, inputData) == 72, "XApuResult tail must match evidence/gdk/xapu.h");
_Static_assert(sizeof(XApuConnectInputParameters) == 24, "XApuConnectInputParameters must match evidence/gdk/xapu.h");
_Static_assert(sizeof(XApuConnectOutputParameters) == 16, "XApuConnectOutputParameters must match evidence/gdk/xapu.h");

#pragma pack(pop)

HRESULT WINAPI XApuConnect(const XApuConnectInputParameters* params, XApuConnectOutputParameters* data, XApuHandle* handle);
HRESULT WINAPI XApuDisconnect(XApuHandle handle);
HRESULT WINAPI XApuEnqueueCommand(XApuHandle handle, const XApuCommandId* command, uint32_t* totalCommandCount);
HRESULT WINAPI XApuDequeueResult(XApuHandle handle, XApuResult* commandResult);
uint32_t WINAPI XApuGetResultCount(XApuHandle handle, uint32_t* totalResultCount);
