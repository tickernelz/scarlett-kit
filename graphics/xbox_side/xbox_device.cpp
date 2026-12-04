#define INITGUID
#define COM_NO_WINDOWS_H
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <type_traits>
#include <malloc.h>
#ifndef __in_ecount_opt
#define __in_ecount_opt(x)
#endif
#include "d3d12_xs.h"
#include "../../survey/survey.h"
#include "../neutral/neutral.h"
#include "../neutral/neutral_api.h"
#include "../neutral/sk_alloc_counter.h"
#include "../neutral/sk_pso_stream.h"
#include "../neutral/sk_topology.h"
#include "../neutral/sk_frame_clock.h"
#include "../pc_side/sk_pso.h"
#include "../pc_side/sk_dxil.h"
#include "sk_pso_resolve.h"
#include "sk_compute_pso.h"
#include "xbox_objects.h"
#include "descriptor_lookup.h"
#include "ring_mirror.inc"

#define SK_OFF(s, f) offsetof(s, f)
#define SK_FIELD_XS(xs_type, xs_field, off) static_assert(SK_OFF(xs_type, xs_field) == (off), #xs_type "." #xs_field " offset")

static_assert(sizeof(D3D12_COMMAND_QUEUE_DESC) == SK_LAYOUT_QUEUE_DESC, "queue desc layout");
SK_FIELD_XS(D3D12_COMMAND_QUEUE_DESC, Type, 0);
SK_FIELD_XS(D3D12_COMMAND_QUEUE_DESC, Priority, 4);
SK_FIELD_XS(D3D12_COMMAND_QUEUE_DESC, Flags, 8);
SK_FIELD_XS(D3D12_COMMAND_QUEUE_DESC, NodeMask, 12);
static_assert(sizeof(D3D12_DESCRIPTOR_HEAP_DESC) == SK_LAYOUT_HEAP_DESC, "heap desc layout");
SK_FIELD_XS(D3D12_DESCRIPTOR_HEAP_DESC, Type, 0);
SK_FIELD_XS(D3D12_DESCRIPTOR_HEAP_DESC, NumDescriptors, 4);
SK_FIELD_XS(D3D12_DESCRIPTOR_HEAP_DESC, Flags, 8);
SK_FIELD_XS(D3D12_DESCRIPTOR_HEAP_DESC, NodeMask, 12);
static_assert(sizeof(D3D12_HEAP_PROPERTIES) == SK_LAYOUT_HEAP_PROPERTIES, "heap props layout");
SK_FIELD_XS(D3D12_HEAP_PROPERTIES, Type, 0);
SK_FIELD_XS(D3D12_HEAP_PROPERTIES, CPUPageProperty, 4);
SK_FIELD_XS(D3D12_HEAP_PROPERTIES, MemoryPoolPreference, 8);
SK_FIELD_XS(D3D12_HEAP_PROPERTIES, CreationNodeMask, 12);
SK_FIELD_XS(D3D12_HEAP_PROPERTIES, VisibleNodeMask, 16);
static_assert(sizeof(D3D12_RESOURCE_DESC) == SK_LAYOUT_RESOURCE_DESC, "resource desc layout");
SK_FIELD_XS(D3D12_RESOURCE_DESC, Dimension, 0);
SK_FIELD_XS(D3D12_RESOURCE_DESC, Alignment, 8);
SK_FIELD_XS(D3D12_RESOURCE_DESC, Width, 16);
SK_FIELD_XS(D3D12_RESOURCE_DESC, Height, 24);
SK_FIELD_XS(D3D12_RESOURCE_DESC, DepthOrArraySize, 28);
SK_FIELD_XS(D3D12_RESOURCE_DESC, MipLevels, 30);
SK_FIELD_XS(D3D12_RESOURCE_DESC, Format, 32);
SK_FIELD_XS(D3D12_RESOURCE_DESC, SampleDesc, 36);
SK_FIELD_XS(D3D12_RESOURCE_DESC, Layout, 44);
SK_FIELD_XS(D3D12_RESOURCE_DESC, Flags, 48);
static_assert(sizeof(D3D12_RENDER_TARGET_VIEW_DESC) == SK_LAYOUT_RTV_DESC, "rtv desc size");
SK_FIELD_XS(D3D12_RENDER_TARGET_VIEW_DESC, Format, 0);
SK_FIELD_XS(D3D12_RENDER_TARGET_VIEW_DESC, ViewDimension, 4);
SK_FIELD_XS(D3D12_RENDER_TARGET_VIEW_DESC, Texture2D, 8);
SK_FIELD_XS(D3D12_TEX2D_RTV, MipSlice, 0);
SK_FIELD_XS(D3D12_TEX2D_RTV, PlaneSlice, 4);
SK_FIELD_XS(D3D12_TEX2D_ARRAY_RTV, MipSlice, 0);
SK_FIELD_XS(D3D12_TEX2D_ARRAY_RTV, FirstArraySlice, 4);
SK_FIELD_XS(D3D12_TEX2D_ARRAY_RTV, ArraySize, 8);
SK_FIELD_XS(D3D12_TEX2D_ARRAY_RTV, PlaneSlice, 12);
SK_FIELD_XS(D3D12_TEX2DMS_ARRAY_RTV, FirstArraySlice, 0);
SK_FIELD_XS(D3D12_TEX2DMS_ARRAY_RTV, ArraySize, 4);
SK_FIELD_XS(D3D12_TEX3D_RTV, MipSlice, 0);
SK_FIELD_XS(D3D12_TEX3D_RTV, FirstWSlice, 4);
SK_FIELD_XS(D3D12_TEX3D_RTV, WSize, 8);
SK_FIELD_XS(D3D12_BUFFER_RTV, FirstElement, 0);
SK_FIELD_XS(D3D12_BUFFER_RTV, NumElements, 8);
static_assert(sizeof(D3D12_CLEAR_VALUE) == SK_LAYOUT_CLEAR_VALUE, "clear value size");
SK_FIELD_XS(D3D12_CLEAR_VALUE, Format, 0);
SK_FIELD_XS(D3D12_CLEAR_VALUE, Color, 4);
static_assert(sizeof(D3D12_ROOT_PARAMETER1) == SK_LAYOUT_ROOT_PARAMETER && sizeof(D3D12_DESCRIPTOR_RANGE1) == SK_LAYOUT_DESCRIPTOR_RANGE && sizeof(D3D12_STATIC_SAMPLER_DESC) == SK_LAYOUT_STATIC_SAMPLER && sizeof(D3D12_ROOT_SIGNATURE_DESC1) == SK_LAYOUT_ROOT_SIGNATURE_DESC && sizeof(D3D12_VERSIONED_ROOT_SIGNATURE_DESC) == SK_LAYOUT_VERSIONED_ROOT_SIGNATURE_DESC, "root signature sizes");
SK_FIELD_XS(D3D12_ROOT_PARAMETER1, ParameterType, 0);
SK_FIELD_XS(D3D12_ROOT_PARAMETER1, Descriptor, 8);
SK_FIELD_XS(D3D12_ROOT_PARAMETER1, ShaderVisibility, 24);
SK_FIELD_XS(D3D12_DESCRIPTOR_RANGE1, RangeType, 0);
SK_FIELD_XS(D3D12_DESCRIPTOR_RANGE1, NumDescriptors, 4);
SK_FIELD_XS(D3D12_DESCRIPTOR_RANGE1, BaseShaderRegister, 8);
SK_FIELD_XS(D3D12_DESCRIPTOR_RANGE1, RegisterSpace, 12);
SK_FIELD_XS(D3D12_DESCRIPTOR_RANGE1, Flags, 16);
SK_FIELD_XS(D3D12_DESCRIPTOR_RANGE1, OffsetInDescriptorsFromTableStart, 20);
SK_FIELD_XS(D3D12_STATIC_SAMPLER_DESC, Filter, 0);
SK_FIELD_XS(D3D12_STATIC_SAMPLER_DESC, BorderColor, 28);
SK_FIELD_XS(D3D12_STATIC_SAMPLER_DESC, ShaderRegister, 40);
SK_FIELD_XS(D3D12_STATIC_SAMPLER_DESC, ShaderVisibility, 48);
SK_FIELD_XS(D3D12_ROOT_SIGNATURE_DESC1, NumParameters, 0);
SK_FIELD_XS(D3D12_ROOT_SIGNATURE_DESC1, pParameters, 8);
SK_FIELD_XS(D3D12_ROOT_SIGNATURE_DESC1, NumStaticSamplers, 16);
SK_FIELD_XS(D3D12_ROOT_SIGNATURE_DESC1, pStaticSamplers, 24);
SK_FIELD_XS(D3D12_ROOT_SIGNATURE_DESC1, Flags, 32);
SK_FIELD_XS(D3D12_VERSIONED_ROOT_SIGNATURE_DESC, Version, 0);
SK_FIELD_XS(D3D12_VERSIONED_ROOT_SIGNATURE_DESC, Desc_1_0, 8);
static_assert(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV == 0 && D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER == 1 && D3D12_DESCRIPTOR_HEAP_TYPE_RTV == 2 && D3D12_DESCRIPTOR_HEAP_TYPE_DSV == 3, "xs heap type values");
static_assert(D3D12_HEAP_TYPE_DEFAULT == 1 && D3D12_HEAP_TYPE_UPLOAD == 2 && D3D12_TEXTURE_LAYOUT_UNKNOWN == 0 && D3D12_TEXTURE_LAYOUT_ROW_MAJOR == 1 && D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET == 1 && D3D12_RTV_DIMENSION_TEXTURE2D == 4 && D3D12_RTV_DIMENSION_TEXTURE2DARRAY == 5, "xs enum values");
static_assert(D3D_PRIMITIVE_TOPOLOGY_TRIANGLEFAN == SK_XS_TOPOLOGY_TRIANGLEFAN && D3D_PRIMITIVE_TOPOLOGY_RECTLIST == SK_XS_TOPOLOGY_RECTLIST && D3D_PRIMITIVE_TOPOLOGY_LINELOOP == SK_XS_TOPOLOGY_LINELOOP
    && D3D_PRIMITIVE_TOPOLOGY_QUADLIST == SK_XS_TOPOLOGY_QUADLIST && D3D_PRIMITIVE_TOPOLOGY_QUADSTRIP == SK_XS_TOPOLOGY_QUADSTRIP
    && D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP_ADJ == 13 && D3D_PRIMITIVE_TOPOLOGY_1_CONTROL_POINT_PATCHLIST == 33 && D3D_PRIMITIVE_TOPOLOGY_32_CONTROL_POINT_PATCHLIST == 64, "xs primitive topology values");
