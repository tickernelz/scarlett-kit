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
#include "../neutral/neutral_api.h"

#define SK_OFF(s, f) offsetof(s, f)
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

static HMODULE sk_d3d12_module;
static sk_pfn_d3d12_create_device sk_d3d12_create_device;
static sk_pfn_serialize_versioned sk_pc_serialize_versioned;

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
static D3D12_RESOURCE_FLAGS sk_pc_resource_flags(uint32_t xs, bool on_arena_heap);

static bool sk_pc_format_is_depth(uint32_t format)
{
    switch (format)
    {
    case 19:
    case 20:
    case 21:
    case 22:
    case 40:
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
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, false, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    desc.Layout = sk_pc_texture_layout(desc.Dimension, desc.Layout);
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommittedResource(reinterpret_cast<const D3D12_HEAP_PROPERTIES*>(heap_properties_20_bytes), D3D12_HEAP_FLAG_NONE,
        &desc, sk_pc_resource_state(xs_initial_state), reinterpret_cast<const D3D12_CLEAR_VALUE*>(clear_value_20_bytes_or_null), IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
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
    reinterpret_cast<ID3D12Device*>(d)->CreateRenderTargetView(reinterpret_cast<ID3D12Resource*>(resource_or_null), reinterpret_cast<const D3D12_RENDER_TARGET_VIEW_DESC*>(desc_or_null), h);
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
    return reinterpret_cast<ID3D12Device*>(d)->CheckFeatureSupport(static_cast<D3D12_FEATURE>(feature), data, size);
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


static sk_hresult sk_device_create_root_signature(sk_pc_object* d, uint32_t node_mask, const void* blob, size_t blob_bytes, sk_pc_object** out)
{
    if (!out || !blob)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12RootSignature* rs = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateRootSignature(node_mask, blob, blob_bytes, IID_ID3D12RootSignature, reinterpret_cast<void**>(&rs));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(rs);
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
    reinterpret_cast<ID3D12Device*>(d)->CreateShaderResourceView(reinterpret_cast<ID3D12Resource*>(resource), reinterpret_cast<const D3D12_SHADER_RESOURCE_VIEW_DESC*>(desc), sk_pc_cd(dest));
}

static void sk_device_create_unordered_access_view(sk_pc_object* d, sk_pc_object* resource, sk_pc_object* counter, const void* desc, sk_cpu_descriptor_handle dest)
{
    reinterpret_cast<ID3D12Device*>(d)->CreateUnorderedAccessView(reinterpret_cast<ID3D12Resource*>(resource), reinterpret_cast<ID3D12Resource*>(counter), reinterpret_cast<const D3D12_UNORDERED_ACCESS_VIEW_DESC*>(desc), sk_pc_cd(dest));
}

static void sk_device_create_depth_stencil_view(sk_pc_object* d, sk_pc_object* resource, const void* desc, sk_cpu_descriptor_handle dest)
{
    reinterpret_cast<ID3D12Device*>(d)->CreateDepthStencilView(reinterpret_cast<ID3D12Resource*>(resource), reinterpret_cast<const D3D12_DEPTH_STENCIL_VIEW_DESC*>(desc), sk_pc_cd(dest));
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

static sk_hresult sk_device_create_heap(sk_pc_object* d, const void* desc, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Heap* heap = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateHeap(reinterpret_cast<const D3D12_HEAP_DESC*>(desc), IID_ID3D12Heap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(heap);
    return SK_S_OK;
}

static sk_hresult sk_device_create_placed_resource(sk_pc_object* d, sk_pc_object* heap, uint64_t offset, const void* desc_56_bytes, uint32_t xs_flags, uint32_t xs_initial_state, sk_bool32 on_arena_heap, const void* clear, sk_pc_object** out)
{
    if (!out || !heap || !desc_56_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Resource* resource = nullptr;
    D3D12_RESOURCE_DESC desc = *reinterpret_cast<const D3D12_RESOURCE_DESC*>(desc_56_bytes);
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, on_arena_heap != 0, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    desc.Layout = sk_pc_texture_layout(desc.Dimension, desc.Layout);
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreatePlacedResource(reinterpret_cast<ID3D12Heap*>(heap), offset, &desc, sk_pc_resource_state(xs_initial_state), reinterpret_cast<const D3D12_CLEAR_VALUE*>(clear), IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(resource);
    return SK_S_OK;
}

enum
{
    SK_XS_BARRIER_LAYOUT_UNDEFINED = 0xffffffffu,
    SK_XS_BARRIER_LAYOUT_COMMON = 0,
    SK_XS_BARRIER_LAYOUT_GENERIC_READ = 1,
    SK_XS_BARRIER_LAYOUT_RENDER_TARGET = 2,
    SK_XS_BARRIER_LAYOUT_UNORDERED_ACCESS = 3,
    SK_XS_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE = 4,
    SK_XS_BARRIER_LAYOUT_DEPTH_STENCIL_READ = 5,
    SK_XS_BARRIER_LAYOUT_SHADER_RESOURCE = 6,
    SK_XS_BARRIER_LAYOUT_COPY_SOURCE = 7,
    SK_XS_BARRIER_LAYOUT_COPY_DEST = 8,
    SK_XS_BARRIER_LAYOUT_RESOLVE_SOURCE = 9,
    SK_XS_BARRIER_LAYOUT_RESOLVE_DEST = 10,
    SK_XS_BARRIER_LAYOUT_SHADING_RATE_SOURCE = 11,
    SK_XS_BARRIER_LAYOUT_VIDEO_DECODE_READ = 12,
    SK_XS_BARRIER_LAYOUT_VIDEO_DECODE_WRITE = 13,
    SK_XS_BARRIER_LAYOUT_VIDEO_PROCESS_READ = 14,
    SK_XS_BARRIER_LAYOUT_VIDEO_PROCESS_WRITE = 15,
    SK_XS_BARRIER_LAYOUT_VIDEO_ENCODE_READ = 16,
    SK_XS_BARRIER_LAYOUT_VIDEO_ENCODE_WRITE = 17,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COMMON = 18,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ = 19,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_UNORDERED_ACCESS = 20,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_SHADER_RESOURCE = 21,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_SOURCE = 22,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_DEST = 23,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COMMON = 24,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_GENERIC_READ = 25,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_UNORDERED_ACCESS = 26,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_SHADER_RESOURCE = 27,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_SOURCE = 28,
    SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_DEST = 29,
    SK_XS_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON = 30,
    SK_XS_BARRIER_LAYOUT_PRESENT = 31,
    SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE = 32
};

static D3D12_RESOURCE_STATES sk_pc_resource_state_from_layout(uint32_t layout)
{
    switch (layout)
    {
    case SK_XS_BARRIER_LAYOUT_UNDEFINED:
    case SK_XS_BARRIER_LAYOUT_COMMON:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COMMON:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COMMON:
    case SK_XS_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON:
        return D3D12_RESOURCE_STATE_COMMON;
    case SK_XS_BARRIER_LAYOUT_GENERIC_READ:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_GENERIC_READ:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE:
        return D3D12_RESOURCE_STATE_GENERIC_READ;
    case SK_XS_BARRIER_LAYOUT_RENDER_TARGET:
        return D3D12_RESOURCE_STATE_RENDER_TARGET;
    case SK_XS_BARRIER_LAYOUT_UNORDERED_ACCESS:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_UNORDERED_ACCESS:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_UNORDERED_ACCESS:
        return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    case SK_XS_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE:
        return D3D12_RESOURCE_STATE_DEPTH_WRITE;
    case SK_XS_BARRIER_LAYOUT_DEPTH_STENCIL_READ:
        return D3D12_RESOURCE_STATE_DEPTH_READ;
    case SK_XS_BARRIER_LAYOUT_SHADER_RESOURCE:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_SHADER_RESOURCE:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_SHADER_RESOURCE:
        return static_cast<D3D12_RESOURCE_STATES>(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    case SK_XS_BARRIER_LAYOUT_COPY_SOURCE:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_SOURCE:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_SOURCE:
        return D3D12_RESOURCE_STATE_COPY_SOURCE;
    case SK_XS_BARRIER_LAYOUT_COPY_DEST:
    case SK_XS_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_DEST:
    case SK_XS_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_DEST:
        return D3D12_RESOURCE_STATE_COPY_DEST;
    case SK_XS_BARRIER_LAYOUT_RESOLVE_SOURCE:
        return D3D12_RESOURCE_STATE_RESOLVE_SOURCE;
    case SK_XS_BARRIER_LAYOUT_RESOLVE_DEST:
        return D3D12_RESOURCE_STATE_RESOLVE_DEST;
    case SK_XS_BARRIER_LAYOUT_SHADING_RATE_SOURCE:
        return D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE;
    case SK_XS_BARRIER_LAYOUT_VIDEO_DECODE_READ:
        return D3D12_RESOURCE_STATE_VIDEO_DECODE_READ;
    case SK_XS_BARRIER_LAYOUT_VIDEO_DECODE_WRITE:
        return D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE;
    case SK_XS_BARRIER_LAYOUT_VIDEO_PROCESS_READ:
        return D3D12_RESOURCE_STATE_VIDEO_PROCESS_READ;
    case SK_XS_BARRIER_LAYOUT_VIDEO_PROCESS_WRITE:
        return D3D12_RESOURCE_STATE_VIDEO_PROCESS_WRITE;
    case SK_XS_BARRIER_LAYOUT_VIDEO_ENCODE_READ:
        return D3D12_RESOURCE_STATE_VIDEO_ENCODE_READ;
    case SK_XS_BARRIER_LAYOUT_VIDEO_ENCODE_WRITE:
        return D3D12_RESOURCE_STATE_VIDEO_ENCODE_WRITE;
    case SK_XS_BARRIER_LAYOUT_PRESENT:
        return D3D12_RESOURCE_STATE_PRESENT;
    default:
        break;
    }
    if (InterlockedCompareExchange(&sk_pc_logged_unknown_resource_state, 1, 0) == 0)
    {
        char line[128];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "barrier layout 0x%x has no classic resource state; COMMON used", layout);
        if (n > 0)
            sk_pc_log(line);
    }
    return D3D12_RESOURCE_STATE_COMMON;
}

static void sk_device_get_resource_allocation_info(sk_pc_object* d, uint32_t visible_mask, uint32_t num_descs, const void* descs_56_bytes, uint64_t out_16_bytes[2])
{
    D3D12_RESOURCE_ALLOCATION_INFO info = {};
    if (!num_descs || !descs_56_bytes)
    {
        out_16_bytes[0] = 0;
        out_16_bytes[1] = 0;
        return;
    }
    D3D12_RESOURCE_DESC descs[64];
    D3D12_RESOURCE_DESC* translated = descs;
    if (num_descs > 64)
        translated = static_cast<D3D12_RESOURCE_DESC*>(HeapAlloc(GetProcessHeap(), 0, num_descs * sizeof(D3D12_RESOURCE_DESC)));
    if (translated && num_descs > 64)
        sk_alloc_counter_add(&sk_gfx_alloc, num_descs * sizeof(D3D12_RESOURCE_DESC));
    if (!translated)
    {
        out_16_bytes[0] = 0;
        out_16_bytes[1] = 0;
        return;
    }
    const D3D12_RESOURCE_DESC* src = static_cast<const D3D12_RESOURCE_DESC*>(descs_56_bytes);
    for (uint32_t i = 0; i < num_descs; ++i)
    {
        translated[i] = src[i];
        translated[i].Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(src[i].Flags, false, static_cast<uint32_t>(src[i].Format)), static_cast<uint32_t>(src[i].Format));
        translated[i].Layout = sk_pc_texture_layout(src[i].Dimension, src[i].Layout);
    }
    ID3D12Device* grai_device = reinterpret_cast<ID3D12Device*>(d);
    grai_device->GetResourceAllocationInfo(&info, visible_mask, num_descs, translated);
    const uint32_t grai_depth_uav = static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) | static_cast<uint32_t>(D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    for (uint32_t i = 0; i < num_descs; ++i)
    {
        if (translated[i].Dimension == D3D12_RESOURCE_DIMENSION_BUFFER || (src[i].Flags & grai_depth_uav) != grai_depth_uav
                || !sk_pc_format_is_depth(static_cast<uint32_t>(src[i].Format)) || info.SizeInBytes == ~0ull)
            continue;
        const uint64_t primary = info.SizeInBytes;
        const uint64_t twin = sk_pc_depth_uav_twin_bytes(grai_device, &translated[i]);
        info.SizeInBytes = primary + twin;
        char line[320];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "GetResourceAllocationInfo: depth format %u with UNORDERED_ACCESS -> PC is asked fmt=%u flags=0x%x layout=%d primary=0x%llx twin_fmt=%u twin=0x%llx total=0x%llx",
            (unsigned)src[i].Format, (unsigned)translated[i].Format, (unsigned)translated[i].Flags, (int)translated[i].Layout,
            (unsigned long long)primary, (unsigned)DXGI_FORMAT_R32_TYPELESS, (unsigned long long)twin, (unsigned long long)info.SizeInBytes);
        if (n > 0)
            sk_pc_log(line);
    }
    if (translated != descs)
        HeapFree(GetProcessHeap(), 0, translated);
    out_16_bytes[0] = info.SizeInBytes;
    out_16_bytes[1] = info.Alignment;
}
static_assert(sizeof(D3D12_RESOURCE_DESC) == 56, "GetResourceAllocationInfo translates the desc array per element");

static uint32_t sk_resource_state_from_layout(uint32_t layout)
{
    return static_cast<uint32_t>(sk_pc_resource_state_from_layout(layout));
}
static sk_hresult sk_device_create_committed_resource3(sk_pc_object* d, const void* heap_properties_20_bytes, uint32_t heap_flags, const void* desc1_64_bytes, uint32_t xs_flags, uint32_t xs_layout,
    const void* clear_value_20_bytes_or_null, sk_pc_object** out)
{
    static_assert(static_cast<uint32_t>(SK_XS_BARRIER_LAYOUT_PRESENT) != static_cast<uint32_t>(D3D12_BARRIER_LAYOUT_PRESENT), "the GDKX barrier layout numbers are not the PC ones; translate by name");
    if (!out || !heap_properties_20_bytes || !desc1_64_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    const D3D12_RESOURCE_DESC1* desc1 = static_cast<const D3D12_RESOURCE_DESC1*>(desc1_64_bytes);
    if (desc1->SamplerFeedbackMipRegion.Width != 0 || desc1->SamplerFeedbackMipRegion.Height != 0 || desc1->SamplerFeedbackMipRegion.Depth != 0)
    {
        sk_pc_log("CreateCommittedResource3: sampler feedback mip region is not wired, E_NOTIMPL");
        return E_NOTIMPL;
    }
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = desc1->Dimension;
    desc.Alignment = desc1->Alignment;
    desc.Width = desc1->Width;
    desc.Height = desc1->Height;
    desc.DepthOrArraySize = desc1->DepthOrArraySize;
    desc.MipLevels = desc1->MipLevels;
    desc.Format = desc1->Format;
    desc.SampleDesc = desc1->SampleDesc;
    desc.Layout = sk_pc_texture_layout(desc1->Dimension, desc1->Layout);
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, false, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    ID3D12Resource* resource = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommittedResource(reinterpret_cast<const D3D12_HEAP_PROPERTIES*>(heap_properties_20_bytes),
        static_cast<D3D12_HEAP_FLAGS>(heap_flags), &desc, sk_pc_resource_state_from_layout(xs_layout), reinterpret_cast<const D3D12_CLEAR_VALUE*>(clear_value_20_bytes_or_null),
        IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(resource);
    return SK_S_OK;
}
static sk_hresult sk_device_create_placed_resource1(sk_pc_object* d, sk_pc_object* heap, uint64_t offset, const void* desc1_64_bytes, uint32_t xs_flags, uint32_t xs_layout, const void* clear, sk_pc_object** out)
{
    if (!out || !heap || !desc1_64_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    const D3D12_RESOURCE_DESC1* desc1 = reinterpret_cast<const D3D12_RESOURCE_DESC1*>(desc1_64_bytes);
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = desc1->Dimension;
    desc.Alignment = desc1->Alignment;
    desc.Width = desc1->Width;
    desc.Height = desc1->Height;
    desc.DepthOrArraySize = desc1->DepthOrArraySize;
    desc.MipLevels = desc1->MipLevels;
    desc.Format = desc1->Format;
    desc.SampleDesc = desc1->SampleDesc;
    desc.Layout = sk_pc_texture_layout(desc1->Dimension, desc1->Layout);
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, true, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    ID3D12Resource* resource = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreatePlacedResource(reinterpret_cast<ID3D12Heap*>(heap), offset, &desc, sk_pc_resource_state_from_layout(xs_layout),
        reinterpret_cast<const D3D12_CLEAR_VALUE*>(clear), IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(resource);
    return SK_S_OK;
}

static sk_hresult sk_device_create_reserved_resource(sk_pc_object* d, const void* desc_56_bytes, uint32_t xs_flags, uint32_t xs_initial_state, const void* clear, sk_pc_object** out)
{
    if (!out || !desc_56_bytes)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Resource* resource = nullptr;
    D3D12_RESOURCE_DESC desc = *reinterpret_cast<const D3D12_RESOURCE_DESC*>(desc_56_bytes);
    desc.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, false, static_cast<uint32_t>(desc.Format)), static_cast<uint32_t>(desc.Format));
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateReservedResource(&desc, sk_pc_resource_state(xs_initial_state), reinterpret_cast<const D3D12_CLEAR_VALUE*>(clear), IID_ID3D12Resource, reinterpret_cast<void**>(&resource));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(resource);
    return SK_S_OK;
}

static sk_hresult sk_device_create_fence(sk_pc_object* d, uint64_t initial, uint32_t flags, sk_pc_object** out)
{
    if (!out)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Fence* fence = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateFence(initial, static_cast<D3D12_FENCE_FLAGS>(flags), IID_ID3D12Fence, reinterpret_cast<void**>(&fence));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(fence);
    return SK_S_OK;
}

static sk_hresult sk_device_create_query_heap(sk_pc_object* d, const void* desc, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12QueryHeap* heap = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateQueryHeap(reinterpret_cast<const D3D12_QUERY_HEAP_DESC*>(desc), IID_ID3D12QueryHeap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(heap);
    return SK_S_OK;
}

static sk_hresult sk_device_create_command_signature(sk_pc_object* d, const void* desc, sk_pc_object* root_signature, sk_pc_object** out)
{
    if (!out || !desc)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12CommandSignature* sig = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device*>(d)->CreateCommandSignature(reinterpret_cast<const D3D12_COMMAND_SIGNATURE_DESC*>(desc), reinterpret_cast<ID3D12RootSignature*>(root_signature), IID_ID3D12CommandSignature, reinterpret_cast<void**>(&sig));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(sig);
    return SK_S_OK;
}

static sk_hresult sk_device_open_existing_heap_from_address(sk_pc_object* d, const void* address, sk_pc_object** out)
{
    if (!out || !address)
        return SK_E_POINTER;
    (*out) = nullptr;
    ID3D12Heap* heap = nullptr;
    HRESULT hr = reinterpret_cast<ID3D12Device3*>(d)->OpenExistingHeapFromAddress(address, IID_ID3D12Heap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    (*out) = sk_obj(heap);
    return SK_S_OK;
}

static void sk_device_get_copyable_footprints(sk_pc_object* d, const void* desc, uint32_t first, uint32_t count, uint64_t base, void* layouts, uint32_t* rows, uint64_t* row_sizes, uint64_t* total)
{
    reinterpret_cast<ID3D12Device*>(d)->GetCopyableFootprints(reinterpret_cast<const D3D12_RESOURCE_DESC*>(desc), first, count, base, reinterpret_cast<D3D12_PLACED_SUBRESOURCE_FOOTPRINT*>(layouts), rows, row_sizes, total);
}

static void sk_device_get_copyable_footprints_xs(sk_pc_object* d, const void* desc_56_bytes, uint32_t xs_flags, uint32_t first, uint32_t count, uint64_t base,
    void* layouts, uint32_t* rows, uint64_t* row_sizes, uint64_t* total)
{
    if (!desc_56_bytes)
        return;
    D3D12_RESOURCE_DESC translated = *reinterpret_cast<const D3D12_RESOURCE_DESC*>(desc_56_bytes);
    translated.Flags = sk_pc_flags_drop_depth_uav(sk_pc_resource_flags_for_format(xs_flags, false, static_cast<uint32_t>(translated.Format)), static_cast<uint32_t>(translated.Format));
    translated.Layout = sk_pc_texture_layout(translated.Dimension, translated.Layout);
    reinterpret_cast<ID3D12Device*>(d)->GetCopyableFootprints(&translated, first, count, base, reinterpret_cast<D3D12_PLACED_SUBRESOURCE_FOOTPRINT*>(layouts), rows, row_sizes, total);
}

static sk_hresult sk_list_clear_state(sk_pc_object* l, sk_pc_object* pso)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearState(reinterpret_cast<ID3D12PipelineState*>(pso));
    return SK_S_OK;
}

static void sk_list_draw_instanced(sk_pc_object* l, uint32_t vc, uint32_t ic, uint32_t sv, uint32_t si)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->DrawInstanced(vc, ic, sv, si);
}

static void sk_list_draw_indexed_instanced(sk_pc_object* l, uint32_t ic, uint32_t inst, uint32_t sidx, int32_t base, uint32_t si)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->DrawIndexedInstanced(ic, inst, sidx, base, si);
}

static void sk_list_dispatch(sk_pc_object* l, uint32_t x, uint32_t y, uint32_t z)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->Dispatch(x, y, z);
}

static void sk_list_copy_buffer_region(sk_pc_object* l, sk_pc_object* dst, uint64_t doff, sk_pc_object* src, uint64_t soff, uint64_t n)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->CopyBufferRegion(reinterpret_cast<ID3D12Resource*>(dst), doff, reinterpret_cast<ID3D12Resource*>(src), soff, n);
}

static void sk_list_copy_texture_region(sk_pc_object* l, const void* dst, uint32_t x, uint32_t y, uint32_t z, const void* src, const void* box)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->CopyTextureRegion(reinterpret_cast<const D3D12_TEXTURE_COPY_LOCATION*>(dst), x, y, z, reinterpret_cast<const D3D12_TEXTURE_COPY_LOCATION*>(src), reinterpret_cast<const D3D12_BOX*>(box));
}

static void sk_list_copy_resource(sk_pc_object* l, sk_pc_object* dst, sk_pc_object* src)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->CopyResource(reinterpret_cast<ID3D12Resource*>(dst), reinterpret_cast<ID3D12Resource*>(src));
}

static void sk_list_resolve_subresource(sk_pc_object* l, sk_pc_object* dst, uint32_t dsub, sk_pc_object* src, uint32_t ssub, uint32_t fmt)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResolveSubresource(reinterpret_cast<ID3D12Resource*>(dst), dsub, reinterpret_cast<ID3D12Resource*>(src), ssub, static_cast<DXGI_FORMAT>(fmt));
}

static void sk_list_ia_set_primitive_topology(sk_pc_object* l, uint32_t t)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->IASetPrimitiveTopology(static_cast<D3D12_PRIMITIVE_TOPOLOGY>(t));
}

