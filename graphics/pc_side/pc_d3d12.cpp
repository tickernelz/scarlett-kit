#define INITGUID
#include <windows.h>
#include <ole2.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define COM_NO_WINDOWS_H
#include "d3dcommon.h"
#include "dxgitype.h"
#include "dxgiformat.h"
#include "dxgicommon.h"
#include "d3d12.h"
#include "dxgi.h"
#include "dxgitype.h"
#include "dxgi1_2.h"
#include "dxgi1_4.h"
#include "../neutral/sk_alloc_counter.h"
#include "../neutral/sk_topology.h"
#include "../neutral/neutral_api.h"

#define SK_OFF(s, f) offsetof(s, f)
static_assert(D3D_PRIMITIVE_TOPOLOGY_LINELIST == SK_PC_TOPOLOGY_LINELIST && D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST == SK_PC_TOPOLOGY_TRIANGLELIST
    && D3D_PRIMITIVE_TOPOLOGY_TRIANGLEFAN == SK_XS_TOPOLOGY_TRIANGLEFAN && D3D_PRIMITIVE_TOPOLOGY_LINELIST_ADJ == 10 && D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP_ADJ == 13
    && D3D_PRIMITIVE_TOPOLOGY_1_CONTROL_POINT_PATCHLIST == 33 && D3D_PRIMITIVE_TOPOLOGY_32_CONTROL_POINT_PATCHLIST == 64, "PC primitive topology values");
static_assert(D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE == SK_PC_TOPOLOGY_TYPE_TRIANGLE && D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH == SK_PC_TOPOLOGY_TYPE_PATCH, "PC primitive topology type values");
#define SK_FIELD_XS_PC(xs_type, xs_field, pc_type, pc_field) static_assert(SK_OFF(xs_type, xs_field) == SK_OFF(pc_type, pc_field), #xs_type "." #xs_field " offset")

SK_FIELD_XS_PC(sk_pc_command_queue_desc, Type, D3D12_COMMAND_QUEUE_DESC, Type);
SK_FIELD_XS_PC(sk_pc_command_queue_desc, Priority, D3D12_COMMAND_QUEUE_DESC, Priority);
SK_FIELD_XS_PC(sk_pc_command_queue_desc, Flags, D3D12_COMMAND_QUEUE_DESC, Flags);
SK_FIELD_XS_PC(sk_pc_command_queue_desc, NodeMask, D3D12_COMMAND_QUEUE_DESC, NodeMask);
SK_FIELD_XS_PC(sk_pc_descriptor_heap_desc, Type, D3D12_DESCRIPTOR_HEAP_DESC, Type);
SK_FIELD_XS_PC(sk_pc_descriptor_heap_desc, NumDescriptors, D3D12_DESCRIPTOR_HEAP_DESC, NumDescriptors);
SK_FIELD_XS_PC(sk_pc_descriptor_heap_desc, Flags, D3D12_DESCRIPTOR_HEAP_DESC, Flags);
SK_FIELD_XS_PC(sk_pc_descriptor_heap_desc, NodeMask, D3D12_DESCRIPTOR_HEAP_DESC, NodeMask);
SK_FIELD_XS_PC(sk_pc_rtv_desc, Format, D3D12_RENDER_TARGET_VIEW_DESC, Format);
SK_FIELD_XS_PC(sk_pc_rtv_desc, ViewDimension, D3D12_RENDER_TARGET_VIEW_DESC, ViewDimension);
SK_FIELD_XS_PC(sk_pc_rtv_desc, u, D3D12_RENDER_TARGET_VIEW_DESC, Texture2D);
SK_FIELD_XS_PC(sk_pc_rtv_tex2d, MipSlice, D3D12_TEX2D_RTV, MipSlice);
SK_FIELD_XS_PC(sk_pc_rtv_tex2d, PlaneSlice, D3D12_TEX2D_RTV, PlaneSlice);
SK_FIELD_XS_PC(sk_pc_rtv_tex2d_array, MipSlice, D3D12_TEX2D_ARRAY_RTV, MipSlice);
SK_FIELD_XS_PC(sk_pc_rtv_tex2d_array, FirstArraySlice, D3D12_TEX2D_ARRAY_RTV, FirstArraySlice);
SK_FIELD_XS_PC(sk_pc_rtv_tex2d_array, ArraySize, D3D12_TEX2D_ARRAY_RTV, ArraySize);
SK_FIELD_XS_PC(sk_pc_rtv_tex2dms_array, FirstArraySlice, D3D12_TEX2DMS_ARRAY_RTV, FirstArraySlice);
SK_FIELD_XS_PC(sk_pc_rtv_tex2dms_array, ArraySize, D3D12_TEX2DMS_ARRAY_RTV, ArraySize);
SK_FIELD_XS_PC(sk_pc_rtv_tex2d_array, PlaneSlice, D3D12_TEX2D_ARRAY_RTV, PlaneSlice);
SK_FIELD_XS_PC(sk_pc_rtv_tex3d, MipSlice, D3D12_TEX3D_RTV, MipSlice);
SK_FIELD_XS_PC(sk_pc_rtv_tex3d, FirstWSlice, D3D12_TEX3D_RTV, FirstWSlice);
SK_FIELD_XS_PC(sk_pc_rtv_tex3d, WSize, D3D12_TEX3D_RTV, WSize);
SK_FIELD_XS_PC(sk_pc_rtv_buffer, FirstElement, D3D12_BUFFER_RTV, FirstElement);
SK_FIELD_XS_PC(sk_pc_rtv_buffer, NumElements, D3D12_BUFFER_RTV, NumElements);
SK_FIELD_XS_PC(sk_pc_clear_value, Format, D3D12_CLEAR_VALUE, Format);
SK_FIELD_XS_PC(sk_pc_clear_value, u, D3D12_CLEAR_VALUE, Color);
static_assert(sizeof(D3D12_HEAP_PROPERTIES) == SK_LAYOUT_HEAP_PROPERTIES, "heap properties size");
static_assert(SK_OFF(D3D12_HEAP_PROPERTIES, Type) == 0 && SK_OFF(D3D12_HEAP_PROPERTIES, CPUPageProperty) == 4 && SK_OFF(D3D12_HEAP_PROPERTIES, MemoryPoolPreference) == 8 && SK_OFF(D3D12_HEAP_PROPERTIES, CreationNodeMask) == 12 && SK_OFF(D3D12_HEAP_PROPERTIES, VisibleNodeMask) == 16, "heap properties offsets");
static_assert(sizeof(D3D12_RESOURCE_DESC) == SK_LAYOUT_RESOURCE_DESC, "resource desc size");
static_assert(SK_OFF(D3D12_RESOURCE_DESC, Dimension) == 0 && SK_OFF(D3D12_RESOURCE_DESC, Alignment) == 8 && SK_OFF(D3D12_RESOURCE_DESC, Width) == 16 && SK_OFF(D3D12_RESOURCE_DESC, Height) == 24 && SK_OFF(D3D12_RESOURCE_DESC, DepthOrArraySize) == 28 && SK_OFF(D3D12_RESOURCE_DESC, MipLevels) == 30 && SK_OFF(D3D12_RESOURCE_DESC, Format) == 32 && SK_OFF(D3D12_RESOURCE_DESC, SampleDesc) == 36 && SK_OFF(D3D12_RESOURCE_DESC, Layout) == 44 && SK_OFF(D3D12_RESOURCE_DESC, Flags) == 48, "resource desc offsets");
static_assert(sizeof(D3D12_COMMAND_QUEUE_DESC) == SK_LAYOUT_QUEUE_DESC, "queue desc size");
static_assert(sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS) == 60 && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, StandardSwizzle64KBSupported) == 40
    && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, CrossNodeSharingTier) == 44 && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, ResourceHeapTier) == 56, "PC D3D12_FEATURE_DATA_D3D12_OPTIONS 60-byte layout");
static_assert(sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS1) == 24 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS3) == 20 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS6) == 20
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS9) == 24 && sizeof(D3D12_FEATURE_DATA_ARCHITECTURE) == 16 && sizeof(D3D12_FEATURE_DATA_ARCHITECTURE1) == 20
    && sizeof(D3D12_FEATURE_DATA_COMMAND_QUEUE_PRIORITY) == 12 && sizeof(D3D12_FEATURE_DATA_CROSS_NODE) == 8 && sizeof(D3D12_FEATURE_DATA_DISPLAYABLE) == 8
    && sizeof(D3D12_FEATURE_DATA_FEATURE_LEVELS) == 24 && sizeof(D3D12_FEATURE_DATA_FORMAT_SUPPORT) == 12 && sizeof(D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT) == 8
    && sizeof(D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS) == 16 && sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_SUPPORT) == 8
    && sizeof(D3D12_FEATURE_DATA_QUERY_META_COMMAND) == 56 && sizeof(D3D12_FEATURE_DATA_SERIALIZATION) == 8 && sizeof(D3D12_FEATURE_DATA_SHADER_CACHE) == 4, "PC feature data sizes");
static_assert(D3D12_FEATURE_D3D12_OPTIONS == 0 && D3D12_FEATURE_ARCHITECTURE == 1 && D3D12_FEATURE_FEATURE_LEVELS == 2 && D3D12_FEATURE_FORMAT_SUPPORT == 3
    && D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS == 4 && D3D12_FEATURE_FORMAT_INFO == 5 && D3D12_FEATURE_GPU_VIRTUAL_ADDRESS_SUPPORT == 6 && D3D12_FEATURE_SHADER_MODEL == 7
    && D3D12_FEATURE_D3D12_OPTIONS1 == 8 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_SUPPORT == 10 && D3D12_FEATURE_ROOT_SIGNATURE == 12 && D3D12_FEATURE_ARCHITECTURE1 == 16
    && D3D12_FEATURE_D3D12_OPTIONS2 == 18 && D3D12_FEATURE_SHADER_CACHE == 19 && D3D12_FEATURE_COMMAND_QUEUE_PRIORITY == 20 && D3D12_FEATURE_D3D12_OPTIONS3 == 21
    && D3D12_FEATURE_EXISTING_HEAPS == 22 && D3D12_FEATURE_D3D12_OPTIONS4 == 23 && D3D12_FEATURE_SERIALIZATION == 24 && D3D12_FEATURE_CROSS_NODE == 25
    && D3D12_FEATURE_D3D12_OPTIONS5 == 27 && D3D12_FEATURE_DISPLAYABLE == 28 && D3D12_FEATURE_D3D12_OPTIONS6 == 30 && D3D12_FEATURE_QUERY_META_COMMAND == 31
    && D3D12_FEATURE_D3D12_OPTIONS7 == 32 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPE_COUNT == 33 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPES == 34
    && D3D12_FEATURE_D3D12_OPTIONS8 == 36 && D3D12_FEATURE_D3D12_OPTIONS9 == 37 && D3D12_FEATURE_D3D12_OPTIONS10 == 39 && D3D12_FEATURE_D3D12_OPTIONS11 == 40
    && D3D12_FEATURE_D3D12_OPTIONS12 == 41 && D3D12_FEATURE_D3D12_OPTIONS13 == 42 && D3D12_FEATURE_D3D12_OPTIONS14 == 43, "PC D3D12_FEATURE values");