static_assert(D3D12XBOX_PRIMITIVE_TOPOLOGY_TYPE_RECT == SK_XS_TOPOLOGY_TYPE_RECT && D3D12XBOX_PRIMITIVE_TOPOLOGY_TYPE_QUAD == SK_XS_TOPOLOGY_TYPE_QUAD
    && D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH == SK_PC_TOPOLOGY_TYPE_PATCH, "xs primitive topology type values");
static_assert(DXGI_FORMAT_R8G8B8A8_UNORM == 28 && DXGI_FORMAT_R16G16B16A16_FLOAT == 10 && DXGI_FORMAT_R32G32B32A32_FLOAT == 2 && DXGI_FORMAT_D32_FLOAT == 40, "xs dxgi format values");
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
static_assert(sizeof(D3D12XBOX_RESOURCE_BARRIER_SUMMARY_ACTIONS) == 56 && SK_OFF(D3D12XBOX_RESOURCE_BARRIER_SUMMARY_ACTIONS, SyncBottomOfPipe) == 0 && SK_OFF(D3D12XBOX_RESOURCE_BARRIER_SUMMARY_ACTIONS, SyncTopOfPipe) == 24
    && SK_OFF(D3D12XBOX_RESOURCE_BARRIER_SUMMARY_ACTIONS, Supplemental) == 48 && sizeof(D3D12XBOX_SYNC_PARAMS) == 24 && SK_OFF(D3D12XBOX_SYNC_PARAMS, SyncFlags) == 0 && SK_OFF(D3D12XBOX_SYNC_PARAMS, ControlFlags) == 4
    && SK_OFF(D3D12XBOX_SYNC_PARAMS, BaseAddress) == 8 && SK_OFF(D3D12XBOX_SYNC_PARAMS, SizeInBytes) == 16, "XS-only stage-b structs");