static void sk_list_rs_set_viewports(sk_pc_object* l, uint32_t n, const void* v)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->RSSetViewports(n, reinterpret_cast<const D3D12_VIEWPORT*>(v));
}

static void sk_list_rs_set_scissor_rects(sk_pc_object* l, uint32_t n, const void* r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->RSSetScissorRects(n, reinterpret_cast<const D3D12_RECT*>(r));
}

static void sk_list_om_set_blend_factor(sk_pc_object* l, const float f[4])
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->OMSetBlendFactor(f);
}

static void sk_list_om_set_stencil_ref(sk_pc_object* l, uint32_t r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->OMSetStencilRef(r);
}

static void sk_list_set_pipeline_state(sk_pc_object* l, sk_pc_object* p)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetPipelineState(reinterpret_cast<ID3D12PipelineState*>(p));
}

static void sk_list_resource_barrier(sk_pc_object* l, uint32_t n, const void* b)
{
    D3D12_RESOURCE_BARRIER pc[64];
    uint32_t kept = 0;
    const D3D12_RESOURCE_BARRIER* xs = reinterpret_cast<const D3D12_RESOURCE_BARRIER*>(b);
    for (uint32_t i = 0; i < n; ++i)
    {
        pc[kept] = xs[i];
        if (xs[i].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION)
        {
            D3D12_RESOURCE_STATES before = sk_pc_resource_state(static_cast<uint32_t>(xs[i].Transition.StateBefore));
            D3D12_RESOURCE_STATES after = sk_pc_resource_state(static_cast<uint32_t>(xs[i].Transition.StateAfter));
            if (before == after)
                continue;
            pc[kept].Transition.StateBefore = before;
            pc[kept].Transition.StateAfter = after;
        }
        ++kept;
        if (kept == 64)
        {
            reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResourceBarrier(kept, pc);
            kept = 0;
        }
    }
    if (kept)
        reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResourceBarrier(kept, pc);
}

