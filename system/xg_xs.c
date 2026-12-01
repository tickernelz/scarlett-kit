#include "graphics_xg_types.h"

#define XG_TEXTURE_LAYOUT_SWIZZLE_MODE_LINEAR 0x100u

HRESULT __cdecl XGSuggestSwizzleMode(const XG_RESOURCE_DESC* resourceDesc, UINT32 flags, XG_TEXTURE_LAYOUT* textureLayout)
{
    (void)flags;
    if (!textureLayout) return E_POINTER;
    *textureLayout = XG_TEXTURE_LAYOUT_SWIZZLE_MODE_LINEAR;

    if (!resourceDesc || resourceDesc->Dimension == XG_RESOURCE_DIMENSION_UNKNOWN) return E_INVALIDARG;
    return S_OK;
}