static_assert(D3D12_RESOURCE_BARRIER_FLAG_BEGIN_ONLY == 0x1 && D3D12_RESOURCE_BARRIER_FLAG_END_ONLY == 0x2 && D3D12_FENCE_FLAG_SHARED == 0x1 && D3D12_FENCE_FLAG_SHARED_CROSS_ADAPTER == 0x2
    && D3D12_FENCE_FLAG_NON_MONITORED == 0x4 && D3D12_HEAP_TYPE_CUSTOM == 4 && D3D12_CPU_PAGE_PROPERTY_WRITE_BACK == 3 && D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE == 0x1
    && D3D12XBOX_RESOURCE_BARRIER_FLAG_PREVENT_PIPELINE_FLUSH == 0x10000 && D3D12XBOX_FENCE_FLAG_DSTORAGE_DEBUG_USE_AFTER_FREE == 0x80 && D3D12XBOX_DESCRIPTOR_HEAP_TYPE_SAMPLER_UNBOUNDED == 4
    && sizeof(D3D12RootSignature_Function_Table) == 9 * sizeof(void*) && sizeof(D3D12Fence_Function_Table) == 11 * sizeof(void*) && sizeof(D3D12Fence1_Function_Table) == 13 * sizeof(void*) && sizeof(D3D12Heap_Function_Table) == 9 * sizeof(void*)
    && sizeof(D3D12QueryHeap_Function_Table) == 8 * sizeof(void*) && sizeof(D3D12CommandSignature_Function_Table) == 8 * sizeof(void*) && sizeof(D3D12PipelineState_Function_Table) == 14 * sizeof(void*)
    && sizeof(ID3D12RootSignature) == 16 && sizeof(ID3D12Fence) == 16 && sizeof(ID3D12Heap) == 16 && sizeof(ID3D12QueryHeap) == 16 && sizeof(ID3D12CommandSignature) == 16 && sizeof(ID3D12PipelineState) == 48, "XS stage-b enum values, tables and objects");
