#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#define _Static_assert static_assert

#pragma pack(push, 1)

enum class XApuProcessType : uint32_t
{
    None = 0,
    DecodeOpus = 1,
    DecodeConvertOpus = 2,
    ConvertPCM = 3,
};
enum class XApuCommandType : uint32_t
{
    None = 0,
    Activate = 1,
    Deactivate = 2,
    Process = 3,
    Notify = 4,
    Reset = 5,
};
enum class XApuCommandOptions : uint32_t
{
    None = 0,
    SignalOnCompletion = 1,
    Flush = 2,
    Decoder = 4,
};
DEFINE_ENUM_FLAG_OPERATORS(XApuCommandOptions);
enum class XApuStateOptions : uint32_t
{
    None = 0,
    OutputReady = 1,
    NeedMoreInput = 2,
    MoreOutputAvailable = 4,
    OutputSaturation = 8,
};
DEFINE_ENUM_FLAG_OPERATORS(XApuStateOptions);
enum class XApuConnectOptions : uint32_t
{
    None = 0,
    DisableFifoOrdering = 1,
    DeinterleavedInput = 2,
    DeinterleavedOutput = 4,
    EnableResultReadyEvent = 8,
};
DEFINE_ENUM_FLAG_OPERATORS(XApuConnectOptions);
typedef struct XApuConnectInputParameters
{
    XApuProcessType processType;
    uint32_t maxStreamCount;
    uint32_t maxQueuedCommandsPerStream;
    uint32_t baseDataLength;
    uint32_t maxFrameCountPerOutput;
    XApuConnectOptions options;
} XApuConnectInputParameters;
typedef struct XApuConnectOutputParameters
{
    void* baseData;
    HANDLE resultReadyEvent;
} XApuConnectOutputParameters;
typedef struct XApuCommandId
{
    XApuCommandType type;
    uint32_t streamIndex;
    uint32_t sequence;
    XApuCommandOptions options;
    void* context;
} XApuCommandId;
typedef struct XApuResult
{
    XApuCommandId id;
    XApuStateOptions state;
    uint64_t stateData;
    uint64_t totalExecutionTime;
    HRESULT  errorCode;
    uint32_t outputFrameCount;
    uint32_t outputDataLength;
    void*    outputData;
    float    currentPitch;
    uint32_t inputDataLength;
    void*    inputData;
} XApuResult;
typedef struct XApuUtilization
{
    uint32_t availableStreamCount;
    uint32_t maximumStreamCount;
} XApuUtilization;

#pragma pack(pop)

typedef XApuConnectInputParameters REF_IN;
typedef XApuConnectOutputParameters REF_OUT;
typedef XApuCommandId REF_ID;
typedef XApuResult REF_RESULT;

namespace kit {
#include "audio_xapu_types.h"
}

#define OFF(type, field) ((int)((char*)&((type*)0)->field - (char*)0))
int main() {
    if (sizeof(REF_IN) != sizeof(kit::XApuConnectInputParameters)) return 1;
    if (OFF(REF_IN, options) != offsetof(kit::XApuConnectInputParameters, options)) return 2;
    if (sizeof(REF_OUT) != sizeof(kit::XApuConnectOutputParameters)) return 3;
    if (sizeof(REF_ID) != sizeof(kit::XApuCommandId)) return 4;
    if (OFF(REF_ID, context) != offsetof(kit::XApuCommandId, context)) return 5;
    if (sizeof(REF_RESULT) != sizeof(kit::XApuResult)) return 6;
    if (OFF(REF_RESULT, inputData) != offsetof(kit::XApuResult, inputData)) return 7;
    return 0;
}
