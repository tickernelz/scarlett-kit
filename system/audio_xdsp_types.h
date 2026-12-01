#pragma once
#include <windows.h>
#include <stdint.h>
#include <stddef.h>

#pragma pack(push, 1)

#define XDSP_ERROR(code) MAKE_HRESULT(SEVERITY_ERROR, 0xAC8, code)
#define XDSP_E_QUEUE_FULL XDSP_ERROR(0x10A0)
#define XDSP_E_PENDING_RESULTS XDSP_ERROR(0x10A1)
#define XDSP_E_NO_DEVICE_RESOURCES XDSP_ERROR(0x10A2)
#define XDSP_E_DEVICE_FATAL_ERROR XDSP_ERROR(0x10A3)
#define XDSP_E_NOT_ALL_HANDLES_DEACTIVATED XDSP_ERROR(0x10A4)
#define XDSP_E_MAX_CLIENTS_EXCEEDED XDSP_ERROR(0x10A5)
#define XDSP_E_MAX_AGGREGATE_IMPULSE_RESPONSE_EXCEEDED XDSP_ERROR(0x10A6)
#define XDSP_E_INVALID_IMPULSE_RESPONSE_LENGTH XDSP_ERROR(0x10A7)

typedef struct XDspStatus {
    uint32_t lastSubmittedCommandSequence;
    uint32_t lastProcessedCommandSequence;
    uint32_t firstFailedCommandSequence;
    HRESULT result;
} XDspStatus;

typedef struct XDspActivationParameters {
    uint32_t type;
    uint32_t options;
    uint32_t blockFrameCount;
    uint32_t channelCount;
    uint32_t impulseResponseLengthInFloats;
    float* impulseResponse;
} XDspActivationParameters;

typedef struct XDspCommand {
    float beginScale;
    float endScale;
    float* inputBlockBuffer;
    float* outputBlockBuffer;
    float* blockBufferMultiplier;
} XDspCommand;

_Static_assert(sizeof(XDspStatus) == 16, "XDspStatus must match evidence/gdk/xdspaudio.h");
_Static_assert(sizeof(XDspActivationParameters) == 28, "XDspActivationParameters must match evidence/gdk/xdspaudio.h");
_Static_assert(offsetof(XDspActivationParameters, impulseResponse) == 20, "XDspActivationParameters tail must match evidence/gdk/xdspaudio.h");
_Static_assert(sizeof(XDspCommand) == 32, "XDspCommand must match evidence/gdk/xdspaudio.h");
_Static_assert(offsetof(XDspCommand, blockBufferMultiplier) == 24, "XDspCommand tail must match evidence/gdk/xdspaudio.h");
_Static_assert(offsetof(XDspStatus, result) == 12, "XDspStatus tail must match evidence/gdk/xdspaudio.h");

#pragma pack(pop)

typedef struct XDSPClient XDSPClient;
typedef struct XDSPStream XDSPStream;

typedef XDSPClient* XDspClientHandle;
typedef XDSPStream* XDspStreamHandle;

struct XDSPClient {
    float* baseBuffer;
    uint32_t baseBufferLength;
    uint32_t maximumStreamCount;
    uint32_t activeStreamCount;
};

struct XDSPStream {
    XDSPClient* client;
    XDspStatus status;
    uint32_t blockFrameCount;
    uint32_t channelCount;
};

HRESULT WINAPI XDspActivate(XDspClientHandle clientHandle, const XDspActivationParameters* params, XDspStatus** status, XDspStreamHandle* streamHandle);
HRESULT WINAPI XDspConnectWithMaximumStreamLimit(float* baseBuffer, uint32_t baseBufferLength, uint32_t aggregateImpulseResponseInSeconds, uint32_t maximumStreamCount, uint32_t maximumChannelCount, XDspClientHandle* handle);
HRESULT WINAPI XDspDeactivate(XDspStreamHandle handle);
HRESULT WINAPI XDspDisconnect(XDspClientHandle handle);
HRESULT WINAPI XDspSubmitCommand(XDspStreamHandle handle, const XDspCommand* command, uint32_t* commandSequence);