static_assert(sizeof(D3D12Device11_Function_Table) == 139 * sizeof(void*), "device11 table slot count");
static_assert(sizeof(D3D12GraphicsCommandList8_Function_Table) == 150 * sizeof(void*), "list8 table slot count");
static_assert(sizeof(D3D12CommandQueue_Function_Table) == 38 * sizeof(void*), "queue table slot count");
static_assert(sizeof(D3D12DescriptorHeap_Function_Table) == 12 * sizeof(void*), "heap table slot count");
static_assert(sizeof(D3D12Resource_Function_Table) == 18 * sizeof(void*), "resource table slot count");
static_assert(sizeof(D3D12CommandAllocator_Function_Table) == 10 * sizeof(void*), "allocator table slot count");
static_assert(offsetof(IGraphicsUnknown, m_pFunction) == 0, "m_pFunction first");
static_assert(sizeof(IGraphicsUnknown) == 16, "IGraphicsUnknown size");
static_assert(sizeof(ID3D12Device11) == 88 && offsetof(ID3D12Device11, m_NullConstantBufferAddress) == 16 && offsetof(ID3D12Device11, m_OutOfLineFlags) == 24, "ID3D12Device11 layout");
static_assert(sizeof(ID3D12CommandQueue) == 24 && offsetof(ID3D12CommandQueue, m_Type) == 16, "ID3D12CommandQueue layout");
static_assert(sizeof(ID3D12CommandAllocator) == 16 && sizeof(ID3D12DescriptorHeap) == 16 && sizeof(ID3D12Resource) == 16, "child layouts");
static_assert(sizeof(ID3D12GraphicsCommandList8) == 1384 && offsetof(ID3D12GraphicsCommandList8, m_Type) == 16 && offsetof(ID3D12GraphicsCommandList8, m_Putter) == 24, "ID3D12GraphicsCommandList8 layout");

#include "generated/sk_slots_proto.inc"

static sk_pc_api* sk_api;

sk_pc_api* sk_xbox_api(void)
{
    return sk_api;
}

void sk_xbox_api_set(sk_pc_api* api)
{
    sk_api = api;
}

static DWORDLONG sk_caller_rva(void* return_address)
{
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(return_address, &info, sizeof(info)) || info.State != MEM_COMMIT || info.Type != MEM_IMAGE)
        return 0;
    const DWORDLONG base = reinterpret_cast<DWORDLONG>(info.AllocationBase);
    return reinterpret_cast<DWORDLONG>(return_address) - base;
}

