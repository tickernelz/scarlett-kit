#ifndef SK_NEUTRAL_H
#define SK_NEUTRAL_H

#include <stdint.h>
#include <stddef.h>

typedef int32_t sk_hresult;
typedef uint32_t sk_uint;
typedef uint64_t sk_uint64;
typedef int32_t sk_int32;
typedef uint32_t sk_bool32;

#define SK_S_OK ((sk_hresult)0)
#define SK_S_FALSE ((sk_hresult)1)
#define SK_E_NOTIMPL ((sk_hresult)0x80004001)
#define SK_E_NOINTERFACE ((sk_hresult)0x80004002)
#define SK_E_POINTER ((sk_hresult)0x80004003)
#define SK_E_INVALIDARG ((sk_hresult)0x80070057)
#define SK_E_OUTOFMEMORY ((sk_hresult)0x8007000E)
#define SK_E_FAIL ((sk_hresult)0x80004005)
#define SK_DXGI_ERROR_UNSUPPORTED ((sk_hresult)0x887A0004)
#define SK_DXGI_ERROR_DEVICE_REMOVED ((sk_hresult)0x887A0005)

typedef struct sk_guid
{
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} sk_guid;

typedef struct sk_cpu_descriptor_handle
{
    size_t ptr;
} sk_cpu_descriptor_handle;

typedef struct sk_gpu_descriptor_handle
{
    uint64_t ptr;
} sk_gpu_descriptor_handle;

#define SK_LAYOUT_QUEUE_DESC 16
#define SK_LAYOUT_HEAP_DESC 16
#define SK_LAYOUT_HEAP_PROPERTIES 20
#define SK_LAYOUT_RESOURCE_DESC 56
#define SK_LAYOUT_RTV_DESC 24
#define SK_LAYOUT_CLEAR_VALUE 20
#define SK_LAYOUT_ROOT_SIGNATURE_DESC 40
#define SK_LAYOUT_ROOT_PARAMETER 32
#define SK_LAYOUT_DESCRIPTOR_RANGE 24
#define SK_LAYOUT_STATIC_SAMPLER 52
#define SK_LAYOUT_VERSIONED_ROOT_SIGNATURE_DESC 48
#define SK_LAYOUT_D3D12_HEAP_DESC 48
#define SK_LAYOUT_RESOURCE_BARRIER 32
#define SK_LAYOUT_GRAPHICS_PSO_DESC 656
#define SK_LAYOUT_COMPUTE_PSO_DESC 56
#define SK_LAYOUT_SRV_DESC 40
#define SK_LAYOUT_UAV_DESC 40
#define SK_LAYOUT_DSV_DESC 24
#define SK_LAYOUT_SAMPLER_DESC 52
#define SK_LAYOUT_CBV_DESC 16
#define SK_LAYOUT_QUERY_HEAP_DESC 12
#define SK_LAYOUT_COMMAND_SIGNATURE_DESC 24
#define SK_LAYOUT_TEXTURE_COPY_LOCATION 48
#define SK_LAYOUT_VERTEX_BUFFER_VIEW 16
#define SK_LAYOUT_INDEX_BUFFER_VIEW 16
#define SK_LAYOUT_STREAM_OUTPUT_BUFFER_VIEW 24
#define SK_LAYOUT_VIEWPORT 24
#define SK_LAYOUT_RECT 16
#define SK_LAYOUT_BOX 24
#define SK_LAYOUT_DISCARD_REGION 24
#define SK_LAYOUT_WRITEBUFFERIMMEDIATE_PARAMETER 16
#define SK_LAYOUT_INDIRECT_ARGUMENT_DESC 16
#define SK_LAYOUT_SO_DECLARATION_ENTRY 24
#define SK_LAYOUT_INPUT_ELEMENT_DESC 32
#define SK_LAYOUT_BLEND_DESC 328
#define SK_LAYOUT_RASTERIZER_DESC 44
#define SK_LAYOUT_DEPTH_STENCIL_DESC 52
#define SK_LAYOUT_SHADER_BYTECODE 16
#define SK_LAYOUT_STREAM_OUTPUT_DESC 32
#define SK_LAYOUT_INPUT_LAYOUT_DESC 16
#define SK_LAYOUT_CACHED_PIPELINE_STATE 16
#define SK_LAYOUT_SUBRESOURCE_FOOTPRINT 20
#define SK_LAYOUT_PLACED_SUBRESOURCE_FOOTPRINT 32
#define SK_LAYOUT_BUFFER_SRV 24
#define SK_LAYOUT_BUFFER_UAV 32

#endif