static_assert(sizeof(D3D12_DESCRIPTOR_HEAP_DESC) == SK_LAYOUT_HEAP_DESC, "heap desc size");
static_assert(sizeof(D3D12_RENDER_TARGET_VIEW_DESC) == SK_LAYOUT_RTV_DESC, "rtv desc size");
static_assert(sizeof(D3D12_CLEAR_VALUE) == SK_LAYOUT_CLEAR_VALUE, "clear value size");
static_assert(sizeof(D3D12_ROOT_PARAMETER1) == SK_LAYOUT_ROOT_PARAMETER && sizeof(D3D12_DESCRIPTOR_RANGE1) == SK_LAYOUT_DESCRIPTOR_RANGE && sizeof(D3D12_STATIC_SAMPLER_DESC) == SK_LAYOUT_STATIC_SAMPLER && sizeof(D3D12_ROOT_SIGNATURE_DESC1) == SK_LAYOUT_ROOT_SIGNATURE_DESC && sizeof(D3D12_VERSIONED_ROOT_SIGNATURE_DESC) == SK_LAYOUT_VERSIONED_ROOT_SIGNATURE_DESC, "root signature sizes");
static_assert(SK_OFF(D3D12_ROOT_PARAMETER1, ParameterType) == 0 && SK_OFF(D3D12_ROOT_PARAMETER1, Descriptor) == 8 && SK_OFF(D3D12_ROOT_PARAMETER1, ShaderVisibility) == 24, "root parameter offsets");
static_assert(SK_OFF(D3D12_DESCRIPTOR_RANGE1, RangeType) == 0 && SK_OFF(D3D12_DESCRIPTOR_RANGE1, NumDescriptors) == 4 && SK_OFF(D3D12_DESCRIPTOR_RANGE1, BaseShaderRegister) == 8 && SK_OFF(D3D12_DESCRIPTOR_RANGE1, RegisterSpace) == 12 && SK_OFF(D3D12_DESCRIPTOR_RANGE1, Flags) == 16 && SK_OFF(D3D12_DESCRIPTOR_RANGE1, OffsetInDescriptorsFromTableStart) == 20, "descriptor range offsets");
static_assert(SK_OFF(D3D12_STATIC_SAMPLER_DESC, Filter) == 0 && SK_OFF(D3D12_STATIC_SAMPLER_DESC, BorderColor) == 28 && SK_OFF(D3D12_STATIC_SAMPLER_DESC, ShaderRegister) == 40 && SK_OFF(D3D12_STATIC_SAMPLER_DESC, ShaderVisibility) == 48, "static sampler offsets");
static_assert(SK_OFF(D3D12_ROOT_SIGNATURE_DESC1, NumParameters) == 0 && SK_OFF(D3D12_ROOT_SIGNATURE_DESC1, pParameters) == 8 && SK_OFF(D3D12_ROOT_SIGNATURE_DESC1, NumStaticSamplers) == 16 && SK_OFF(D3D12_ROOT_SIGNATURE_DESC1, pStaticSamplers) == 24 && SK_OFF(D3D12_ROOT_SIGNATURE_DESC1, Flags) == 32, "root signature desc offsets");
static_assert(SK_OFF(D3D12_VERSIONED_ROOT_SIGNATURE_DESC, Version) == 0 && SK_OFF(D3D12_VERSIONED_ROOT_SIGNATURE_DESC, Desc_1_0) == 8, "versioned root signature offsets");
static_assert(sizeof(D3D12_SHADER_RESOURCE_VIEW_DESC) == SK_LAYOUT_SRV_DESC
    && sizeof(D3D12_BUFFER_SRV) == SK_LAYOUT_BUFFER_SRV
    && sizeof(D3D12_TEX1D_SRV) == 12
    && sizeof(D3D12_TEX1D_ARRAY_SRV) == 20
    && sizeof(D3D12_TEX2D_SRV) == 16
    && sizeof(D3D12_TEX2D_ARRAY_SRV) == 24
    && sizeof(D3D12_TEX3D_SRV) == 12
    && sizeof(D3D12_TEXCUBE_SRV) == 12
    && sizeof(D3D12_TEXCUBE_ARRAY_SRV) == 20
    && sizeof(D3D12_CONSTANT_BUFFER_VIEW_DESC) == SK_LAYOUT_CBV_DESC
    && sizeof(D3D12_UNORDERED_ACCESS_VIEW_DESC) == SK_LAYOUT_UAV_DESC
    && sizeof(D3D12_BUFFER_UAV) == SK_LAYOUT_BUFFER_UAV
    && sizeof(D3D12_TEX1D_UAV) == 4
    && sizeof(D3D12_TEX2D_UAV) == 8
    && sizeof(D3D12_TEX2D_ARRAY_UAV) == 16
    && sizeof(D3D12_TEX3D_UAV) == 12
    && sizeof(D3D12_DEPTH_STENCIL_VIEW_DESC) == SK_LAYOUT_DSV_DESC
    && sizeof(D3D12_TEX1D_DSV) == 4
    && sizeof(D3D12_TEX2D_DSV) == 4
    && sizeof(D3D12_TEX2D_ARRAY_DSV) == 12
    && sizeof(D3D12_SAMPLER_DESC) == SK_LAYOUT_SAMPLER_DESC
    && sizeof(D3D12_RESOURCE_BARRIER) == SK_LAYOUT_RESOURCE_BARRIER
    && sizeof(D3D12_RESOURCE_TRANSITION_BARRIER) == 24
    && sizeof(D3D12_RESOURCE_ALIASING_BARRIER) == 16
    && sizeof(D3D12_RESOURCE_UAV_BARRIER) == 8
    && sizeof(D3D12_GRAPHICS_PIPELINE_STATE_DESC) == SK_LAYOUT_GRAPHICS_PSO_DESC
    && sizeof(D3D12_COMPUTE_PIPELINE_STATE_DESC) == SK_LAYOUT_COMPUTE_PSO_DESC
    && sizeof(D3D12_SHADER_BYTECODE) == SK_LAYOUT_SHADER_BYTECODE
    && sizeof(D3D12_STREAM_OUTPUT_DESC) == SK_LAYOUT_STREAM_OUTPUT_DESC
    && sizeof(D3D12_INPUT_LAYOUT_DESC) == SK_LAYOUT_INPUT_LAYOUT_DESC
    && sizeof(D3D12_CACHED_PIPELINE_STATE) == SK_LAYOUT_CACHED_PIPELINE_STATE
    && sizeof(D3D12_BLEND_DESC) == SK_LAYOUT_BLEND_DESC
    && sizeof(D3D12_RENDER_TARGET_BLEND_DESC) == 40
    && sizeof(D3D12_RASTERIZER_DESC) == SK_LAYOUT_RASTERIZER_DESC
    && sizeof(D3D12_DEPTH_STENCIL_DESC) == SK_LAYOUT_DEPTH_STENCIL_DESC
    && sizeof(D3D12_DEPTH_STENCILOP_DESC) == 16
    && sizeof(D3D12_SO_DECLARATION_ENTRY) == SK_LAYOUT_SO_DECLARATION_ENTRY
    && sizeof(D3D12_INPUT_ELEMENT_DESC) == SK_LAYOUT_INPUT_ELEMENT_DESC
    && sizeof(D3D12_HEAP_DESC) == SK_LAYOUT_D3D12_HEAP_DESC
    && sizeof(D3D12_QUERY_HEAP_DESC) == SK_LAYOUT_QUERY_HEAP_DESC
    && sizeof(D3D12_COMMAND_SIGNATURE_DESC) == SK_LAYOUT_COMMAND_SIGNATURE_DESC
    && sizeof(D3D12_INDIRECT_ARGUMENT_DESC) == SK_LAYOUT_INDIRECT_ARGUMENT_DESC
    && sizeof(D3D12_TEXTURE_COPY_LOCATION) == SK_LAYOUT_TEXTURE_COPY_LOCATION
    && sizeof(D3D12_VERTEX_BUFFER_VIEW) == SK_LAYOUT_VERTEX_BUFFER_VIEW
    && sizeof(D3D12_INDEX_BUFFER_VIEW) == SK_LAYOUT_INDEX_BUFFER_VIEW
    && sizeof(D3D12_STREAM_OUTPUT_BUFFER_VIEW) == SK_LAYOUT_STREAM_OUTPUT_BUFFER_VIEW
    && sizeof(D3D12_VIEWPORT) == SK_LAYOUT_VIEWPORT
    && sizeof(D3D12_RECT) == SK_LAYOUT_RECT
    && sizeof(D3D12_BOX) == SK_LAYOUT_BOX
    && sizeof(D3D12_SUBRESOURCE_FOOTPRINT) == SK_LAYOUT_SUBRESOURCE_FOOTPRINT
    && sizeof(D3D12_PLACED_SUBRESOURCE_FOOTPRINT) == SK_LAYOUT_PLACED_SUBRESOURCE_FOOTPRINT
    && sizeof(D3D12_DISCARD_REGION) == SK_LAYOUT_DISCARD_REGION
    && sizeof(D3D12_WRITEBUFFERIMMEDIATE_PARAMETER) == SK_LAYOUT_WRITEBUFFERIMMEDIATE_PARAMETER, "stage-b struct sizes match the two-header probe");