void sk_xbox_log(const char* message)
{
    char line[1200];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "scarlett-kit d3d12_xs: %s\n", message);
    if (n > 0)
        OutputDebugStringA(line);
}

void sk_stub_log(const char* label, void* return_address)
{
    const DWORDLONG rva = sk_caller_rva(return_address);
    sk_survey_note(SK_SURVEY_REFUSE, label, (uint64_t)rva, 0);
    if (!rva)
    {
        sk_xbox_log(label);
        return;
    }
    char line[512];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "%s [caller rva 0x%llx]", label, rva);
    if (n > 0)
        sk_xbox_log(line);
}

#define SK_LOG_ONCE(msg) do { static volatile LONG sk_logged = 0; if (InterlockedCompareExchange(&sk_logged, 1, 0) == 0) sk_xbox_log(msg); } while (0)

static void sk_log_view_slot(const char* slot, void* return_address, ID3D12Resource* resource, UINT format, UINT dimension, UINT64 dest)
{
    char line[256];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "%s: resource=%s fmt=%u dim=%u dest=0x%llx [caller rva 0x%llx]", slot, resource ? "object" : "null", format, dimension,
        (unsigned long long)dest, (unsigned long long)sk_caller_rva(return_address));
    if (n > 0)
        sk_xbox_log(line);
}

void sk_stub_enter(const char* label, bool returns_in_rax, void* return_address)
{
    if (!returns_in_rax)
    {
        sk_stub_log(label, return_address);
        sk_survey_note(SK_SURVEY_FASTFAIL, label, (uint64_t)sk_caller_rva(return_address), 0);
        if (sk_survey_active())
            return;
        RaiseFailFastException(nullptr, nullptr, 0);
    }
}

template <typename T> T sk_stub_value()
{
    T v;
    memset(&v, 0, sizeof(v));
    return v;
}

void sk_stub_getter_unimplemented(const char* label, void* return_address)
{
    sk_stub_log(label, return_address);
    sk_survey_note(SK_SURVEY_FASTFAIL, label, (uint64_t)sk_caller_rva(return_address), 0);
    if (sk_survey_active())
        return;
    RaiseFailFastException(nullptr, nullptr, 0);
}

#include "perf_counters.inc"
#include "generated/sk_device11_table.inc"
#include "generated/sk_list8_table.inc"
#include "generated/sk_queue_table.inc"
#include "generated/sk_allocator_table.inc"
#include "generated/sk_heap_table.inc"
#include "generated/sk_resource_table.inc"
#include "generated/sk_rootsig_table.inc"
#include "generated/sk_fence1_table.inc"
#include "generated/sk_d3d12_heap_table.inc"
#include "generated/sk_queryheap_table.inc"
#include "generated/sk_cmdsig_table.inc"
#include "generated/sk_pso_table.inc"
#include "generated/sk_tables.inc"

sk_wrap* sk_wrap_of(void* self)
{
    return reinterpret_cast<sk_wrap*>(static_cast<char*>(self) - sizeof(sk_wrap));
}

extern "C" {
static void sk_labels_free(void* labels);
static void sk_labels_reset(void* list);
static void sk_labels_execute(ID3D12CommandQueue* pQueue, UINT Count, ID3D12CommandList* const* ppCommandLists, sk_pc_object** raw, void* return_address);
}

extern "C" {
static void sk_arena_page_release_entry(void* entry);
static void sk_arena_map_drop_range(uint64_t base, uint64_t end);
static uint64_t sk_guest_to_pc(uint64_t address);
}

static void sk_destroy(sk_wrap* w)
{
    sk_labels_free(w->labels);
    if (w->arena_page)
        sk_arena_page_release_entry(w->arena_page);
    else if (w->arena_address)
        sk_arena_map_drop_range(w->arena_address, w->arena_address + 1);
    if (w->pc)
        sk_api->object_release(w->pc);
    if (w->heap)
    {
        sk_wrap* h = sk_wrap_of(w->heap);
        if (InterlockedDecrement(&h->refs) == 0)
            sk_destroy(h);
    }
    if (w->owner)
    {
        sk_wrap* o = sk_wrap_of(w->owner);
        if (InterlockedDecrement(&o->refs) == 0)
            sk_destroy(o);
    }
    HeapFree(GetProcessHeap(), 0, w);
}