static void sk_list_global_barrier(sk_pc_object* l, sk_bool32 wait_shader, sk_bool32 flush_memory)
{
    D3D12_RESOURCE_BARRIER barriers[2];
    uint32_t count = 0;
    memset(barriers, 0, sizeof(barriers));
    if (wait_shader)
    {
        barriers[count].Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        barriers[count].UAV.pResource = nullptr;
        ++count;
    }
    if (flush_memory)
    {
        barriers[count].Type = D3D12_RESOURCE_BARRIER_TYPE_ALIASING;
        barriers[count].Aliasing.pResourceBefore = nullptr;
        barriers[count].Aliasing.pResourceAfter = nullptr;
        ++count;
    }
    if (count)
        reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResourceBarrier(count, barriers);
}

static void sk_list_begin_query(sk_pc_object* l, sk_pc_object* q, uint32_t t, uint32_t i)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->BeginQuery(reinterpret_cast<ID3D12QueryHeap*>(q), static_cast<D3D12_QUERY_TYPE>(t), i);
}

static void sk_list_end_query(sk_pc_object* l, sk_pc_object* q, uint32_t t, uint32_t i)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->EndQuery(reinterpret_cast<ID3D12QueryHeap*>(q), static_cast<D3D12_QUERY_TYPE>(t), i);
}