static_assert(SK_OFF(D3D12_SHADER_RESOURCE_VIEW_DESC, Format) == 0
    && SK_OFF(D3D12_SHADER_RESOURCE_VIEW_DESC, ViewDimension) == 4
    && SK_OFF(D3D12_SHADER_RESOURCE_VIEW_DESC, Shader4ComponentMapping) == 8
    && SK_OFF(D3D12_SHADER_RESOURCE_VIEW_DESC, Texture2D) == 16
    && SK_OFF(D3D12_BUFFER_SRV, FirstElement) == 0
    && SK_OFF(D3D12_BUFFER_SRV, NumElements) == 8
    && SK_OFF(D3D12_BUFFER_SRV, StructureByteStride) == 12
    && SK_OFF(D3D12_BUFFER_SRV, Flags) == 16
    && SK_OFF(D3D12_TEX1D_SRV, MostDetailedMip) == 0
    && SK_OFF(D3D12_TEX1D_SRV, MipLevels) == 4, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_TEX1D_ARRAY_SRV, MostDetailedMip) == 0
    && SK_OFF(D3D12_TEX1D_ARRAY_SRV, MipLevels) == 4
    && SK_OFF(D3D12_TEX1D_ARRAY_SRV, FirstArraySlice) == 8
    && SK_OFF(D3D12_TEX1D_ARRAY_SRV, ArraySize) == 12
    && SK_OFF(D3D12_TEX2D_SRV, MostDetailedMip) == 0
    && SK_OFF(D3D12_TEX2D_SRV, MipLevels) == 4
    && SK_OFF(D3D12_TEX2D_SRV, PlaneSlice) == 8
    && SK_OFF(D3D12_TEX2D_SRV, ResourceMinLODClamp) == 12
    && SK_OFF(D3D12_TEX2D_ARRAY_SRV, MostDetailedMip) == 0
    && SK_OFF(D3D12_TEX2D_ARRAY_SRV, MipLevels) == 4, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_TEX2D_ARRAY_SRV, FirstArraySlice) == 8
    && SK_OFF(D3D12_TEX2D_ARRAY_SRV, ArraySize) == 12
    && SK_OFF(D3D12_TEX2D_ARRAY_SRV, PlaneSlice) == 16
    && SK_OFF(D3D12_TEX3D_SRV, MostDetailedMip) == 0
    && SK_OFF(D3D12_TEX3D_SRV, MipLevels) == 4
    && SK_OFF(D3D12_TEXCUBE_SRV, MostDetailedMip) == 0
    && SK_OFF(D3D12_TEXCUBE_SRV, MipLevels) == 4
    && SK_OFF(D3D12_TEXCUBE_ARRAY_SRV, MostDetailedMip) == 0
    && SK_OFF(D3D12_TEXCUBE_ARRAY_SRV, First2DArrayFace) == 8
    && SK_OFF(D3D12_TEXCUBE_ARRAY_SRV, NumCubes) == 12, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_CONSTANT_BUFFER_VIEW_DESC, BufferLocation) == 0
    && SK_OFF(D3D12_CONSTANT_BUFFER_VIEW_DESC, SizeInBytes) == 8
    && SK_OFF(D3D12_UNORDERED_ACCESS_VIEW_DESC, Format) == 0
    && SK_OFF(D3D12_UNORDERED_ACCESS_VIEW_DESC, ViewDimension) == 4
    && SK_OFF(D3D12_UNORDERED_ACCESS_VIEW_DESC, Texture2D) == 8
    && SK_OFF(D3D12_BUFFER_UAV, FirstElement) == 0
    && SK_OFF(D3D12_BUFFER_UAV, NumElements) == 8
    && SK_OFF(D3D12_BUFFER_UAV, StructureByteStride) == 12
    && SK_OFF(D3D12_BUFFER_UAV, CounterOffsetInBytes) == 16
    && SK_OFF(D3D12_BUFFER_UAV, Flags) == 24, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_TEX1D_UAV, MipSlice) == 0
    && SK_OFF(D3D12_TEX2D_UAV, MipSlice) == 0
    && SK_OFF(D3D12_TEX2D_UAV, PlaneSlice) == 4
    && SK_OFF(D3D12_TEX2D_ARRAY_UAV, MipSlice) == 0
    && SK_OFF(D3D12_TEX2D_ARRAY_UAV, FirstArraySlice) == 4
    && SK_OFF(D3D12_TEX2D_ARRAY_UAV, ArraySize) == 8
    && SK_OFF(D3D12_TEX2D_ARRAY_UAV, PlaneSlice) == 12
    && SK_OFF(D3D12_TEX3D_UAV, MipSlice) == 0
    && SK_OFF(D3D12_TEX3D_UAV, FirstWSlice) == 4
    && SK_OFF(D3D12_TEX3D_UAV, WSize) == 8, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_DEPTH_STENCIL_VIEW_DESC, Format) == 0
    && SK_OFF(D3D12_DEPTH_STENCIL_VIEW_DESC, ViewDimension) == 4
    && SK_OFF(D3D12_DEPTH_STENCIL_VIEW_DESC, Flags) == 8
    && SK_OFF(D3D12_DEPTH_STENCIL_VIEW_DESC, Texture2D) == 12
    && SK_OFF(D3D12_TEX1D_DSV, MipSlice) == 0
    && SK_OFF(D3D12_TEX2D_DSV, MipSlice) == 0
    && SK_OFF(D3D12_TEX2D_ARRAY_DSV, MipSlice) == 0
    && SK_OFF(D3D12_TEX2D_ARRAY_DSV, FirstArraySlice) == 4
    && SK_OFF(D3D12_TEX2D_ARRAY_DSV, ArraySize) == 8
    && SK_OFF(D3D12_SAMPLER_DESC, Filter) == 0, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_SAMPLER_DESC, AddressU) == 4
    && SK_OFF(D3D12_SAMPLER_DESC, MipLODBias) == 16
    && SK_OFF(D3D12_SAMPLER_DESC, MaxAnisotropy) == 20
    && SK_OFF(D3D12_SAMPLER_DESC, ComparisonFunc) == 24
    && SK_OFF(D3D12_SAMPLER_DESC, BorderColor) == 28
    && SK_OFF(D3D12_SAMPLER_DESC, MinLOD) == 44
    && SK_OFF(D3D12_SAMPLER_DESC, MaxLOD) == 48
    && SK_OFF(D3D12_RESOURCE_BARRIER, Type) == 0
    && SK_OFF(D3D12_RESOURCE_BARRIER, Flags) == 4
    && SK_OFF(D3D12_RESOURCE_BARRIER, Transition) == 8, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_RESOURCE_BARRIER, Aliasing) == 8
    && SK_OFF(D3D12_RESOURCE_BARRIER, UAV) == 8
    && SK_OFF(D3D12_RESOURCE_TRANSITION_BARRIER, pResource) == 0
    && SK_OFF(D3D12_RESOURCE_TRANSITION_BARRIER, Subresource) == 8
    && SK_OFF(D3D12_RESOURCE_TRANSITION_BARRIER, StateBefore) == 12
    && SK_OFF(D3D12_RESOURCE_TRANSITION_BARRIER, StateAfter) == 16
    && SK_OFF(D3D12_RESOURCE_ALIASING_BARRIER, pResourceBefore) == 0
    && SK_OFF(D3D12_RESOURCE_ALIASING_BARRIER, pResourceAfter) == 8
    && SK_OFF(D3D12_RESOURCE_UAV_BARRIER, pResource) == 0
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, pRootSignature) == 0, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, VS) == 8
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, PS) == 24
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, DS) == 40
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, HS) == 56
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, GS) == 72
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, StreamOutput) == 88
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, BlendState) == 120
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, SampleMask) == 448
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, RasterizerState) == 452
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, DepthStencilState) == 496, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, InputLayout) == 552
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, IBStripCutValue) == 568
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, PrimitiveTopologyType) == 572
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, NumRenderTargets) == 576
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, RTVFormats) == 580
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, DSVFormat) == 612
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, SampleDesc) == 616
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, NodeMask) == 624
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, CachedPSO) == 632
    && SK_OFF(D3D12_GRAPHICS_PIPELINE_STATE_DESC, Flags) == 648, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_COMPUTE_PIPELINE_STATE_DESC, pRootSignature) == 0
    && SK_OFF(D3D12_COMPUTE_PIPELINE_STATE_DESC, CS) == 8
    && SK_OFF(D3D12_COMPUTE_PIPELINE_STATE_DESC, NodeMask) == 24
    && SK_OFF(D3D12_COMPUTE_PIPELINE_STATE_DESC, CachedPSO) == 32
    && SK_OFF(D3D12_COMPUTE_PIPELINE_STATE_DESC, Flags) == 48
    && SK_OFF(D3D12_SHADER_BYTECODE, pShaderBytecode) == 0
    && SK_OFF(D3D12_SHADER_BYTECODE, BytecodeLength) == 8
    && SK_OFF(D3D12_STREAM_OUTPUT_DESC, pSODeclaration) == 0
    && SK_OFF(D3D12_STREAM_OUTPUT_DESC, NumEntries) == 8
    && SK_OFF(D3D12_STREAM_OUTPUT_DESC, pBufferStrides) == 16, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_STREAM_OUTPUT_DESC, NumStrides) == 24
    && SK_OFF(D3D12_STREAM_OUTPUT_DESC, RasterizedStream) == 28
    && SK_OFF(D3D12_INPUT_LAYOUT_DESC, pInputElementDescs) == 0
    && SK_OFF(D3D12_INPUT_LAYOUT_DESC, NumElements) == 8
    && SK_OFF(D3D12_CACHED_PIPELINE_STATE, pCachedBlob) == 0
    && SK_OFF(D3D12_CACHED_PIPELINE_STATE, CachedBlobSizeInBytes) == 8
    && SK_OFF(D3D12_BLEND_DESC, AlphaToCoverageEnable) == 0
    && SK_OFF(D3D12_BLEND_DESC, IndependentBlendEnable) == 4
    && SK_OFF(D3D12_BLEND_DESC, RenderTarget) == 8
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, BlendEnable) == 0, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, LogicOpEnable) == 4
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, SrcBlend) == 8
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, DestBlend) == 12
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, BlendOp) == 16
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, SrcBlendAlpha) == 20
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, DestBlendAlpha) == 24
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, BlendOpAlpha) == 28
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, LogicOp) == 32
    && SK_OFF(D3D12_RENDER_TARGET_BLEND_DESC, RenderTargetWriteMask) == 36
    && SK_OFF(D3D12_RASTERIZER_DESC, FillMode) == 0, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_RASTERIZER_DESC, CullMode) == 4
    && SK_OFF(D3D12_RASTERIZER_DESC, FrontCounterClockwise) == 8
    && SK_OFF(D3D12_RASTERIZER_DESC, DepthBias) == 12
    && SK_OFF(D3D12_RASTERIZER_DESC, DepthBiasClamp) == 16
    && SK_OFF(D3D12_RASTERIZER_DESC, SlopeScaledDepthBias) == 20
    && SK_OFF(D3D12_RASTERIZER_DESC, DepthClipEnable) == 24
    && SK_OFF(D3D12_RASTERIZER_DESC, MultisampleEnable) == 28
    && SK_OFF(D3D12_RASTERIZER_DESC, AntialiasedLineEnable) == 32
    && SK_OFF(D3D12_RASTERIZER_DESC, ForcedSampleCount) == 36
    && SK_OFF(D3D12_RASTERIZER_DESC, ConservativeRaster) == 40, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_DEPTH_STENCIL_DESC, DepthEnable) == 0
    && SK_OFF(D3D12_DEPTH_STENCIL_DESC, DepthWriteMask) == 4
    && SK_OFF(D3D12_DEPTH_STENCIL_DESC, DepthFunc) == 8
    && SK_OFF(D3D12_DEPTH_STENCIL_DESC, StencilEnable) == 12
    && SK_OFF(D3D12_DEPTH_STENCIL_DESC, StencilReadMask) == 16
    && SK_OFF(D3D12_DEPTH_STENCIL_DESC, StencilWriteMask) == 17
    && SK_OFF(D3D12_DEPTH_STENCIL_DESC, FrontFace) == 20
    && SK_OFF(D3D12_DEPTH_STENCIL_DESC, BackFace) == 36
    && SK_OFF(D3D12_DEPTH_STENCILOP_DESC, StencilFailOp) == 0
    && SK_OFF(D3D12_DEPTH_STENCILOP_DESC, StencilDepthFailOp) == 4, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_DEPTH_STENCILOP_DESC, StencilPassOp) == 8
    && SK_OFF(D3D12_DEPTH_STENCILOP_DESC, StencilFunc) == 12
    && SK_OFF(D3D12_SO_DECLARATION_ENTRY, Stream) == 0
    && SK_OFF(D3D12_SO_DECLARATION_ENTRY, SemanticName) == 8
    && SK_OFF(D3D12_SO_DECLARATION_ENTRY, SemanticIndex) == 16
    && SK_OFF(D3D12_SO_DECLARATION_ENTRY, StartComponent) == 20
    && SK_OFF(D3D12_SO_DECLARATION_ENTRY, ComponentCount) == 21
    && SK_OFF(D3D12_SO_DECLARATION_ENTRY, OutputSlot) == 22
    && SK_OFF(D3D12_INPUT_ELEMENT_DESC, SemanticName) == 0
    && SK_OFF(D3D12_INPUT_ELEMENT_DESC, SemanticIndex) == 8, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_INPUT_ELEMENT_DESC, Format) == 12
    && SK_OFF(D3D12_INPUT_ELEMENT_DESC, InputSlot) == 16
    && SK_OFF(D3D12_INPUT_ELEMENT_DESC, AlignedByteOffset) == 20
    && SK_OFF(D3D12_INPUT_ELEMENT_DESC, InputSlotClass) == 24
    && SK_OFF(D3D12_INPUT_ELEMENT_DESC, InstanceDataStepRate) == 28
    && SK_OFF(D3D12_HEAP_DESC, SizeInBytes) == 0
    && SK_OFF(D3D12_HEAP_DESC, Properties) == 8
    && SK_OFF(D3D12_HEAP_DESC, Alignment) == 32
    && SK_OFF(D3D12_HEAP_DESC, Flags) == 40
    && SK_OFF(D3D12_QUERY_HEAP_DESC, Type) == 0, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_QUERY_HEAP_DESC, Count) == 4
    && SK_OFF(D3D12_QUERY_HEAP_DESC, NodeMask) == 8
    && SK_OFF(D3D12_COMMAND_SIGNATURE_DESC, ByteStride) == 0
    && SK_OFF(D3D12_COMMAND_SIGNATURE_DESC, NumArgumentDescs) == 4
    && SK_OFF(D3D12_COMMAND_SIGNATURE_DESC, pArgumentDescs) == 8
    && SK_OFF(D3D12_COMMAND_SIGNATURE_DESC, NodeMask) == 16
    && SK_OFF(D3D12_INDIRECT_ARGUMENT_DESC, Type) == 0
    && SK_OFF(D3D12_INDIRECT_ARGUMENT_DESC, VertexBuffer) == 4
    && SK_OFF(D3D12_TEXTURE_COPY_LOCATION, pResource) == 0
    && SK_OFF(D3D12_TEXTURE_COPY_LOCATION, Type) == 8, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_TEXTURE_COPY_LOCATION, PlacedFootprint) == 16
    && SK_OFF(D3D12_VERTEX_BUFFER_VIEW, BufferLocation) == 0
    && SK_OFF(D3D12_VERTEX_BUFFER_VIEW, SizeInBytes) == 8
    && SK_OFF(D3D12_VERTEX_BUFFER_VIEW, StrideInBytes) == 12
    && SK_OFF(D3D12_INDEX_BUFFER_VIEW, BufferLocation) == 0
    && SK_OFF(D3D12_INDEX_BUFFER_VIEW, SizeInBytes) == 8
    && SK_OFF(D3D12_INDEX_BUFFER_VIEW, Format) == 12
    && SK_OFF(D3D12_STREAM_OUTPUT_BUFFER_VIEW, BufferLocation) == 0
    && SK_OFF(D3D12_STREAM_OUTPUT_BUFFER_VIEW, SizeInBytes) == 8
    && SK_OFF(D3D12_STREAM_OUTPUT_BUFFER_VIEW, BufferFilledSizeLocation) == 16, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_VIEWPORT, TopLeftX) == 0
    && SK_OFF(D3D12_VIEWPORT, Width) == 8
    && SK_OFF(D3D12_VIEWPORT, MinDepth) == 16
    && SK_OFF(D3D12_RECT, left) == 0
    && SK_OFF(D3D12_RECT, top) == 4
    && SK_OFF(D3D12_RECT, right) == 8
    && SK_OFF(D3D12_RECT, bottom) == 12
    && SK_OFF(D3D12_BOX, left) == 0
    && SK_OFF(D3D12_BOX, right) == 12
    && SK_OFF(D3D12_SUBRESOURCE_FOOTPRINT, Format) == 0, "stage-b field offsets match the two-header probe");