static ULONG sk_add_ref(void* self)
{
    return (ULONG)InterlockedIncrement(&sk_wrap_of(self)->refs);
}

static ULONG sk_release(void* self)
{
    sk_wrap* w = sk_wrap_of(self);
    ULONG r = (ULONG)InterlockedDecrement(&w->refs);
    if (r == 0)
        sk_destroy(w);
    return r;
}

void* sk_alloc_wrapped(sk_kind kind, size_t object_bytes, sk_pc_object* pc, void* owner)
{
    sk_wrap* w = static_cast<sk_wrap*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(sk_wrap) + object_bytes));
    if (!w)
        return nullptr;
    sk_alloc_counter_add(&sk_gfx_alloc, sizeof(sk_wrap) + object_bytes);
    w->refs = 1;
    w->kind = kind;
    w->pc = pc;
    w->owner = owner;
    if (owner)
        InterlockedIncrement(&sk_wrap_of(owner)->refs);
    return static_cast<void*>(w + 1);
}

void* sk_alloc_device(size_t object_bytes, sk_pc_object* pc)
{
    return sk_alloc_wrapped(SK_KIND_DEVICE, object_bytes, pc, nullptr);
}

static bool sk_iid_is_device(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12Device) || IsEqualGUID(riid, IID_ID3D12Device1) || IsEqualGUID(riid, IID_ID3D12Device2)
        || IsEqualGUID(riid, IID_ID3D12Device3) || IsEqualGUID(riid, IID_ID3D12Device4) || IsEqualGUID(riid, IID_ID3D12Device5)
        || IsEqualGUID(riid, IID_ID3D12Device6) || IsEqualGUID(riid, IID_ID3D12Device7) || IsEqualGUID(riid, IID_ID3D12Device8)
        || IsEqualGUID(riid, IID_ID3D12Device9) || IsEqualGUID(riid, IID_ID3D12Device10) || IsEqualGUID(riid, IID_ID3D12Device11)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_list(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12GraphicsCommandList) || IsEqualGUID(riid, IID_ID3D12GraphicsCommandList1)
        || IsEqualGUID(riid, IID_ID3D12GraphicsCommandList2) || IsEqualGUID(riid, IID_ID3D12GraphicsCommandList3)
        || IsEqualGUID(riid, IID_ID3D12GraphicsCommandList4) || IsEqualGUID(riid, IID_ID3D12GraphicsCommandList5)
        || IsEqualGUID(riid, IID_ID3D12GraphicsCommandList6) || IsEqualGUID(riid, IID_ID3D12GraphicsCommandList7)
        || IsEqualGUID(riid, IID_ID3D12GraphicsCommandList8) || IsEqualGUID(riid, IID_ID3D12CommandList)
        || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_queue(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12CommandQueue) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_allocator(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12CommandAllocator) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_heap(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12DescriptorHeap) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_resource(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12Resource) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_address_readable(const void* address, size_t bytes)
{
    const uintptr_t pointer = reinterpret_cast<uintptr_t>(address);
    if (pointer < 0x10000 || (pointer & 3) != 0)
        return false;
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(address, &info, sizeof(info)))
        return false;
    if (info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return false;
    const char* base = static_cast<const char*>(info.BaseAddress);
    const char* p = static_cast<const char*>(address);
    return p >= base && static_cast<size_t>(base + info.RegionSize - p) >= bytes;
}

static const char* sk_kind_name(sk_kind kind)
{
    switch (kind)
    {
    case SK_KIND_DEVICE: return "device";
    case SK_KIND_COMMAND_QUEUE: return "queue";
    case SK_KIND_COMMAND_ALLOCATOR: return "allocator";
    case SK_KIND_COMMAND_LIST: return "list";
    case SK_KIND_DESCRIPTOR_HEAP: return "heap";
    case SK_KIND_RESOURCE: return "resource";
    case SK_KIND_HEAP: return "d3d12heap";
    case SK_KIND_FENCE: return "fence";
    case SK_KIND_ROOT_SIGNATURE: return "rootsig";
    case SK_KIND_COMMAND_SIGNATURE: return "cmdsig";
    case SK_KIND_QUERY_HEAP: return "queryheap";
    case SK_KIND_PIPELINE_STATE: return "pso";
    }
    return "unknown";
}