static void sk_list_resolve_query_data(sk_pc_object* l, sk_pc_object* q, uint32_t t, uint32_t s, uint32_t n, sk_pc_object* dst, uint64_t off)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ResolveQueryData(reinterpret_cast<ID3D12QueryHeap*>(q), static_cast<D3D12_QUERY_TYPE>(t), s, n, reinterpret_cast<ID3D12Resource*>(dst), off);
}

static void sk_list_set_predication(sk_pc_object* l, sk_pc_object* buf, uint64_t off, uint32_t op)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetPredication(reinterpret_cast<ID3D12Resource*>(buf), off, static_cast<D3D12_PREDICATION_OP>(op));
}

static void sk_list_set_descriptor_heaps(sk_pc_object* l, uint32_t n, sk_pc_object* const* heaps)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetDescriptorHeaps(n, reinterpret_cast<ID3D12DescriptorHeap* const*>(heaps));
}

static void sk_list_set_compute_root_signature(sk_pc_object* l, sk_pc_object* rs)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootSignature(reinterpret_cast<ID3D12RootSignature*>(rs));
}

static void sk_list_set_graphics_root_signature(sk_pc_object* l, sk_pc_object* rs)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootSignature(reinterpret_cast<ID3D12RootSignature*>(rs));
}

static void sk_list_set_compute_root_descriptor_table(sk_pc_object* l, uint32_t i, sk_gpu_descriptor_handle h)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootDescriptorTable(i, sk_pc_gd(h));
}

static void sk_list_set_graphics_root_descriptor_table(sk_pc_object* l, uint32_t i, sk_gpu_descriptor_handle h)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootDescriptorTable(i, sk_pc_gd(h));
}

static void sk_list_set_compute_root_32bit_constant(sk_pc_object* l, uint32_t i, uint32_t v, uint32_t o)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRoot32BitConstant(i, v, o);
}

static void sk_list_set_graphics_root_32bit_constant(sk_pc_object* l, uint32_t i, uint32_t v, uint32_t o)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRoot32BitConstant(i, v, o);
}

static void sk_list_set_compute_root_32bit_constants(sk_pc_object* l, uint32_t i, uint32_t n, const void* p, uint32_t o)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRoot32BitConstants(i, n, p, o);
}

static void sk_list_set_graphics_root_32bit_constants(sk_pc_object* l, uint32_t i, uint32_t n, const void* p, uint32_t o)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRoot32BitConstants(i, n, p, o);
}

static void sk_list_set_compute_root_cbv(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootConstantBufferView(i, a);
}