static_assert(SK_OFF(D3D12_SUBRESOURCE_FOOTPRINT, RowPitch) == 16
    && SK_OFF(D3D12_PLACED_SUBRESOURCE_FOOTPRINT, Offset) == 0
    && SK_OFF(D3D12_PLACED_SUBRESOURCE_FOOTPRINT, Footprint) == 8
    && SK_OFF(D3D12_DISCARD_REGION, NumRects) == 0
    && SK_OFF(D3D12_DISCARD_REGION, pRects) == 8
    && SK_OFF(D3D12_WRITEBUFFERIMMEDIATE_PARAMETER, Dest) == 0
    && SK_OFF(D3D12_WRITEBUFFERIMMEDIATE_PARAMETER, Value) == 8, "stage-b field offsets match the two-header probe");
static_assert(D3D12_RESOURCE_BARRIER_FLAG_BEGIN_ONLY == 0x1 && D3D12_RESOURCE_BARRIER_FLAG_END_ONLY == 0x2 && D3D12_FENCE_FLAG_SHARED == 0x1 && D3D12_FENCE_FLAG_SHARED_CROSS_ADAPTER == 0x2
    && D3D12_FENCE_FLAG_NON_MONITORED == 0x4 && D3D12_HEAP_TYPE_CUSTOM == 4 && D3D12_CPU_PAGE_PROPERTY_WRITE_BACK == 3 && D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE == 0x1, "PC stage-b enum values");
static_assert(D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET == 0x1 && D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL == 0x2 && D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS == 0x4
    && D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE == 0x8 && D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER == 0x10 && D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS == 0x20
    && D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE == 0x100 && D3D12_RESOURCE_FLAG_VIDEO_DECODE_REFERENCE_ONLY == 0x40, "PC resource flag values the XS->PC flag mapper relies on");
static_assert(D3D12_RESOURCE_STATE_COMMON == 0 && D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE == 0x400000 && D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE == 0x1000000
    && D3D12_RESOURCE_STATE_GENERIC_READ == 0xAC3 && D3D12_RESOURCE_STATE_VIDEO_DECODE_READ == 0x10000 && D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE == 0x20000
    && D3D12_RESOURCE_STATE_VIDEO_PROCESS_READ == 0x40000 && D3D12_RESOURCE_STATE_VIDEO_PROCESS_WRITE == 0x80000 && D3D12_RESOURCE_STATE_VIDEO_ENCODE_READ == 0x200000
    && D3D12_RESOURCE_STATE_VIDEO_ENCODE_WRITE == 0x800000 && D3D12_RESOURCE_STATE_RESERVED_INTERNAL_80000000 == 0x80000000, "PC resource state values the XS->PC state mapper relies on");
static_assert(sizeof(D3D12_CPU_DESCRIPTOR_HANDLE) == sizeof(sk_cpu_descriptor_handle) && offsetof(D3D12_CPU_DESCRIPTOR_HANDLE, ptr) == 0 && offsetof(sk_cpu_descriptor_handle, ptr) == 0, "CPU descriptor handle is one pointer on both sides");
static_assert(sizeof(D3D12_RESOURCE_BARRIER) == SK_LAYOUT_RESOURCE_BARRIER, "barrier size for the per-chunk translation array");
static_assert(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV == 0 && D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER == 1 && D3D12_HEAP_TYPE_DEFAULT == 1 && D3D12_HEAP_TYPE_UPLOAD == 2 && D3D12_TEXTURE_LAYOUT_UNKNOWN == 0 && D3D12_TEXTURE_LAYOUT_ROW_MAJOR == 1 && D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET == 1 && D3D12_RTV_DIMENSION_TEXTURE2D == 4, "pc enum values");

typedef HRESULT(WINAPI* sk_pfn_d3d12_create_device)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
typedef HRESULT(WINAPI* sk_pfn_serialize_versioned)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3D10Blob**, ID3D10Blob**);
typedef HRESULT(WINAPI* sk_pfn_create_versioned_rs_deserializer)(const void*, size_t, REFIID, void**);