static bool sk_is_own_module(HMODULE module)
{
    static HMODULE own = nullptr;
    if (!own)
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&sk_is_own_module), &own);
    return module && module == own;
}

static const char* sk_module_tag(void* address, DWORDLONG* rva)
{
    (*rva) = 0;
    MEMORY_BASIC_INFORMATION info;
    if (!address || !VirtualQuery(address, &info, sizeof(info)) || info.State != MEM_COMMIT || info.Type != MEM_IMAGE)
        return "?";
    (*rva) = reinterpret_cast<DWORDLONG>(address) - reinterpret_cast<DWORDLONG>(info.AllocationBase);
    HMODULE module = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCSTR>(address), &module))
        return "?";
    return sk_is_own_module(module) ? "kit" : "exe";
}

static void sk_log_query_interface(const char* label, IGraphicsUnknown* self, const void* riid, void** out, void* caller)
{
    DWORDLONG caller_rva = 0;
    const char* caller_module = sk_module_tag(caller, &caller_rva);
    const bool readable = sk_address_readable(riid, sizeof(GUID));
    unsigned long long table = 0;
    if (sk_address_readable(self, sizeof(void*)))
        table = reinterpret_cast<unsigned long long>(*reinterpret_cast<void**>(self));
    const char* kind = "foreign";
    unsigned long long owner = 0;
    if (sk_address_readable(static_cast<char*>(static_cast<void*>(self)) - sizeof(sk_wrap), sizeof(sk_wrap)))
    {
        const sk_wrap* w = reinterpret_cast<const sk_wrap*>(static_cast<char*>(static_cast<void*>(self)) - sizeof(sk_wrap));
        if (w->kind >= SK_KIND_DEVICE && w->kind <= SK_KIND_PIPELINE_STATE)
        {
            kind = sk_kind_name(w->kind);
            owner = reinterpret_cast<unsigned long long>(w->owner);
        }
    }
    char guid[48];
    if (readable)
    {
        const GUID* g = reinterpret_cast<const GUID*>(riid);
        _snprintf_s(guid, sizeof(guid), _TRUNCATE, "%08lx-%04x-%04x-%02x%02x%02x%02x%02x%02x%02x%02x", (unsigned long)g->Data1, g->Data2, g->Data3,
            g->Data4[0], g->Data4[1], g->Data4[2], g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
    }
    else
        strcpy_s(guid, sizeof(guid), "unreadable");
    void* frames[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    const USHORT frame_count = CaptureStackBackTrace(0, 6, frames, nullptr);
    char trace[360];
    int len = 0;
    for (USHORT i = 0; i < frame_count && len < static_cast<int>(sizeof(trace)) - 32; ++i)
    {
        DWORDLONG frame_rva = 0;
        const char* frame_module = sk_module_tag(frames[i], &frame_rva);
        len += _snprintf_s(trace + len, sizeof(trace) - len, _TRUNCATE, "%s%s:0x%llx", i ? "," : "", frame_module, frame_rva);
    }
    char line[1000];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "%s QueryInterface: object=0x%llx kind=%s table=0x%llx owner=0x%llx riid=0x%llx readable=%d iid=%s ppv=0x%llx caller=%s:0x%llx frames=%s",
        label, reinterpret_cast<unsigned long long>(self), kind, table, owner, reinterpret_cast<unsigned long long>(riid), readable ? 1 : 0, guid,
        reinterpret_cast<unsigned long long>(out), caller_module, caller_rva, trace);
    if (n > 0)
        sk_xbox_log(line);
}

static HRESULT sk_query_interface(const char* label, IGraphicsUnknown* self, bool (*accepts)(REFIID), REFIID riid, void** out, void* caller, bool log_always)
{
    const bool readable = sk_address_readable(&riid, sizeof(GUID));
    if (log_always || !readable)
        sk_log_query_interface(label, self, &riid, out, caller);
    if (!out)
        return E_POINTER;
    (*out) = nullptr;
    if (!readable)
        return E_NOINTERFACE;
    if (!accepts(riid))
        return E_NOINTERFACE;
    sk_add_ref(self);
    (*out) = self;
    return S_OK;
}

static sk_pc_object* sk_pc_of(IGraphicsUnknown* self)
{
    return sk_wrap_of(self)->pc;
}

struct sk_fence_tail
{
    uint64_t cell;
    uint64_t watch_target;
    ID3D12Fence* watch_next;
    bool watched;
    bool watch_poll;
};

static sk_fence_tail* sk_fence_tail_of(ID3D12Fence* pFence)
{
    return reinterpret_cast<sk_fence_tail*>(reinterpret_cast<char*>(static_cast<void*>(pFence)) + sizeof(ID3D12Fence1));
}

static uint64_t* sk_fence_cell(ID3D12Fence* pFence)
{
    return &sk_fence_tail_of(pFence)->cell;
}

static void sk_fence_cell_raise(uint64_t* cell, uint64_t value)
{
    if (value == UINT64_MAX)
        return;
    uint64_t current = *cell;
    while (value > current)
    {
        const uint64_t seen = static_cast<uint64_t>(InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(cell), static_cast<LONG64>(value), static_cast<LONG64>(current)));
        if (seen == current)
            return;
        current = seen;
    }
}