static void sk_list_set_graphics_root_cbv(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootConstantBufferView(i, a);
}

static void sk_list_set_compute_root_srv(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootShaderResourceView(i, a);
}

static void sk_list_set_graphics_root_srv(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootShaderResourceView(i, a);
}

static void sk_list_set_compute_root_uav(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetComputeRootUnorderedAccessView(i, a);
}

static void sk_list_set_graphics_root_uav(sk_pc_object* l, uint32_t i, uint64_t a)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetGraphicsRootUnorderedAccessView(i, a);
}

static void sk_list_ia_set_index_buffer(sk_pc_object* l, const void* v)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->IASetIndexBuffer(reinterpret_cast<const D3D12_INDEX_BUFFER_VIEW*>(v));
}

static void sk_list_ia_set_vertex_buffers(sk_pc_object* l, uint32_t s, uint32_t n, const void* v)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->IASetVertexBuffers(s, n, reinterpret_cast<const D3D12_VERTEX_BUFFER_VIEW*>(v));
}

static void sk_list_so_set_targets(sk_pc_object* l, uint32_t s, uint32_t n, const void* v)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SOSetTargets(s, n, reinterpret_cast<const D3D12_STREAM_OUTPUT_BUFFER_VIEW*>(v));
}

static void sk_list_clear_depth_stencil_view(sk_pc_object* l, sk_cpu_descriptor_handle h, uint32_t f, float depth, uint8_t stencil, uint32_t n, const void* r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearDepthStencilView(sk_pc_cd(h), static_cast<D3D12_CLEAR_FLAGS>(f), depth, stencil, n, reinterpret_cast<const D3D12_RECT*>(r));
}

static void sk_list_clear_uav_uint(sk_pc_object* l, sk_gpu_descriptor_handle g, sk_cpu_descriptor_handle c, sk_pc_object* res, const uint32_t v[4], uint32_t n, const void* r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearUnorderedAccessViewUint(sk_pc_gd(g), sk_pc_cd(c), reinterpret_cast<ID3D12Resource*>(res), v, n, reinterpret_cast<const D3D12_RECT*>(r));
}

static void sk_list_clear_uav_float(sk_pc_object* l, sk_gpu_descriptor_handle g, sk_cpu_descriptor_handle c, sk_pc_object* res, const float v[4], uint32_t n, const void* r)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ClearUnorderedAccessViewFloat(sk_pc_gd(g), sk_pc_cd(c), reinterpret_cast<ID3D12Resource*>(res), v, n, reinterpret_cast<const D3D12_RECT*>(r));
}

static void sk_list_discard_resource(sk_pc_object* l, sk_pc_object* res, const void* region)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->DiscardResource(reinterpret_cast<ID3D12Resource*>(res), reinterpret_cast<const D3D12_DISCARD_REGION*>(region));
}

static void sk_list_execute_indirect(sk_pc_object* l, sk_pc_object* sig, uint32_t max, sk_pc_object* args, uint64_t aoff, sk_pc_object* count, uint64_t coff)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ExecuteIndirect(reinterpret_cast<ID3D12CommandSignature*>(sig), max, reinterpret_cast<ID3D12Resource*>(args), aoff, reinterpret_cast<ID3D12Resource*>(count), coff);
}

static void sk_list_execute_bundle(sk_pc_object* l, sk_pc_object* b)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->ExecuteBundle(reinterpret_cast<ID3D12GraphicsCommandList*>(b));
}

static void sk_list_set_marker(sk_pc_object* l, uint32_t m, const void* p, uint32_t n)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->SetMarker(m, p, n);
}

static void sk_list_begin_event(sk_pc_object* l, uint32_t m, const void* p, uint32_t n)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->BeginEvent(m, p, n);
}

static void sk_list_end_event(sk_pc_object* l)
{
    reinterpret_cast<ID3D12GraphicsCommandList*>(l)->EndEvent();
}

static void sk_list_om_set_depth_bounds(sk_pc_object* l, float lo, float hi)
{
    reinterpret_cast<ID3D12GraphicsCommandList1*>(l)->OMSetDepthBounds(lo, hi);
}

static void sk_list_write_buffer_immediate(sk_pc_object* l, uint32_t n, const void* p, const void* m)
{
    reinterpret_cast<ID3D12GraphicsCommandList2*>(l)->WriteBufferImmediate(n, reinterpret_cast<const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER*>(p), reinterpret_cast<const D3D12_WRITEBUFFERIMMEDIATE_MODE*>(m));
}

static_assert(D3D12_BARRIER_LAYOUT_PRESENT == SK_PC_BARRIER_LAYOUT_PRESENT && D3D12_BARRIER_LAYOUT_GENERIC_READ == SK_PC_BARRIER_LAYOUT_GENERIC_READ
    && D3D12_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON == SK_PC_BARRIER_LAYOUT_LAST_SHARED && static_cast<uint32_t>(D3D12_BARRIER_LAYOUT_UNDEFINED) == SK_PC_BARRIER_LAYOUT_UNDEFINED
    && D3D12_BARRIER_SYNC_SPLIT == SK_PC_BARRIER_SYNC_SPLIT && static_cast<uint32_t>(D3D12_BARRIER_ACCESS_NO_ACCESS) == SK_PC_BARRIER_ACCESS_NO_ACCESS, "PC barrier values");
static_assert(sizeof(D3D12_BARRIER_GROUP) == SK_PC_BARRIER_GROUP_BYTES && sizeof(D3D12_GLOBAL_BARRIER) == SK_PC_GLOBAL_BARRIER_BYTES && sizeof(D3D12_BUFFER_BARRIER) == SK_PC_BUFFER_BARRIER_BYTES
    && sizeof(D3D12_TEXTURE_BARRIER) == SK_PC_TEXTURE_BARRIER_BYTES, "PC barrier layout");

static sk_hresult sk_list_barrier(sk_pc_object* l, uint32_t n, const void* groups)
{
    static volatile LONG supported = -1;
    LONG s = supported;
    if (s < 0)
    {
        s = 0;
        ID3D12Device* device = nullptr;
        if (SUCCEEDED(reinterpret_cast<ID3D12GraphicsCommandList*>(l)->GetDevice(IID_ID3D12Device, reinterpret_cast<void**>(&device))))
        {
            D3D12_FEATURE_DATA_D3D12_OPTIONS12 options;
            memset(&options, 0, sizeof(options));
            s = SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS12, &options, sizeof(options))) && options.EnhancedBarriersSupported ? 1 : 0;
            device->Release();
        }
        InterlockedExchange(&supported, s);
        sk_pc_log(s ? "enhanced barriers: supported by the PC device" : "enhanced barriers: NOT supported by the PC device, Barrier groups are refused");
    }
    if (!s)
        return E_NOTIMPL;
    reinterpret_cast<ID3D12GraphicsCommandList7*>(l)->Barrier(n, reinterpret_cast<const D3D12_BARRIER_GROUP*>(groups));
    return SK_S_OK;
}