static HMODULE sk_d3d12_module;
static sk_pfn_d3d12_create_device sk_d3d12_create_device;
static sk_pfn_serialize_versioned sk_pc_serialize_versioned;
static sk_pfn_create_versioned_rs_deserializer sk_pc_create_rs_deserializer;

void sk_pc_log(const char* message)
{
    char line[512];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "scarlett-kit d3d12_xs: %s\n", message);
    if (n > 0)
        OutputDebugStringA(line);
}

static bool sk_load_d3d12(void)
{
    if (sk_d3d12_create_device)
        return true;
    sk_d3d12_module = LoadLibraryA("d3d12.dll");
    if (!sk_d3d12_module)
    {
        sk_pc_log("d3d12.dll not found");
        return false;
    }
    sk_d3d12_create_device = reinterpret_cast<sk_pfn_d3d12_create_device>(GetProcAddress(sk_d3d12_module, "D3D12CreateDevice"));
    sk_pc_serialize_versioned = reinterpret_cast<sk_pfn_serialize_versioned>(GetProcAddress(sk_d3d12_module, "D3D12SerializeVersionedRootSignature"));
    sk_pc_create_rs_deserializer = reinterpret_cast<sk_pfn_create_versioned_rs_deserializer>(GetProcAddress(sk_d3d12_module, "D3D12CreateVersionedRootSignatureDeserializer"));
    if (!sk_d3d12_create_device)
    {
        sk_pc_log("D3D12CreateDevice not exported by d3d12.dll");
        return false;
    }
    return true;
}

static sk_pc_object* sk_obj(void* p)
{
    return reinterpret_cast<sk_pc_object*>(p);
}

static sk_hresult sk_create_device(sk_pc_object** out_device)
{
    if (!out_device)
        return SK_E_POINTER;
    (*out_device) = nullptr;
    if (!sk_load_d3d12())
        return SK_E_FAIL;
    ID3D12Device* device = nullptr;
    HRESULT hr = sk_d3d12_create_device(nullptr, D3D_FEATURE_LEVEL_11_0, IID_ID3D12Device, reinterpret_cast<void**>(&device));
    if (FAILED(hr) || !device)
    {
        sk_pc_log("D3D12CreateDevice failed");
        return hr;
    }
    (*out_device) = sk_obj(device);
    return SK_S_OK;
}

static uint32_t sk_device_max_version(sk_pc_object* d)
{
    const IID* chain[] = { &IID_ID3D12Device11, &IID_ID3D12Device10, &IID_ID3D12Device9, &IID_ID3D12Device8, &IID_ID3D12Device7, &IID_ID3D12Device6, &IID_ID3D12Device5, &IID_ID3D12Device4, &IID_ID3D12Device3, &IID_ID3D12Device2, &IID_ID3D12Device1 };
    void* probe = nullptr;
    for (uint32_t i = 0; i < 11; ++i)
    {
        if (SUCCEEDED(reinterpret_cast<IUnknown*>(d)->QueryInterface(*chain[i], &probe)) && probe)
        {
            reinterpret_cast<IUnknown*>(probe)->Release();
            return 11 - i;
        }
    }
    return 0;
}

static uint32_t sk_device_get_node_count(sk_pc_object* d)
{
    return reinterpret_cast<ID3D12Device*>(d)->GetNodeCount();
}

static sk_hresult sk_device_create_command_queue(sk_pc_object* d, const sk_pc_command_queue_desc* desc, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12CommandQueue* queue = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommandQueue(reinterpret_cast<const D3D12_COMMAND_QUEUE_DESC*>(desc), IID_ID3D12CommandQueue, reinterpret_cast<void**>(&queue));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(queue);
    return SK_S_OK;
}

static sk_hresult sk_device_create_command_allocator(sk_pc_object* d, sk_pc_command_list_type type, sk_pc_object** out)
{
    if (!out)
        return SK_E_POINTER;
    (*out) = nullptr;
    if (type != SK_PC_COMMAND_LIST_TYPE_DIRECT && type != SK_PC_COMMAND_LIST_TYPE_BUNDLE && type != SK_PC_COMMAND_LIST_TYPE_COMPUTE && type != SK_PC_COMMAND_LIST_TYPE_COPY)
        return SK_E_INVALIDARG;
    ID3D12CommandAllocator* allocator = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommandAllocator(static_cast<D3D12_COMMAND_LIST_TYPE>(type), IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&allocator));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(allocator);
    return SK_S_OK;
}

static sk_hresult sk_device_create_command_list(sk_pc_object* d, uint32_t node_mask, sk_pc_command_list_type type, sk_pc_object* allocator, sk_pc_object* initial_state, sk_pc_object** out)
{
    if (!out || !allocator)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommandList(node_mask, static_cast<D3D12_COMMAND_LIST_TYPE>(type),
        reinterpret_cast<ID3D12CommandAllocator*>(allocator), reinterpret_cast<ID3D12PipelineState*>(initial_state), IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&list));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(list);
    return SK_S_OK;
}

static sk_hresult sk_device_create_descriptor_heap(sk_pc_object* d, const sk_pc_descriptor_heap_desc* desc, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12DescriptorHeap* heap = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateDescriptorHeap(reinterpret_cast<const D3D12_DESCRIPTOR_HEAP_DESC*>(desc), IID_ID3D12DescriptorHeap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(heap);
    return SK_S_OK;
}

static uint32_t sk_device_get_descriptor_handle_increment_size(sk_pc_object* d, uint32_t heap_type)
{
    return reinterpret_cast<ID3D12Device*>(d)->GetDescriptorHandleIncrementSize(static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(heap_type));
}

static const uint32_t SK_XS_RESOURCE_FLAG_RAYTRACING = 0x80u;
static const uint32_t SK_XS_RESOURCE_FLAG_FORCE_HTILE_OR_DCC_COMPAT = 0x100u;
static const uint32_t SK_XS_RESOURCE_FLAG_FORCE_FMASK_COMPAT = 0x200u;
static const uint32_t SK_XS_RESOURCE_FLAG_PREFER_INDEX_BUFFER = 0x10000u;
static const uint32_t SK_XS_RESOURCE_FLAG_PREFER_INDIRECT_BUFFER = 0x20000u;
static const uint32_t SK_XS_RESOURCE_FLAG_PREFER_PREDICATION_BUFFER = 0x40000u;
static const uint32_t SK_XS_RESOURCE_FLAG_PREFER_STREAM_OUTPUT = 0x80000u;
static const uint32_t SK_XS_RESOURCE_FLAG_DENY_COMPRESSION_DATA = 0x300000u;
static const uint32_t SK_XS_RESOURCE_FLAG_FORCE_TEXTURE_COMPAT = 0x800000u;
static const uint32_t SK_XS_RESOURCE_FLAG_ALLOW_DCC = 0x400000u;
static const uint32_t SK_XS_RESOURCE_FLAG_DENY_DEPTH_COMPRESSION_EXPCLEAR = 0x1000000u;
static const uint32_t SK_XS_RESOURCE_FLAG_DENY_DEPTH_COMPRESSION_PLANES = 0x2000000u;
static const uint32_t SK_XS_RESOURCE_FLAG_DENY_STENCIL_COMPRESSION_SMEM = 0x4000000u;
static const uint32_t SK_XS_RESOURCE_FLAG_DENY_DEPTH_STENCIL_HTILE = 0x80000000u;
static const uint32_t SK_XS_RESOURCE_FLAG_KNOWN_MASK = 0x3fu | SK_XS_RESOURCE_FLAG_RAYTRACING | SK_XS_RESOURCE_FLAG_FORCE_HTILE_OR_DCC_COMPAT | SK_XS_RESOURCE_FLAG_FORCE_FMASK_COMPAT
    | SK_XS_RESOURCE_FLAG_PREFER_INDEX_BUFFER | SK_XS_RESOURCE_FLAG_PREFER_INDIRECT_BUFFER | SK_XS_RESOURCE_FLAG_PREFER_PREDICATION_BUFFER | SK_XS_RESOURCE_FLAG_PREFER_STREAM_OUTPUT
    | SK_XS_RESOURCE_FLAG_DENY_COMPRESSION_DATA | SK_XS_RESOURCE_FLAG_FORCE_TEXTURE_COMPAT | SK_XS_RESOURCE_FLAG_ALLOW_DCC | SK_XS_RESOURCE_FLAG_DENY_DEPTH_COMPRESSION_EXPCLEAR
    | SK_XS_RESOURCE_FLAG_DENY_DEPTH_COMPRESSION_PLANES | SK_XS_RESOURCE_FLAG_DENY_STENCIL_COMPRESSION_SMEM | SK_XS_RESOURCE_FLAG_DENY_DEPTH_STENCIL_HTILE;
static const uint32_t SK_XS_RESOURCE_STATE_PRESENT = 0x100000u;
static const uint32_t SK_XS_RESOURCE_STATE_GENERIC_READ = 0x8C3u;
static const uint32_t SK_XS_RESOURCE_STATE_PUBLIC_MASK = 0x3FFFu | D3D12_RESOURCE_STATE_VIDEO_DECODE_READ | D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE | D3D12_RESOURCE_STATE_VIDEO_PROCESS_READ
    | D3D12_RESOURCE_STATE_VIDEO_PROCESS_WRITE | D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE | D3D12_RESOURCE_STATE_VIDEO_ENCODE_READ | D3D12_RESOURCE_STATE_VIDEO_ENCODE_WRITE
    | D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE;
static_assert(SK_XS_RESOURCE_STATE_PUBLIC_MASK == 0x1EF3FFFu, "PC public resource state whitelist");
static volatile LONG sk_pc_logged_unknown_resource_flag;
static volatile LONG sk_pc_logged_unknown_resource_state;

static volatile LONG sk_pc_logged_rt_ds_resolved;
static volatile LONG sk_pc_logged_console_only_feature_support;
static D3D12_RESOURCE_FLAGS sk_pc_resource_flags(uint32_t xs, bool on_arena_heap);

static uint32_t sk_pc_format(uint32_t format)
{
    switch (format)
    {
    case 118:
        return 20;
    case 119:
        return 21;
    case 120:
        return 22;
    default:
        return format;
    }
}

static bool sk_pc_format_console_only(uint32_t format)
{
    return format == 116 || format == 117;
}

static bool sk_pc_format_refuse(uint32_t format, const char* where)
{
    if (!sk_pc_format_console_only(format))
        return false;
    char line[192];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "%s: console-only format %u has no PC DXGI value, E_NOTIMPL", where, format);
    if (n > 0)
        sk_pc_log(line);
    return true;
}

