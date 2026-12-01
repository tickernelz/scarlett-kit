#include "graphics_ffx_types.h"

ffxReturnCode_t ffxCreateContext(ffxContext* context, ffxCreateContextDescHeader* desc, const ffxAllocationCallbacks* memCb)
{
    (void)desc; (void)memCb;
    if (context) *context = NULL;
    OutputDebugStringA("scarlett-kit: ffxCreateContext has no FidelityFX SDK provider behind it\n");
    return FFX_API_RETURN_NO_PROVIDER;
}

ffxReturnCode_t ffxDestroyContext(ffxContext* context, const ffxAllocationCallbacks* memCb)
{
    (void)memCb;
    if (context) *context = NULL;
    return FFX_API_RETURN_NO_PROVIDER;
}

ffxReturnCode_t ffxQuery(ffxContext* context, ffxQueryDescHeader* desc)
{
    (void)context; (void)desc;
    return FFX_API_RETURN_NO_PROVIDER;
}

ffxReturnCode_t ffxDispatch(ffxContext* context, const ffxDispatchDescHeader* desc)
{
    (void)context; (void)desc;
    return FFX_API_RETURN_NO_PROVIDER;
}