static sk_hresult sk_timestamp_ring_create(sk_pc_object* d, uint32_t count, sk_pc_object** out_heap, sk_pc_object** out_readback, const volatile uint64_t** out_values)
{
    if (!out_heap || !out_readback || !out_values)
        return SK_E_POINTER;
    ID3D12Device* device = reinterpret_cast<ID3D12Device*>(d);
    D3D12_QUERY_HEAP_DESC qd = { D3D12_QUERY_HEAP_TYPE_TIMESTAMP, count, 0 };
    ID3D12QueryHeap* heap = nullptr;
    HRESULT hr = device->CreateQueryHeap(&qd, IID_ID3D12QueryHeap, reinterpret_cast<void**>(&heap));
    if (FAILED(hr))
        return hr;
    D3D12_HEAP_PROPERTIES hp;
    memset(&hp, 0, sizeof(hp));
    hp.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rd;
    memset(&rd, 0, sizeof(rd));
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rd.Width = static_cast<UINT64>(count) * sizeof(uint64_t);
    rd.Height = 1;
    rd.DepthOrArraySize = 1;
    rd.MipLevels = 1;
    rd.SampleDesc.Count = 1;
    rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* readback = nullptr;
    hr = device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource, reinterpret_cast<void**>(&readback));
    void* mapped = nullptr;
    if (SUCCEEDED(hr))
        hr = readback->Map(0, nullptr, &mapped);
    if (FAILED(hr))
    {
        if (readback)
            readback->Release();
        heap->Release();
        return hr;
    }
    memset(mapped, 0, static_cast<size_t>(rd.Width));
    (*out_heap) = sk_obj(heap);
    (*out_readback) = sk_obj(readback);
    (*out_values) = static_cast<const volatile uint64_t*>(mapped);
    return SK_S_OK;
}

static void sk_list_write_timestamp(sk_pc_object* l, sk_pc_object* heap, sk_pc_object* readback, uint32_t index)
{
    ID3D12GraphicsCommandList* list = reinterpret_cast<ID3D12GraphicsCommandList*>(l);
    list->EndQuery(reinterpret_cast<ID3D12QueryHeap*>(heap), D3D12_QUERY_TYPE_TIMESTAMP, index);
    list->ResolveQueryData(reinterpret_cast<ID3D12QueryHeap*>(heap), D3D12_QUERY_TYPE_TIMESTAMP, index, 1, reinterpret_cast<ID3D12Resource*>(readback), static_cast<UINT64>(index) * sizeof(uint64_t));
}

static void sk_list_dispatch_mesh(sk_pc_object* l, uint32_t x, uint32_t y, uint32_t z)
{
    reinterpret_cast<ID3D12GraphicsCommandList6*>(l)->DispatchMesh(x, y, z);
}

static void sk_d3d12_heap_get_desc(sk_pc_object* h, void* out)
{
    if (!out)
        return;
    D3D12_HEAP_DESC d;
    memset(&d, 0, sizeof(d));
    reinterpret_cast<ID3D12Heap*>(h)->GetDesc(&d);
    memcpy(out, &d, sizeof(d));
}

static sk_hresult sk_resource_map(sk_pc_object* r, void** out, const void* range)
{
    if (!out)
        return SK_E_POINTER;
    return reinterpret_cast<ID3D12Resource*>(r)->Map(0, reinterpret_cast<const D3D12_RANGE*>(range), out);
}

static void sk_resource_unmap(sk_pc_object* r, const void* range)
{
    reinterpret_cast<ID3D12Resource*>(r)->Unmap(0, reinterpret_cast<const D3D12_RANGE*>(range));
}

static uint64_t sk_fence_get_completed_value(sk_pc_object* f)
{
    return reinterpret_cast<ID3D12Fence*>(f)->GetCompletedValue();
}

static sk_hresult sk_fence_set_event_on_completion(sk_pc_object* f, uint64_t v, void* e)
{
    return reinterpret_cast<ID3D12Fence*>(f)->SetEventOnCompletion(v, e);
}

static sk_hresult sk_fence_signal(sk_pc_object* f, uint64_t v)
{
    return reinterpret_cast<ID3D12Fence*>(f)->Signal(v);
}

static sk_hresult sk_queue_signal(sk_pc_object* q, sk_pc_object* f, uint64_t v)
{
    return reinterpret_cast<ID3D12CommandQueue*>(q)->Signal(reinterpret_cast<ID3D12Fence*>(f), v);
}

static sk_hresult sk_queue_wait(sk_pc_object* q, sk_pc_object* f, uint64_t v)
{
    return reinterpret_cast<ID3D12CommandQueue*>(q)->Wait(reinterpret_cast<ID3D12Fence*>(f), v);
}

static sk_hresult sk_resource_write_to_subresource(sk_pc_object* r, uint32_t dst_sub, const void* box, const void* src, uint32_t row_pitch, uint32_t depth_pitch)
{
    return reinterpret_cast<ID3D12Resource*>(r)->WriteToSubresource(dst_sub, reinterpret_cast<const D3D12_BOX*>(box), src, row_pitch, depth_pitch);
}

static sk_hresult sk_resource_read_from_subresource(sk_pc_object* r, void* dst, uint32_t row_pitch, uint32_t depth_pitch, uint32_t src_sub, const void* box)
{
    return reinterpret_cast<ID3D12Resource*>(r)->ReadFromSubresource(dst, row_pitch, depth_pitch, src_sub, reinterpret_cast<const D3D12_BOX*>(box));
}

static sk_hresult sk_allocator_reset(sk_pc_object* a)
{
    return reinterpret_cast<ID3D12CommandAllocator*>(a)->Reset();
}

static sk_hresult sk_queue_get_timestamp_frequency(sk_pc_object* q, uint64_t* out)
{
    if (!out)
        return SK_E_POINTER;
    return reinterpret_cast<ID3D12CommandQueue*>(q)->GetTimestampFrequency(out);
}

static sk_hresult sk_command_queue_wait_idle(sk_pc_object* q, sk_pc_object* d)
{
    sk_pc_object* fence = nullptr;
    HRESULT hr = sk_device_create_fence(d, 0, 0, &fence);
    if (FAILED(hr))
        return hr;
    ID3D12Fence* f = reinterpret_cast<ID3D12Fence*>(fence);
    hr = reinterpret_cast<ID3D12CommandQueue*>(q)->Signal(f, 1);
    HANDLE ev = nullptr;
    if (SUCCEEDED(hr))
    {
        ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!ev)
            hr = E_HANDLE;
    }
    if (SUCCEEDED(hr))
        hr = f->SetEventOnCompletion(1, ev);
    if (SUCCEEDED(hr))
    {
        if (WaitForSingleObject(ev, 30000) != WAIT_OBJECT_0)
            hr = E_FAIL;
    }
    if (ev)
        CloseHandle(ev);
    f->Release();
    return hr;
}

static void sk_device_get_custom_heap_properties(sk_pc_object* d, uint32_t node_mask, uint32_t heap_type, void* out_20_bytes)
{
    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    reinterpret_cast<ID3D12Device*>(d)->GetCustomHeapProperties(&props, node_mask, static_cast<D3D12_HEAP_TYPE>(heap_type));
    memcpy(out_20_bytes, &props, 20);
}

typedef HRESULT (WINAPI* sk_pfn_create_dxgi_factory2)(UINT flags, REFIID riid, void** out_factory);