static const D3D12_CLEAR_VALUE* sk_pc_clear_value_translate(const void* in, D3D12_CLEAR_VALUE* out)
{
    if (!in)
        return nullptr;
    *out = *reinterpret_cast<const D3D12_CLEAR_VALUE*>(in);
    out->Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(out->Format)));
    return out;
}

static bool sk_pc_format_is_depth(uint32_t format)
{
    switch (format)
    {
    case 19:
    case 20:
    case 21:
    case 22:
    case 40:
    case 118:
    case 45:
    case 51:
    case 70:
    case 71:
    case 72:
    case 73:
    case 74:
        return true;
    default:
        return false;
    }
}

static D3D12_RESOURCE_FLAGS sk_pc_resource_flags_for_format(uint32_t xs, bool on_arena_heap, uint32_t format)
{
    uint32_t flags = static_cast<uint32_t>(sk_pc_resource_flags(xs, on_arena_heap));
    const uint32_t both = static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) | static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
    if ((flags & both) == both)
    {
        const bool depth = sk_pc_format_is_depth(format);
        flags &= ~both;
        flags |= static_cast<uint32_t>(depth ? D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL : D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
        if (InterlockedCompareExchange(&sk_pc_logged_rt_ds_resolved, 1, 0) == 0)
        {
            char line[160];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "resource flags asked for RENDER_TARGET and DEPTH_STENCIL at once; kept %s for format %u", depth ? "DEPTH_STENCIL" : "RENDER_TARGET", format);
            if (n > 0)
                sk_pc_log(line);
        }
    }
    return static_cast<D3D12_RESOURCE_FLAGS>(flags);
}

static D3D12_RESOURCE_FLAGS sk_pc_resource_flags(uint32_t xs, bool on_arena_heap)
{
    uint32_t pc = xs & 0x3fu;
    if (xs & SK_XS_RESOURCE_FLAG_RAYTRACING)
        pc |= D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE;
    if (on_arena_heap)
        pc |= D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER;
    if ((xs & ~SK_XS_RESOURCE_FLAG_KNOWN_MASK) != 0 && InterlockedCompareExchange(&sk_pc_logged_unknown_resource_flag, 1, 0) == 0)
    {
        char line[128];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "resource flags 0x%08x have no PC definition and were dropped", xs & ~SK_XS_RESOURCE_FLAG_KNOWN_MASK);
        if (n > 0)
            sk_pc_log(line);
    }
    return static_cast<D3D12_RESOURCE_FLAGS>(pc);
}

static volatile LONG sk_pc_logged_depth_uav;

static D3D12_RESOURCE_FLAGS sk_pc_flags_drop_depth_uav(D3D12_RESOURCE_FLAGS flags, uint32_t format)
{
    const uint32_t depth_uav = static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) | static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    if ((static_cast<uint32_t>(flags) & depth_uav) == depth_uav && sk_pc_format_is_depth(format))
    {
        flags = static_cast<D3D12_RESOURCE_FLAGS>(static_cast<uint32_t>(flags) & ~static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS));
        if (InterlockedCompareExchange(&sk_pc_logged_depth_uav, 1, 0) == 0)
        {
            char line[224];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "resource flags asked for DEPTH_STENCIL and UNORDERED_ACCESS on depth format %u: a PC depth image has no storage view, UAV dropped", format);
            if (n > 0)
                sk_pc_log(line);
        }
    }
    return flags;
}

static uint64_t sk_pc_depth_uav_twin_bytes(ID3D12Device* device, const D3D12_RESOURCE_DESC* primary)
{
    D3D12_RESOURCE_DESC twin = *primary;
    twin.Format = DXGI_FORMAT_R32_TYPELESS;
    twin.Alignment = 0;
    twin.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    twin.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    D3D12_RESOURCE_ALLOCATION_INFO info = {};
    device->GetResourceAllocationInfo(&info, 1, 1, &twin);
    if (info.SizeInBytes == 0 || info.SizeInBytes == ~0ull)
        return 0;
    const uint64_t alignment = info.Alignment ? info.Alignment : D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    return (info.SizeInBytes + alignment - 1) & ~(alignment - 1);
}

static volatile LONG sk_pc_logged_layout_swizzle_bits;
static volatile LONG sk_pc_logged_layout_unclassified;

static D3D12_TEXTURE_LAYOUT sk_pc_texture_layout(D3D12_RESOURCE_DIMENSION dim, D3D12_TEXTURE_LAYOUT xs_layout)
{
    const uint32_t l = static_cast<uint32_t>(xs_layout);
    if (l <= static_cast<uint32_t>(D3D12_TEXTURE_LAYOUT_64KB_STANDARD_SWIZZLE))
        return xs_layout;
    const uint32_t mode = l & 0x11fu;
    const LONG bit = (mode >= 0x100u && mode <= 0x11fu) ? static_cast<LONG>(1u << (mode - 0x100u)) : 0;
    bool log_now;
    if (bit != 0)
        log_now = (InterlockedOr(&sk_pc_logged_layout_swizzle_bits, bit) & bit) == 0;
    else
        log_now = InterlockedCompareExchange(&sk_pc_logged_layout_unclassified, 1, 0) == 0;
    if (log_now)
    {
        char line[192];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "texture layout 0x%x (dim=%d, console swizzle mode 0x%x, bank rotation 0x%x): no PC layout exists, asked with UNKNOWN",
            l, static_cast<int>(dim), mode, l & ~0x11fu);
        if (n > 0)
            sk_pc_log(line);
    }
    return D3D12_TEXTURE_LAYOUT_UNKNOWN;
}

static D3D12_RESOURCE_STATES sk_pc_resource_state(uint32_t xs)
{
    uint32_t s = xs;
    if ((s & SK_XS_RESOURCE_STATE_PRESENT) != 0)
    {
        s &= ~SK_XS_RESOURCE_STATE_PRESENT;
        if (s == 0)
            s = D3D12_RESOURCE_STATE_COMMON;
    }
    if ((s & SK_XS_RESOURCE_STATE_GENERIC_READ) == SK_XS_RESOURCE_STATE_GENERIC_READ)
        s = (s & ~SK_XS_RESOURCE_STATE_GENERIC_READ) | D3D12_RESOURCE_STATE_GENERIC_READ;
    const uint32_t dropped = s & ~SK_XS_RESOURCE_STATE_PUBLIC_MASK;
    s &= SK_XS_RESOURCE_STATE_PUBLIC_MASK;
    if (dropped != 0 && InterlockedCompareExchange(&sk_pc_logged_unknown_resource_state, 1, 0) == 0)
    {
        char line[128];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "resource state 0x%08x has bits with no PC definition and they were dropped", dropped);
        if (n > 0)
            sk_pc_log(line);
    }
    return static_cast<D3D12_RESOURCE_STATES>(s);
}

static sk_hresult sk_device_create_committed_resource(sk_pc_object* d, const void* heap_properties_20_bytes, const void* resource_desc_56_bytes, uint32_t xs_flags, uint32_t xs_initial_state, const void* clear_value_20_bytes_or_null, sk_pc_object** out)
{
    if (!out || !heap_properties_20_bytes || !resource_desc_56_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Resource* resource = nullptr;
    D3D12_RESOURCE_DESC desc = *reinterpret_cast<const D3D12_RESOURCE_DESC*>(resource_desc_56_bytes);
    if (sk_pc_format_refuse(static_cast<uint32_t>(desc.Format), "CreateCommittedResource"))
        return E_NOTIMPL;
    desc.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(desc.Format)));
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, false, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    desc.Layout = sk_pc_texture_layout(desc.Dimension, desc.Layout);
    D3D12_CLEAR_VALUE translated_clear;
    const D3D12_CLEAR_VALUE* clear = sk_pc_clear_value_translate(clear_value_20_bytes_or_null, &translated_clear);
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommittedResource(reinterpret_cast<const D3D12_HEAP_PROPERTIES*>(heap_properties_20_bytes), D3D12_HEAP_FLAG_NONE,
        &desc, sk_pc_resource_state(xs_initial_state), clear, IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
    {
        sk_pc_log("CreateCommittedResource failed");
        return hr;
    }
    (*out) = sk_obj(resource);
    return SK_S_OK;
}

static void sk_device_create_render_target_view(sk_pc_object* d, sk_pc_object* resource_or_null, const sk_pc_rtv_desc* desc_or_null, sk_cpu_descriptor_handle dest)
{
    D3D12_CPU_DESCRIPTOR_HANDLE h;
    h.ptr = dest.ptr;
    const D3D12_RENDER_TARGET_VIEW_DESC* use = reinterpret_cast<const D3D12_RENDER_TARGET_VIEW_DESC*>(desc_or_null);
    D3D12_RENDER_TARGET_VIEW_DESC local;
    if (use)
    {
        local = *use;
        local.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(local.Format)));
        use = &local;
    }
    reinterpret_cast<ID3D12Device*>(d)->CreateRenderTargetView(reinterpret_cast<ID3D12Resource*>(resource_or_null), use, h);
}

static void sk_device_copy_descriptors_simple(sk_pc_object* d, uint32_t count, sk_cpu_descriptor_handle dest, sk_cpu_descriptor_handle src, uint32_t heap_type)
{
    D3D12_CPU_DESCRIPTOR_HANDLE dh, sh;
    dh.ptr = dest.ptr;
    sh.ptr = src.ptr;
    reinterpret_cast<ID3D12Device*>(d)->CopyDescriptorsSimple(count, dh, sh, static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(heap_type));
}