static void sk_fence_cell_publish(ID3D12Fence* pFence)
{
    sk_fence_cell_raise(sk_fence_cell(pFence), sk_api->fence_get_completed_value(sk_pc_of(pFence)));
}

static HRESULT sk_create_child(ID3D12Device* self, sk_kind kind, size_t object_bytes, const void* table, sk_pc_object* pc, void** out)
{
    IGraphicsUnknown* obj = static_cast<IGraphicsUnknown*>(sk_alloc_wrapped(kind, object_bytes, pc, self));
    if (!obj)
    {
        sk_api->object_release(pc);
        return E_OUTOFMEMORY;
    }
    obj->m_pFunction = const_cast<GraphicsUnknown_Function_Table*>(static_cast<const GraphicsUnknown_Function_Table*>(table));
    (*out) = obj;
    return S_OK;
}

extern "C" {

HRESULT D3DAPI sk_device_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("device", pUnknown, sk_iid_is_device, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_device_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_device_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_list_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("list", pUnknown, sk_iid_is_list, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_list_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_list_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_queue_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("queue", pUnknown, sk_wrap_of(pUnknown)->kind == SK_KIND_COMMAND_ALLOCATOR ? sk_iid_is_allocator : sk_iid_is_queue, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_queue_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_queue_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_heap_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("heap", pUnknown, sk_iid_is_heap, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_heap_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_heap_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_resource_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("resource", pUnknown, sk_iid_is_resource, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_resource_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_resource_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}


static sk_pc_object* sk_ring_pc_device;
static volatile LONG sk_ring_pc_device_set;

#include "lift_table.inc"
#include "xmem_module.inc"

static void sk_ft_hook(int is_present, int ok);

#include "device_create.inc"
#include "device_views.inc"
#include "pipeline_state.inc"
#include "arena_shift.inc"
#include "arena_radv.inc"
#include "arena_window.inc"
#include "ring_probe.inc"
#include "arena_map.inc"
#include "perf_counters_late.inc"
#include "null_view.inc"
#include "arena_guest.inc"
#include "arena_materialize.inc"
#include "resource_placed.inc"
#include "page_mapping.inc"
#include "list_labels.inc"
#include "list_state.inc"
#include "present.inc"

static void sk_stats_write_line(const char* text, char* wrapped, size_t size)
{
    const int n = _snprintf_s(wrapped, size, _TRUNCATE, "scarlett-kit d3d12_xs: %s\n", text);
    HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
    DWORD written = 0;
    if (n > 0)
    {
        const DWORD len = (DWORD)strlen(wrapped);
        if (err && err != INVALID_HANDLE_VALUE && WriteFile(err, wrapped, len, &written, nullptr) && written == len)
            return;
        sk_xbox_log(text);
        return;
    }
    sk_xbox_log(text);
}

#include "sk_frametime.inc"

static void sk_ft_emit(const char* body)
{
    char wrapped[SK_FT_LINE];
    sk_stats_write_line(body, wrapped, sizeof(wrapped));
}

static uint64_t sk_ft_pso_now(void)
{
    return (uint64_t)InterlockedCompareExchange64(&sk_pso_calls, 0, 0);
}
}

static_assert(SK_PERF_LIST_SLOTS > 0, "perf counter include order");