static IDXGIFactory4* sk_dxgi_factory(void)
{
    HMODULE dxgi = LoadLibraryA("dxgi.dll");
    if (!dxgi)
    {
        sk_pc_log("dxgi.dll not found");
        return nullptr;
    }
    sk_pfn_create_dxgi_factory2 create_factory = reinterpret_cast<sk_pfn_create_dxgi_factory2>(GetProcAddress(dxgi, "CreateDXGIFactory2"));
    if (!create_factory)
    {
        sk_pc_log("CreateDXGIFactory2 not exported by dxgi.dll");
        return nullptr;
    }
    IDXGIFactory4* factory = nullptr;
    HRESULT hr = create_factory(0, IID_IDXGIFactory4, reinterpret_cast<void**>(&factory));
    if (FAILED(hr) || !factory)
    {
        sk_pc_log("CreateDXGIFactory2 failed");
        return nullptr;
    }
    return factory;
}

static void sk_device_get_adapter_name(sk_pc_object* d, char* out_name, uint32_t out_bytes)
{
    if (!out_name || out_bytes == 0)
        return;
    out_name[0] = 0;
    IDXGIFactory4* factory = sk_dxgi_factory();
    if (!factory)
        return;
    LUID luid;
    memset(&luid, 0, sizeof(luid));
    reinterpret_cast<ID3D12Device*>(d)->GetAdapterLuid(&luid);
    IDXGIAdapter* adapter = nullptr;
    HRESULT hr = factory->EnumAdapterByLuid(luid, IID_IDXGIAdapter, reinterpret_cast<void**>(&adapter));
    if (SUCCEEDED(hr) && adapter)
    {
        DXGI_ADAPTER_DESC desc;
        memset(&desc, 0, sizeof(desc));
        if (SUCCEEDED(adapter->GetDesc(&desc)))
        {
            char name[256];
            int n = WideCharToMultiByte(CP_ACP, 0, desc.Description, -1, name, sizeof(name) - 1, nullptr, nullptr);
            name[(n > 0 ? n : 1) - 1] = 0;
            _snprintf_s(out_name, out_bytes, _TRUNCATE, "%s", name);
        }
        adapter->Release();
    }
    else
    {
        sk_pc_log("EnumAdapterByLuid failed; adapter name unavailable");
    }
    factory->Release();
}

static const uint32_t sk_present_buffer_count = 2;

struct sk_present_slot
{
    ID3D12CommandAllocator* allocator;
    ID3D12GraphicsCommandList* list;
    uint64_t copy_value;
};

static ID3D12CommandQueue* sk_present_queue;
static IDXGISwapChain3* sk_present_chain;
static ID3D12Fence* sk_present_title_fence;
static uint64_t sk_present_title_value;
static ID3D12Fence* sk_present_copy_fence;
static uint64_t sk_present_copy_value;
static sk_present_slot sk_present_slots[sk_present_buffer_count];
static uint32_t sk_present_next_slot;
static uint32_t sk_present_width;
static uint32_t sk_present_height;
static uint32_t sk_present_format;

static void sk_present_release(void)
{
    for (sk_present_slot& slot : sk_present_slots)
    {
        if (slot.list)
            slot.list->Release();
        if (slot.allocator)
            slot.allocator->Release();
        slot = sk_present_slot();
    }
    if (sk_present_copy_fence)
        sk_present_copy_fence->Release();
    if (sk_present_title_fence)
        sk_present_title_fence->Release();
    if (sk_present_chain)
        sk_present_chain->Release();
    if (sk_present_queue)
        sk_present_queue->Release();
    sk_present_copy_fence = nullptr;
    sk_present_title_fence = nullptr;
    sk_present_chain = nullptr;
    sk_present_queue = nullptr;
}

static HRESULT sk_present_wait_copy(uint64_t value)
{
    if (sk_present_copy_fence->GetCompletedValue() >= value)
        return S_OK;
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!event)
        return E_FAIL;
    HRESULT hr = sk_present_copy_fence->SetEventOnCompletion(value, event);
    if (SUCCEEDED(hr) && WaitForSingleObject(event, 10000) != WAIT_OBJECT_0)
        hr = E_FAIL;
    CloseHandle(event);
    return hr;
}

static HRESULT sk_present_create_objects(ID3D12Device* dev, HWND window, uint32_t width, uint32_t height, uint32_t format)
{
    D3D12_COMMAND_QUEUE_DESC queue_desc;
    memset(&queue_desc, 0, sizeof(queue_desc));
    queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    HRESULT hr = dev->CreateCommandQueue(&queue_desc, IID_ID3D12CommandQueue, reinterpret_cast<void**>(&sk_present_queue));
    if (FAILED(hr))
        return hr;
    IDXGIFactory4* factory = sk_dxgi_factory();
    if (!factory)
        return SK_E_FAIL;
    DXGI_SWAP_CHAIN_DESC1 desc;
    memset(&desc, 0, sizeof(desc));
    desc.Width = width;
    desc.Height = height;
    desc.Format = static_cast<DXGI_FORMAT>(format);
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = sk_present_buffer_count;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* chain = nullptr;
    hr = factory->CreateSwapChainForHwnd(sk_present_queue, window, &desc, nullptr, nullptr, &chain);
    factory->Release();
    if (FAILED(hr) || !chain)
    {
        sk_pc_log("CreateSwapChainForHwnd failed");
        return FAILED(hr) ? hr : SK_E_FAIL;
    }
    hr = chain->QueryInterface(IID_IDXGISwapChain3, reinterpret_cast<void**>(&sk_present_chain));
    chain->Release();
    if (FAILED(hr))
        return hr;
    hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&sk_present_title_fence));
    if (FAILED(hr))
        return hr;
    hr = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence, reinterpret_cast<void**>(&sk_present_copy_fence));
    if (FAILED(hr))
        return hr;
    for (sk_present_slot& slot : sk_present_slots)
    {
        hr = dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&slot.allocator));
        if (FAILED(hr))
            return hr;
        hr = dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, slot.allocator, nullptr, IID_ID3D12GraphicsCommandList, reinterpret_cast<void**>(&slot.list));
        if (FAILED(hr))
            return hr;
        slot.list->Close();
    }
    return S_OK;
}

static sk_hresult sk_present_create(sk_pc_object* device, void* window, uint32_t width, uint32_t height, uint32_t format)
{
    if (sk_present_chain)
    {
        if (sk_present_width == width && sk_present_height == height && sk_present_format == format)
            return SK_S_OK;
        HRESULT hr = sk_present_wait_copy(sk_present_copy_value);
        if (SUCCEEDED(hr))
            hr = sk_present_chain->ResizeBuffers(0, width, height, static_cast<DXGI_FORMAT>(format), 0);
        if (FAILED(hr))
        {
            sk_pc_log("present: ResizeBuffers failed");
            return hr;
        }
        sk_present_width = width;
        sk_present_height = height;
        sk_present_format = format;
        return SK_S_OK;
    }
    if (!window || !width || !height)
        return SK_E_INVALIDARG;
    HRESULT hr = sk_present_create_objects(reinterpret_cast<ID3D12Device*>(device), static_cast<HWND>(window), width, height, format);
    if (FAILED(hr))
    {
        sk_present_release();
        return hr;
    }
    sk_present_width = width;
    sk_present_height = height;
    sk_present_format = format;
    sk_pc_log("present: flip-model swap chain created");
    return SK_S_OK;
}

static sk_bool32 sk_present_ready(void)
{
    return sk_present_chain != nullptr;
}