static sk_hresult sk_device_check_feature_support(sk_pc_object* d, uint32_t feature, void* data, uint32_t size)
{
    if (!data)
        return SK_E_POINTER;
    ID3D12Device* device = reinterpret_cast<ID3D12Device*>(d);
    if (feature == D3D12_FEATURE_FORMAT_SUPPORT || feature == D3D12_FEATURE_FORMAT_INFO)
    {
        const uint32_t expected = feature == D3D12_FEATURE_FORMAT_SUPPORT ? sizeof(D3D12_FEATURE_DATA_FORMAT_SUPPORT) : sizeof(D3D12_FEATURE_DATA_FORMAT_INFO);
        if (size != expected)
            return SK_E_INVALIDARG;
        uint32_t* format = static_cast<uint32_t*>(data);
        if (sk_pc_format_console_only(*format))
        {
            if (InterlockedCompareExchange(&sk_pc_logged_console_only_feature_support, 1, 0) == 0)
            {
                char line[200];
                int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CheckFeatureSupport: console-only format %u has no PC DXGI value, reporting no support", *format);
                if (n > 0)
                    sk_pc_log(line);
            }
            if (feature == D3D12_FEATURE_FORMAT_SUPPORT)
            {
                D3D12_FEATURE_DATA_FORMAT_SUPPORT* support = static_cast<D3D12_FEATURE_DATA_FORMAT_SUPPORT*>(data);
                support->Support1 = static_cast<D3D12_FORMAT_SUPPORT1>(0);
                support->Support2 = static_cast<D3D12_FORMAT_SUPPORT2>(0);
            }
            else
                static_cast<D3D12_FEATURE_DATA_FORMAT_INFO*>(data)->PlaneCount = 0;
            return SK_S_OK;
        }
        const uint32_t pc_format = sk_pc_format(*format);
        if (pc_format == *format)
            return device->CheckFeatureSupport(static_cast<D3D12_FEATURE>(feature), data, size);
        const uint32_t guest_format = *format;
        *format = pc_format;
        const HRESULT hr = device->CheckFeatureSupport(static_cast<D3D12_FEATURE>(feature), data, size);
        *format = guest_format;
        return hr;
    }
    return device->CheckFeatureSupport(static_cast<D3D12_FEATURE>(feature), data, size);
}

static sk_hresult sk_device_get_device_removed_reason(sk_pc_object* d)
{
    return reinterpret_cast<ID3D12Device*>(d)->GetDeviceRemovedReason();
}

static void sk_device_get_adapter_luid(sk_pc_object* d, uint8_t luid_out[8])
{
    LUID l;
    memset(&l, 0, sizeof(l));
    reinterpret_cast<ID3D12Device*>(d)->GetAdapterLuid(&l);
    memcpy(luid_out, &l, 8);
}

static sk_cpu_descriptor_handle sk_heap_get_cpu_start(sk_pc_object* h)
{
    D3D12_CPU_DESCRIPTOR_HANDLE c;
    memset(&c, 0, sizeof(c));
    reinterpret_cast<ID3D12DescriptorHeap*>(h)->GetCPUDescriptorHandleForHeapStart(&c);
    sk_cpu_descriptor_handle r;
    r.ptr = c.ptr;
    return r;
}

static sk_gpu_descriptor_handle sk_heap_get_gpu_start(sk_pc_object* h)
{
    D3D12_GPU_DESCRIPTOR_HANDLE g;
    memset(&g, 0, sizeof(g));
    reinterpret_cast<ID3D12DescriptorHeap*>(h)->GetGPUDescriptorHandleForHeapStart(&g);
    sk_gpu_descriptor_handle r;
    r.ptr = g.ptr;
    return r;
}

static void sk_heap_get_desc(sk_pc_object* h, sk_pc_descriptor_heap_desc* out_desc)
{
    if (!out_desc)
        return;
    D3D12_DESCRIPTOR_HEAP_DESC d;
    memset(&d, 0, sizeof(d));
    reinterpret_cast<ID3D12DescriptorHeap*>(h)->GetDesc(&d);
    memcpy(out_desc, &d, sizeof(d));
}

static sk_hresult sk_list_close(sk_pc_object* l)
{
    return reinterpret_cast<ID3D12GraphicsCommandList*>(l)->Close();
}

static sk_hresult sk_list_reset(sk_pc_object* l, sk_pc_object* allocator, sk_pc_object* initial_state)
{
    if (!allocator)
        return SK_E_POINTER;
    return reinterpret_cast<ID3D12GraphicsCommandList*>(l)->Reset(reinterpret_cast<ID3D12CommandAllocator*>(allocator), reinterpret_cast<ID3D12PipelineState*>(initial_state));
}

static void sk_list_om_set_render_targets(sk_pc_object* l, uint32_t count, const sk_cpu_descriptor_handle* rtv, sk_bool32 single_handle_to_descriptor_range, const sk_cpu_descriptor_handle* dsv)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->OMSetRenderTargets(count, reinterpret_cast<const D3D12_CPU_DESCRIPTOR_HANDLE*>(rtv), single_handle_to_descriptor_range != 0, reinterpret_cast<const D3D12_CPU_DESCRIPTOR_HANDLE*>(dsv));
}

static void sk_list_clear_render_target_view(sk_pc_object* l, sk_cpu_descriptor_handle rtv, const float color[4], uint32_t num_rects, const void* rects)
{
    D3D12_CPU_DESCRIPTOR_HANDLE h;
    h.ptr = rtv.ptr;
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearRenderTargetView(h, color, num_rects, reinterpret_cast<const D3D12_RECT*>(rects));
}

static sk_pc_command_list_type sk_list_get_type(sk_pc_object* l)
{
    return static_cast<sk_pc_command_list_type>(reinterpret_cast<ID3D12GraphicsCommandList*>(l)->GetType());
}

static sk_hresult sk_queue_execute_command_lists(sk_pc_object* q, uint32_t count, sk_pc_object* const* lists)
{
    reinterpret_cast<ID3D12CommandQueue*>(q)->ExecuteCommandLists(count, reinterpret_cast<ID3D12CommandList* const*>(lists));
    return SK_S_OK;
}

static uint64_t sk_resource_get_gpu_virtual_address(sk_pc_object* r)
{
    return reinterpret_cast<ID3D12Resource*>(r)->GetGPUVirtualAddress();
}

static void sk_resource_get_desc(sk_pc_object* r, void* out_desc_56_bytes)
{
    if (!out_desc_56_bytes)
        return;
    D3D12_RESOURCE_DESC d;
    memset(&d, 0, sizeof(d));
    reinterpret_cast<ID3D12Resource*>(r)->GetDesc(&d);
    memcpy(out_desc_56_bytes, &d, sizeof(d));
}

static uint32_t sk_object_add_ref(sk_pc_object* o)
{
    return reinterpret_cast<IUnknown*>(o)->AddRef();
}

static uint32_t sk_object_release(sk_pc_object* o)
{
    return reinterpret_cast<IUnknown*>(o)->Release();
}

static sk_hresult sk_object_get_private_data(sk_pc_object* o, const sk_guid* guid, sk_uint* size, void* data)
{
    return reinterpret_cast<ID3D12Object*>(o)->GetPrivateData(*reinterpret_cast<const GUID*>(guid), size, data);
}

static sk_hresult sk_object_set_private_data(sk_pc_object* o, const sk_guid* guid, sk_uint size, const void* data)
{
    return reinterpret_cast<ID3D12Object*>(o)->SetPrivateData(*reinterpret_cast<const GUID*>(guid), size, data);
}

static sk_hresult sk_object_set_private_data_interface_null(sk_pc_object* o, const sk_guid* guid)
{
    return reinterpret_cast<ID3D12Object*>(o)->SetPrivateDataInterface(*reinterpret_cast<const GUID*>(guid), nullptr);
}

static sk_hresult sk_object_set_name(sk_pc_object* o, const wchar_t* name)
{
    return reinterpret_cast<ID3D12Object*>(o)->SetName(name);
}

static sk_hresult sk_serialize_versioned_root_signature(const void* desc_48_bytes, sk_pc_object** out_blob, sk_pc_object** out_error_blob)
{
    if (!out_blob || !desc_48_bytes)
        return SK_E_POINTER;
    (*out_blob) = nullptr;
    if (out_error_blob)
        (*out_error_blob) = nullptr;
    if (!sk_load_d3d12() || !sk_pc_serialize_versioned)
    {
        sk_pc_log("D3D12SerializeVersionedRootSignature missing in d3d12.dll");
        return SK_E_FAIL;
    }
    ID3D10Blob* blob = nullptr;
    ID3D10Blob* err = nullptr;
    HRESULT hr = sk_pc_serialize_versioned(reinterpret_cast<const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*>(desc_48_bytes), &blob, &err);
    if (err)
        err->Release();
    if (FAILED(hr))
    {
        sk_pc_log("D3D12SerializeVersionedRootSignature failed on the PC side");
        return hr;
    }
    (*out_blob) = sk_obj(blob);
    return SK_S_OK;
}

static void* sk_blob_get_buffer(sk_pc_object* b)
{
    return reinterpret_cast<ID3D10Blob*>(b)->GetBufferPointer();
}

static size_t sk_blob_get_size(sk_pc_object* b)
{
    return reinterpret_cast<ID3D10Blob*>(b)->GetBufferSize();
}


enum
{
    SK_RS_MEM_SRV = 1,
    SK_RS_OUT_UAV = 2
};

static uint32_t sk_rs_range_bit(D3D12_DESCRIPTOR_RANGE_TYPE type)
{
    if (type == D3D12_DESCRIPTOR_RANGE_TYPE_SRV)
        return SK_RS_MEM_SRV;
    if (type == D3D12_DESCRIPTOR_RANGE_TYPE_UAV)
        return SK_RS_OUT_UAV;
    return 0;
}

static uint32_t sk_rs_exposed_lift_bindings(const D3D12_ROOT_SIGNATURE_DESC1* desc, uint32_t* cost)
{
    uint32_t exposed = 0;
    uint32_t total = 0;
    for (uint32_t i = 0; i < desc->NumParameters; ++i)
    {
        const D3D12_ROOT_PARAMETER1* param = &desc->pParameters[i];
        if (param->ParameterType == D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE)
        {
            total += 1;
            for (uint32_t j = 0; j < param->DescriptorTable.NumDescriptorRanges; ++j)
            {
                const D3D12_DESCRIPTOR_RANGE1* range = &param->DescriptorTable.pDescriptorRanges[j];
                if (range->RegisterSpace == 0 && range->BaseShaderRegister == 0 && range->NumDescriptors >= 1)
                    exposed |= sk_rs_range_bit(range->RangeType);
            }
        }
        else if (param->ParameterType == D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS)
        {
            total += param->Constants.Num32BitValues;
        }
        else
        {
            total += 2;
            if (param->Descriptor.ShaderRegister == 0 && param->Descriptor.RegisterSpace == 0)
            {
                if (param->ParameterType == D3D12_ROOT_PARAMETER_TYPE_SRV)
                    exposed |= SK_RS_MEM_SRV;
                else if (param->ParameterType == D3D12_ROOT_PARAMETER_TYPE_UAV)
                    exposed |= SK_RS_OUT_UAV;
            }
        }
    }
    if (cost)
        *cost = total;
    return exposed;
}

