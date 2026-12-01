#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#define _Static_assert static_assert

#pragma pack(push, 1)

enum class XDspProcessType : uint32_t
{
    None = 0,
    Convolution = 1,
    ForwardFourierTransform = 2,
    InverseFourierTransform = 3,
};
enum class XDspActivationOptions : uint32_t
{
    None = 0,
    Deinterleaved = 2,
    EnablePolarFormat = 4,
    StereoImpulseResponse = 8,
};
DEFINE_ENUM_FLAG_OPERATORS(XDspActivationOptions);
typedef struct XDspActivationParameters
{
    XDspProcessType type;
    XDspActivationOptions options;
    uint32_t blockFrameCount;
    uint32_t channelCount;
    uint32_t impulseResponseLengthInFloats;
    float*   impulseResponse;
} XDspActivationParameters;
typedef struct XDspCommand
{
    float beginScale;
    float endScale;
    float* inputBlockBuffer;
    float* outputBlockBuffer;
    float* blockBufferMultiplier;
} XDspCommand;
typedef struct XDspStatus
{
    uint32_t lastSubmittedCommandSequence;
    uint32_t lastProcessedCommandSequence;
    uint32_t firstFailedCommandSequence;
    HRESULT result;
} XDspStatus;

#pragma pack(pop)

typedef XDspActivationParameters REF_ACT;
typedef XDspCommand REF_CMD;
typedef XDspStatus REF_STATUS;

namespace kit {
#include "audio_xdsp_types.h"
}

#define OFF(type, field) ((int)((char*)&((type*)0)->field - (char*)0))
int main() {
    if (sizeof(REF_ACT) != sizeof(kit::XDspActivationParameters)) return 1;
    if (OFF(REF_ACT, impulseResponse) != offsetof(kit::XDspActivationParameters, impulseResponse)) return 2;
    if (sizeof(REF_CMD) != sizeof(kit::XDspCommand)) return 3;
    if (OFF(REF_CMD, blockBufferMultiplier) != offsetof(kit::XDspCommand, blockBufferMultiplier)) return 4;
    if (sizeof(REF_STATUS) != sizeof(kit::XDspStatus)) return 5;
    if (OFF(REF_STATUS, result) != offsetof(kit::XDspStatus, result)) return 6;
    return 0;
}