static sk_hresult sk_present_copy_resource(sk_pc_object* source, sk_pc_object* title_queue)
{
    if (!sk_present_chain || !source || !title_queue)
        return SK_E_FAIL;
    ID3D12CommandQueue* title = reinterpret_cast<ID3D12CommandQueue*>(title_queue);
    sk_present_slot& slot = sk_present_slots[sk_present_next_slot];
    HRESULT hr = sk_present_wait_copy(slot.copy_value);
    if (FAILED(hr))
        return hr;
    hr = title->Signal(sk_present_title_fence, ++sk_present_title_value);
    if (FAILED(hr))
        return hr;
    hr = sk_present_queue->Wait(sk_present_title_fence, sk_present_title_value);
    if (FAILED(hr))
        return hr;
    ID3D12Resource* back_buffer = nullptr;
    hr = sk_present_chain->GetBuffer(sk_present_chain->GetCurrentBackBufferIndex(), IID_ID3D12Resource, reinterpret_cast<void**>(&back_buffer));
    if (FAILED(hr) || !back_buffer)
    {
        sk_pc_log("present: GetBuffer(GetCurrentBackBufferIndex()) failed");
        return FAILED(hr) ? hr : SK_E_FAIL;
    }
    D3D12_RESOURCE_BARRIER barrier;
    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = back_buffer;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
    hr = slot.allocator->Reset();
    if (SUCCEEDED(hr))
        hr = slot.list->Reset(slot.allocator, nullptr);
    if (FAILED(hr))
    {
        back_buffer->Release();
        return hr;
    }
    slot.list->ResourceBarrier(1, &barrier);
    slot.list->CopyResource(back_buffer, reinterpret_cast<ID3D12Resource*>(source));
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    slot.list->ResourceBarrier(1, &barrier);
    hr = slot.list->Close();
    back_buffer->Release();
    if (FAILED(hr))
        return hr;
    ID3D12CommandList* lists[1] = { slot.list };
    sk_present_queue->ExecuteCommandLists(1, lists);
    slot.copy_value = ++sk_present_copy_value;
    hr = sk_present_queue->Signal(sk_present_copy_fence, slot.copy_value);
    if (FAILED(hr))
        return hr;
    sk_present_next_slot = (sk_present_next_slot + 1) % sk_present_buffer_count;
    return title->Wait(sk_present_copy_fence, sk_present_copy_value);
}

static sk_hresult sk_present_show(uint32_t sync_interval, uint32_t flags)
{
    if (!sk_present_chain)
        return SK_E_FAIL;
    return sk_present_chain->Present(sync_interval, flags);
}

static sk_pc_api sk_api = {
    sk_create_device,
    sk_device_max_version,
    sk_device_get_node_count,
    sk_device_create_command_queue,
    sk_device_create_command_allocator,
    sk_device_create_command_list,
    sk_device_create_descriptor_heap,
    sk_device_get_descriptor_handle_increment_size,
    sk_device_get_resource_allocation_info,
    sk_device_create_committed_resource,
    sk_device_create_render_target_view,
    sk_device_copy_descriptors_simple,
    sk_device_check_feature_support,
    sk_device_get_device_removed_reason,
    sk_device_get_adapter_luid,
    sk_heap_get_cpu_start,
    sk_heap_get_gpu_start,
    sk_heap_get_desc,
    sk_list_close,
    sk_list_reset,
    sk_list_om_set_render_targets,
    sk_list_clear_render_target_view,
    sk_list_get_type,
    sk_queue_execute_command_lists,
    sk_resource_get_gpu_virtual_address,
    sk_resource_get_desc,
    sk_object_add_ref,
    sk_object_release,
    sk_object_get_private_data,
    sk_object_set_private_data,
    sk_object_set_private_data_interface_null,
    sk_object_set_name,
    sk_serialize_versioned_root_signature,
    sk_blob_get_buffer,
    sk_blob_get_size,
    sk_device_create_root_signature,
    sk_device_create_graphics_pipeline_state,
    sk_device_create_pipeline_state_stream,
    sk_device_create_compute_pipeline_state,
    sk_device_create_constant_buffer_view,
    sk_device_create_shader_resource_view,
    sk_device_create_unordered_access_view,
    sk_device_create_depth_stencil_view,
    sk_device_create_sampler,
    sk_device_copy_descriptors,
    sk_device_create_heap,
    sk_device_create_placed_resource,
    sk_device_create_committed_resource3,

    sk_device_create_placed_resource1,
    sk_resource_state_from_layout,
    sk_device_create_reserved_resource,
    sk_device_create_fence,
    sk_device_create_query_heap,
    sk_device_create_command_signature,
    sk_device_open_existing_heap_from_address,
    sk_device_get_copyable_footprints,
    sk_device_get_copyable_footprints_xs,
    sk_list_clear_state,
    sk_list_draw_instanced,
    sk_list_draw_indexed_instanced,
    sk_list_dispatch,
    sk_list_copy_buffer_region,
    sk_list_copy_texture_region,
    sk_list_copy_resource,
    sk_list_resolve_subresource,
    sk_list_ia_set_primitive_topology,
    sk_list_rs_set_viewports,
    sk_list_rs_set_scissor_rects,
    sk_list_om_set_blend_factor,
    sk_list_om_set_stencil_ref,
    sk_list_set_pipeline_state,
    sk_list_resource_barrier,
    sk_list_global_barrier,
    sk_list_begin_query,
    sk_list_end_query,
    sk_list_resolve_query_data,
    sk_list_set_predication,
    sk_list_set_descriptor_heaps,
    sk_list_set_compute_root_signature,
    sk_list_set_graphics_root_signature,
    sk_list_set_compute_root_descriptor_table,
    sk_list_set_graphics_root_descriptor_table,
    sk_list_set_compute_root_32bit_constant,
    sk_list_set_graphics_root_32bit_constant,
    sk_list_set_compute_root_32bit_constants,
    sk_list_set_graphics_root_32bit_constants,
    sk_list_set_compute_root_cbv,
    sk_list_set_graphics_root_cbv,
    sk_list_set_compute_root_srv,
    sk_list_set_graphics_root_srv,
    sk_list_set_compute_root_uav,
    sk_list_set_graphics_root_uav,
    sk_list_ia_set_index_buffer,
    sk_list_ia_set_vertex_buffers,
    sk_list_so_set_targets,
    sk_list_clear_depth_stencil_view,
    sk_list_clear_uav_uint,
    sk_list_clear_uav_float,
    sk_list_discard_resource,
    sk_list_execute_indirect,
    sk_list_execute_bundle,
    sk_list_set_marker,
    sk_list_begin_event,
    sk_list_end_event,
    sk_list_om_set_depth_bounds,
    sk_list_write_buffer_immediate,
    sk_list_dispatch_mesh,
    sk_d3d12_heap_get_desc,
    sk_resource_map,
    sk_resource_unmap,
    sk_fence_get_completed_value,
    sk_fence_set_event_on_completion,
    sk_fence_signal,
    sk_queue_signal,
    sk_queue_wait,
    sk_command_queue_wait_idle,
    sk_queue_get_timestamp_frequency,
    sk_allocator_reset,
    sk_resource_write_to_subresource,
    sk_resource_read_from_subresource,
    sk_device_get_custom_heap_properties,
    sk_device_get_adapter_name,
    sk_present_create,
    sk_present_ready,
    sk_present_copy_resource,
    sk_present_show,
    sk_list_barrier,
    sk_timestamp_ring_create,
    sk_list_write_timestamp,
};

sk_pc_api* sk_pc_api_get(void)
{
    return &sk_api;
}