static ID3D10Blob* sk_rs_blob_with_lift_bindings(const void* blob, size_t blob_bytes, uint32_t* lift_params)
{
    if (!sk_pc_serialize_versioned || !sk_pc_create_rs_deserializer)
        return nullptr;
    ID3D12VersionedRootSignatureDeserializer* des = nullptr;
    HRESULT hr = sk_pc_create_rs_deserializer(blob, blob_bytes, IID_ID3D12VersionedRootSignatureDeserializer, reinterpret_cast<void**>(&des));
    if (FAILED(hr) || !des)
        return nullptr;
    const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* versioned = nullptr;
    hr = des->GetRootSignatureDescAtVersion(D3D_ROOT_SIGNATURE_VERSION_1_1, &versioned);
    ID3D10Blob* out = nullptr;
    if (SUCCEEDED(hr) && versioned)
    {
        const D3D12_ROOT_SIGNATURE_DESC1* desc = &versioned->Desc_1_1;
        uint32_t cost = 0;
        const uint32_t missing = (SK_RS_MEM_SRV | SK_RS_OUT_UAV) & ~sk_rs_exposed_lift_bindings(desc, &cost);
        if (missing && cost < 64 && desc->NumParameters < 64)
        {
            D3D12_ROOT_PARAMETER1* params = (D3D12_ROOT_PARAMETER1*)malloc((desc->NumParameters + 1) * sizeof(D3D12_ROOT_PARAMETER1));
            if (params)
            {
                memcpy(params, desc->pParameters, desc->NumParameters * sizeof(D3D12_ROOT_PARAMETER1));
                D3D12_DESCRIPTOR_RANGE1 ranges[2];
                uint32_t range_count = 0;
                if (missing & SK_RS_MEM_SRV)
                    ranges[range_count++] = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE,
                                             SK_PC_LIFT_TABLE_MEM_SRV};
                if (missing & SK_RS_OUT_UAV)
                    ranges[range_count++] = {D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE,
                                             SK_PC_LIFT_TABLE_OUT_UAV};
                D3D12_ROOT_PARAMETER1* added = &params[desc->NumParameters];
                memset(added, 0, sizeof(*added));
                added->ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
                added->DescriptorTable.NumDescriptorRanges = range_count;
                added->DescriptorTable.pDescriptorRanges = ranges;
                added->ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
                D3D12_VERSIONED_ROOT_SIGNATURE_DESC next;
                memset(&next, 0, sizeof(next));
                next.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
                next.Desc_1_1 = *desc;
                next.Desc_1_1.NumParameters = desc->NumParameters + 1;
                next.Desc_1_1.pParameters = params;
                ID3D10Blob* err = nullptr;
                hr = sk_pc_serialize_versioned(&next, &out, &err);
                if (err)
                    err->Release();
                if (FAILED(hr))
                    out = nullptr;
                else
                    *lift_params = desc->NumParameters + 1;
                free(params);
            }
        }
    }
    des->Release();
    return out;
}

static sk_hresult sk_device_create_root_signature(sk_pc_object* d, uint32_t node_mask, const void* blob, size_t blob_bytes, sk_pc_object** out, uint32_t* out_lift_params)
{
    if (!out || !blob)
        return SK_E_POINTER;
    (*out) = nullptr;
    if (out_lift_params)
        (*out_lift_params) = 0;
    ID3D12RootSignature* rs = nullptr;
    uint32_t lift_params = 0;
    ID3D10Blob* augmented = sk_rs_blob_with_lift_bindings(blob, blob_bytes, &lift_params);
    HRESULT hr = augmented ? reinterpret_cast<ID3D12Device*>(d)->CreateRootSignature(node_mask, augmented->GetBufferPointer(),
                                                                                       augmented->GetBufferSize(), IID_ID3D12RootSignature,
                                                                                       reinterpret_cast<void**>(&rs))
                           : E_FAIL;
    if (FAILED(hr) || !augmented)
    {
        lift_params = 0;
        hr = reinterpret_cast<ID3D12Device*>(d)->CreateRootSignature(node_mask, blob, blob_bytes, IID_ID3D12RootSignature, reinterpret_cast<void**>(&rs));
    }
    if (augmented)
        augmented->Release();
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(rs);
    if (out_lift_params)
        (*out_lift_params) = lift_params;
    return SK_S_OK;
}

static sk_hresult sk_device_create_pipeline_state_stream(sk_pc_object* d, const void* stream, size_t bytes, sk_pc_object** out)
{
    if (!out || !stream || bytes < 8)
        return SK_E_POINTER;
    *out = nullptr;
    ID3D12Device2* device2 = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->QueryInterface(IID_ID3D12Device2, reinterpret_cast<void**>(&device2));
    if (FAILED(hr) || !device2)
        return hr;
    D3D12_PIPELINE_STATE_STREAM_DESC desc;
    desc.SizeInBytes = bytes;
    desc.pPipelineStateSubobjectStream = const_cast<void*>(stream);
    ID3D12PipelineState* pso = nullptr;
    hr = device2->CreatePipelineState(&desc, IID_ID3D12PipelineState, reinterpret_cast<void**>(&pso));
    device2->Release();
    if (FAILED(hr))
        return hr;
    *out = sk_obj(pso);
    return SK_S_OK;
}

static sk_hresult sk_device_create_graphics_pipeline_state(sk_pc_object* d, const void* desc, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12PipelineState* pso = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateGraphicsPipelineState(reinterpret_cast<const D3D12_GRAPHICS_PIPELINE_STATE_DESC*>(desc), IID_ID3D12PipelineState, reinterpret_cast<void**>(&pso));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(pso);
    return SK_S_OK;
}

static sk_hresult sk_device_create_compute_pipeline_state(sk_pc_object* d, const void* desc, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12PipelineState* pso = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateComputePipelineState(reinterpret_cast<const D3D12_COMPUTE_PIPELINE_STATE_DESC*>(desc), IID_ID3D12PipelineState, reinterpret_cast<void**>(&pso));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(pso);
    return SK_S_OK;
}

static D3D12_CPU_DESCRIPTOR_HANDLE sk_pc_cd(sk_cpu_descriptor_handle h) { D3D12_CPU_DESCRIPTOR_HANDLE r; r.ptr = h.ptr; return r; }
static D3D12_GPU_DESCRIPTOR_HANDLE sk_pc_gd(sk_gpu_descriptor_handle h) { D3D12_GPU_DESCRIPTOR_HANDLE r; r.ptr = h.ptr; return r; }

static void sk_device_create_constant_buffer_view(sk_pc_object* d, const void* desc, sk_cpu_descriptor_handle dest)
{
    reinterpret_cast<ID3D12Device*>(d)->CreateConstantBufferView(reinterpret_cast<const D3D12_CONSTANT_BUFFER_VIEW_DESC*>(desc), sk_pc_cd(dest));
}

static void sk_device_create_shader_resource_view(sk_pc_object* d, sk_pc_object* resource, const void* desc, sk_cpu_descriptor_handle dest)
{
    const D3D12_SHADER_RESOURCE_VIEW_DESC* use = reinterpret_cast<const D3D12_SHADER_RESOURCE_VIEW_DESC*>(desc);
    D3D12_SHADER_RESOURCE_VIEW_DESC local;
    if (use)
    {
        local = *use;
        local.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(local.Format)));
        use = &local;
    }
    reinterpret_cast<ID3D12Device*>(d)->CreateShaderResourceView(reinterpret_cast<ID3D12Resource*>(resource), use, sk_pc_cd(dest));
}

static void sk_device_create_unordered_access_view(sk_pc_object* d, sk_pc_object* resource, sk_pc_object* counter, const void* desc, sk_cpu_descriptor_handle dest)
{
    const D3D12_UNORDERED_ACCESS_VIEW_DESC* use = reinterpret_cast<const D3D12_UNORDERED_ACCESS_VIEW_DESC*>(desc);
    D3D12_UNORDERED_ACCESS_VIEW_DESC local;
    if (use)
    {
        local = *use;
        local.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(local.Format)));
        use = &local;
    }
    reinterpret_cast<ID3D12Device*>(d)->CreateUnorderedAccessView(reinterpret_cast<ID3D12Resource*>(resource), reinterpret_cast<ID3D12Resource*>(counter), use, sk_pc_cd(dest));
}

static void sk_device_create_depth_stencil_view(sk_pc_object* d, sk_pc_object* resource, const void* desc, sk_cpu_descriptor_handle dest)
{
    const D3D12_DEPTH_STENCIL_VIEW_DESC* use = reinterpret_cast<const D3D12_DEPTH_STENCIL_VIEW_DESC*>(desc);
    D3D12_DEPTH_STENCIL_VIEW_DESC local;
    if (use)
    {
        local = *use;
        local.Format = static_cast<DXGI_FORMAT>(sk_pc_format(static_cast<uint32_t>(local.Format)));
        use = &local;
    }
    reinterpret_cast<ID3D12Device*>(d)->CreateDepthStencilView(reinterpret_cast<ID3D12Resource*>(resource), use, sk_pc_cd(dest));
}

static void sk_device_create_sampler(sk_pc_object* d, const void* desc, sk_cpu_descriptor_handle dest)
{
    reinterpret_cast<ID3D12Device*>(d)->CreateSampler(reinterpret_cast<const D3D12_SAMPLER_DESC*>(desc), sk_pc_cd(dest));
}

static void sk_device_copy_descriptors(sk_pc_object* d, uint32_t num_dest, const sk_cpu_descriptor_handle* dest_starts, const uint32_t* dest_sizes, uint32_t num_src, const sk_cpu_descriptor_handle* src_starts, const uint32_t* src_sizes, uint32_t heap_type)
{
    reinterpret_cast<ID3D12Device*>(d)->CopyDescriptors(num_dest, reinterpret_cast<const D3D12_CPU_DESCRIPTOR_HANDLE*>(dest_starts), dest_sizes, num_src,
        reinterpret_cast<const D3D12_CPU_DESCRIPTOR_HANDLE*>(src_starts), src_sizes, static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(heap_type));
}

#include "pc_resources.inc"
#include "pc_command_list.inc"
#include "pc_present.inc"
