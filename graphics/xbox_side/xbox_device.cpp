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
#include "../neutral/neutral.h"
#include "../neutral/neutral_api.h"
#include "../neutral/sk_alloc_counter.h"
#include "../neutral/sk_pso_stream.h"
#include "../pc_side/sk_pso.h"
#include "../pc_side/sk_dxil.h"
#include "xbox_objects.h"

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
    RaiseFailFastException(nullptr, nullptr, 0);
}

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
static uint64_t sk_guest_to_pc(uint64_t address);
}

static void sk_destroy(sk_wrap* w)
{
    sk_labels_free(w->labels);
    if (w->arena_page)
        sk_arena_page_release_entry(w->arena_page);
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

static uint64_t* sk_fence_cell(ID3D12Fence* pFence)
{
    return reinterpret_cast<uint64_t*>(reinterpret_cast<char*>(static_cast<void*>(pFence)) + sizeof(ID3D12Fence1));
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

void D3DAPI sk_child_GetDevice(ID3D12DeviceChild* pDeviceChild, REFIID riid, void** ppDevice)
{
    if (!ppDevice)
        return;
    (*ppDevice) = nullptr;
    IGraphicsUnknown* owner = static_cast<IGraphicsUnknown*>(sk_wrap_of(pDeviceChild)->owner);
    if (!owner)
        return;
    owner->QueryInterface(riid, ppDevice);
}

HRESULT D3DAPI sk_object_GetPrivateData(ID3D12Object* pObject, REFGUID guid, UINT* pDataSize, void* pData)
{
    if (!pDataSize)
        return E_INVALIDARG;
    sk_guid g;
    memcpy(&g, &guid, sizeof(g));
    return sk_api->object_get_private_data(sk_pc_of(pObject), &g, pDataSize, pData);
}

HRESULT D3DAPI sk_object_SetPrivateData(ID3D12Object* pObject, REFGUID guid, UINT DataSize, const void* pData)
{
    sk_guid g;
    memcpy(&g, &guid, sizeof(g));
    return sk_api->object_set_private_data(sk_pc_of(pObject), &g, DataSize, pData);
}

HRESULT D3DAPI sk_object_SetPrivateDataInterface(ID3D12Object* pObject, REFGUID guid, const IUnknown* pData)
{
    sk_guid g;
    memcpy(&g, &guid, sizeof(g));
    if (!pData)
        return sk_api->object_set_private_data_interface_null(sk_pc_of(pObject), &g);
    SK_LOG_ONCE("SetPrivateDataInterface with a non-null interface is not wired");
    return E_NOTIMPL;
}

HRESULT D3DAPI sk_object_SetName(ID3D12Object* pObject, LPCWSTR pName)
{
    return sk_api->object_set_name(sk_pc_of(pObject), pName);
}

UINT D3DAPI sk_device_GetNodeCount(ID3D12Device* pDevice)
{
    return sk_api->device_get_node_count(sk_pc_of(pDevice));
}

HRESULT D3DAPI sk_device_CreateCommandQueue(ID3D12Device* pDevice, const D3D12_COMMAND_QUEUE_DESC* pDesc, REFIID riid, void** ppCommandQueue)
{
    if (!ppCommandQueue)
        return E_POINTER;
    (*ppCommandQueue) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_queue(riid))
        return E_NOINTERFACE;
    if (pDesc->NodeMask != 0 && pDesc->NodeMask != 1)
        return E_INVALIDARG;
    sk_pc_object* queue = nullptr;
    HRESULT hr = sk_api->device_create_command_queue(sk_pc_of(pDevice), reinterpret_cast<const sk_pc_command_queue_desc*>(pDesc), &queue);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_COMMAND_QUEUE, sizeof(ID3D12CommandQueue), &sk_queue_table, queue, ppCommandQueue);
    if (SUCCEEDED(hr))
        static_cast<ID3D12CommandQueue*>(*ppCommandQueue)->m_Type = pDesc->Type;
    return hr;
}

HRESULT D3DAPI sk_device_CreateCommandAllocator(ID3D12Device* pDevice, D3D12_COMMAND_LIST_TYPE type, REFIID riid, void** ppCommandAllocator)
{
    if (!ppCommandAllocator)
        return E_POINTER;
    (*ppCommandAllocator) = nullptr;
    if (!sk_iid_is_allocator(riid))
        return E_NOINTERFACE;
    sk_pc_object* allocator = nullptr;
    HRESULT hr = sk_api->device_create_command_allocator(sk_pc_of(pDevice), static_cast<sk_pc_command_list_type>(type), &allocator);
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_COMMAND_ALLOCATOR, sizeof(ID3D12CommandAllocator), &sk_allocator_table, allocator, ppCommandAllocator);
}

static HRESULT sk_create_command_list(ID3D12Device* pDevice, D3D12_COMMAND_LIST_TYPE type, ID3D12CommandAllocator* pCommandAllocator, ID3D12PipelineState* pInitialState, REFIID riid, void** ppCommandList)
{
    if (!ppCommandList)
        return E_POINTER;
    (*ppCommandList) = nullptr;
    if (!sk_iid_is_list(riid))
        return E_NOINTERFACE;
    if (type != D3D12_COMMAND_LIST_TYPE_DIRECT && type != D3D12_COMMAND_LIST_TYPE_COMPUTE && type != D3D12_COMMAND_LIST_TYPE_COPY && type != D3D12_COMMAND_LIST_TYPE_BUNDLE)
        return E_INVALIDARG;
    if (pInitialState)
    {
        SK_LOG_ONCE("CreateCommandList: initial pipeline state is not wired (no PSO exists on the PC side)");
        return E_NOTIMPL;
    }
    if (!pCommandAllocator || sk_wrap_of(pCommandAllocator)->kind != SK_KIND_COMMAND_ALLOCATOR)
        return E_INVALIDARG;
    sk_pc_object* list = nullptr;
    HRESULT hr = sk_api->device_create_command_list(sk_pc_of(pDevice), 0, static_cast<sk_pc_command_list_type>(type), sk_pc_of(pCommandAllocator), nullptr, &list);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_COMMAND_LIST, sizeof(ID3D12GraphicsCommandList8), &sk_list8_table, list, ppCommandList);
    if (SUCCEEDED(hr))
        static_cast<ID3D12GraphicsCommandList8*>(*ppCommandList)->m_Type = type;
    return hr;
}

HRESULT D3DAPI sk_device_CreateCommandList(ID3D12Device* pDevice, UINT nodeMask, D3D12_COMMAND_LIST_TYPE type, ID3D12CommandAllocator* pCommandAllocator, ID3D12PipelineState* pInitialState, REFIID riid, void** ppCommandList)
{
    if (nodeMask != 0 && nodeMask != 1)
        return E_INVALIDARG;
    return sk_create_command_list(pDevice, type, pCommandAllocator, pInitialState, riid, ppCommandList);
}

HRESULT D3DAPI sk_device_CreateCommandListX(ID3D12Device* pDevice, const D3D12XBOX_COMMAND_LIST_DESC* pDesc, ID3D12CommandAllocator* pCommandAllocator, ID3D12PipelineState* pInitialState, REFIID riid, void** ppCommandList)
{
    if (!ppCommandList)
        return E_POINTER;
    (*ppCommandList) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    const UINT known = static_cast<UINT>(D3D12XBOX_COMMAND_LIST_FLAG_DISABLE_AUTOMATIC_KICKOFFS) | static_cast<UINT>(D3D12XBOX_COMMAND_LIST_FLAG_ENABLE_IB_CHAINING);
    if ((UINT(pDesc->Flags) & ~known) != 0)
    {
        SK_LOG_ONCE("CreateCommandListX: unknown command list flags, E_NOTIMPL");
        return E_NOTIMPL;
    }
    if (pDesc->ResourceBarrierBatchSize != 0)
    {
        SK_LOG_ONCE("CreateCommandListX: non-zero resource barrier batch size has no PC equivalent, E_NOTIMPL");
        return E_NOTIMPL;
    }
    if (pDesc->NodeMask != 0 && pDesc->NodeMask != 1)
        return E_INVALIDARG;
    return sk_create_command_list(pDevice, pDesc->Type, pCommandAllocator, pInitialState, riid, ppCommandList);
}

static HRESULT sk_register_two_sided_heap(sk_wrap* w, sk_pc_object* heap, uint32_t count, void** ppv_heap);
sk_cpu_descriptor_handle sk_translate_cpu_handle(sk_cpu_descriptor_handle handle);
HRESULT D3DAPI sk_device_CreateDescriptorHeap(ID3D12Device* pDevice, const D3D12_DESCRIPTOR_HEAP_DESC* pDescriptorHeapDesc, REFIID riid, void** ppvHeap)
{
    if (!ppvHeap)
        return E_POINTER;
    (*ppvHeap) = nullptr;
    if (!pDescriptorHeapDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_heap(riid))
        return E_NOINTERFACE;
    if ((pDescriptorHeapDesc->Flags & ~D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0)
    {
        SK_LOG_ONCE("CreateDescriptorHeap: unknown heap flags, E_NOTIMPL");
        return E_NOTIMPL;
    }
    D3D12_DESCRIPTOR_HEAP_DESC pc_desc = *pDescriptorHeapDesc;
    if (pDescriptorHeapDesc->Type == D3D12XBOX_DESCRIPTOR_HEAP_TYPE_SAMPLER_UNBOUNDED)
    {
        pc_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
        if ((pDescriptorHeapDesc->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0 && pc_desc.NumDescriptors > 2048)
        {
            SK_LOG_ONCE("CreateDescriptorHeap: Xbox sampler-unbounded heap clamped to the PC shader-visible sampler limit (2048)");
            pc_desc.NumDescriptors = 2048;
        }
    }
    sk_pc_object* heap = nullptr;
    HRESULT hr = sk_api->device_create_descriptor_heap(sk_pc_of(pDevice), reinterpret_cast<const sk_pc_descriptor_heap_desc*>(&pc_desc), &heap);
    {
        char line[220];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreateDescriptorHeap: type=%d num=%u flags=0x%x node=%u xs_type=%d -> hr=0x%08lx", (int)pc_desc.Type, pc_desc.NumDescriptors,
            (unsigned)pc_desc.Flags, pc_desc.NodeMask, (int)pDescriptorHeapDesc->Type, (unsigned long)hr);
        if (n > 0)
            sk_stub_log(line, __builtin_return_address(0));
    }
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_DESCRIPTOR_HEAP, sizeof(ID3D12DescriptorHeap), &sk_heap_table, heap, ppvHeap);
    if (SUCCEEDED(hr))
    {
        sk_wrap* w = sk_wrap_of(*ppvHeap);
        w->xs_flags = (UINT)pDescriptorHeapDesc->Type;
        const bool shader_visible_cbv = pDescriptorHeapDesc->Type == D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
            && (pDescriptorHeapDesc->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0;
        if (shader_visible_cbv)
            return sk_register_two_sided_heap(w, heap, pDescriptorHeapDesc->NumDescriptors, ppvHeap);
    }
    return hr;
}

D3D12_RESOURCE_ALLOCATION_INFO D3DAPI sk_device_GetResourceAllocationInfo(ID3D12Device* pDevice, UINT VisibleMask, UINT NumResourceDescs, const D3D12_RESOURCE_DESC* pRDescs)
{
    D3D12_RESOURCE_ALLOCATION_INFO info;
    memset(&info, 0, sizeof(info));
    if (!NumResourceDescs || !pRDescs)
        return info;
    uint64_t out[2] = {};
    sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), VisibleMask, NumResourceDescs, pRDescs, out);
    info.SizeInBytes = out[0];
    info.Alignment = out[1];
    for (UINT i = 0; i < NumResourceDescs && i < 4; ++i)
    {
        const D3D12_RESOURCE_DESC& d = pRDescs[i];
        char line[360];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "GetResourceAllocationInfo: desc[%u/%u] dim=%d fmt=%u w=%llu h=%u d=%u mips=%u layout=%d flags=0x%x align=0x%llx -> size=0x%llx alignment=0x%llx%s [caller rva 0x%llx]",
            i, NumResourceDescs, (int)d.Dimension, (unsigned)d.Format, (unsigned long long)d.Width, (unsigned)d.Height, (unsigned)d.DepthOrArraySize, (unsigned)d.MipLevels, (int)d.Layout,
            (unsigned)d.Flags, (unsigned long long)d.Alignment, (unsigned long long)out[0], (unsigned long long)out[1], out[0] == 0xffffffffffffffffull ? " (UINT64_MAX = vkd3d refuses this desc)" : "",
            (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
        if (n > 0)
            sk_xbox_log(line);
    }
    return info;
}

D3D12_RESOURCE_ALLOCATION_INFO D3DAPI sk_device_GetResourceAllocationInfo2(ID3D12Device8* pDevice, UINT VisibleMask, UINT NumResourceDescs, const D3D12_RESOURCE_DESC1* pResourceDescs, D3D12_RESOURCE_ALLOCATION_INFO1* pResourceAllocationInfo1)
{
    D3D12_RESOURCE_ALLOCATION_INFO info;
    memset(&info, 0, sizeof(info));
    if (!NumResourceDescs || !pResourceDescs)
        return info;
    D3D12_RESOURCE_DESC fallback[64];
    D3D12_RESOURCE_DESC* translated = fallback;
    if (NumResourceDescs > 64)
        translated = static_cast<D3D12_RESOURCE_DESC*>(HeapAlloc(GetProcessHeap(), 0, static_cast<size_t>(NumResourceDescs) * sizeof(D3D12_RESOURCE_DESC)));
    if (translated && NumResourceDescs > 64)
        sk_alloc_counter_add(&sk_gfx_alloc, static_cast<size_t>(NumResourceDescs) * sizeof(D3D12_RESOURCE_DESC));
    if (!translated)
    {
        info.SizeInBytes = UINT64_MAX;
        info.Alignment = 0;
        return info;
    }
    for (UINT i = 0; i < NumResourceDescs; ++i)
    {
        const D3D12_RESOURCE_DESC1& src = pResourceDescs[i];
        D3D12_RESOURCE_DESC& dst = translated[i];
        memset(&dst, 0, sizeof(dst));
        dst.Dimension = src.Dimension;
        dst.Alignment = src.Alignment;
        dst.Width = src.Width;
        dst.Height = src.Height;
        dst.DepthOrArraySize = src.DepthOrArraySize;
        dst.MipLevels = src.MipLevels;
        dst.Format = src.Format;
        dst.SampleDesc = src.SampleDesc;
        dst.Layout = src.Layout;
        dst.Flags = src.Flags;
    }
    uint64_t total[2] = {};
    sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), VisibleMask, NumResourceDescs, translated, total);
    info.SizeInBytes = total[0];
    info.Alignment = total[1];
    uint64_t offset = 0;
    for (UINT i = 0; i < NumResourceDescs; ++i)
    {
        uint64_t one[2] = {};
        sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), VisibleMask, 1, &translated[i], one);
        const uint64_t alignment = one[1] ? one[1] : 1;
        offset = alignment ? ((offset + alignment - 1) / alignment) * alignment : offset;
        if (pResourceAllocationInfo1)
        {
            pResourceAllocationInfo1[i].Offset = offset;
            pResourceAllocationInfo1[i].Alignment = one[1];
            pResourceAllocationInfo1[i].SizeInBytes = one[0];
        }
        if (i < 4)
        {
            const D3D12_RESOURCE_DESC1& d = pResourceDescs[i];
            char line[420];
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                "GetResourceAllocationInfo2: desc[%u/%u] dim=%d fmt=%u w=%llu h=%u d=%u mips=%u layout=%d flags=0x%x align=0x%llx sampler=%ux%ux%u -> offset=0x%llx size=0x%llx alignment=0x%llx total=0x%llx total_alignment=0x%llx [caller rva 0x%llx]",
                i, NumResourceDescs, (int)d.Dimension, (unsigned)d.Format, (unsigned long long)d.Width, (unsigned)d.Height, (unsigned)d.DepthOrArraySize, (unsigned)d.MipLevels, (int)d.Layout,
                (unsigned)d.Flags, (unsigned long long)d.Alignment, (unsigned)d.SamplerFeedbackMipRegion.Width, (unsigned)d.SamplerFeedbackMipRegion.Height, (unsigned)d.SamplerFeedbackMipRegion.Depth,
                (unsigned long long)offset, (unsigned long long)one[0], (unsigned long long)one[1], (unsigned long long)info.SizeInBytes, (unsigned long long)info.Alignment,
                (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
            if (n > 0)
                sk_xbox_log(line);
        }
        if (one[0] == UINT64_MAX)
            info.SizeInBytes = UINT64_MAX;
        offset += one[0] == UINT64_MAX ? 0 : one[0];
    }
    if (translated != fallback)
        HeapFree(GetProcessHeap(), 0, translated);
    return info;
}

UINT D3DAPI sk_device_GetDescriptorHandleIncrementSize(ID3D12Device* pDevice, D3D12_DESCRIPTOR_HEAP_TYPE DescriptorHeapType)
{
    if (DescriptorHeapType == D3D12XBOX_DESCRIPTOR_HEAP_TYPE_SAMPLER_UNBOUNDED)
        return sk_api->device_get_descriptor_handle_increment_size(sk_pc_of(pDevice), (UINT)D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    return sk_api->device_get_descriptor_handle_increment_size(sk_pc_of(pDevice), (UINT)DescriptorHeapType);
}

HRESULT D3DAPI sk_device_CreateCommittedResource(ID3D12Device* pDevice, const D3D12_HEAP_PROPERTIES* pHeapProperties, D3D12_HEAP_FLAGS HeapFlags, const D3D12_RESOURCE_DESC* pResourceDesc,
    D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riidResource, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!pHeapProperties || !pResourceDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_resource(riidResource))
        return E_NOINTERFACE;
    const D3D12_HEAP_FLAGS xs_only_heap_flags = static_cast<D3D12_HEAP_FLAGS>(D3D12XBOX_HEAP_FLAG_ALLOW_INDIRECT_BUFFERS | D3D12_HEAP_FLAG_ALLOW_SHADER_ATOMICS);
    if ((HeapFlags & ~static_cast<D3D12_HEAP_FLAGS>(D3D12_HEAP_FLAG_DENY_BUFFERS | D3D12_HEAP_FLAG_ALLOW_DISPLAY | D3D12_HEAP_FLAG_DENY_RT_DS_TEXTURES | D3D12_HEAP_FLAG_DENY_NON_RT_DS_TEXTURES | xs_only_heap_flags)) != 0)
    {
        SK_LOG_ONCE("CreateCommittedResource: a heap flag has no PC equivalent (shared / cross-adapter / protected / write-watch), E_NOTIMPL");
        return E_NOTIMPL;
    }
    HeapFlags = static_cast<D3D12_HEAP_FLAGS>(HeapFlags & ~xs_only_heap_flags);
    if (pResourceDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER && pResourceDesc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D)
    {
        SK_LOG_ONCE("CreateCommittedResource: only BUFFER and TEXTURE2D are wired");
        return E_NOTIMPL;
    }
    if (pResourceDesc->SampleDesc.Count > 1)
    {
        SK_LOG_ONCE("CreateCommittedResource: MSAA resource passed through to the PC device, the device decides");
    }
    sk_pc_object* resource = nullptr;
    HRESULT hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), pHeapProperties, pResourceDesc, (UINT)pResourceDesc->Flags, (UINT)InitialState, pOptimizedClearValue, &resource);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
    if (SUCCEEDED(hr))
        sk_wrap_of(*ppvResource)->xs_flags = (UINT)pResourceDesc->Flags;
    return hr;
}

void D3DAPI sk_device_CreateRenderTargetView(ID3D12Device* pDevice, ID3D12Resource* pResource, const D3D12_RENDER_TARGET_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_log_view_slot("CreateRenderTargetView", __builtin_return_address(0), pResource, pDesc ? (UINT)pDesc->Format : 0xffffffffu, pDesc ? (UINT)pDesc->ViewDimension : 0xffffffffu, DestDescriptor.ptr);
    sk_api->device_create_render_target_view(sk_pc_of(pDevice), pResource ? sk_pc_of(pResource) : nullptr, reinterpret_cast<const sk_pc_rtv_desc*>(pDesc), sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

static void sk_arena_map_report_unfilled_copy(uint64_t dest, uint32_t count, uint32_t increment, const char* when);

void D3DAPI sk_device_CopyDescriptorsSimple(ID3D12Device* pDevice, UINT NumDescriptors, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptorRangeStart, D3D12_CPU_DESCRIPTOR_HANDLE SrcDescriptorRangeStart, D3D12_DESCRIPTOR_HEAP_TYPE DescriptorHeapsType)
{
    sk_arena_map_report_unfilled_copy(DestDescriptorRangeStart.ptr, NumDescriptors, sk_device_GetDescriptorHandleIncrementSize(pDevice, DescriptorHeapsType), "CopyDescriptorsSimple");
    sk_cpu_descriptor_handle d = sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptorRangeStart.ptr });
    sk_cpu_descriptor_handle s = sk_translate_cpu_handle(sk_cpu_descriptor_handle{ SrcDescriptorRangeStart.ptr });
    sk_api->device_copy_descriptors_simple(sk_pc_of(pDevice), NumDescriptors, d, s, (UINT)DescriptorHeapsType);
}

static_assert(sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS) == 64 && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, StandardSwizzle64KBSupported) == 40
    && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, ASTCProfile) == 44 && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, CrossNodeSharingTier) == 48
    && offsetof(D3D12_FEATURE_DATA_D3D12_OPTIONS, ResourceHeapTier) == 60, "D3D12_FEATURE_DATA_D3D12_OPTIONS XS layout");
static_assert(sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS1) == 24 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS2) == 8 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS3) == 20
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS4) == 12 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS5) == 12 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS6) == 20
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS7) == 8 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS8) == 4 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS9) == 24
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS10) == 8 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS11) == 4 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS12) == 12
    && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS13) == 24 && sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS14) == 12, "D3D12_FEATURE_DATA_OPTIONS1..14 XS sizes");
static_assert(sizeof(D3D12_FEATURE_DATA_ARCHITECTURE) == 16 && sizeof(D3D12_FEATURE_DATA_ARCHITECTURE1) == 20 && sizeof(D3D12_FEATURE_DATA_COMMAND_QUEUE_PRIORITY) == 12
    && sizeof(D3D12_FEATURE_DATA_CROSS_NODE) == 8 && sizeof(D3D12_FEATURE_DATA_DISPLAYABLE) == 8 && sizeof(D3D12_FEATURE_DATA_EXISTING_HEAPS) == 4
    && sizeof(D3D12_FEATURE_DATA_FEATURE_LEVELS) == 24 && sizeof(D3D12_FEATURE_DATA_FORMAT_INFO) == 8 && sizeof(D3D12_FEATURE_DATA_FORMAT_SUPPORT) == 12
    && sizeof(D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT) == 8 && sizeof(D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS) == 16
    && sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_SUPPORT) == 8 && sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_TYPES) == 16
    && sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_TYPE_COUNT) == 8 && sizeof(D3D12_FEATURE_DATA_QUERY_META_COMMAND) == 56
    && sizeof(D3D12_FEATURE_DATA_ROOT_SIGNATURE) == 4 && sizeof(D3D12_FEATURE_DATA_SERIALIZATION) == 8 && sizeof(D3D12_FEATURE_DATA_SHADER_CACHE) == 4
    && sizeof(D3D12_FEATURE_DATA_SHADER_MODEL) == 4, "D3D12_FEATURE_DATA non-OPTIONS XS sizes");
static_assert(D3D12_FEATURE_D3D12_OPTIONS == 0 && D3D12_FEATURE_ARCHITECTURE == 1 && D3D12_FEATURE_FEATURE_LEVELS == 2 && D3D12_FEATURE_FORMAT_SUPPORT == 3
    && D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS == 4 && D3D12_FEATURE_FORMAT_INFO == 5 && D3D12_FEATURE_GPU_VIRTUAL_ADDRESS_SUPPORT == 6
    && D3D12_FEATURE_SHADER_MODEL == 7 && D3D12_FEATURE_D3D12_OPTIONS1 == 8 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_SUPPORT == 10
    && D3D12_FEATURE_ROOT_SIGNATURE == 12 && D3D12_FEATURE_ARCHITECTURE1 == 16 && D3D12_FEATURE_D3D12_OPTIONS2 == 18 && D3D12_FEATURE_SHADER_CACHE == 19
    && D3D12_FEATURE_COMMAND_QUEUE_PRIORITY == 20 && D3D12_FEATURE_D3D12_OPTIONS3 == 21 && D3D12_FEATURE_EXISTING_HEAPS == 22
    && D3D12_FEATURE_D3D12_OPTIONS4 == 23 && D3D12_FEATURE_SERIALIZATION == 24 && D3D12_FEATURE_CROSS_NODE == 25 && D3D12_FEATURE_D3D12_OPTIONS5 == 27
    && D3D12_FEATURE_DISPLAYABLE == 28 && D3D12_FEATURE_D3D12_OPTIONS6 == 30 && D3D12_FEATURE_QUERY_META_COMMAND == 31
    && D3D12_FEATURE_D3D12_OPTIONS7 == 32 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPE_COUNT == 33 && D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPES == 34
    && D3D12_FEATURE_D3D12_OPTIONS8 == 36 && D3D12_FEATURE_D3D12_OPTIONS9 == 37 && D3D12_FEATURE_D3D12_OPTIONS10 == 39 && D3D12_FEATURE_D3D12_OPTIONS11 == 40
    && D3D12_FEATURE_D3D12_OPTIONS12 == 41 && D3D12_FEATURE_D3D12_OPTIONS13 == 42 && D3D12_FEATURE_D3D12_OPTIONS14 == 43, "D3D12_FEATURE XS values");
struct sk_pc_options_60
{
    BOOL DoublePrecisionFloatShaderOps;
    BOOL OutputMergerLogicOp;
    UINT MinPrecisionSupport;
    UINT TiledResourcesTier;
    UINT ResourceBindingTier;
    BOOL PSSpecifiedStencilRefSupported;
    BOOL TypedUAVLoadAdditionalFormats;
    BOOL ROVsSupported;
    UINT ConservativeRasterizationTier;
    UINT MaxGPUVirtualAddressBitsPerResource;
    BOOL StandardSwizzle64KBSupported;
    UINT CrossNodeSharingTier;
    BOOL CrossAdapterRowMajorTextureSupported;
    BOOL VPAndRTArrayIndexFromAnyShaderFeedingRasterizerSupportedWithoutGSEmulation;
    UINT ResourceHeapTier;
};
static_assert(sizeof(sk_pc_options_60) == 60 && offsetof(sk_pc_options_60, StandardSwizzle64KBSupported) == 40 && offsetof(sk_pc_options_60, CrossNodeSharingTier) == 44
    && offsetof(sk_pc_options_60, ResourceHeapTier) == 56, "PC D3D12_FEATURE_DATA_D3D12_OPTIONS 60-byte layout");

static UINT sk_feature_data_size(D3D12_FEATURE feature)
{
    switch (feature)
    {
    case D3D12_FEATURE_ARCHITECTURE: return sizeof(D3D12_FEATURE_DATA_ARCHITECTURE);
    case D3D12_FEATURE_ARCHITECTURE1: return sizeof(D3D12_FEATURE_DATA_ARCHITECTURE1);
    case D3D12_FEATURE_COMMAND_QUEUE_PRIORITY: return sizeof(D3D12_FEATURE_DATA_COMMAND_QUEUE_PRIORITY);
    case D3D12_FEATURE_CROSS_NODE: return sizeof(D3D12_FEATURE_DATA_CROSS_NODE);
    case D3D12_FEATURE_D3D12_OPTIONS1: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS1);
    case D3D12_FEATURE_D3D12_OPTIONS2: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS2);
    case D3D12_FEATURE_D3D12_OPTIONS3: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS3);
    case D3D12_FEATURE_D3D12_OPTIONS4: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS4);
    case D3D12_FEATURE_D3D12_OPTIONS5: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS5);
    case D3D12_FEATURE_D3D12_OPTIONS6: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS6);
    case D3D12_FEATURE_D3D12_OPTIONS7: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS7);
    case D3D12_FEATURE_D3D12_OPTIONS8: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS8);
    case D3D12_FEATURE_D3D12_OPTIONS9: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS9);
    case D3D12_FEATURE_D3D12_OPTIONS10: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS10);
    case D3D12_FEATURE_D3D12_OPTIONS11: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS11);
    case D3D12_FEATURE_D3D12_OPTIONS12: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS12);
    case D3D12_FEATURE_D3D12_OPTIONS13: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS13);
    case D3D12_FEATURE_D3D12_OPTIONS14: return sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS14);
    case D3D12_FEATURE_DISPLAYABLE: return sizeof(D3D12_FEATURE_DATA_DISPLAYABLE);
    case D3D12_FEATURE_EXISTING_HEAPS: return sizeof(D3D12_FEATURE_DATA_EXISTING_HEAPS);
    case D3D12_FEATURE_FEATURE_LEVELS: return sizeof(D3D12_FEATURE_DATA_FEATURE_LEVELS);
    case D3D12_FEATURE_FORMAT_INFO: return sizeof(D3D12_FEATURE_DATA_FORMAT_INFO);
    case D3D12_FEATURE_FORMAT_SUPPORT: return sizeof(D3D12_FEATURE_DATA_FORMAT_SUPPORT);
    case D3D12_FEATURE_GPU_VIRTUAL_ADDRESS_SUPPORT: return sizeof(D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT);
    case D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS: return sizeof(D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS);
    case D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_SUPPORT: return sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_SUPPORT);
    case D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPES: return sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_TYPES);
    case D3D12_FEATURE_PROTECTED_RESOURCE_SESSION_TYPE_COUNT: return sizeof(D3D12_FEATURE_DATA_PROTECTED_RESOURCE_SESSION_TYPE_COUNT);
    case D3D12_FEATURE_QUERY_META_COMMAND: return sizeof(D3D12_FEATURE_DATA_QUERY_META_COMMAND);
    case D3D12_FEATURE_ROOT_SIGNATURE: return sizeof(D3D12_FEATURE_DATA_ROOT_SIGNATURE);
    case D3D12_FEATURE_SERIALIZATION: return sizeof(D3D12_FEATURE_DATA_SERIALIZATION);
    case D3D12_FEATURE_SHADER_CACHE: return sizeof(D3D12_FEATURE_DATA_SHADER_CACHE);
    case D3D12_FEATURE_SHADER_MODEL: return sizeof(D3D12_FEATURE_DATA_SHADER_MODEL);
    default: return 0;
    }
}

HRESULT D3DAPI sk_device_CheckFeatureSupport(ID3D12Device* pDevice, D3D12_FEATURE Feature, void* pFeatureSupportData, UINT FeatureSupportDataSize)
{
    if (!pFeatureSupportData)
        return E_INVALIDARG;
    if (Feature == D3D12_FEATURE_D3D12_OPTIONS)
    {
        if (FeatureSupportDataSize != sizeof(D3D12_FEATURE_DATA_D3D12_OPTIONS))
            return E_INVALIDARG;
        sk_pc_options_60 pc;
        memset(&pc, 0, sizeof(pc));
        HRESULT hr = sk_api->device_check_feature_support(sk_pc_of(pDevice), (UINT)Feature, &pc, sizeof(pc));
        if (FAILED(hr))
        {
            SK_LOG_ONCE("CheckFeatureSupport(D3D12_OPTIONS): PC query failed");
            return hr;
        }
        D3D12_FEATURE_DATA_D3D12_OPTIONS* xs = static_cast<D3D12_FEATURE_DATA_D3D12_OPTIONS*>(pFeatureSupportData);
        xs->DoublePrecisionFloatShaderOps = pc.DoublePrecisionFloatShaderOps;
        xs->OutputMergerLogicOp = pc.OutputMergerLogicOp;
        xs->MinPrecisionSupport = static_cast<D3D12_SHADER_MIN_PRECISION_SUPPORT>(pc.MinPrecisionSupport);
        xs->TiledResourcesTier = static_cast<D3D12_TILED_RESOURCES_TIER>(pc.TiledResourcesTier);
        xs->ResourceBindingTier = static_cast<D3D12_RESOURCE_BINDING_TIER>(pc.ResourceBindingTier);
        xs->PSSpecifiedStencilRefSupported = pc.PSSpecifiedStencilRefSupported;
        xs->TypedUAVLoadAdditionalFormats = pc.TypedUAVLoadAdditionalFormats;
        xs->ROVsSupported = pc.ROVsSupported;
        xs->ConservativeRasterizationTier = static_cast<D3D12_CONSERVATIVE_RASTERIZATION_TIER>(pc.ConservativeRasterizationTier);
        xs->MaxGPUVirtualAddressBitsPerResource = pc.MaxGPUVirtualAddressBitsPerResource;
        xs->StandardSwizzle64KBSupported = pc.StandardSwizzle64KBSupported;
        xs->ASTCProfile = D3D12_ASTC_PROFILE_NOT_SUPPORTED;
        xs->CrossNodeSharingTier = static_cast<D3D12_CROSS_NODE_SHARING_TIER>(pc.CrossNodeSharingTier);
        xs->CrossAdapterRowMajorTextureSupported = pc.CrossAdapterRowMajorTextureSupported;
        xs->VPAndRTArrayIndexFromAnyShaderFeedingRasterizerSupportedWithoutGSEmulation = pc.VPAndRTArrayIndexFromAnyShaderFeedingRasterizerSupportedWithoutGSEmulation;
        xs->ResourceHeapTier = static_cast<D3D12_RESOURCE_HEAP_TIER>(pc.ResourceHeapTier);
        return S_OK;
    }
    UINT expected = sk_feature_data_size(Feature);
    if (expected == 0 || FeatureSupportDataSize != expected)
    {
        SK_LOG_ONCE("CheckFeatureSupport: feature not in the verified identical layout whitelist, E_NOTIMPL");
        return E_NOTIMPL;
    }
    return sk_api->device_check_feature_support(sk_pc_of(pDevice), (UINT)Feature, pFeatureSupportData, FeatureSupportDataSize);
}

HRESULT D3DAPI sk_device_GetDeviceRemovedReason(ID3D12Device* pDevice)
{
    return sk_api->device_get_device_removed_reason(sk_pc_of(pDevice));
}

D3D12_COMMAND_LIST_TYPE D3DAPI sk_list_GetType(ID3D12CommandList* pCommandList)
{
    return static_cast<ID3D12GraphicsCommandList8*>(pCommandList)->m_Type;
}

HRESULT D3DAPI sk_list_Close(ID3D12GraphicsCommandList* pCommandList)
{
    return sk_api->list_close(sk_pc_of(pCommandList));
}

HRESULT D3DAPI sk_list_Reset(ID3D12GraphicsCommandList* pCommandList, ID3D12CommandAllocator* pAllocator, ID3D12PipelineState* pInitialState)
{
    if (!pAllocator)
        return E_INVALIDARG;
    if (pInitialState)
    {
        SK_LOG_ONCE("Reset: initial pipeline state is not wired (no PSO exists on the PC side)");
        return E_NOTIMPL;
    }
    if (sk_wrap_of(pAllocator)->kind != SK_KIND_COMMAND_ALLOCATOR)
        return E_INVALIDARG;
    sk_labels_reset(pCommandList);
    return sk_api->list_reset(sk_pc_of(pCommandList), sk_pc_of(pAllocator), nullptr);
}

void D3DAPI sk_list_OMSetRenderTargets(ID3D12GraphicsCommandList* pCommandList, UINT NumRenderTargetDescriptors, const D3D12_CPU_DESCRIPTOR_HANDLE* pRenderTargetDescriptors, BOOL RTsSingleHandleToDescriptorRange, const D3D12_CPU_DESCRIPTOR_HANDLE* pDepthStencilDescriptor)
{
    sk_api->list_om_set_render_targets(sk_pc_of(pCommandList), NumRenderTargetDescriptors, reinterpret_cast<const sk_cpu_descriptor_handle*>(pRenderTargetDescriptors),
        RTsSingleHandleToDescriptorRange ? 1 : 0, reinterpret_cast<const sk_cpu_descriptor_handle*>(pDepthStencilDescriptor));
}

void D3DAPI sk_list_ClearRenderTargetView(ID3D12GraphicsCommandList* pCommandList, D3D12_CPU_DESCRIPTOR_HANDLE RenderTargetView, const FLOAT ColorRGBA[4], UINT NumRects, const D3D12_RECT* pRects)
{
    sk_cpu_descriptor_handle h{ RenderTargetView.ptr };
    sk_api->list_clear_render_target_view(sk_pc_of(pCommandList), h, ColorRGBA, NumRects, pRects);
}

void D3DAPI sk_queue_ExecuteCommandLists(ID3D12CommandQueue* pQueue, UINT Count, ID3D12CommandList* const* ppCommandLists)
{
    if (Count == 0)
        return;
    if (!ppCommandLists)
        return;
    sk_pc_object** raw = static_cast<sk_pc_object**>(_malloca(sizeof(sk_pc_object*) * Count));
    if (!raw)
        return;
    for (UINT i = 0; i < Count; ++i)
    {
        if (!ppCommandLists[i] || sk_wrap_of(ppCommandLists[i])->kind != SK_KIND_COMMAND_LIST)
        {
            sk_xbox_log("ExecuteCommandLists: null or foreign command list, nothing submitted");
            _freea(raw);
            return;
        }
        raw[i] = sk_pc_of(ppCommandLists[i]);
    }
    sk_labels_execute(pQueue, Count, ppCommandLists, raw, __builtin_return_address(0));
    _freea(raw);
}

D3D12_CPU_DESCRIPTOR_HANDLE D3DAPI sk_heap_GetCPUDescriptorHandleForHeapStart(ID3D12DescriptorHeap* pHeap)
{
    sk_cpu_descriptor_handle h = sk_api->heap_get_cpu_start(sk_pc_of(pHeap));
    D3D12_CPU_DESCRIPTOR_HANDLE r;
    r.ptr = sk_wrap_of(pHeap)->arena_base ? sk_wrap_of(pHeap)->arena_base : h.ptr;
    if (InterlockedCompareExchange(&sk_wrap_of(pHeap)->cpu_start_logged, 1, 0) == 0)
    {
        char line[220];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "GetCPUDescriptorHandleForHeapStart: ptr=0x%llx", (unsigned long long)r.ptr);
        if (n > 0)
            sk_stub_log(line, __builtin_return_address(0));
    }
    return r;
}

D3D12_GPU_DESCRIPTOR_HANDLE D3DAPI sk_heap_GetGPUDescriptorHandleForHeapStart(ID3D12DescriptorHeap* pHeap)
{
    sk_gpu_descriptor_handle h = sk_api->heap_get_gpu_start(sk_pc_of(pHeap));
    D3D12_GPU_DESCRIPTOR_HANDLE r;
    const sk_wrap* w = sk_wrap_of(pHeap);
    if (w->arena_base)
    {
        const sk_cpu_descriptor_handle c = sk_api->heap_get_cpu_start(sk_pc_of(pHeap));
        r.ptr = h.ptr + (w->arena_base - c.ptr);
    }
    else
        r.ptr = h.ptr;
    return r;
}

void D3DAPI sk_heap_GetDesc(ID3D12DescriptorHeap* pHeap, D3D12_DESCRIPTOR_HEAP_DESC* pDesc)
{
    if (!pDesc)
        return;
    sk_api->heap_get_desc(sk_pc_of(pHeap), reinterpret_cast<sk_pc_descriptor_heap_desc*>(pDesc));
    pDesc->Type = static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(sk_wrap_of(pHeap)->xs_flags);
}

void D3DAPI sk_resource_GetDesc(ID3D12Resource* pResource, D3D12_RESOURCE_DESC* pDesc)
{
    if (!pDesc)
        return;
    sk_api->resource_get_desc(sk_pc_of(pResource), pDesc);
    const sk_wrap* w = sk_wrap_of(pResource);
    pDesc->Flags = static_cast<D3D12_RESOURCE_FLAGS>(w->xs_flags);
    if (w->guest_placed)
        pDesc->Width = w->guest_bytes;
}

D3D12_GPU_VIRTUAL_ADDRESS D3DAPI sk_resource_GetGPUVirtualAddress(ID3D12Resource* pResource)
{
    const sk_wrap* w = sk_wrap_of(pResource);
    if (w->guest_placed)
        return w->arena_address;
    return sk_api->resource_get_gpu_virtual_address(sk_pc_of(pResource));
}


static uint32_t sk_format_element_bytes(uint32_t format)
{
    if (format >= 1 && format <= 4)
        return 16;
    if (format >= 5 && format <= 8)
        return 12;
    if (format >= 9 && format <= 22)
        return 8;
    if (format >= 23 && format <= 47)
        return 4;
    if (format >= 48 && format <= 59)
        return 2;
    if (format >= 60 && format <= 65)
        return 1;
    return 0;
}

static bool sk_iid_is_rootsig(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12RootSignature) || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_fence(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12Fence) || IsEqualGUID(riid, IID_ID3D12Fence1) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_d3d12heap(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12Heap) || IsEqualGUID(riid, IID_ID3D12Heap1) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild)
        || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_queryheap(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12QueryHeap) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_cmdsig(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12CommandSignature) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

static bool sk_iid_is_pso(REFIID riid)
{
    return IsEqualGUID(riid, IID_ID3D12PipelineState) || IsEqualGUID(riid, IID_ID3D12Pageable) || IsEqualGUID(riid, IID_ID3D12DeviceChild) || IsEqualGUID(riid, IID_ID3D12Object) || IsEqualGUID(riid, IID_IGraphicsUnknown);
}

HRESULT D3DAPI sk_rootsig_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("rootsig", pUnknown, sk_iid_is_rootsig, riid, ppObject, __builtin_return_address(0), true);
}

ULONG D3DAPI sk_rootsig_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_rootsig_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_fence_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("fence", pUnknown, sk_iid_is_fence, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_fence_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_fence_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_d3d12heap_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("d3d12heap", pUnknown, sk_iid_is_d3d12heap, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_d3d12heap_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_d3d12heap_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_queryheap_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("queryheap", pUnknown, sk_iid_is_queryheap, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_queryheap_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_queryheap_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_cmdsig_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("cmdsig", pUnknown, sk_iid_is_cmdsig, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_cmdsig_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_cmdsig_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

HRESULT D3DAPI sk_pso_QueryInterface(IGraphicsUnknown* pUnknown, REFIID riid, void** ppObject)
{
    return sk_query_interface("pso", pUnknown, sk_iid_is_pso, riid, ppObject, __builtin_return_address(0), false);
}

ULONG D3DAPI sk_pso_AddRef(IGraphicsUnknown* pUnknown)
{
    return sk_add_ref(pUnknown);
}

ULONG D3DAPI sk_pso_Release(IGraphicsUnknown* pUnknown)
{
    return sk_release(pUnknown);
}

#include "pso_probe.inc"

HRESULT D3DAPI sk_device_CreateRootSignature(ID3D12Device* pDevice, UINT nodeMask, const void* pBlobWithRootSignature, SIZE_T BlobLengthInBytes, REFIID riid, void** ppvRootSignature)
{
    if (!ppvRootSignature)
        return E_POINTER;
    (*ppvRootSignature) = nullptr;
    if (!pBlobWithRootSignature)
        return E_INVALIDARG;
    if (!sk_iid_is_rootsig(riid))
        return E_NOINTERFACE;
    if (nodeMask != 0 && nodeMask != 1)
        return E_INVALIDARG;
    sk_pc_object* rs = nullptr;
    HRESULT hr = sk_api->device_create_root_signature(sk_pc_of(pDevice), nodeMask, pBlobWithRootSignature, BlobLengthInBytes, &rs);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_ROOT_SIGNATURE, sizeof(ID3D12RootSignature), &sk_rootsig_table, rs, ppvRootSignature);
    if (SUCCEEDED(hr))
        sk_pso_probe_root_signature(*ppvRootSignature, pBlobWithRootSignature, BlobLengthInBytes);
    return hr;
}

void D3DAPI sk_device_CreateConstantBufferView(ID3D12Device* pDevice, const D3D12_CONSTANT_BUFFER_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    if (!pDesc)
    {
        sk_api->device_create_constant_buffer_view(sk_pc_of(pDevice), nullptr, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
        return;
    }
    D3D12_CONSTANT_BUFFER_VIEW_DESC local = *pDesc;
    local.BufferLocation = sk_guest_to_pc(local.BufferLocation);
    sk_api->device_create_constant_buffer_view(sk_pc_of(pDevice), &local, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreateShaderResourceView(ID3D12Device* pDevice, ID3D12Resource* pResource, const D3D12_SHADER_RESOURCE_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_log_view_slot("CreateShaderResourceView", __builtin_return_address(0), pResource, pDesc ? (UINT)pDesc->Format : 0xffffffffu, pDesc ? (UINT)pDesc->ViewDimension : 0xffffffffu, DestDescriptor.ptr);
    D3D12_SHADER_RESOURCE_VIEW_DESC local;
    const D3D12_SHADER_RESOURCE_VIEW_DESC* use = pDesc;
    const uint64_t skew = pResource ? sk_wrap_of(pResource)->arena_skew : 0;
    if (pDesc && skew && pDesc->ViewDimension != D3D12_SRV_DIMENSION_BUFFER)
        SK_LOG_ONCE("CreateShaderResourceView: a texture-dimension view at an offset inside the block keeps the block base, as main did");
    if (pDesc && skew && pDesc->ViewDimension == D3D12_SRV_DIMENSION_BUFFER)
    {
        local = *pDesc;
        const UINT stride = local.Buffer.StructureByteStride;
        const bool byte_offsets = stride == 0 && local.Format == DXGI_FORMAT_UNKNOWN;
        const bool raw = stride == 0 && local.Format == DXGI_FORMAT_R32_TYPELESS && (local.Buffer.Flags & D3D12_BUFFER_SRV_FLAG_RAW) != 0;
        const UINT element = stride ? stride : (raw ? 4 : sk_format_element_bytes(static_cast<uint32_t>(local.Format)));
        if (!byte_offsets && (element == 0 || skew % element))
        {
            sk_xbox_log("CreateShaderResourceView: a buffer view on a skewed placement cannot carry that offset, the view is not written");
            return;
        }
        local.Buffer.FirstElement += byte_offsets ? skew : skew / element;
        use = &local;
    }
    sk_api->device_create_shader_resource_view(sk_pc_of(pDevice), pResource ? sk_pc_of(pResource) : nullptr, use, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreateUnorderedAccessView(ID3D12Device* pDevice, ID3D12Resource* pResource, ID3D12Resource* pCounterResource, const D3D12_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_log_view_slot("CreateUnorderedAccessView", __builtin_return_address(0), pResource, pDesc ? (UINT)pDesc->Format : 0xffffffffu, pDesc ? (UINT)pDesc->ViewDimension : 0xffffffffu, DestDescriptor.ptr);
    D3D12_UNORDERED_ACCESS_VIEW_DESC local;
    const D3D12_UNORDERED_ACCESS_VIEW_DESC* use = pDesc;
    const uint64_t skew = pResource ? sk_wrap_of(pResource)->arena_skew : 0;
    const uint64_t counter_skew = pCounterResource ? sk_wrap_of(pCounterResource)->arena_skew : 0;
    if (pDesc && (skew || counter_skew) && pDesc->ViewDimension != D3D12_UAV_DIMENSION_BUFFER)
        SK_LOG_ONCE("CreateUnorderedAccessView: a texture-dimension view at an offset inside the block keeps the block base, as main did");
    if (pDesc && (skew || counter_skew) && pDesc->ViewDimension == D3D12_UAV_DIMENSION_BUFFER)
    {
        local = *pDesc;
        if (skew)
        {
            const UINT stride = local.Buffer.StructureByteStride;
            const bool byte_offsets = stride == 0 && local.Format == DXGI_FORMAT_UNKNOWN;
            const bool raw = stride == 0 && local.Format == DXGI_FORMAT_R32_TYPELESS && (local.Buffer.Flags & D3D12_BUFFER_UAV_FLAG_RAW) != 0;
            const UINT element = stride ? stride : (raw ? 4 : sk_format_element_bytes(static_cast<uint32_t>(local.Format)));
            if (!byte_offsets && (element == 0 || skew % element))
            {
                sk_xbox_log("CreateUnorderedAccessView: a buffer view on a skewed placement cannot carry that offset, the view is not written");
                return;
            }
            local.Buffer.FirstElement += byte_offsets ? skew : skew / element;
        }
        if (counter_skew)
            local.Buffer.CounterOffsetInBytes += counter_skew;
        use = &local;
    }
    sk_api->device_create_unordered_access_view(sk_pc_of(pDevice), pResource ? sk_pc_of(pResource) : nullptr, pCounterResource ? sk_pc_of(pCounterResource) : nullptr, use, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreateDepthStencilView(ID3D12Device* pDevice, ID3D12Resource* pResource, const D3D12_DEPTH_STENCIL_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_log_view_slot("CreateDepthStencilView", __builtin_return_address(0), pResource, pDesc ? (UINT)pDesc->Format : 0xffffffffu, pDesc ? (UINT)pDesc->ViewDimension : 0xffffffffu, DestDescriptor.ptr);
    sk_api->device_create_depth_stencil_view(sk_pc_of(pDevice), pResource ? sk_pc_of(pResource) : nullptr, pDesc, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

static_assert(offsetof(D3D12XBOX_SAMPLER_DESC, FilterMag) == 4 && offsetof(D3D12XBOX_SAMPLER_DESC, FilterMin) == 8 && offsetof(D3D12XBOX_SAMPLER_DESC, FilterMip) == 12
    && offsetof(D3D12XBOX_SAMPLER_DESC, FilterZ) == 16 && offsetof(D3D12XBOX_SAMPLER_DESC, FilterMode) == 20 && offsetof(D3D12XBOX_SAMPLER_DESC, AddressU) == 24
    && offsetof(D3D12XBOX_SAMPLER_DESC, AddressV) == 28 && offsetof(D3D12XBOX_SAMPLER_DESC, AddressW) == 32 && offsetof(D3D12XBOX_SAMPLER_DESC, MinLOD) == 36
    && offsetof(D3D12XBOX_SAMPLER_DESC, MaxLOD) == 40 && offsetof(D3D12XBOX_SAMPLER_DESC, MipLODBias) == 44 && offsetof(D3D12XBOX_SAMPLER_DESC, MaxAnisotropy) == 52
    && offsetof(D3D12XBOX_SAMPLER_DESC, ComparisonFunc) == 64 && offsetof(D3D12XBOX_SAMPLER_DESC, BorderColor) == 68 && sizeof(D3D12XBOX_SAMPLER_DESC) == 108
    && sizeof(D3D12_SAMPLER_DESC) == 52, "sampler desc layouts");
static_assert(D3D12XBOX_TEXTURE_FILTER_MODE_LERP == 0 && D3D12XBOX_TEXTURE_FILTER_MODE_MIN == 1 && D3D12XBOX_TEXTURE_FILTER_MODE_MAX == 2
    && D3D12XBOX_TEXTURE_XY_FILTER_POINT == 0 && D3D12XBOX_TEXTURE_XY_FILTER_BILINEAR == 1 && D3D12XBOX_TEXTURE_XY_FILTER_ANISO_POINT == 2
    && D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR == 3 && D3D12XBOX_TEXTURE_MIP_FILTER_NONE == 0 && D3D12XBOX_TEXTURE_MIP_FILTER_POINT == 1
    && D3D12XBOX_TEXTURE_MIP_FILTER_LINEAR == 2 && D3D12_FILTER_TYPE_POINT == 0 && D3D12_FILTER_TYPE_LINEAR == 1
    && D3D12_FILTER_REDUCTION_TYPE_STANDARD == 0 && D3D12_FILTER_REDUCTION_TYPE_MINIMUM == 2 && D3D12_FILTER_REDUCTION_TYPE_MAXIMUM == 3
    && D3D12_MIN_FILTER_SHIFT == 4 && D3D12_MAG_FILTER_SHIFT == 2 && D3D12_MIP_FILTER_SHIFT == 0 && D3D12_ANISOTROPIC_FILTERING_BIT == 0x40
    && D3D12_FILTER_REDUCTION_TYPE_SHIFT == 7, "sampler filter encodings");

static D3D12_FILTER sk_pc_sampler_filter(const D3D12XBOX_SAMPLER_DESC* xs)
{
    const bool anisotropic = xs->FilterMag == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_POINT || xs->FilterMag == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR
        || xs->FilterMin == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_POINT || xs->FilterMin == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR;
    const D3D12_FILTER_TYPE mag = (xs->FilterMag == D3D12XBOX_TEXTURE_XY_FILTER_BILINEAR || xs->FilterMag == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR)
        ? D3D12_FILTER_TYPE_LINEAR : D3D12_FILTER_TYPE_POINT;
    const D3D12_FILTER_TYPE min = (xs->FilterMin == D3D12XBOX_TEXTURE_XY_FILTER_BILINEAR || xs->FilterMin == D3D12XBOX_TEXTURE_XY_FILTER_ANISO_BILINEAR)
        ? D3D12_FILTER_TYPE_LINEAR : D3D12_FILTER_TYPE_POINT;
    const D3D12_FILTER_TYPE mip = xs->FilterMip == D3D12XBOX_TEXTURE_MIP_FILTER_LINEAR ? D3D12_FILTER_TYPE_LINEAR : D3D12_FILTER_TYPE_POINT;
    D3D12_FILTER_REDUCTION_TYPE reduction = D3D12_FILTER_REDUCTION_TYPE_STANDARD;
    if (xs->FilterMode == D3D12XBOX_TEXTURE_FILTER_MODE_MIN)
        reduction = D3D12_FILTER_REDUCTION_TYPE_MINIMUM;
    else if (xs->FilterMode == D3D12XBOX_TEXTURE_FILTER_MODE_MAX)
        reduction = D3D12_FILTER_REDUCTION_TYPE_MAXIMUM;
    const UINT bits = anisotropic ? D3D12_ANISOTROPIC_FILTERING_BIT : 0;
    return static_cast<D3D12_FILTER>(bits | ((min & D3D12_FILTER_TYPE_MASK) << D3D12_MIN_FILTER_SHIFT) | ((mag & D3D12_FILTER_TYPE_MASK) << D3D12_MAG_FILTER_SHIFT)
        | ((mip & D3D12_FILTER_TYPE_MASK) << D3D12_MIP_FILTER_SHIFT) | ((reduction & D3D12_FILTER_REDUCTION_TYPE_MASK) << D3D12_FILTER_REDUCTION_TYPE_SHIFT));
}

void D3DAPI sk_device_CreateSamplerX(ID3D12Device* pDevice, const D3D12XBOX_SAMPLER_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    if (!pDesc)
        return;
    D3D12_SAMPLER_DESC pc;
    memset(&pc, 0, sizeof(pc));
    pc.Filter = sk_pc_sampler_filter(pDesc);
    pc.AddressU = pDesc->AddressU;
    pc.AddressV = pDesc->AddressV;
    pc.AddressW = pDesc->AddressW;
    pc.MipLODBias = pDesc->MipLODBias;
    pc.MaxAnisotropy = pDesc->MaxAnisotropy;
    pc.ComparisonFunc = pDesc->ComparisonFunc;
    memcpy(pc.BorderColor, pDesc->BorderColor, sizeof(pc.BorderColor));
    pc.MinLOD = pDesc->MinLOD;
    pc.MaxLOD = pDesc->MaxLOD;
    sk_api->device_create_sampler(sk_pc_of(pDevice), &pc, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreateSampler(ID3D12Device* pDevice, const D3D12_SAMPLER_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_api->device_create_sampler(sk_pc_of(pDevice), pDesc, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CopyDescriptors(ID3D12Device* pDevice, UINT NumDestDescriptorRanges, const D3D12_CPU_DESCRIPTOR_HANDLE* pDestDescriptorRangeStarts, const UINT* pDestDescriptorRangeSizes,
    UINT NumSrcDescriptorRanges, const D3D12_CPU_DESCRIPTOR_HANDLE* pSrcDescriptorRangeStarts, const UINT* pSrcDescriptorRangeSizes, D3D12_DESCRIPTOR_HEAP_TYPE DescriptorHeapsType)
{
    if (!NumDestDescriptorRanges || !NumSrcDescriptorRanges)
        return;
    if (!pDestDescriptorRangeStarts || !pSrcDescriptorRangeStarts)
        return;
    sk_cpu_descriptor_handle dest_ranges[64];
    sk_cpu_descriptor_handle src_ranges[64];
    for (UINT pass = 0; pass < 2; ++pass)
    {
        const UINT count = pass == 0 ? NumDestDescriptorRanges : NumSrcDescriptorRanges;
        const D3D12_CPU_DESCRIPTOR_HANDLE* src = pass == 0 ? pDestDescriptorRangeStarts : pSrcDescriptorRangeStarts;
        sk_cpu_descriptor_handle* dst = pass == 0 ? dest_ranges : src_ranges;
        for (UINT i = 0; i < count && i < 64; ++i)
            dst[i] = sk_translate_cpu_handle(sk_cpu_descriptor_handle{ src[i].ptr });
    }
    const UINT increment = sk_device_GetDescriptorHandleIncrementSize(pDevice, DescriptorHeapsType);
    for (UINT i = 0; i < NumDestDescriptorRanges; ++i)
        sk_arena_map_report_unfilled_copy(pDestDescriptorRangeStarts[i].ptr, pDestDescriptorRangeSizes ? pDestDescriptorRangeSizes[i] : 1, increment, "CopyDescriptors");
    sk_api->device_copy_descriptors(sk_pc_of(pDevice), NumDestDescriptorRanges, dest_ranges, pDestDescriptorRangeSizes,
        NumSrcDescriptorRanges, src_ranges, pSrcDescriptorRangeSizes, (UINT)DescriptorHeapsType);
}

static HRESULT sk_check_resource_desc_for_copy(const D3D12_RESOURCE_DESC* pDesc)
{
    if (!pDesc)
        return E_INVALIDARG;
    if (pDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER && pDesc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D)
    {
        SK_LOG_ONCE("CreateCommitted/Placed/ReservedResource: only BUFFER and TEXTURE2D are wired");
        return E_NOTIMPL;
    }
    if (pDesc->SampleDesc.Count > 1)
    {
        SK_LOG_ONCE("CreateCommitted/Placed/ReservedResource: MSAA resource passed through to the PC device, the device decides");
    }
    return S_OK;
}

HRESULT D3DAPI sk_device_CreateHeap(ID3D12Device* pDevice, const D3D12_HEAP_DESC* pDesc, REFIID riid, void** ppvHeap)
{
    if (!ppvHeap)
        return E_POINTER;
    (*ppvHeap) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_d3d12heap(riid))
        return E_NOINTERFACE;
    if ((pDesc->Flags & D3D12XBOX_HEAP_FLAG_ALLOW_INDIRECT_BUFFERS) != 0 || (pDesc->Flags & D3D12_HEAP_FLAG_ALLOW_SHADER_ATOMICS) != 0)
    {
        SK_LOG_ONCE("CreateHeap: Xbox-only heap flags (ALLOW_INDIRECT_BUFFERS / ALLOW_SHADER_ATOMICS) are not representable on PC");
        return E_NOTIMPL;
    }
    D3D12_HEAP_DESC pc = *pDesc;
    pc.Flags &= ~(D3D12XBOX_HEAP_FLAG_ALLOW_INDIRECT_BUFFERS | D3D12_HEAP_FLAG_ALLOW_SHADER_ATOMICS);
    sk_pc_object* heap = nullptr;
    HRESULT hr = sk_api->device_create_heap(sk_pc_of(pDevice), &pc, &heap);
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_HEAP, sizeof(ID3D12Heap), &sk_d3d12_heap_table, heap, ppvHeap);
}

HRESULT D3DAPI sk_device_CreatePlacedResource(ID3D12Device* pDevice, ID3D12Heap* pHeap, UINT64 HeapOffset, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!pHeap || sk_wrap_of(pHeap)->kind != SK_KIND_HEAP)
        return E_INVALIDARG;
    if (!sk_iid_is_resource(riid))
        return E_NOINTERFACE;
    HRESULT hr = sk_check_resource_desc_for_copy(pDesc);
    if (FAILED(hr))
        return hr;
    sk_pc_object* resource = nullptr;
    bool placed_on_heap = true;
    hr = sk_api->device_create_placed_resource(sk_pc_of(pDevice), sk_pc_of(pHeap), HeapOffset, pDesc, (UINT)pDesc->Flags, (UINT)InitialState, 0, pOptimizedClearValue, &resource);
    if (FAILED(hr) && pDesc->SampleDesc.Count > 1)
    {
        char msaa_line[224];
        int msaa_n = _snprintf_s(msaa_line, sizeof(msaa_line), _TRUNCATE, "CreatePlacedResource: the heap refused hr=0x%08lx (samples=%u), the MSAA resource goes to a device heap",
            (unsigned long)hr, (unsigned)pDesc->SampleDesc.Count);
        if (msaa_n > 0)
            sk_xbox_log(msaa_line);
        D3D12_HEAP_PROPERTIES msaa_props;
        memset(&msaa_props, 0, sizeof(msaa_props));
        msaa_props.Type = D3D12_HEAP_TYPE_DEFAULT;
        placed_on_heap = false;
        hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), &msaa_props, pDesc, (UINT)pDesc->Flags, (UINT)InitialState, pOptimizedClearValue, &resource);
    }
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
    if (SUCCEEDED(hr))
    {
        sk_wrap* w = sk_wrap_of(*ppvResource);
        if (placed_on_heap)
        {
            w->heap = pHeap;
            InterlockedIncrement(&sk_wrap_of(pHeap)->refs);
        }
        w->xs_flags = (UINT)pDesc->Flags;
    }
    return hr;
}

HRESULT D3DAPI sk_device_CreateReservedResource(ID3D12Device* pDevice, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!sk_iid_is_resource(riid))
        return E_NOINTERFACE;
    HRESULT hr = sk_check_resource_desc_for_copy(pDesc);
    if (FAILED(hr))
        return hr;
    sk_pc_object* resource = nullptr;
    hr = sk_api->device_create_reserved_resource(sk_pc_of(pDevice), pDesc, (UINT)pDesc->Flags, (UINT)InitialState, pOptimizedClearValue, &resource);
    if (SUCCEEDED(hr))
        sk_wrap_of(*ppvResource)->xs_flags = (UINT)pDesc->Flags;
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
}

HRESULT D3DAPI sk_device_CreateFence(ID3D12Device* pDevice, UINT64 InitialValue, D3D12_FENCE_FLAGS Flags, REFIID riid, void** ppFence)
{
    if (!ppFence)
        return E_POINTER;
    (*ppFence) = nullptr;
    if (!sk_iid_is_fence(riid))
        return E_NOINTERFACE;
    if ((Flags & D3D12XBOX_FENCE_FLAG_DSTORAGE_DEBUG_USE_AFTER_FREE) != 0)
    {
        SK_LOG_ONCE("CreateFence: D3D12XBOX_FENCE_FLAG_DSTORAGE_DEBUG_USE_AFTER_FREE is a console debug flag, E_INVALIDARG");
        return E_INVALIDARG;
    }
    sk_pc_object* fence = nullptr;
    HRESULT hr = sk_api->device_create_fence(sk_pc_of(pDevice), InitialValue, (UINT)Flags, &fence);
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_FENCE, sizeof(ID3D12Fence1) + sizeof(uint64_t), &sk_fence1_table, fence, ppFence);
    if (FAILED(hr))
        return hr;
    ID3D12Fence* created = static_cast<ID3D12Fence*>(*ppFence);
    sk_wrap_of(created)->xs_flags = static_cast<uint32_t>(Flags);
    (*sk_fence_cell(created)) = InitialValue;
    return S_OK;
}

HRESULT D3DAPI sk_device_CreateQueryHeap(ID3D12Device* pDevice, const D3D12_QUERY_HEAP_DESC* pDesc, REFIID riid, void** ppvHeap)
{
    if (!ppvHeap)
        return E_POINTER;
    (*ppvHeap) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_queryheap(riid))
        return E_NOINTERFACE;
    sk_pc_object* heap = nullptr;
    HRESULT hr = sk_api->device_create_query_heap(sk_pc_of(pDevice), pDesc, &heap);
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_QUERY_HEAP, sizeof(ID3D12QueryHeap), &sk_queryheap_table, heap, ppvHeap);
}

static bool sk_indirect_args_pc_representable(const D3D12_COMMAND_SIGNATURE_DESC* pDesc)
{
    if (!pDesc->pArgumentDescs && pDesc->NumArgumentDescs)
        return false;
    for (UINT i = 0; i < pDesc->NumArgumentDescs; ++i)
    {
        switch (pDesc->pArgumentDescs[i].Type)
        {
        case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED:
        case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH:
        case D3D12_INDIRECT_ARGUMENT_TYPE_VERTEX_BUFFER_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_INDEX_BUFFER_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT:
        case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT_BUFFER_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_SHADER_RESOURCE_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_UNORDERED_ACCESS_VIEW:
        case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_RAYS:
        case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH:
        case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCHX:
        case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCH_L2:
            break;
        default:
            return false;
        }
    }
    return true;
}

static_assert(sizeof(D3D12_COMMAND_SIGNATURE_DESC) == 24 && sizeof(D3D12_INDIRECT_ARGUMENT_DESC) == 16, "the GDKX command signature desc is passed through byte-for-byte; DISPATCHX/DISPATCH_L2 only rename the Type");
static_assert(offsetof(D3D12_INDIRECT_ARGUMENT_DESC, Type) == 0, "the argument Type leads the desc in both ABIs");

static const char* sk_indirect_arg_type_name(UINT type)
{
    switch (type)
    {
    case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW: return "DRAW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED: return "DRAW_INDEXED";
    case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH: return "DISPATCH";
    case D3D12_INDIRECT_ARGUMENT_TYPE_VERTEX_BUFFER_VIEW: return "VERTEX_BUFFER_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_INDEX_BUFFER_VIEW: return "INDEX_BUFFER_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT: return "CONSTANT";
    case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT_BUFFER_VIEW: return "CONSTANT_BUFFER_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_SHADER_RESOURCE_VIEW: return "SHADER_RESOURCE_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_UNORDERED_ACCESS_VIEW: return "UNORDERED_ACCESS_VIEW";
    case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_RAYS: return "DISPATCH_RAYS";
    case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH: return "DISPATCH_MESH";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_PADDING: return "XBOX_PADDING";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_PRIMITIVE_TOPOLOGY: return "XBOX_PRIMITIVE_TOPOLOGY";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DESCRIPTOR_TABLE: return "XBOX_DESCRIPTOR_TABLE";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_PIPELINE_STATE: return "XBOX_PIPELINE_STATE";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCHX: return "XBOX_DISPATCHX";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCH_L2: return "XBOX_DISPATCH_L2";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DPBB_BREAK_BATCH: return "XBOX_DPBB_BREAK_BATCH";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH_X: return "XBOX_DISPATCH_MESH_X";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_FLUSH_PIPELINEX: return "XBOX_FLUSH_PIPELINEX";
    case D3D12XBOX_INDIRECT_ARGUMENT_TYPE_COMPUTE_SHADER_LAUNCH_PARAMETERSX: return "XBOX_COMPUTE_SHADER_LAUNCH_PARAMETERSX";
    default: return "UNKNOWN";
    }
}

static void sk_log_command_signature(const D3D12_COMMAND_SIGNATURE_DESC* pDesc, bool representable, void* return_address)
{
    char line[400];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreateCommandSignature: byte_stride=%u num_args=%u node=%u representable=%d args=", pDesc->ByteStride, pDesc->NumArgumentDescs,
        pDesc->NodeMask, representable ? 1 : 0);
    int len = n > 0 ? n : 0;
    for (UINT i = 0; i < pDesc->NumArgumentDescs && len < 300; ++i)
    {
        const D3D12_INDIRECT_ARGUMENT_DESC& a = pDesc->pArgumentDescs[i];
        int m = _snprintf_s(line + len, sizeof(line) - len, _TRUNCATE, "%s%s(%u)", i ? "," : "", sk_indirect_arg_type_name(a.Type), (unsigned)a.Type);
        if (m <= 0)
            break;
        len += m;
    }
    _snprintf_s(line + len, sizeof(line) - len, _TRUNCATE, " [caller rva 0x%llx]", (unsigned long long)sk_caller_rva(return_address));
    sk_xbox_log(line);
}

HRESULT D3DAPI sk_device_CreateCommandSignature(ID3D12Device* pDevice, const D3D12_COMMAND_SIGNATURE_DESC* pDesc, ID3D12RootSignature* pRootSignature, REFIID riid, void** ppvCommandSignature)
{
    if (!ppvCommandSignature)
        return E_POINTER;
    (*ppvCommandSignature) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    if (!sk_iid_is_cmdsig(riid))
        return E_NOINTERFACE;
    if (pRootSignature && sk_wrap_of(pRootSignature)->kind != SK_KIND_ROOT_SIGNATURE)
        return E_INVALIDARG;
    const bool representable = sk_indirect_args_pc_representable(pDesc);
    sk_log_command_signature(pDesc, representable, __builtin_return_address(0));
    if (!representable)
        return E_NOTIMPL;
    D3D12_INDIRECT_ARGUMENT_DESC pc_args[32];
    D3D12_COMMAND_SIGNATURE_DESC pc = *pDesc;
    pc.NodeMask = 0;
    if (pDesc->NumArgumentDescs <= 32)
    {
        for (UINT i = 0; i < pDesc->NumArgumentDescs; ++i)
        {
            pc_args[i] = pDesc->pArgumentDescs[i];
            if (pc_args[i].Type == D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCHX || pc_args[i].Type == D3D12XBOX_INDIRECT_ARGUMENT_TYPE_DISPATCH_L2)
            {
                memset(&pc_args[i], 0, sizeof(pc_args[i]));
                pc_args[i].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;
            }
        }
        pc.pArgumentDescs = pc_args;
    }
    sk_pc_object* sig = nullptr;
    HRESULT hr = sk_api->device_create_command_signature(sk_pc_of(pDevice), &pc, pRootSignature ? sk_pc_of(pRootSignature) : nullptr, &sig);
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice, SK_KIND_COMMAND_SIGNATURE, sizeof(ID3D12CommandSignature), &sk_cmdsig_table, sig, ppvCommandSignature);
}

void D3DAPI sk_device_GetCopyableFootprints(ID3D12Device* pDevice, const D3D12_RESOURCE_DESC* pResourceDesc, UINT FirstSubresource, UINT NumSubresources, UINT64 BaseOffset, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* pLayouts, UINT* pNumRows, UINT64* pRowSizeInBytes, UINT64* pTotalBytes)
{
    if (!pResourceDesc)
        return;
    sk_api->device_get_copyable_footprints(sk_pc_of(pDevice), pResourceDesc, FirstSubresource, NumSubresources, BaseOffset, pLayouts, pNumRows, pRowSizeInBytes, pTotalBytes);
}

LUID D3DAPI sk_device_GetAdapterLuid(ID3D12Device* pDevice)
{
    LUID l;
    memset(&l, 0, sizeof(l));
    sk_api->device_get_adapter_luid(sk_pc_of(pDevice), reinterpret_cast<uint8_t*>(&l));
    return l;
}

HRESULT D3DAPI sk_device_CreateGraphicsPipelineState(ID3D12Device* pDevice, const D3D12_GRAPHICS_PIPELINE_STATE_DESC* pDesc, REFIID riid, void** ppPipelineState)
{
    if (!ppPipelineState)
        return E_POINTER;
    (*ppPipelineState) = nullptr;
    if (!sk_iid_is_pso(riid))
        return E_NOINTERFACE;
    SK_LOG_ONCE("CreateGraphicsPipelineState: shader bytecode is RDNA2 machine code, no PC equivalent until M3 provides DXIL, E_NOTIMPL");
    return E_NOTIMPL;
}

HRESULT D3DAPI sk_device_CreateComputePipelineState(ID3D12Device* pDevice, const D3D12_COMPUTE_PIPELINE_STATE_DESC* pDesc, REFIID riid, void** ppPipelineState)
{
    if (!ppPipelineState)
        return E_POINTER;
    (*ppPipelineState) = nullptr;
    if (!sk_iid_is_pso(riid))
        return E_NOINTERFACE;
    SK_LOG_ONCE("CreateComputePipelineState: shader bytecode is RDNA2 machine code, no PC equivalent until M3 provides DXIL, E_NOTIMPL");
    return E_NOTIMPL;
}

#define SKS_PSO_SEEN_MAX 48
static volatile LONG64 sk_pso_calls;
static volatile LONG64 sk_pso_ticks;
static volatile LONG sk_pso_reported;
static LARGE_INTEGER sk_pso_freq;

struct sk_mirror_stats
{
    uint64_t CopyBytes;
    uint64_t FillBytes;
    uint64_t WriteBackBytes;
    uint64_t StoreBytes;
    uint64_t Aliases;
    uint64_t AliasPages;
    uint64_t AliasFaults;
    uint64_t Syncs;
    uint64_t FlushCalls;
    uint64_t FlushPages;
};

typedef BOOL(WINAPI* sk_pfn_mirror_stats)(sk_mirror_stats*);

static void sk_mirror_read(sk_mirror_stats* out)
{
    static sk_pfn_mirror_stats fn;
    static bool resolved;
    memset(out, 0, sizeof(*out));
    if (!resolved)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn_mirror_stats>(GetProcAddress(xmem, "xmem_kit_mirror_stats"));
        resolved = true;
    }
    if (fn)
        fn(out);
}

static volatile LONG64 sk_ms_frames;
static volatile LONG64 sk_ms_ext_calls;
static volatile LONG64 sk_ms_ext_bind_bytes;
static volatile LONG64 sk_ms_ext_copy_bytes;
static volatile LONG64 sk_ms_ext_placed_bytes;
static volatile LONG64 sk_ms_ext_cpu_ticks;
static volatile LONG64 sk_ms_ext_gpu_ticks;
static volatile LONG64 sk_ms_ext_verify_ticks;
static LONG sk_ms_emitting;
static int sk_ms_state = -1;
static LONG64 sk_ms_interval_ms = 1000;
static LARGE_INTEGER sk_ms_freq;
static LARGE_INTEGER sk_ms_window;
static uint64_t sk_ms_last_frames;
static uint64_t sk_ms_last_ext_calls;
static uint64_t sk_ms_last_ext_bind;
static uint64_t sk_ms_last_ext_copy;
static uint64_t sk_ms_last_ext_placed;
static uint64_t sk_ms_last_ext_cpu;
static uint64_t sk_ms_last_ext_gpu;
static uint64_t sk_ms_last_ext_verify;
static uint64_t sk_ms_last_pso_calls;
static uint64_t sk_ms_last_pso_ticks;
static uint64_t sk_ms_last_fill;
static uint64_t sk_ms_last_write_back;
static uint64_t sk_ms_last_store;
static uint64_t sk_ms_last_copy;
static uint64_t sk_ms_last_aliases;
static uint64_t sk_ms_last_alias_faults;
static uint64_t sk_ms_last_syncs;
static uint64_t sk_ms_last_flush_calls;
static uint64_t sk_ms_last_flush_pages;

static bool sk_memstats_on(void)
{
    if (sk_ms_state < 0)
    {
        char text[24];
        const DWORD on_len = GetEnvironmentVariableA("SK_MEMSTATS", text, sizeof(text));
        sk_ms_state = (on_len > 0 && !(on_len == 1 && text[0] == '0')) ? 1 : 0;
        const DWORD iv_len = GetEnvironmentVariableA("SK_MEMSTATS_INTERVAL_MS", text, sizeof(text));
        if (iv_len > 0 && iv_len < sizeof(text))
        {
            LONG64 value = 0;
            DWORD k = 0;
            for (; k < iv_len && text[k] >= '0' && text[k] <= '9'; ++k)
                value = value * 10 + (text[k] - '0');
            if (k == iv_len && value >= 100 && value <= 600000)
                sk_ms_interval_ms = value;
        }
        QueryPerformanceFrequency(&sk_ms_freq);
    }
    return sk_ms_state != 0;
}

static double sk_ms_ms(uint64_t ticks)
{
    return sk_ms_freq.QuadPart ? (double)ticks * 1000.0 / (double)sk_ms_freq.QuadPart : 0.0;
}

static void sk_memstats_bind(uint64_t bind_bytes, uint64_t copy_bytes, uint64_t cpu_ticks, uint64_t gpu_ticks, uint64_t verify_ticks, uint64_t placed_bytes)
{
    if (!sk_memstats_on())
        return;
    InterlockedIncrement64(&sk_ms_ext_calls);
    InterlockedExchangeAdd64(&sk_ms_ext_bind_bytes, (LONG64)bind_bytes);
    InterlockedExchangeAdd64(&sk_ms_ext_copy_bytes, (LONG64)copy_bytes);
    InterlockedExchangeAdd64(&sk_ms_ext_placed_bytes, (LONG64)placed_bytes);
    InterlockedExchangeAdd64(&sk_ms_ext_cpu_ticks, (LONG64)cpu_ticks);
    InterlockedExchangeAdd64(&sk_ms_ext_gpu_ticks, (LONG64)gpu_ticks);
    InterlockedExchangeAdd64(&sk_ms_ext_verify_ticks, (LONG64)verify_ticks);
}

static void sk_memstats_emit_line(const char* text)
{
    char wrapped[1200];
    const int n = _snprintf_s(wrapped, sizeof(wrapped), _TRUNCATE, "scarlett-kit d3d12_xs: %s\n", text);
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

static void sk_memstats_maybe_emit(void)
{
    if (!sk_memstats_on())
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (sk_ms_window.QuadPart == 0)
    {
        sk_ms_window = now;
        return;
    }
    if (sk_ms_ms((uint64_t)(now.QuadPart - sk_ms_window.QuadPart)) < (double)sk_ms_interval_ms)
        return;
    if (InterlockedCompareExchange(&sk_ms_emitting, 1, 0) != 0)
        return;
    QueryPerformanceCounter(&now);
    const uint64_t elapsed_ticks = (uint64_t)(now.QuadPart - sk_ms_window.QuadPart);
    if (sk_ms_ms(elapsed_ticks) < (double)sk_ms_interval_ms)
    {
        InterlockedExchange(&sk_ms_emitting, 0);
        return;
    }
    sk_mirror_stats mirror;
    sk_mirror_read(&mirror);
    const uint64_t frames = (uint64_t)InterlockedCompareExchange64(&sk_ms_frames, 0, 0);
    const uint64_t ext_calls = (uint64_t)InterlockedCompareExchange64(&sk_ms_ext_calls, 0, 0);
    const uint64_t ext_bind = (uint64_t)InterlockedCompareExchange64(&sk_ms_ext_bind_bytes, 0, 0);
    const uint64_t ext_copy = (uint64_t)InterlockedCompareExchange64(&sk_ms_ext_copy_bytes, 0, 0);
    const uint64_t ext_placed = (uint64_t)InterlockedCompareExchange64(&sk_ms_ext_placed_bytes, 0, 0);
    const uint64_t ext_cpu = (uint64_t)InterlockedCompareExchange64(&sk_ms_ext_cpu_ticks, 0, 0);
    const uint64_t ext_gpu = (uint64_t)InterlockedCompareExchange64(&sk_ms_ext_gpu_ticks, 0, 0);
    const uint64_t ext_verify = (uint64_t)InterlockedCompareExchange64(&sk_ms_ext_verify_ticks, 0, 0);
    const uint64_t pso_calls = (uint64_t)InterlockedCompareExchange64(&sk_pso_calls, 0, 0);
    const uint64_t pso_ticks = (uint64_t)InterlockedCompareExchange64(&sk_pso_ticks, 0, 0);
    const uint64_t d_frames = frames - sk_ms_last_frames;
    const uint64_t d_ext_calls = ext_calls - sk_ms_last_ext_calls;
    const uint64_t d_ext_bind = ext_bind - sk_ms_last_ext_bind;
    const uint64_t d_ext_copy = ext_copy - sk_ms_last_ext_copy;
    const uint64_t d_ext_placed = ext_placed - sk_ms_last_ext_placed;
    const uint64_t d_ext_cpu = ext_cpu - sk_ms_last_ext_cpu;
    const uint64_t d_ext_gpu = ext_gpu - sk_ms_last_ext_gpu;
    const uint64_t d_ext_verify = ext_verify - sk_ms_last_ext_verify;
    const uint64_t d_pso_calls = pso_calls - sk_ms_last_pso_calls;
    const uint64_t d_pso_ticks = pso_ticks - sk_ms_last_pso_ticks;
    const uint64_t d_fill = mirror.FillBytes - sk_ms_last_fill;
    const uint64_t d_write_back = mirror.WriteBackBytes - sk_ms_last_write_back;
    const uint64_t d_store = mirror.StoreBytes - sk_ms_last_store;
    const uint64_t d_copy = mirror.CopyBytes - sk_ms_last_copy;
    const uint64_t d_aliases = mirror.Aliases - sk_ms_last_aliases;
    const uint64_t d_alias_faults = mirror.AliasFaults - sk_ms_last_alias_faults;
    const uint64_t d_syncs = mirror.Syncs - sk_ms_last_syncs;
    const uint64_t d_flush_calls = mirror.FlushCalls - sk_ms_last_flush_calls;
    const uint64_t d_flush_pages = mirror.FlushPages - sk_ms_last_flush_pages;
    const uint64_t copied = d_copy + d_ext_copy;
    const double elapsed = sk_ms_ms(elapsed_ticks);
    const double pso_ms = sk_ms_ms(d_pso_ticks);
    char line[1024];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "memstats interval_ms=%.1f frames=%llu fps=%.2f copied_bytes=%llu copied_per_frame=%llu "
        "ext_calls=%llu ext_bind_bytes=%llu ext_copy_bytes=%llu ext_placed_bytes=%llu ext_copy_cpu_ms=%.3f ext_copy_gpu_ms=%.3f ext_verify_ms=%.3f "
        "pso_calls=%llu pso_ms=%.3f pso_us_per_call=%.2f "
        "xmem_fill_bytes=%llu xmem_writeback_bytes=%llu xmem_store_bytes=%llu xmem_copy_bytes=%llu xmem_aliases=%llu xmem_alias_pages=%llu xmem_alias_faults=%llu xmem_syncs=%llu xmem_flush_calls=%llu xmem_flush_pages=%llu",
        elapsed, (unsigned long long)d_frames, elapsed > 0.0 ? (double)d_frames * 1000.0 / elapsed : 0.0,
        (unsigned long long)copied, (unsigned long long)(d_frames ? copied / d_frames : 0),
        (unsigned long long)d_ext_calls, (unsigned long long)d_ext_bind, (unsigned long long)d_ext_copy, (unsigned long long)d_ext_placed,
        sk_ms_ms(d_ext_cpu), sk_ms_ms(d_ext_gpu), sk_ms_ms(d_ext_verify),
        (unsigned long long)d_pso_calls, pso_ms, d_pso_calls ? pso_ms * 1000.0 / (double)d_pso_calls : 0.0,
        (unsigned long long)d_fill, (unsigned long long)d_write_back, (unsigned long long)d_store, (unsigned long long)d_copy,
        (unsigned long long)d_aliases, (unsigned long long)mirror.AliasPages, (unsigned long long)d_alias_faults,
        (unsigned long long)d_syncs, (unsigned long long)d_flush_calls, (unsigned long long)d_flush_pages);
    if (n > 0)
        sk_memstats_emit_line(line);
    sk_ms_last_frames = frames;
    sk_ms_last_ext_calls = ext_calls;
    sk_ms_last_ext_bind = ext_bind;
    sk_ms_last_ext_copy = ext_copy;
    sk_ms_last_ext_placed = ext_placed;
    sk_ms_last_ext_cpu = ext_cpu;
    sk_ms_last_ext_gpu = ext_gpu;
    sk_ms_last_ext_verify = ext_verify;
    sk_ms_last_pso_calls = pso_calls;
    sk_ms_last_pso_ticks = pso_ticks;
    sk_ms_last_fill = mirror.FillBytes;
    sk_ms_last_write_back = mirror.WriteBackBytes;
    sk_ms_last_store = mirror.StoreBytes;
    sk_ms_last_copy = mirror.CopyBytes;
    sk_ms_last_aliases = mirror.Aliases;
    sk_ms_last_alias_faults = mirror.AliasFaults;
    sk_ms_last_syncs = mirror.Syncs;
    sk_ms_last_flush_calls = mirror.FlushCalls;
    sk_ms_last_flush_pages = mirror.FlushPages;
    sk_ms_window = now;
    InterlockedExchange(&sk_ms_emitting, 0);
}


static void sk_pso_account(uint64_t ticks)
{
    const LONG64 calls = InterlockedIncrement64(&sk_pso_calls);
    InterlockedExchangeAdd64(&sk_pso_ticks, (LONG64)ticks);
    if (calls % 10000 == 0)
    {
        if (sk_pso_freq.QuadPart == 0)
            QueryPerformanceFrequency(&sk_pso_freq);
        const LONG64 total = InterlockedCompareExchange64(&sk_pso_ticks, 0, 0);
        const LONG64 now = InterlockedCompareExchange64(&sk_pso_calls, 0, 0);
        const double ms = sk_pso_freq.QuadPart ? (double)total * 1000.0 / (double)sk_pso_freq.QuadPart : 0.0;
        char line[224];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: cost calls=%lld total_ms=%.1f per_call_us=%.2f", (long long)now, ms, now ? ms * 1000.0 / (double)now : 0.0);
        if (n > 0)
            sk_xbox_log(line);
        InterlockedExchange(&sk_pso_reported, 1);
    }
    sk_memstats_maybe_emit();
}

static volatile LONG sk_pso_created;
static volatile LONG sk_pso_blocked;
static volatile LONG sk_pso_create_failed;

HRESULT D3DAPI sk_device_CreatePipelineState(ID3D12Device2* pDevice2, const D3D12_PIPELINE_STATE_STREAM_DESC* pDesc, REFIID riid, void** ppPipelineState)
{
    if (!ppPipelineState)
        return E_POINTER;
    (*ppPipelineState) = nullptr;
    if (!pDesc || !pDesc->pPipelineStateSubobjectStream || pDesc->SizeInBytes < 8)
        return E_INVALIDARG;
    LARGE_INTEGER t0;
    QueryPerformanceCounter(&t0);
    const unsigned char* stream = static_cast<const unsigned char*>(pDesc->pPipelineStateSubobjectStream);
    const uint64_t* riid_words = reinterpret_cast<const uint64_t*>(&riid);
    char line[320];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "CreatePipelineState: size=0x%llx riid=%016llx-%016llx [caller rva 0x%llx]",
        (unsigned long long)pDesc->SizeInBytes, (unsigned long long)riid_words[0], (unsigned long long)riid_words[1],
        (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
    if (n > 0)
        sk_xbox_log(line);
    uint64_t raw[8] = {};
    const SIZE_T raw_count = pDesc->SizeInBytes < sizeof(raw) ? pDesc->SizeInBytes / 8 : 8;
    memcpy(raw, stream, raw_count * 8);
    n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "CreatePipelineState: stream words %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx",
        (unsigned long long)raw[0], (unsigned long long)raw[1], (unsigned long long)raw[2], (unsigned long long)raw[3],
        (unsigned long long)raw[4], (unsigned long long)raw[5], (unsigned long long)raw[6], (unsigned long long)raw[7]);
    if (n > 0)
        sk_xbox_log(line);
    sk_pso_subobject subobjects[32];
    size_t subobject_count = 0;
    sk_pso_stream_error error;
    const int walked = sk_pso_stream_walk(stream, pDesc->SizeInBytes, subobjects, 32, &subobject_count, &error);
    if (walked != SK_PSO_OK)
    {
        n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: walk error=%d at 0x%x type=%u payload=0x%x", error.code, error.offset, error.type, error.payload_bytes);
        if (n > 0)
            sk_xbox_log(line);
        return E_NOTIMPL;
    }
    const size_t logged = subobject_count < 32 ? subobject_count : 32;
    for (size_t i = 0; i < logged; i++)
    {
        const sk_pso_subobject& sub = subobjects[i];
        const unsigned char* payload = stream + sub.offset + sub.payload_offset;
        if (sub.type == 0)
        {
            uint64_t root;
            memcpy(&root, payload, sizeof root);
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: subobject[0x%x] root_signature=0x%llx", sub.offset, (unsigned long long)root);
        }
        else if (sub.type <= 6)
        {
            uint64_t code;
            uint64_t bytes;
            memcpy(&code, payload, sizeof code);
            memcpy(&bytes, payload + 8, sizeof bytes);
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: subobject[0x%x] type=%u code=0x%llx bytes=0x%llx", sub.offset, sub.type, (unsigned long long)code, (unsigned long long)bytes);
        }
        else
        {
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: subobject[0x%x] type=%u payload=0x%x", sub.offset, sub.type, sub.payload_bytes);
        }
    }
    const void* rs_object = nullptr;
    const void* vs_blob = nullptr;
    const void* ps_blob = nullptr;
    uint64_t vs_bytes64 = 0;
    uint64_t ps_bytes64 = 0;
    for (size_t i = 0; i < subobject_count; ++i)
    {
        const sk_pso_subobject& sub = subobjects[i];
        const unsigned char* payload = stream + sub.payload_offset;
        if (sub.type == 0)
        {
            uint64_t value = 0;
            memcpy(&value, payload, sizeof value);
            rs_object = reinterpret_cast<const void*>(static_cast<uintptr_t>(value));
        }
        else if (sub.type == 1 || sub.type == 2)
        {
            uint64_t code = 0;
            uint64_t bytes = 0;
            memcpy(&code, payload, sizeof code);
            memcpy(&bytes, payload + 8, sizeof bytes);
            if (sub.type == 1)
            {
                vs_blob = reinterpret_cast<const void*>(static_cast<uintptr_t>(code));
                vs_bytes64 = bytes;
            }
            else
            {
                ps_blob = reinterpret_cast<const void*>(static_cast<uintptr_t>(code));
                ps_bytes64 = bytes;
            }
        }
    }
    sk_pso_resolvers resolvers;
    memset(&resolvers, 0, sizeof(resolvers));
    resolvers.root_signature = rs_object ? sk_pc_of(reinterpret_cast<IGraphicsUnknown*>(const_cast<void*>(rs_object))) : nullptr;
    if (vs_blob && vs_bytes64 <= 0xffffffffull)
        sk_dxil_lookup(vs_blob, static_cast<uint32_t>(vs_bytes64), &resolvers.vs, &resolvers.vs_bytes);
    if (ps_blob && ps_bytes64 <= 0xffffffffull)
        sk_dxil_lookup(ps_blob, static_cast<uint32_t>(ps_bytes64), &resolvers.ps, &resolvers.ps_bytes);
    unsigned char pc_stream[SK_PSO_OUT_CAPACITY];
    size_t pc_bytes = 0;
    sk_pso_report translate_report;
    const bool translated = sk_pso_translate(stream, pDesc->SizeInBytes, &resolvers, pc_stream, sizeof(pc_stream), &pc_bytes, &translate_report);
    HRESULT result = E_NOTIMPL;
    if (!translated)
    {
        InterlockedIncrement(&sk_pso_blocked);
        n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: translation blocked: %s (kept=%u replaced=%u blocked=%u vs=%u ps=%u)",
            translate_report.first_block[0] ? translate_report.first_block : "no component translated",
            (unsigned)translate_report.kept, (unsigned)translate_report.replaced, (unsigned)translate_report.blocked,
            (unsigned)resolvers.vs_bytes, (unsigned)resolvers.ps_bytes);
        if (n > 0)
            sk_xbox_log(line);
    }
    else
    {
        sk_pc_object* pc_pso = nullptr;
        const HRESULT hr = sk_api->device_create_pipeline_state_stream(sk_pc_of(pDevice2), pc_stream, pc_bytes, &pc_pso);
        if (SUCCEEDED(hr) && pc_pso)
        {
            if (SUCCEEDED(sk_create_child(pDevice2, SK_KIND_PIPELINE_STATE, sizeof(ID3D12PipelineState), &sk_pso_table, pc_pso, ppPipelineState)))
            {
                InterlockedIncrement(&sk_pso_created);
                result = S_OK;
            }
            else
            {
                result = E_FAIL;
            }
        }
        else
        {
            InterlockedIncrement(&sk_pso_create_failed);
            result = hr;
        }
        n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: pc create hr=0x%08lx bytes=0x%zx vs=%u ps=%u kept=%u replaced=%u",
            (unsigned long)hr, pc_bytes, (unsigned)resolvers.vs_bytes, (unsigned)resolvers.ps_bytes,
            (unsigned)translate_report.kept, (unsigned)translate_report.replaced);
        if (n > 0)
            sk_xbox_log(line);
    }
    if ((InterlockedCompareExchange(&sk_pso_created, 0, 0) + InterlockedCompareExchange(&sk_pso_blocked, 0, 0) + InterlockedCompareExchange(&sk_pso_create_failed, 0, 0)) % 64 == 0)
    {
        n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: translate summary ok=%ld blocked=%ld create_failed=%ld",
            (long)InterlockedCompareExchange(&sk_pso_created, 0, 0), (long)InterlockedCompareExchange(&sk_pso_blocked, 0, 0),
            (long)InterlockedCompareExchange(&sk_pso_create_failed, 0, 0));
        if (n > 0)
            sk_xbox_log(line);
    }
    LARGE_INTEGER t1;
    QueryPerformanceCounter(&t1);
    sk_pso_account((uint64_t)(t1.QuadPart - t0.QuadPart));
    return result;
}

HRESULT D3DAPI sk_device_CreateGraphicsPipelineStateX(ID3D12Device* pDevice, const D3D12_GRAPHICS_PIPELINE_STATE_DESC* pBaseDesc, UINT NumExtendedDescs, const D3D12XBOX_EXTENDED_GRAPHICS_PIPELINE_STATE_DESC* pExtendedDescs, REFIID riid, void** ppPipelineState)
{
    if (!ppPipelineState)
        return E_POINTER;
    (*ppPipelineState) = nullptr;
    if (!sk_iid_is_pso(riid))
        return E_NOINTERFACE;
    SK_LOG_ONCE("CreateGraphicsPipelineStateX: shader bytecode is RDNA2 machine code, no PC equivalent until M3 provides DXIL, E_NOTIMPL");
    return E_NOTIMPL;
}

HRESULT D3DAPI sk_device_CreateComputePipelineStateX(ID3D12Device* pDevice, const D3D12_COMPUTE_PIPELINE_STATE_DESC* pBaseDesc, UINT NumExtendedDescs, const D3D12XBOX_EXTENDED_COMPUTE_PIPELINE_STATE_DESC* pExtendedDescs, REFIID riid, void** ppPipelineState)
{
    if (!ppPipelineState)
        return E_POINTER;
    (*ppPipelineState) = nullptr;
    if (!sk_iid_is_pso(riid))
        return E_NOINTERFACE;
    sk_pso_probe_compute(pBaseDesc, NumExtendedDescs, pExtendedDescs, (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
    return E_NOTIMPL;
}

HRESULT D3DAPI sk_device_OpenExistingHeapFromAddress(ID3D12Device3* pDevice3, const void* pAddress, REFIID riid, void** ppvHeap)
{
    if (!ppvHeap)
        return E_POINTER;
    (*ppvHeap) = nullptr;
    if (!pAddress)
        return E_INVALIDARG;
    if (!sk_iid_is_d3d12heap(riid))
        return E_NOINTERFACE;
    sk_pc_object* heap = nullptr;
    HRESULT hr = sk_api->device_open_existing_heap_from_address(sk_pc_of(pDevice3), pAddress, &heap);
    if (FAILED(hr))
        return hr;
    return sk_create_child(pDevice3, SK_KIND_HEAP, sizeof(ID3D12Heap), &sk_d3d12_heap_table, heap, ppvHeap);
}

static uint64_t sk_arena_base(void)
{
    typedef ULONGLONG(*sk_pfn)(void);
    static sk_pfn fn;
    if (!fn)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn>(GetProcAddress(xmem, "xmem_kit_arena_base"));
    }
    return fn ? fn() : 0;
}

static uint64_t sk_arena_size(void)
{
    typedef ULONGLONG(*sk_pfn)(void);
    static sk_pfn fn;
    if (!fn)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn>(GetProcAddress(xmem, "xmem_kit_arena_size"));
    }
    return fn ? fn() : 0;
}

static uint64_t sk_copy_bytes(void)
{
    typedef BOOL(WINAPI* sk_pfn)(uint64_t*);
    static sk_pfn fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn>(GetProcAddress(xmem, "xmem_kit_copy_bytes"));
        resolved = true;
    }
    uint64_t total = 0;
    return fn && fn(&total) ? total : 0;
}

static bool sk_probe_copy_stats(void)
{
    static int state = -1;
    if (state < 0)
        state = GetEnvironmentVariableA("SK_PROBE_COPY_STATS", nullptr, 0) > 0 ? 1 : 0;
    return state != 0;
}

struct sk_kit_window
{
    uint64_t base;
    uint64_t size;
    uint32_t index;
};

enum { SK_WINDOW_MAX = 64 };

struct sk_window_heap
{
    uint64_t base;
    uint64_t size;
    sk_pc_object* device;
    sk_pc_object* heap;
    bool gpu_alias;
    bool tried;
};

static sk_window_heap sk_window_heaps[SK_WINDOW_MAX];

typedef BOOL(WINAPI* sk_pfn_window_of)(uint64_t, sk_kit_window*);
typedef uint32_t(WINAPI* sk_pfn_window_count)(void);
typedef BOOL(WINAPI* sk_pfn_window_at)(uint32_t, sk_kit_window*);
typedef BOOL(WINAPI* sk_pfn_window_adopt)(uint64_t, uint64_t);

static bool sk_window_adopt(uint64_t base, uint64_t size)
{
    static sk_pfn_window_adopt fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn_window_adopt>(GetProcAddress(xmem, "xmem_kit_window_adopt"));
        resolved = true;
    }
    return fn ? fn(base, size) != FALSE : false;
}

struct sk_kit_span
{
    uint64_t base;
    uint64_t size;
    uint32_t protection;
    uint32_t mappable;
    uint32_t in_arena;
    uint32_t placeholder;
};

static_assert(sizeof(sk_kit_span) == 32, "xmem span info layout");

typedef BOOL(WINAPI* sk_pfn_span_of)(uint64_t, sk_kit_span*);

static bool sk_span_of(uint64_t address, sk_kit_span* out)
{
    static sk_pfn_span_of fn;
    static bool resolved;
    memset(out, 0, sizeof(*out));
    if (!resolved)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn_span_of>(GetProcAddress(xmem, "xmem_kit_span_of"));
        resolved = true;
    }
    return fn ? fn(address, out) != FALSE : false;
}

static sk_pfn_window_of sk_window_of_fn(void)
{
    static sk_pfn_window_of fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn_window_of>(GetProcAddress(xmem, "xmem_kit_window_of"));
        resolved = true;
    }
    return fn;
}

static bool sk_window_of(uint64_t address, sk_kit_window* out)
{
    memset(out, 0, sizeof(*out));
    sk_pfn_window_of fn = sk_window_of_fn();
    if (fn)
        return fn(address, out) != FALSE;
    const uint64_t base = sk_arena_base();
    const uint64_t size = sk_arena_size();
    if (!base || !size || address < base || address >= base + size)
        return false;
    out->base = base;
    out->size = size;
    out->index = 0;
    return true;
}

struct sk_region_view
{
    uint64_t base;
    uint64_t size;
    uint32_t state;
    uint32_t type;
    uint32_t loc_state;
    uint32_t loc_type;
};

static bool sk_region_of(uint64_t address, sk_region_view* out)
{
    MEMORY_BASIC_INFORMATION mbi;
    memset(out, 0, sizeof(*out));
    memset(&mbi, 0, sizeof(mbi));
    if (!VirtualQuery(reinterpret_cast<const void*>(address), &mbi, sizeof(mbi)))
        return false;
    out->base = reinterpret_cast<uint64_t>(mbi.AllocationBase);
    out->size = static_cast<uint64_t>(mbi.RegionSize);
    out->state = mbi.State;
    out->type = mbi.Type;
    out->loc_state = mbi.State;
    out->loc_type = mbi.Type;
    return true;
}

typedef uint32_t(WINAPI* sk_pfn_adopted_count)(void);
static uint32_t sk_window_adopted_count(void);
typedef BOOL(WINAPI* sk_pfn_adopt_stats)(uint32_t*, uint32_t*, uint32_t*, uint32_t*);
typedef BOOL(WINAPI* sk_pfn_release_watch)(void(WINAPI*)(uint64_t, uint64_t));

struct sk_adopt_stats
{
    uint32_t live;
    uint32_t regions;
    uint32_t windows;
    uint32_t released;
};

static sk_adopt_stats sk_adopt_counters(void)
{
    static sk_pfn_adopt_stats fn;
    static bool resolved;
    sk_adopt_stats out;
    memset(&out, 0, sizeof(out));
    if (!resolved)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn_adopt_stats>(GetProcAddress(xmem, "xmem_kit_window_adopt_stats"));
        resolved = true;
    }
    if (!fn || !fn(&out.live, &out.regions, &out.windows, &out.released))
        out.live = sk_window_adopted_count();
    return out;
}

static uint32_t sk_window_adopted_count(void)
{
    static sk_pfn_adopted_count fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xmem = GetModuleHandleA("xmem.dll");
        if (xmem)
            fn = reinterpret_cast<sk_pfn_adopted_count>(GetProcAddress(xmem, "xmem_kit_window_adopted_count"));
        resolved = true;
    }
    return fn ? fn() : 0;
}

static bool sk_window_claim(uint64_t address, sk_kit_window* window, sk_region_view* region, const char** reason, bool* adopted)
{
    (*adopted) = false;
    if (sk_window_of(address, window))
        return true;
    memset(window, 0, sizeof(*window));
    memset(region, 0, sizeof(*region));
    sk_region_view at;
    if (!sk_region_of(address, &at))
    {
        (*reason) = "VirtualQuery(address) failed";
        return false;
    }
    if (!at.base || !sk_region_of(at.base, region))
    {
        (*reason) = "no readable AllocationBase for the location";
        return false;
    }
    region->loc_state = at.loc_state;
    region->loc_type = at.loc_type;
    if (region->state != MEM_COMMIT)
    {
        (*reason) = "the AllocationBase is not MEM_COMMIT";
        return false;
    }
    if (region->type != MEM_PRIVATE)
    {
        (*reason) = "the AllocationBase is not MEM_PRIVATE";
        return false;
    }
    if (address < region->base || address >= region->base + region->size)
    {
        (*reason) = "the location is outside the committed region of its AllocationBase";
        return false;
    }
    if (!sk_window_adopt(region->base, region->size))
    {
        (*reason) = "xmem_kit_window_adopt refused the region";
        return false;
    }
    if (!sk_window_of(address, window))
    {
        (*reason) = "xmem adopted the region but reports no window at the location";
        return false;
    }
    (*adopted) = true;
    return true;
}

static volatile LONG sk_x1_refusals;

static void sk_x1_refuse_note(const char* reason, uint64_t location, const D3D12_RESOURCE_DESC* desc, const sk_region_view* region, uint32_t window, void* caller)
{
    const LONG n = InterlockedIncrement(&sk_x1_refusals);
    if (n > 8 && (n % 64) != 0)
        return;
    const sk_adopt_stats stats = sk_adopt_counters();
    char line[640];
    const int len = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "CreatePlacedResourceX1 refused #%ld: reason=%s location=0x%llx dim=%u width=0x%llx height=%u region base=0x%llx size=0x%llx state=0x%lx type=0x%lx loc_state=0x%lx loc_type=0x%lx window=%u adopt live=%u regions=%u windows=%u released=%u [caller rva 0x%llx]",
        (long)n, reason, (unsigned long long)location, (unsigned)desc->Dimension, (unsigned long long)desc->Width, (unsigned)desc->Height,
        (unsigned long long)region->base, (unsigned long long)region->size, (unsigned long)region->state, (unsigned long)region->type,
        (unsigned long)region->loc_state, (unsigned long)region->loc_type, (unsigned)window,
        stats.live, stats.regions, stats.windows, stats.released,
        (unsigned long long)sk_caller_rva(caller));
    if (len > 0)
        sk_xbox_log(line);
}

static sk_hresult sk_arena_alias_probe(sk_pc_object* device, sk_pc_object* arena_heap, uint64_t base, uint64_t probe_offset)
{
    const UINT probe_bytes = 4096;
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = probe_bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    D3D12_HEAP_PROPERTIES rb_props;
    memset(&rb_props, 0, sizeof(rb_props));
    rb_props.Type = D3D12_HEAP_TYPE_READBACK;
    sk_pc_command_queue_desc qd;
    memset(&qd, 0, sizeof(qd));
    sk_pc_object* arena_res = nullptr;
    sk_pc_object* readback = nullptr;
    sk_pc_object* alloc = nullptr;
    sk_pc_object* list = nullptr;
    sk_pc_object* queue = nullptr;
    sk_pc_object* fence = nullptr;
    HANDLE ev = nullptr;
    sk_hresult result = E_FAIL;
    HRESULT hr = S_OK;
    UINT saved[probe_bytes / 4];
    UINT pattern[probe_bytes / 4];
    volatile UINT* cpu = reinterpret_cast<volatile UINT*>(base + probe_offset);
    for (UINT i = 0; i < probe_bytes / 4; ++i)
    {
        saved[i] = cpu[i];
        pattern[i] = 0x3C5A0000u ^ (i * 2654435761u);
    }
    for (;;)
    {
        hr = sk_api->device_create_placed_resource(device, arena_heap, probe_offset, &desc, 0, D3D12_RESOURCE_STATE_COPY_SOURCE, 1, nullptr, &arena_res);
        if (FAILED(hr))
            break;
        if (FAILED(sk_api->device_create_committed_resource(device, &rb_props, &desc, 0, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, &readback)))
            break;
        if (FAILED(sk_api->device_create_command_queue(device, &qd, &queue)))
            break;
        if (FAILED(sk_api->device_create_command_allocator(device, SK_PC_COMMAND_LIST_TYPE_DIRECT, &alloc)))
            break;
        if (FAILED(sk_api->device_create_command_list(device, 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, &list)))
            break;
        if (FAILED(sk_api->device_create_fence(device, 0, 0, &fence)))
            break;
        for (UINT i = 0; i < probe_bytes / 4; ++i)
            cpu[i] = pattern[i];
        sk_api->list_copy_buffer_region(list, readback, 0, arena_res, 0, probe_bytes);
        if (FAILED(sk_api->list_close(list)))
            break;
        sk_api->queue_execute_command_lists(queue, 1, &list);
        if (FAILED(sk_api->queue_signal(queue, fence, 1)))
            break;
        ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!ev || FAILED(sk_api->fence_set_event_on_completion(fence, 1, ev)))
            break;
        if (WaitForSingleObject(ev, 30000) != WAIT_OBJECT_0)
        {
            sk_xbox_log("M0-UMA probe: the GPU did not finish reading the arena within 30 s; failing fast instead of releasing objects the GPU may still use");
            RaiseFailFastException(nullptr, nullptr, 0);
        }
        void* out = nullptr;
        if (FAILED(sk_api->resource_map(readback, &out, nullptr)) || !out)
            break;
        result = memcmp(out, pattern, probe_bytes) == 0 ? S_OK : E_FAIL;
        if (FAILED(result))
            hr = E_FAIL;
        sk_api->resource_unmap(readback, nullptr);
        break;
    }
    for (UINT i = 0; i < probe_bytes / 4; ++i)
        cpu[i] = saved[i];
    if (ev)
        CloseHandle(ev);
    if (fence)
        sk_api->object_release(fence);
    if (list)
        sk_api->object_release(list);
    if (alloc)
        sk_api->object_release(alloc);
    if (queue)
        sk_api->object_release(queue);
    if (readback)
        sk_api->object_release(readback);
    if (arena_res)
        sk_api->object_release(arena_res);
    if (FAILED(result))
    {
        char line[200];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "M0-UMA probe failed: last hr=0x%08lx probe_offset=0x%llx placed=%d readback=%d", (unsigned long)hr,
            (unsigned long long)probe_offset, arena_res ? 0 : 1, readback ? 0 : 1);
        if (n > 0)
            sk_xbox_log(line);
    }
    return result;
}

static SRWLOCK sk_window_table_lock = SRWLOCK_INIT;
static bool sk_window_table_ready;

static void sk_window_table_enter(void)
{
    AcquireSRWLockExclusive(&sk_window_table_lock);
    if (!sk_window_table_ready)
    {
        memset(sk_window_heaps, 0, sizeof(sk_window_heaps));
        sk_window_table_ready = true;
    }
}

static void sk_window_watch_arm(void);

static sk_pc_object* sk_window_heap_open(sk_pc_object* device, const sk_kit_window* window, sk_hresult* probe_result)
{
    sk_window_table_enter();
    sk_window_heap* slot = nullptr;
    for (int i = 0; i < SK_WINDOW_MAX; ++i)
    {
        if (sk_window_heaps[i].tried && sk_window_heaps[i].base == window->base && sk_window_heaps[i].device == device)
        {
            slot = &sk_window_heaps[i];
            break;
        }
    }
    sk_pc_object* heap = nullptr;
    sk_hresult result = E_FAIL;
    if (!slot)
    {
        for (int i = 0; i < SK_WINDOW_MAX; ++i)
        {
            if (!sk_window_heaps[i].tried)
            {
                slot = &sk_window_heaps[i];
                break;
            }
        }
    }
    if (!slot)
    {
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        char line[200];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "window heap: the device window table is full (%d entries), refusing to open another", (int)SK_WINDOW_MAX);
        if (n > 0)
            sk_xbox_log(line);
        (*probe_result) = E_FAIL;
        return nullptr;
    }
    if (!slot->tried)
    {
        sk_window_watch_arm();
        slot->tried = true;
        slot->base = window->base;
        slot->size = window->size;
        slot->device = device;
        HRESULT hr = sk_api->device_open_existing_heap_from_address(device, reinterpret_cast<const void*>(window->base), &heap);
        if (SUCCEEDED(hr) && heap)
        {
            slot->heap = heap;
            slot->gpu_alias = SUCCEEDED(sk_arena_alias_probe(device, heap, window->base, window->size >= 65536 ? window->size - 65536 : 0));
        }
        char line[200];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "window heap %u: base=0x%llx size=0x%llx open hr=0x%08lx gpu_alias=%d", window->index,
            (unsigned long long)window->base, (unsigned long long)window->size, (unsigned long)hr, slot->gpu_alias ? 1 : 0);
        if (n > 0)
            sk_xbox_log(line);
        if (slot->gpu_alias)
        {
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "M0-UMA: GPU read of the xmem arena verified once for window %u (CPU pattern == GPU readback, probe at the last 64 KiB-aligned offset)", window->index);
            if (n > 0)
                sk_xbox_log(line);
        }
        else
        {
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "M0-UMA: the GPU does not read xmem window %u (heap open or host memory import refused); CreatePlacedResourceX/X1 returns E_FAIL, no silent staging copy", window->index);
            if (n > 0)
                sk_xbox_log(line);
        }
    }
    result = slot->gpu_alias ? S_OK : E_FAIL;
    heap = slot->gpu_alias ? slot->heap : nullptr;
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    (*probe_result) = result;
    return heap;
}

static void WINAPI sk_window_released_note(uint64_t base, uint64_t size)
{
    AcquireSRWLockExclusive(&sk_window_table_lock);
    for (int i = 0; i < SK_WINDOW_MAX; ++i)
    {
        if (!sk_window_heaps[i].tried || sk_window_heaps[i].base != base)
            continue;
        sk_pc_object* heap = sk_window_heaps[i].heap;
        memset(&sk_window_heaps[i], 0, sizeof(sk_window_heaps[i]));
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        if (heap)
            sk_api->object_release(heap);
        char line[220];
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "window released: base=0x%llx size=0x%llx device heap dropped", (unsigned long long)base, (unsigned long long)size);
        if (n > 0)
            sk_xbox_log(line);
        return;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_window_watch_arm(void)
{
    static volatile LONG armed;
    if (InterlockedCompareExchange(&armed, 1, 0) != 0)
        return;
    HMODULE xmem = GetModuleHandleA("xmem.dll");
    sk_pfn_release_watch fn = xmem ? reinterpret_cast<sk_pfn_release_watch>(GetProcAddress(xmem, "xmem_kit_window_release_watch")) : nullptr;
    if (!fn || !fn(sk_window_released_note))
    {
        InterlockedExchange(&armed, 0);
        sk_xbox_log("window watch: xmem_kit_window_release_watch refused, the device keeps a heap for a released window");
        return;
    }
    sk_xbox_log("window watch: xmem_kit_window_release_watch armed, a released window drops its device heap");
}

sk_pc_object* sk_arena_open(sk_pc_object* device)
{
    sk_kit_window window;
    if (!sk_window_of(sk_arena_base(), &window))
        return nullptr;
    sk_hresult probe = E_FAIL;
    return sk_window_heap_open(device, &window, &probe);
}

static sk_pc_object* sk_arena_open_for(sk_pc_object* device, uint64_t address, uint64_t* offset)
{
    sk_kit_window window;
    if (!sk_window_of(address, &window) || address < window.base || address >= window.base + window.size)
        return nullptr;
    sk_hresult probe = E_FAIL;
    sk_pc_object* heap = sk_window_heap_open(device, &window, &probe);
    if (!heap)
        return nullptr;
    (*offset) = address - window.base;
    return heap;
}

enum { SK_DESCRIPTOR_HEAPS_MAX = 8 };

struct sk_descriptor_heap
{
    bool active;
    uint64_t arena_base;
    uint64_t arena_count;
    uint64_t pc_cpu0;
    uint64_t pc_gpu0;
};

static sk_descriptor_heap sk_descriptor_heaps[SK_DESCRIPTOR_HEAPS_MAX];

enum { SK_CBV_SRV_UAV_INCREMENT = 64, SK_DESCRIPTOR_BLOCK_ATTRIBUTES = 0x04800004 };

static void* sk_xmem_alloc(size_t bytes, uint64_t attributes)
{
    HMODULE xmem = GetModuleHandleA("xmem.dll");
    typedef void*(WINAPI* sk_pfn_alloc)(size_t, uint64_t);
    sk_pfn_alloc alloc = xmem ? reinterpret_cast<sk_pfn_alloc>(GetProcAddress(xmem, "XMemAlloc")) : nullptr;
    return alloc ? alloc(bytes, attributes) : nullptr;
}

static void sk_xmem_free(void* address, uint64_t attributes)
{
    HMODULE xmem = GetModuleHandleA("xmem.dll");
    typedef void(WINAPI* sk_pfn_free)(void*, uint64_t);
    sk_pfn_free free_fn = xmem ? reinterpret_cast<sk_pfn_free>(GetProcAddress(xmem, "XMemFree")) : nullptr;
    if (free_fn && address)
        free_fn(address, attributes);
}

static bool sk_arena_block_valid(uint64_t base, uint64_t bytes)
{
    sk_kit_window window;
    if (!base || !bytes || !sk_window_of(base, &window))
        return false;
    return base >= window.base && base + bytes <= window.base + window.size;
}

static HRESULT sk_register_two_sided_heap(sk_wrap* w, sk_pc_object* heap, uint32_t count, void** ppv_heap)
{
    const uint64_t bytes = static_cast<uint64_t>(count) * SK_CBV_SRV_UAV_INCREMENT;
    void* block_alloc = sk_xmem_alloc(static_cast<size_t>(bytes), SK_DESCRIPTOR_BLOCK_ATTRIBUTES);
    const uint64_t block = reinterpret_cast<uint64_t>(block_alloc);
    if (block_alloc && !sk_arena_block_valid(block, bytes))
    {
        sk_xmem_free(block_alloc, SK_DESCRIPTOR_BLOCK_ATTRIBUTES);
        block_alloc = nullptr;
    }
    if (!block_alloc)
    {
        char line[260];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreateDescriptorHeap: XMemAlloc(bytes=0x%llx, 0x04800004) gave no block inside an active xmem window, E_FAIL (no guessed address)",
            (unsigned long long)bytes);
        if (n > 0)
            sk_xbox_log(line);
        sk_api->object_release(heap);
        (*ppv_heap) = nullptr;
        return E_FAIL;
    }
    sk_window_table_enter();
    sk_descriptor_heap* slot = nullptr;
    for (int i = 0; i < SK_DESCRIPTOR_HEAPS_MAX; ++i)
    {
        if (!sk_descriptor_heaps[i].active)
        {
            slot = &sk_descriptor_heaps[i];
            break;
        }
    }
    if (slot)
    {
        const sk_cpu_descriptor_handle cpu0 = sk_api->heap_get_cpu_start(heap);
        const sk_gpu_descriptor_handle gpu0 = sk_api->heap_get_gpu_start(heap);
        slot->active = true;
        slot->arena_base = block;
        slot->arena_count = count;
        slot->pc_cpu0 = cpu0.ptr;
        slot->pc_gpu0 = gpu0.ptr;
        w->arena_base = block;
        w->arena_count = count;
        char line[300];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "descriptor heap two-sided: arena_base=0x%llx count=%u increment=%d pc_cpu0=0x%llx pc_gpu0=0x%llx (CPU handle = arena, GPU handle = pc_gpu0 + (arena_base - pc_cpu0))",
            (unsigned long long)block, count, SK_CBV_SRV_UAV_INCREMENT, (unsigned long long)cpu0.ptr, (unsigned long long)gpu0.ptr);
        if (n > 0)
            sk_xbox_log(line);
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    if (!slot)
    {
        sk_xbox_log("CreateDescriptorHeap: more than 8 two-sided descriptor heaps, E_FAIL");
        sk_api->object_release(heap);
        (*ppv_heap) = nullptr;
        return E_FAIL;
    }
    return S_OK;
}

sk_cpu_descriptor_handle sk_translate_cpu_handle(sk_cpu_descriptor_handle handle)
{
    const uint64_t ptr = handle.ptr;
    if (!ptr)
        return handle;
    sk_window_table_enter();
    sk_cpu_descriptor_handle out = handle;
    for (int i = 0; i < SK_DESCRIPTOR_HEAPS_MAX; ++i)
    {
        const sk_descriptor_heap& h = sk_descriptor_heaps[i];
        if (h.active && ptr >= h.arena_base && ptr < h.arena_base + h.arena_count * SK_CBV_SRV_UAV_INCREMENT)
        {
            out.ptr = h.pc_cpu0 + (ptr - h.arena_base);
            break;
        }
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    return out;
}


static void sk_arena_map_register(uint64_t base, uint64_t bytes, sk_pc_object* pc, bool display_plane);

static sk_pc_object* sk_materialize_copy_pc(ID3D12Device* pDevice, uint64_t location, const D3D12_RESOURCE_DESC* desc);

HRESULT D3DAPI sk_device_CreatePlacedResourceX(ID3D12Device* pDevice, D3D12_GPU_VIRTUAL_ADDRESS ResourceLocation, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!sk_iid_is_resource(riid))
        return E_NOINTERFACE;
    HRESULT hr = sk_check_resource_desc_for_copy(pDesc);
    if (FAILED(hr))
        return hr;
    sk_kit_window window;
    if (!sk_window_of(ResourceLocation, &window))
    {
        SK_LOG_ONCE("CreatePlacedResourceX: ResourceLocation is not inside an active xmem window, E_FAIL (no silent staging copy)");
        return E_FAIL;
    }
    uint64_t offset = 0;
    sk_pc_object* arena_heap = sk_arena_open_for(sk_pc_of(pDevice), ResourceLocation, &offset);
    if (!arena_heap)
    {
        SK_LOG_ONCE("CreatePlacedResourceX: the xmem window holding ResourceLocation is not GPU-visible, E_FAIL (no silent staging copy)");
        return E_FAIL;
    }
    sk_pc_object* resource = nullptr;
    hr = sk_api->device_create_placed_resource(sk_pc_of(pDevice), arena_heap, offset, pDesc, (UINT)pDesc->Flags, (UINT)InitialState, 1, pOptimizedClearValue, &resource);
    if (FAILED(hr))
    {
        char line[200];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePlacedResourceX: CreatePlacedResource on the window heap failed hr=0x%08lx offset=0x%llx (64 KiB aligned: %d; the arena heap only accepts buffers)",
            (unsigned long)hr, (unsigned long long)offset, (offset % 65536) == 0 ? 1 : 0);
        if (n > 0)
            sk_xbox_log(line);
        if (pDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER && pDesc->SampleDesc.Count <= 1)
        {
            D3D12_HEAP_PROPERTIES tex_props;
            memset(&tex_props, 0, sizeof(tex_props));
            tex_props.Type = D3D12_HEAP_TYPE_DEFAULT;
            sk_pc_object* tex = nullptr;
            const HRESULT tex_hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), &tex_props, pDesc, (UINT)pDesc->Flags, (UINT)InitialState, pOptimizedClearValue, &tex);
            char tex_line[288];
            const int tex_n = _snprintf_s(tex_line, sizeof(tex_line), _TRUNCATE, "CreatePlacedResourceX1: texture on a device heap instead of the window heap dim=%u fmt=%u %llux%u samples=%u create hr=0x%08lx [caller rva 0x%llx]",
                (unsigned)pDesc->Dimension, (unsigned)pDesc->Format, (unsigned long long)pDesc->Width, (unsigned)pDesc->Height, (unsigned)pDesc->SampleDesc.Count, (unsigned long)tex_hr,
                (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
            if (tex_n > 0)
                sk_xbox_log(tex_line);
            if (SUCCEEDED(tex_hr) && tex)
            {
                (*ppvResource) = reinterpret_cast<void*>(tex);
                return S_OK;
            }
            return tex_hr;
        }
        if (pDesc->SampleDesc.Count > 1)
        {
            D3D12_HEAP_PROPERTIES msaa_props;
            memset(&msaa_props, 0, sizeof(msaa_props));
            msaa_props.Type = D3D12_HEAP_TYPE_DEFAULT;
            sk_pc_object* msaa = nullptr;
            hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), &msaa_props, pDesc, (UINT)pDesc->Flags, (UINT)D3D12_RESOURCE_STATE_COMMON, nullptr, &msaa);
            if (SUCCEEDED(hr) && msaa)
            {
                char msaa_line[240];
                int msaa_n = _snprintf_s(msaa_line, sizeof(msaa_line), _TRUNCATE, "MSAA placed resource: device resource without upload (samples=%u, guest bytes are a location token, contents come from GPU work)", (unsigned)pDesc->SampleDesc.Count);
                if (msaa_n > 0)
                    sk_xbox_log(msaa_line);
                sk_arena_map_register(ResourceLocation, pDesc->Width * pDesc->Height * pDesc->DepthOrArraySize * (uint64_t)pDesc->SampleDesc.Count * 16u, msaa, false);
                hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, msaa, ppvResource);
                if (SUCCEEDED(hr))
                {
                    sk_wrap* msaa_wrap = sk_wrap_of(*ppvResource);
                    msaa_wrap->xs_flags = (UINT)pDesc->Flags;
                    msaa_wrap->arena_address = ResourceLocation;
                }
                return hr;
            }
        }
        if (pDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER)
        {
            sk_pc_object* copied = sk_materialize_copy_pc(pDevice, ResourceLocation, pDesc);
            if (copied)
            {
                hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, copied, ppvResource);
                if (SUCCEEDED(hr))
                {
                    sk_wrap* w = sk_wrap_of(*ppvResource);
                    w->xs_flags = (UINT)pDesc->Flags;
                    w->arena_address = ResourceLocation;
                }
                return hr;
            }
        }
        return hr;
    }
    hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
    if (SUCCEEDED(hr))
    {
        sk_wrap* w = sk_wrap_of(*ppvResource);
        w->xs_flags = (UINT)pDesc->Flags;
        w->arena_address = ResourceLocation;
        const uint64_t map_bytes = pDesc->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER ? pDesc->Width : pDesc->Width * pDesc->Height * pDesc->DepthOrArraySize * 16u;
        sk_arena_map_register(ResourceLocation, map_bytes, sk_pc_of(static_cast<IGraphicsUnknown*>(*ppvResource)), false);
        char line[260];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "placed resource mapped: arena=0x%llx bytes=0x%llx dim=%d -> pc resource=%p", (unsigned long long)ResourceLocation, (unsigned long long)map_bytes,
            (int)pDesc->Dimension, static_cast<void*>(sk_pc_of(static_cast<IGraphicsUnknown*>(*ppvResource))));
        if (n > 0)
            sk_xbox_log(line);
    }
    return hr;
}

static_assert(D3D12_BARRIER_LAYOUT_COMMON == 0, "GDK D3D12_BARRIER_LAYOUT_COMMON");
static_assert(D3D12_BARRIER_LAYOUT_GENERIC_READ == 1, "GDK D3D12_BARRIER_LAYOUT_GENERIC_READ");
static_assert(D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS == 3, "GDK D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS");
static_assert(D3D12_BARRIER_LAYOUT_SHADER_RESOURCE == 6, "GDK D3D12_BARRIER_LAYOUT_SHADER_RESOURCE");
static_assert(D3D12_BARRIER_LAYOUT_COPY_SOURCE == 7 && D3D12_BARRIER_LAYOUT_COPY_DEST == 8, "GDK D3D12_BARRIER_LAYOUT_COPY_*");
static_assert(D3D12_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON == 30, "GDK D3D12_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON");
static_assert(D3D12_BARRIER_LAYOUT_PRESENT == 31, "GDK D3D12_BARRIER_LAYOUT_PRESENT is not the PC value 0");
static_assert(D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE == 32, "GDK D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE");

enum { SK_ARENA_MAP_MAX = 128, SK_PLACE_GRANULE = 0x10000 };

enum { SK_WRITE_WATCH_PAGE = 0x10000, SK_WRITE_WATCH_PAGES_MAX = 512 };

enum sk_binding_producer
{
    SK_PRODUCER_UNKNOWN = 0,
    SK_PRODUCER_PLACED = 1,
    SK_PRODUCER_COMMITTED = 2,
    SK_PRODUCER_DISPLAY = 3,
    SK_PRODUCER_EXTERNAL = 4
};

enum sk_binding_path
{
    SK_PATH_UNRESOLVED = 0,
    SK_PATH_ZERO_COPY = 1,
    SK_PATH_DEVICE_COPY = 2
};

struct sk_arena_map_entry
{
    bool active;
    uint64_t base;
    uint64_t bytes;
    sk_pc_object* pc;
    bool display_plane;
    uint32_t producer;
    uint32_t path;
    uint64_t span_base;
    uint64_t span_bytes;
    uint32_t span_protection;
    bool span_mappable;
    bool span_in_arena;
    bool span_placeholder;
    uint32_t format;
    uint32_t dimension;
    uint32_t layout;
    uint32_t flags;
    uint32_t samples;
    uint64_t width;
    uint32_t height;
    uint32_t depth_or_array;
    uint32_t mip_levels;
    uint64_t copy_bytes;
    uint32_t uses;
    uint64_t unfilled_dest;
    bool unfilled_copy_reported;
    bool unfilled_bind_reported;
    bool cache_dirty;
    uint32_t page_words;
    uint32_t baseline[SK_WRITE_WATCH_PAGES_MAX];
};

static uint32_t sk_page_fold(const unsigned char* page, size_t bytes)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < bytes; i += 64)
    {
        h ^= page[i];
        h *= 16777619u;
    }
    return h;
}

static void sk_write_watch_baseline(sk_arena_map_entry* e)
{
    const uint32_t pages = static_cast<uint32_t>((e->bytes + SK_WRITE_WATCH_PAGE - 1) / SK_WRITE_WATCH_PAGE);
    const uint32_t cap = SK_WRITE_WATCH_PAGES_MAX;
    e->page_words = pages < cap ? pages : cap;
    for (uint32_t i = 0; i < e->page_words; ++i)
        e->baseline[i] = sk_page_fold(reinterpret_cast<const unsigned char*>(e->base) + static_cast<size_t>(i) * SK_WRITE_WATCH_PAGE, SK_WRITE_WATCH_PAGE);
}

static void sk_write_watch_report(const sk_arena_map_entry* e, const char* when)
{
    uint32_t changed = 0;
    uint32_t first = 0xffffffffu;
    for (uint32_t i = 0; i < e->page_words; ++i)
    {
        if (sk_page_fold(reinterpret_cast<const unsigned char*>(e->base) + static_cast<size_t>(i) * SK_WRITE_WATCH_PAGE, SK_WRITE_WATCH_PAGE) != e->baseline[i])
        {
            if (first == 0xffffffffu)
                first = i;
            ++changed;
        }
    }
    char line[260];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "write-watch (fold) %s: arena=0x%llx cpu_written_pages=%u/%u first_page_index=%u (page=64 KiB; GPU cannot write this block, so any change is a CPU write)",
        when, (unsigned long long)e->base, changed, e->page_words, first == 0xffffffffu ? 0u : first);
    if (n > 0)
        sk_xbox_log(line);
}

static volatile LONG sk_mat_buffer_ok;
static volatile LONG sk_mat_texture_ok;
static volatile LONG sk_mat_texture_fail;

static sk_arena_map_entry sk_arena_map[SK_ARENA_MAP_MAX];
static volatile LONG sk_arena_map_logged_miss;
static volatile LONG sk_page_cover_count;

struct sk_cover
{
    uint64_t base;
    uint64_t end;
    uint64_t pc_va;
    sk_pc_object* pc;
    uint32_t users;
};

enum { SK_COVER_MAX = 4096, SK_COVER_HINTS = 512, SK_COVER_HINT_PROBES = 16 };

static sk_cover sk_covers[SK_COVER_MAX];
static uint32_t sk_cover_count;
static volatile LONG sk_cover_epoch;

struct sk_cover_hint
{
    uint64_t base;
    uint64_t end;
    uint64_t pc_va;
};

static sk_cover_hint sk_cover_hints[SK_COVER_HINTS];
static volatile uint64_t sk_cover_low;
static volatile uint64_t sk_cover_high;

static void sk_cover_bounds_locked(void)
{
    sk_cover_low = sk_cover_count ? sk_covers[0].base : 0;
    uint64_t high = 0;
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].end > high)
            high = sk_covers[i].end;
    }
    sk_cover_high = high;
}

static void sk_cover_hint_put_locked(const sk_cover* cover)
{
    uint64_t pages = (cover->end - cover->base) >> 16;
    if (pages > 16)
        pages = 1;
    for (uint64_t page = 0; page < pages; ++page)
    {
        const uint64_t base = cover->base + (page << 16);
        const uint64_t end = (cover->end - base) > (1ULL << 16) ? base + (1ULL << 16) : cover->end;
        uint32_t slot = static_cast<uint32_t>((base >> 16) & (SK_COVER_HINTS - 1));
        for (uint32_t probe = 0; probe < SK_COVER_HINT_PROBES; ++probe)
        {
            sk_cover_hint* hint = &sk_cover_hints[slot];
            if (!hint->end || hint->base == base)
            {
                hint->base = base;
                hint->end = end;
                hint->pc_va = cover->pc_va + (page << 16);
                break;
            }
            slot = (slot + 1) & (SK_COVER_HINTS - 1);
        }
    }
}

static void sk_cover_hints_rebuild_locked(void)
{
    memset(sk_cover_hints, 0, sizeof(sk_cover_hints));
    for (uint32_t i = 0; i < sk_cover_count; ++i)
        sk_cover_hint_put_locked(&sk_covers[i]);
    sk_cover_bounds_locked();
}

static void sk_cover_write_begin(void)
{
    InterlockedIncrement(&sk_cover_epoch);
}

static void sk_cover_write_end(void)
{
    InterlockedIncrement(&sk_cover_epoch);
}

static int sk_cover_index_locked(uint64_t base)
{
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].base == base)
            return static_cast<int>(i);
        if (sk_covers[i].base > base)
            break;
    }
    return -1;
}

static int sk_cover_containing_locked(uint64_t base, uint64_t bytes)
{
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].base > base)
            break;
        if (base >= sk_covers[i].base && base + bytes <= sk_covers[i].end)
            return static_cast<int>(i);
    }
    return -1;
}

static int sk_cover_overlapping_locked(uint64_t base, uint64_t bytes)
{
    for (uint32_t i = 0; i < sk_cover_count; ++i)
    {
        if (sk_covers[i].base >= base + bytes)
            break;
        if (sk_covers[i].end > base)
            return static_cast<int>(i);
    }
    return -1;
}

static sk_cover* sk_cover_add_locked(uint64_t base, uint64_t bytes, sk_pc_object* pc, uint64_t pc_va)
{
    if (sk_cover_count >= SK_COVER_MAX)
        return nullptr;
    uint32_t at = 0;
    while (at < sk_cover_count && sk_covers[at].base < base)
        ++at;
    memmove(&sk_covers[at + 1], &sk_covers[at], (sk_cover_count - at) * sizeof(sk_cover));
    sk_cover* cover = &sk_covers[at];
    memset(cover, 0, sizeof(*cover));
    cover->base = base;
    cover->end = base + bytes;
    cover->pc_va = pc_va;
    cover->pc = pc;
    cover->users = 1;
    ++sk_cover_count;
    return cover;
}

static void sk_cover_remove_locked(uint32_t at)
{
    memmove(&sk_covers[at], &sk_covers[at + 1], (sk_cover_count - at - 1) * sizeof(sk_cover));
    --sk_cover_count;
    memset(&sk_covers[sk_cover_count], 0, sizeof(sk_cover));
}

enum sk_cover_lookup
{
    SK_COVER_LOOKUP_FOUND,
    SK_COVER_LOOKUP_ABSENT,
    SK_COVER_LOOKUP_RETRY
};

static sk_cover_lookup sk_cover_find_read(uint64_t address, uint64_t* pc, uint64_t* base)
{
    const LONG epoch = sk_cover_epoch;
    if (epoch & 1)
        return SK_COVER_LOOKUP_RETRY;
    const uint64_t low = sk_cover_low;
    const uint64_t high = sk_cover_high;
    if (address < low || address >= high)
        return epoch == sk_cover_epoch ? SK_COVER_LOOKUP_ABSENT : SK_COVER_LOOKUP_RETRY;
    uint64_t hint_pc = 0;
    uint64_t hint_base = 0;
    uint32_t hint = static_cast<uint32_t>((address >> 16) & (SK_COVER_HINTS - 1));
    for (uint32_t probe = 0; probe < SK_COVER_HINT_PROBES; ++probe)
    {
        const sk_cover_hint* h = &sk_cover_hints[hint];
        if (!h->end)
            break;
        if (address >= h->base && address < h->end)
        {
            hint_pc = h->pc_va + (address - h->base);
            hint_base = h->base;
            break;
        }
        hint = (hint + 1) & (SK_COVER_HINTS - 1);
    }
    if (hint_pc)
    {
        if (epoch != sk_cover_epoch)
            return SK_COVER_LOOKUP_RETRY;
        *pc = hint_pc;
        *base = hint_base;
        return SK_COVER_LOOKUP_FOUND;
    }
    uint32_t lo = 0;
    uint32_t hi = sk_cover_count;
    while (lo < hi)
    {
        const uint32_t mid = (lo + hi) / 2;
        if (sk_covers[mid].base <= address)
            lo = mid + 1;
        else
            hi = mid;
    }
    uint64_t found = 0;
    uint64_t found_base = 0;
    for (uint32_t i = lo; i-- > 0 && (lo - i) <= 8;)
    {
        if (address >= sk_covers[i].base && address < sk_covers[i].end)
        {
            found = sk_covers[i].pc_va + (address - sk_covers[i].base);
            found_base = sk_covers[i].base;
            break;
        }
    }
    if (epoch != sk_cover_epoch)
        return SK_COVER_LOOKUP_RETRY;
    if (!found)
        return SK_COVER_LOOKUP_ABSENT;
    *pc = found;
    *base = found_base;
    return SK_COVER_LOOKUP_FOUND;
}

static sk_arena_map_entry* sk_arena_map_find_exact_locked(uint64_t base)
{
    for (int i = 0; i < SK_ARENA_MAP_MAX; ++i)
    {
        if (sk_arena_map[i].active && sk_arena_map[i].base == base)
            return &sk_arena_map[i];
    }
    return nullptr;
}

static void sk_arena_map_apply_span_locked(sk_arena_map_entry* entry, const sk_kit_span* span)
{
    entry->span_base = span->base;
    entry->span_bytes = span->size;
    entry->span_protection = span->protection;
    entry->span_mappable = span->mappable != 0;
    entry->span_in_arena = span->in_arena != 0;
    entry->span_placeholder = span->placeholder != 0;
}

static void sk_arena_map_fill_desc(sk_arena_map_entry* entry, const D3D12_RESOURCE_DESC& desc)
{
    entry->format = (uint32_t)desc.Format;
    entry->dimension = (uint32_t)desc.Dimension;
    entry->layout = (uint32_t)desc.Layout;
    entry->flags = (uint32_t)desc.Flags;
    entry->samples = desc.SampleDesc.Count;
    entry->width = desc.Width;
    entry->height = desc.Height;
    entry->depth_or_array = desc.DepthOrArraySize;
    entry->mip_levels = desc.MipLevels;
}

static void sk_arena_map_describe(uint64_t base, const D3D12_RESOURCE_DESC* desc, uint32_t producer, uint32_t path)
{
    if (!desc)
        return;
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(base))
    {
        sk_arena_map_fill_desc(entry, *desc);
        entry->producer = producer;
        entry->path = path;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_register(uint64_t base, uint64_t bytes, sk_pc_object* pc, bool display_plane)
{
    sk_kit_span span;
    const bool has_span = sk_span_of(base, &span);
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(base))
    {
        entry->bytes = bytes;
        entry->pc = pc;
        entry->display_plane = display_plane;
        if (entry->producer == SK_PRODUCER_UNKNOWN)
            entry->producer = display_plane ? SK_PRODUCER_DISPLAY : SK_PRODUCER_PLACED;
        if (entry->path == SK_PATH_UNRESOLVED)
            entry->path = display_plane ? SK_PATH_DEVICE_COPY : SK_PATH_ZERO_COPY;
        if (has_span)
            sk_arena_map_apply_span_locked(entry, &span);
        entry->cache_dirty = true;
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        return;
    }
    for (int i = 0; i < SK_ARENA_MAP_MAX; ++i)
    {
        if (sk_arena_map[i].active)
            continue;
        sk_arena_map_entry* entry = &sk_arena_map[i];
        memset(entry, 0, sizeof(*entry));
        entry->active = true;
        entry->base = base;
        entry->bytes = bytes;
        entry->pc = pc;
        entry->display_plane = display_plane;
        entry->producer = display_plane ? SK_PRODUCER_DISPLAY : SK_PRODUCER_PLACED;
        entry->path = display_plane ? SK_PATH_DEVICE_COPY : SK_PATH_ZERO_COPY;
        entry->cache_dirty = true;
        if (has_span)
            sk_arena_map_apply_span_locked(entry, &span);
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        return;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    sk_xbox_log("arena map: full, an arena block could not be mapped to its PC resource");
}

static uint64_t sk_cover_place(uint64_t base, uint64_t bytes, sk_pc_object* pc)
{
    sk_window_table_enter();
    const uint64_t pc_va = sk_api->resource_get_gpu_virtual_address(pc);
    const int at = sk_cover_index_locked(base);
    uint64_t placed = 0;
    if (at < 0)
    {
        sk_api->object_add_ref(pc);
        sk_cover_write_begin();
        const sk_cover* cover = sk_cover_add_locked(base, bytes, pc, pc_va);
        if (cover)
            sk_cover_hint_put_locked(cover);
        sk_cover_bounds_locked();
        sk_cover_write_end();
        if (cover)
            placed = cover->base;
    }
    else if (sk_covers[at].end - sk_covers[at].base < bytes)
    {
        sk_cover* live = &sk_covers[at];
        sk_pc_object* old = live->pc;
        sk_api->object_add_ref(pc);
        sk_cover_write_begin();
        live->end = base + bytes;
        live->pc_va = pc_va;
        live->pc = pc;
        ++live->users;
        sk_cover_hint_put_locked(live);
        sk_cover_bounds_locked();
        sk_cover_write_end();
        placed = live->base;
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        if (old)
            sk_api->object_release(old);
        return placed;
    }
    if (placed)
        InterlockedIncrement(&sk_page_cover_count);
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    return placed;
}

static bool sk_cover_conflicts(uint64_t base, uint64_t bytes)
{
    sk_window_table_enter();
    const int at = sk_cover_overlapping_locked(base, bytes);
    const bool conflict = at >= 0 && sk_covers[at].base != base;
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    return conflict;
}

static uint64_t sk_cover_reuse(uint64_t base, uint64_t bytes, sk_pc_object** pc, uint64_t* cover_bytes)
{
    sk_window_table_enter();
    const int at = sk_cover_containing_locked(base, bytes);
    uint64_t reused = 0;
    if (at >= 0)
    {
        sk_api->object_add_ref(sk_covers[at].pc);
        ++sk_covers[at].users;
        reused = sk_covers[at].base;
        *pc = sk_covers[at].pc;
        if (cover_bytes)
            *cover_bytes = sk_covers[at].end - sk_covers[at].base;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    return reused;
}

static sk_pc_object* sk_cover_pc_for(uint64_t address, uint64_t* base)
{
    sk_pc_object* pc = nullptr;
    uint64_t cover_base = 0;
    sk_window_table_enter();
    const int at = sk_cover_containing_locked(address, 1);
    if (at >= 0)
    {
        pc = sk_covers[at].pc;
        cover_base = sk_covers[at].base;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    *base = cover_base;
    return pc;
}

static void sk_arena_page_release_entry(void* target)
{
    const uint64_t base = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(target));
    sk_window_table_enter();
    const int at = sk_cover_index_locked(base);
    if (at < 0)
    {
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        return;
    }
    sk_cover* cover = &sk_covers[at];
    if (cover->users)
        --cover->users;
    if (!cover->users && cover->pc)
    {
        sk_pc_object* pc = cover->pc;
        sk_cover_write_begin();
        sk_cover_remove_locked(static_cast<uint32_t>(at));
        sk_cover_hints_rebuild_locked();
        sk_cover_write_end();
        InterlockedDecrement(&sk_page_cover_count);
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        if (pc)
            sk_api->object_release(pc);
        return;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_observe_external(uint64_t location, uint64_t extent, const D3D12_RESOURCE_DESC* desc)
{
    sk_kit_span span;
    const bool has_span = sk_span_of(location, &span);
    bool created = false;
    sk_window_table_enter();
    sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(location);
    if (!entry)
    {
        for (int i = 0; i < SK_ARENA_MAP_MAX; ++i)
        {
            if (!sk_arena_map[i].active)
            {
                entry = &sk_arena_map[i];
                memset(entry, 0, sizeof(*entry));
                entry->active = true;
                entry->base = location;
                created = true;
                break;
            }
        }
    }
    if (!entry)
    {
        ReleaseSRWLockExclusive(&sk_window_table_lock);
        sk_xbox_log("external binding registry: full, an out-of-arena location could not be classified");
        return;
    }
    if (extent > entry->bytes)
        entry->bytes = extent;
    if (has_span)
        sk_arena_map_apply_span_locked(entry, &span);
    if (desc)
        sk_arena_map_fill_desc(entry, *desc);
    if (entry->producer == SK_PRODUCER_UNKNOWN)
        entry->producer = SK_PRODUCER_EXTERNAL;
    if (!entry->pc)
        entry->path = SK_PATH_UNRESOLVED;
    entry->cache_dirty = true;
    ++entry->uses;
    const uint64_t span_base = entry->span_base;
    const uint64_t span_bytes = entry->span_bytes;
    const uint32_t format = entry->format;
    const uint32_t dimension = entry->dimension;
    const uint32_t layout = entry->layout;
    const uint64_t bytes = entry->bytes;
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    if (created)
    {
        char line[360];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "external binding: location=0x%llx extent=0x%llx span=0x%llx+0x%llx in_arena=%d mappable=%d fmt=%u dim=%u layout=%u path=unresolved",
            (unsigned long long)location, (unsigned long long)bytes, (unsigned long long)span_base, (unsigned long long)span_bytes,
            has_span && span.in_arena ? 1 : 0, has_span && span.mappable ? 1 : 0, format, dimension, layout);
        if (n > 0)
            sk_xbox_log(line);
    }
}

static void sk_arena_map_note_desc(uint64_t location, const D3D12_RESOURCE_DESC* desc)
{
    if (!desc)
        return;
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(location))
    {
        sk_arena_map_fill_desc(entry, *desc);
        ++entry->uses;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_mark_unfilled(uint64_t location, uint64_t dest)
{
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(location))
    {
        if (entry->unfilled_dest != dest)
        {
            entry->unfilled_dest = dest;
            entry->unfilled_copy_reported = false;
            entry->unfilled_bind_reported = false;
        }
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_report_unfilled_copy(uint64_t dest, uint32_t count, uint32_t increment, const char* when)
{
    if (!dest || !count || !increment)
        return;
    const uint64_t bytes = static_cast<uint64_t>(count) * increment;
    const uint64_t end = bytes > UINT64_MAX - dest ? UINT64_MAX : dest + bytes;
    sk_window_table_enter();
    for (int i = 0; i < SK_ARENA_MAP_MAX; ++i)
    {
        sk_arena_map_entry* entry = &sk_arena_map[i];
        if (!entry->active || entry->pc || !entry->unfilled_dest || entry->unfilled_copy_reported)
            continue;
        if (entry->unfilled_dest < dest || entry->unfilled_dest >= end)
            continue;
        entry->unfilled_copy_reported = true;
        char line[320];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "unfilled descriptor used: %s copies dest=0x%llx from an unresolved external binding location=0x%llx extent=0x%llx; the descriptor was not written",
            when, (unsigned long long)entry->unfilled_dest, (unsigned long long)entry->base, (unsigned long long)entry->bytes);
        if (n > 0)
            sk_xbox_log(line);
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_arena_map_report_unfilled_bind(const char* when)
{
    sk_window_table_enter();
    for (int i = 0; i < SK_ARENA_MAP_MAX; ++i)
    {
        sk_arena_map_entry* entry = &sk_arena_map[i];
        if (!entry->active || entry->pc || !entry->unfilled_dest || entry->unfilled_bind_reported)
            continue;
        entry->unfilled_bind_reported = true;
        char line[320];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "unfilled descriptor used: %s reached draw/dispatch/present with dest=0x%llx from an unresolved external binding location=0x%llx extent=0x%llx; the descriptor was not written",
            when, (unsigned long long)entry->unfilled_dest, (unsigned long long)entry->base, (unsigned long long)entry->bytes);
        if (n > 0)
            sk_xbox_log(line);
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static void sk_write_watch_report_all(const char* when)
{
    sk_window_table_enter();
    for (int i = 0; i < SK_ARENA_MAP_MAX; ++i)
    {
        sk_arena_map_entry* e = &sk_arena_map[i];
        if (e->pc && e->display_plane && e->page_words)
            sk_write_watch_report(e, when);
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static sk_arena_map_entry* sk_arena_map_lookup(uint64_t address)
{
    sk_window_table_enter();
    for (int i = 0; i < SK_ARENA_MAP_MAX; ++i)
    {
        sk_arena_map_entry* e = &sk_arena_map[i];
        if (e->active && e->pc && address >= e->base && address < e->base + e->bytes)
        {
            ReleaseSRWLockExclusive(&sk_window_table_lock);
            return e;
        }
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
    return nullptr;
}

static uint64_t sk_guest_to_pc(uint64_t address)
{
    if (!address || sk_page_cover_count == 0)
        return address;
    uint64_t pc = 0;
    uint64_t base = 0;
    for (int attempt = 0; attempt < 4; ++attempt)
    {
        const sk_cover_lookup state = sk_cover_find_read(address, &pc, &base);
        if (state == SK_COVER_LOOKUP_FOUND)
            return pc;
        if (state == SK_COVER_LOOKUP_ABSENT)
            return address;
    }
    AcquireSRWLockShared(&sk_window_table_lock);
    const sk_cover_lookup state = sk_cover_find_read(address, &pc, &base);
    ReleaseSRWLockShared(&sk_window_table_lock);
    return state == SK_COVER_LOOKUP_FOUND ? pc : address;
}

static void sk_arena_map_note_copy(uint64_t location, uint64_t bytes)
{
    sk_window_table_enter();
    if (sk_arena_map_entry* entry = sk_arena_map_find_exact_locked(location))
    {
        entry->copy_bytes += bytes;
        entry->cache_dirty = false;
    }
    ReleaseSRWLockExclusive(&sk_window_table_lock);
}

static bool sk_range_committed(uint64_t base, uint64_t bytes)
{
    if (!base || !bytes || bytes > UINT64_MAX - base)
        return false;
    uint64_t at = base;
    const uint64_t end = base + bytes;
    while (at < end)
    {
        MEMORY_BASIC_INFORMATION mbi;
        memset(&mbi, 0, sizeof(mbi));
        if (!VirtualQuery(reinterpret_cast<const void*>(at), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT || !mbi.RegionSize)
            return false;
        const uint64_t next = reinterpret_cast<uint64_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (next <= at)
            return false;
        at = next;
    }
    return true;
}

struct sk_xg_computer;

struct sk_xg_computer_vtable
{
    ULONG (__cdecl *add_ref)(sk_xg_computer*);
    ULONG (__cdecl *release)(sk_xg_computer*);
    void* get_layout;
    UINT64 (__cdecl *bytes)(sk_xg_computer*);
    void* alignment;
    void* mip_offset;
    void* offset;
    void* coordinate;
    void* copy_into;
    HRESULT (__cdecl *copy_from)(sk_xg_computer*, void*, UINT32, UINT32, UINT32, const void*, UINT32, UINT32);
};

struct sk_xg_computer
{
    const sk_xg_computer_vtable* vtable;
};

typedef HRESULT (__cdecl *sk_pfn_xg_create_texture_computer)(const void*, sk_xg_computer**);

static sk_pfn_xg_create_texture_computer sk_xg_create_texture_computer_fn(void)
{
    static sk_pfn_xg_create_texture_computer fn;
    static bool resolved;
    if (!resolved)
    {
        HMODULE xg = GetModuleHandleA("xg_xs.dll");
        if (xg)
            fn = reinterpret_cast<sk_pfn_xg_create_texture_computer>(GetProcAddress(xg, "XGCreateTextureComputer"));
        resolved = true;
    }
    return fn;
}

static bool sk_copy_external_to_dest(ID3D12Device* pDevice, uint64_t location, const D3D12_RESOURCE_DESC* src_desc, sk_pc_object* dest, bool dest_in_copy_dest, uint64_t* copied_out, uint64_t* guest_bytes_out)
{
    (*copied_out) = 0;
    (*guest_bytes_out) = 0;
    const bool is_buffer = src_desc->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER;
    if (src_desc->SampleDesc.Count > 1)
    {
        sk_xbox_log("external copy: MSAA source cannot be materialised into a single-sample copy yet");
        return false;
    }
    sk_xg_computer* computer = nullptr;
    uint64_t guest_bytes = src_desc->Width;
    if (!is_buffer)
    {
        sk_pfn_xg_create_texture_computer create_xg = sk_xg_create_texture_computer_fn();
        if (!create_xg)
        {
            sk_xbox_log("external copy: XGCreateTextureComputer is not available, no copy");
            return false;
        }
        if (FAILED(create_xg(src_desc, &computer)) || !computer)
        {
            sk_xbox_log("external copy: XGCreateTextureComputer failed for this desc, no copy");
            return false;
        }
        guest_bytes = computer->vtable->bytes(computer);
    }
    (*guest_bytes_out) = guest_bytes;
    const bool range_ok = guest_bytes && sk_range_committed(location, guest_bytes);
    if (!range_ok)
    {
        if (computer)
            computer->vtable->release(computer);
        sk_xbox_log("external copy: the guest range is not fully committed, no copy");
        return false;
    }
    const UINT mips = src_desc->MipLevels ? src_desc->MipLevels : 1;
    const UINT64 slice_count = src_desc->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? 1 : (src_desc->DepthOrArraySize ? src_desc->DepthOrArraySize : 1);
    const UINT64 subresource_count64 = is_buffer ? 1 : slice_count * mips;
    if (subresource_count64 > 512)
    {
        if (computer)
            computer->vtable->release(computer);
        sk_xbox_log("external copy: too many subresources for the stack footprint table, no copy");
        return false;
    }
    const UINT num_subresources = static_cast<UINT>(subresource_count64);
    D3D12_RESOURCE_DESC pc_desc = *src_desc;
    pc_desc.Alignment = 0;
    pc_desc.SampleDesc.Count = 1;
    pc_desc.Layout = is_buffer ? D3D12_TEXTURE_LAYOUT_ROW_MAJOR : D3D12_TEXTURE_LAYOUT_UNKNOWN;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT layouts[512];
    UINT rows[512] = {};
    UINT64 row_sizes[512] = {};
    UINT64 total_upload_bytes = guest_bytes;
    if (!is_buffer)
        sk_api->device_get_copyable_footprints(sk_pc_of(pDevice), &pc_desc, 0, num_subresources, 0, layouts, rows, row_sizes, &total_upload_bytes);
    if (!total_upload_bytes || total_upload_bytes == UINT64_MAX)
    {
        if (computer)
            computer->vtable->release(computer);
        sk_xbox_log("external copy: the PC device gives no upload footprint for this desc, no copy");
        return false;
    }
    D3D12_HEAP_PROPERTIES upload_props;
    memset(&upload_props, 0, sizeof(upload_props));
    upload_props.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC upload_desc;
    memset(&upload_desc, 0, sizeof(upload_desc));
    upload_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    upload_desc.Width = total_upload_bytes;
    upload_desc.Height = 1;
    upload_desc.DepthOrArraySize = 1;
    upload_desc.MipLevels = 1;
    upload_desc.SampleDesc.Count = 1;
    upload_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    sk_pc_object* upload = nullptr;
    sk_pc_object* queue = nullptr;
    sk_pc_object* alloc = nullptr;
    sk_pc_object* list = nullptr;
    sk_pc_object* fence = nullptr;
    HANDLE event = nullptr;
    bool ok = false;
    bool leak_gpu_objects = false;
    uint64_t copied = 0;
    for (;;)
    {
        if (FAILED(sk_api->device_create_committed_resource(sk_pc_of(pDevice), &upload_props, &upload_desc, 0, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, &upload)))
            break;
        void* mapped = nullptr;
        if (FAILED(sk_api->resource_map(upload, &mapped, nullptr)) || !mapped)
            break;
        bool copy_ok = true;
        if (is_buffer)
        {
            memcpy(mapped, reinterpret_cast<const void*>(location), static_cast<size_t>(guest_bytes));
            copied = guest_bytes;
        }
        else
        {
            for (UINT i = 0; i < num_subresources; ++i)
            {
                const UINT mip = mips ? i % mips : 0;
                const UINT mip_height = src_desc->Height >> mip ? src_desc->Height >> mip : 1;
                const UINT32 slice_pitch = static_cast<UINT32>(static_cast<uint64_t>(layouts[i].Footprint.RowPitch) * mip_height);
                void* linear = static_cast<unsigned char*>(mapped) + layouts[i].Offset;
                if (FAILED(computer->vtable->copy_from(computer, linear, 0, i, 0, reinterpret_cast<const void*>(location), layouts[i].Footprint.RowPitch, slice_pitch)))
                {
                    copy_ok = false;
                    break;
                }
                copied += row_sizes[i] * rows[i];
            }
        }
        sk_api->resource_unmap(upload, nullptr);
        if (!copy_ok)
            break;
        sk_pc_command_queue_desc queue_desc;
        memset(&queue_desc, 0, sizeof(queue_desc));
        if (FAILED(sk_api->device_create_command_queue(sk_pc_of(pDevice), &queue_desc, &queue)))
            break;
        if (FAILED(sk_api->device_create_command_allocator(sk_pc_of(pDevice), SK_PC_COMMAND_LIST_TYPE_DIRECT, &alloc)))
            break;
        if (FAILED(sk_api->device_create_command_list(sk_pc_of(pDevice), 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, &list)))
            break;
        if (FAILED(sk_api->device_create_fence(sk_pc_of(pDevice), 0, 0, &fence)))
            break;
        if (!is_buffer && !dest_in_copy_dest)
        {
            D3D12_RESOURCE_BARRIER barrier;
            memset(&barrier, 0, sizeof(barrier));
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(dest);
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_GENERIC_READ;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
            sk_api->list_resource_barrier(list, 1, &barrier);
        }
        if (is_buffer)
        {
            sk_api->list_copy_buffer_region(list, dest, 0, upload, 0, guest_bytes);
        }
        else
        {
            for (UINT i = 0; i < num_subresources; ++i)
            {
                D3D12_TEXTURE_COPY_LOCATION dst;
                D3D12_TEXTURE_COPY_LOCATION src;
                memset(&dst, 0, sizeof(dst));
                memset(&src, 0, sizeof(src));
                dst.pResource = reinterpret_cast<ID3D12Resource*>(dest);
                dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
                dst.SubresourceIndex = i;
                src.pResource = reinterpret_cast<ID3D12Resource*>(upload);
                src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
                src.PlacedFootprint = layouts[i];
                sk_api->list_copy_texture_region(list, &dst, 0, 0, 0, &src, nullptr);
            }
            D3D12_RESOURCE_BARRIER barrier;
            memset(&barrier, 0, sizeof(barrier));
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(dest);
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
            sk_api->list_resource_barrier(list, 1, &barrier);
        }
        if (FAILED(sk_api->list_close(list)))
            break;
        sk_api->queue_execute_command_lists(queue, 1, &list);
        if (FAILED(sk_api->queue_signal(queue, fence, 1)))
            break;
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event || FAILED(sk_api->fence_set_event_on_completion(fence, 1, event)))
        {
            leak_gpu_objects = true;
            break;
        }
        if (WaitForSingleObject(event, 30000) != WAIT_OBJECT_0)
        {
            sk_xbox_log("external copy: the GPU copy did not finish within 30 s; keeping the command objects alive");
            leak_gpu_objects = true;
            break;
        }
        ok = true;
        break;
    }
    if (event)
        CloseHandle(event);
    if (!leak_gpu_objects)
    {
        if (fence)
            sk_api->object_release(fence);
        if (list)
            sk_api->object_release(list);
        if (alloc)
            sk_api->object_release(alloc);
        if (queue)
            sk_api->object_release(queue);
        if (upload)
            sk_api->object_release(upload);
    }
    if (computer)
        computer->vtable->release(computer);
    if (ok)
        (*copied_out) = copied;
    return ok;
}

static bool sk_arena_map_entry_dirty(const sk_arena_map_entry* entry)
{
    for (uint32_t i = 0; i < entry->page_words; ++i)
    {
        if (sk_page_fold(reinterpret_cast<const unsigned char*>(entry->base) + static_cast<size_t>(i) * SK_WRITE_WATCH_PAGE, SK_WRITE_WATCH_PAGE) != entry->baseline[i])
            return true;
    }
    return false;
}

static void sk_refresh_external_entry(ID3D12Device* pDevice, uint64_t location, const D3D12_RESOURCE_DESC* desc)
{
    sk_arena_map_entry* entry = sk_arena_map_lookup(location);
    if (!entry || entry->path != SK_PATH_DEVICE_COPY || entry->producer != SK_PRODUCER_EXTERNAL)
        return;
    if (!entry->page_words)
    {
        sk_write_watch_baseline(entry);
        return;
    }
    if (!sk_arena_map_entry_dirty(entry))
        return;
    uint64_t copied = 0;
    uint64_t guest_bytes = 0;
    if (sk_copy_external_to_dest(pDevice, location, desc, entry->pc, false, &copied, &guest_bytes))
    {
        sk_arena_map_note_copy(location, copied);
        sk_write_watch_baseline(entry);
        char line[300];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "external binding refresh: location=0x%llx recopied %llu bytes after a guest write", (unsigned long long)location, (unsigned long long)copied);
        if (n > 0)
            sk_xbox_log(line);
    }
}

static sk_arena_map_entry* sk_materialize_copy_fallback(ID3D12Device* pDevice, uint64_t location, const D3D12_RESOURCE_DESC* pResourceDesc)
{
    const bool is_buffer = pResourceDesc->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER;
    D3D12_RESOURCE_DESC pc_desc = *pResourceDesc;
    pc_desc.Alignment = 0;
    pc_desc.SampleDesc.Count = 1;
    pc_desc.Layout = is_buffer ? D3D12_TEXTURE_LAYOUT_ROW_MAJOR : D3D12_TEXTURE_LAYOUT_UNKNOWN;
    D3D12_HEAP_PROPERTIES heap_properties;
    memset(&heap_properties, 0, sizeof(heap_properties));
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;
    sk_pc_object* dest = nullptr;
    HRESULT hr = sk_api->device_create_committed_resource(sk_pc_of(pDevice), &heap_properties, &pc_desc, (UINT)pc_desc.Flags,
        is_buffer ? (UINT)D3D12_RESOURCE_STATE_COMMON : (UINT)D3D12_RESOURCE_STATE_COPY_DEST, nullptr, &dest);
    if (FAILED(hr) || !dest)
    {
        char line[300];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "external copy: creating the device resource for location=0x%llx failed hr=0x%08lx, no descriptor", (unsigned long long)location, (unsigned long)hr);
        if (n > 0)
            sk_xbox_log(line);
        return nullptr;
    }
    uint64_t copied = 0;
    uint64_t guest_bytes = 0;
    if (!sk_copy_external_to_dest(pDevice, location, pResourceDesc, dest, !is_buffer, &copied, &guest_bytes))
    {
        sk_api->object_release(dest);
        return nullptr;
    }
    sk_arena_map_register(location, guest_bytes, dest, false);
    sk_arena_map_describe(location, pResourceDesc, SK_PRODUCER_EXTERNAL, SK_PATH_DEVICE_COPY);
    sk_arena_map_note_copy(location, copied);
    sk_arena_map_entry* entry = sk_arena_map_lookup(location);
    if (entry)
    {
        sk_write_watch_baseline(entry);
        char line[320];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "external binding: location=0x%llx guest_bytes=0x%llx copied=%llu path=device-copy pc=%p", (unsigned long long)location, (unsigned long long)guest_bytes, (unsigned long long)copied, static_cast<void*>(dest));
        if (n > 0)
            sk_xbox_log(line);
    }
    return entry;
}

static sk_pc_object* sk_materialize_copy_pc(ID3D12Device* pDevice, uint64_t location, const D3D12_RESOURCE_DESC* desc)
{
    sk_arena_map_entry* entry = sk_materialize_copy_fallback(pDevice, location, desc);
    return entry ? entry->pc : nullptr;
}

enum { SK_TEX_SUBRESOURCE_MAX = 32, SK_TEX_UPLOAD_MAX = 0x4000000 };

static void sk_materialize_counters(bool texture, bool ok)
{
    if (texture)
        InterlockedIncrement(ok ? &sk_mat_texture_ok : &sk_mat_texture_fail);
    else if (ok)
        InterlockedIncrement(&sk_mat_buffer_ok);
    char line[224];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "materialize: counters buffer_ok=%ld texture_ok=%ld texture_fail=%ld",
        (long)InterlockedCompareExchange(&sk_mat_buffer_ok, 0, 0), (long)InterlockedCompareExchange(&sk_mat_texture_ok, 0, 0), (long)InterlockedCompareExchange(&sk_mat_texture_fail, 0, 0));
    if (n > 0)
        sk_xbox_log(line);
}

static void sk_materialize_refuse_texture(uint64_t location, const char* why, uint64_t a, uint64_t b)
{
    char line[288];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "materialize: path=committed-copy refused: %s location=0x%llx a=0x%llx b=0x%llx", why, (unsigned long long)location, (unsigned long long)a, (unsigned long long)b);
    if (n > 0)
        sk_xbox_log(line);
    sk_materialize_counters(true, false);
}

struct sk_committed_copy
{
    HRESULT hr;
    uint64_t total;
    uint64_t copied;
    uint64_t cpu_ticks;
    uint64_t gpu_ticks;
    uint64_t verify_ticks;
    uint32_t subresources;
    int ran;
    int verified;
    const char* refuse;
    uint64_t refuse_a;
    uint64_t refuse_b;
};

static bool sk_verify_copy(void)
{
    static int state = -1;
    if (state < 0)
        state = GetEnvironmentVariableA("SK_VERIFY_COPY", nullptr, 0) > 0 ? 1 : 0;
    return state != 0;
}

static sk_pc_object* sk_committed_texture_copy(sk_pc_object* device, uint64_t location, const D3D12_RESOURCE_DESC* guest_desc,
    const D3D12_RESOURCE_DESC1* guest_desc1, uint32_t create_layout, D3D12_RESOURCE_STATES initial_state, const D3D12_CLEAR_VALUE* clear, sk_committed_copy* c)
{
    memset(c, 0, sizeof(*c));
    c->hr = E_FAIL;
    c->verified = -1;
    LARGE_INTEGER ms_cpu0, ms_cpu1, ms_gpu0, ms_gpu1, ms_ver0, ms_ver1;
    uint64_t ms_copied = 0;
    ms_cpu0.QuadPart = 0;
    ms_cpu1.QuadPart = 0;
    ms_gpu0.QuadPart = 0;
    ms_gpu1.QuadPart = 0;
    ms_ver0.QuadPart = 0;
    ms_ver1.QuadPart = 0;
    if (guest_desc->SampleDesc.Count > 1)
    {
        c->refuse = "MSAA source needs a per-sample copy";
        c->refuse_a = guest_desc->SampleDesc.Count;
        return nullptr;
    }
    const uint64_t slices = guest_desc->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? 1u : (uint64_t)guest_desc->DepthOrArraySize;
    const uint64_t count64 = (uint64_t)guest_desc->MipLevels * slices;
    if (count64 == 0 || count64 > SK_TEX_SUBRESOURCE_MAX)
    {
        c->refuse = "subresource count outside 1..32";
        c->refuse_a = count64;
        return nullptr;
    }
    const uint32_t count = (uint32_t)count64;
    c->subresources = count;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT layouts[SK_TEX_SUBRESOURCE_MAX];
    UINT rows[SK_TEX_SUBRESOURCE_MAX];
    UINT64 row_bytes[SK_TEX_SUBRESOURCE_MAX];
    memset(layouts, 0, sizeof(layouts));
    memset(rows, 0, sizeof(rows));
    memset(row_bytes, 0, sizeof(row_bytes));
    uint64_t total = 0;
    sk_api->device_get_copyable_footprints_xs(device, guest_desc, (uint32_t)guest_desc->Flags, 0, count, 0, layouts, rows, row_bytes, &total);
    c->total = total;
    if (!total || total == ~0ull || total > (uint64_t)SK_TEX_UPLOAD_MAX)
    {
        c->refuse = "footprint total outside 1..64 MiB";
        c->refuse_a = total;
        c->refuse_b = count;
        return nullptr;
    }
    sk_kit_window window;
    uint64_t available = 0;
    if (sk_window_of(location, &window) && location >= window.base && location < window.base + window.size)
        available = window.base + window.size - location;
    if (available < total)
    {
        c->refuse = "guest bytes available less than the footprint total";
        c->refuse_a = available;
        c->refuse_b = total;
        return nullptr;
    }

    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    props.Type = D3D12_HEAP_TYPE_DEFAULT;
    sk_pc_object* texture = nullptr;
    HRESULT hr;
    if (guest_desc1)
    {
        D3D12_RESOURCE_DESC1 local1 = *guest_desc1;
        local1.Alignment = 0;
        hr = sk_api->device_create_committed_resource3(device, &props, 0, &local1, (uint32_t)guest_desc->Flags, create_layout, clear, &texture);
    }
    else
    {
        D3D12_RESOURCE_DESC local = *guest_desc;
        if (local.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER)
            local.Alignment = 0;
        hr = sk_api->device_create_committed_resource(device, &props, &local, (uint32_t)guest_desc->Flags, (uint32_t)initial_state, clear, &texture);
    }

    D3D12_RESOURCE_DESC buffer_desc;
    memset(&buffer_desc, 0, sizeof(buffer_desc));
    buffer_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buffer_desc.Width = total;
    buffer_desc.Height = 1;
    buffer_desc.DepthOrArraySize = 1;
    buffer_desc.MipLevels = 1;
    buffer_desc.Format = DXGI_FORMAT_UNKNOWN;
    buffer_desc.SampleDesc.Count = 1;
    buffer_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    sk_pc_object* staging = nullptr;
    if (SUCCEEDED(hr))
    {
        D3D12_HEAP_PROPERTIES upload;
        memset(&upload, 0, sizeof(upload));
        upload.Type = D3D12_HEAP_TYPE_UPLOAD;
        hr = sk_api->device_create_committed_resource(device, &upload, &buffer_desc, 0, (uint32_t)D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, &staging);
    }
    void* staged = nullptr;
    if (SUCCEEDED(hr))
        hr = sk_api->resource_map(staging, &staged, nullptr);
    if (SUCCEEDED(hr) && staged)
    {
        QueryPerformanceCounter(&ms_cpu0);
        memcpy(staged, reinterpret_cast<const void*>(location), (size_t)total);
        QueryPerformanceCounter(&ms_cpu1);
        ms_copied = total;
    }

    sk_pc_object* readback = nullptr;
    if (SUCCEEDED(hr) && sk_verify_copy())
    {
        D3D12_HEAP_PROPERTIES rb_props;
        memset(&rb_props, 0, sizeof(rb_props));
        rb_props.Type = D3D12_HEAP_TYPE_READBACK;
        hr = sk_api->device_create_committed_resource(device, &rb_props, &buffer_desc, 0, (uint32_t)D3D12_RESOURCE_STATE_COPY_DEST, nullptr, &readback);
    }

    sk_pc_object* queue = nullptr;
    sk_pc_object* alloc = nullptr;
    sk_pc_object* list = nullptr;
    sk_pc_object* fence = nullptr;
    HANDLE ev = nullptr;
    if (SUCCEEDED(hr))
    {
        sk_pc_command_queue_desc qd;
        memset(&qd, 0, sizeof(qd));
        hr = sk_api->device_create_command_queue(device, &qd, &queue);
    }
    if (SUCCEEDED(hr))
        hr = sk_api->device_create_command_allocator(device, SK_PC_COMMAND_LIST_TYPE_DIRECT, &alloc);
    if (SUCCEEDED(hr))
        hr = sk_api->device_create_command_list(device, 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, &list);
    if (SUCCEEDED(hr))
        hr = sk_api->device_create_fence(device, 0, 0, &fence);
    if (SUCCEEDED(hr))
    {
        D3D12_RESOURCE_BARRIER barrier;
        memset(&barrier, 0, sizeof(barrier));
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(texture);
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = initial_state;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        sk_api->list_resource_barrier(list, 1, &barrier);
        for (uint32_t i = 0; i < count; ++i)
        {
            D3D12_TEXTURE_COPY_LOCATION dst;
            D3D12_TEXTURE_COPY_LOCATION src;
            memset(&dst, 0, sizeof(dst));
            memset(&src, 0, sizeof(src));
            dst.pResource = reinterpret_cast<ID3D12Resource*>(texture);
            dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            dst.SubresourceIndex = i;
            src.pResource = reinterpret_cast<ID3D12Resource*>(staging);
            src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            src.PlacedFootprint = layouts[i];
            sk_api->list_copy_texture_region(list, &dst, 0, 0, 0, &src, nullptr);
        }
        memset(&barrier, 0, sizeof(barrier));
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(texture);
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        sk_api->list_resource_barrier(list, 1, &barrier);
        for (uint32_t i = 0; i < count && readback; ++i)
        {
            D3D12_TEXTURE_COPY_LOCATION dst;
            D3D12_TEXTURE_COPY_LOCATION src;
            memset(&dst, 0, sizeof(dst));
            memset(&src, 0, sizeof(src));
            dst.pResource = reinterpret_cast<ID3D12Resource*>(readback);
            dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            dst.PlacedFootprint = layouts[i];
            src.pResource = reinterpret_cast<ID3D12Resource*>(texture);
            src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            src.SubresourceIndex = i;
            sk_api->list_copy_texture_region(list, &dst, 0, 0, 0, &src, nullptr);
        }
        memset(&barrier, 0, sizeof(barrier));
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(texture);
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
        barrier.Transition.StateAfter = initial_state;
        sk_api->list_resource_barrier(list, 1, &barrier);
        hr = sk_api->list_close(list);
    }
    bool ran = false;
    QueryPerformanceCounter(&ms_gpu0);
    if (SUCCEEDED(hr))
    {
        sk_api->queue_execute_command_lists(queue, 1, &list);
        if (SUCCEEDED(sk_api->queue_signal(queue, fence, 1)))
        {
            ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            if (ev && SUCCEEDED(sk_api->fence_set_event_on_completion(fence, 1, ev)))
                ran = WaitForSingleObject(ev, 30000) == WAIT_OBJECT_0;
        }
    }
    QueryPerformanceCounter(&ms_gpu1);
    int verified = -1;
    QueryPerformanceCounter(&ms_ver0);
    if (ran && readback && staged && sk_verify_copy())
    {
        void* back = nullptr;
        if (SUCCEEDED(sk_api->resource_map(readback, &back, nullptr)) && back)
        {
            bool same = true;
            for (uint32_t i = 0; i < count && same; ++i)
            {
                const uint64_t pitch = layouts[i].Footprint.RowPitch;
                const uint64_t row = row_bytes[i];
                for (UINT r = 0; r < rows[i]; ++r)
                {
                    const uint64_t at = layouts[i].Offset + (uint64_t)r * pitch;
                    if (row > pitch || at + row > total)
                    {
                        same = false;
                        break;
                    }
                    if (memcmp(reinterpret_cast<const char*>(back) + at, reinterpret_cast<const char*>(staged) + at, (size_t)row) != 0)
                    {
                        same = false;
                        break;
                    }
                }
            }
            verified = same ? 1 : 0;
            sk_api->resource_unmap(readback, nullptr);
        }
    }
    QueryPerformanceCounter(&ms_ver1);
    if (staged)
        sk_api->resource_unmap(staging, nullptr);
    if (ev)
        CloseHandle(ev);
    if (fence)
        sk_api->object_release(fence);
    if (list)
        sk_api->object_release(list);
    if (alloc)
        sk_api->object_release(alloc);
    if (queue)
        sk_api->object_release(queue);
    if (readback)
        sk_api->object_release(readback);
    if (staging)
        sk_api->object_release(staging);
    c->copied = ms_copied;
    c->cpu_ticks = ms_cpu1.QuadPart > ms_cpu0.QuadPart ? (uint64_t)(ms_cpu1.QuadPart - ms_cpu0.QuadPart) : 0;
    c->gpu_ticks = ms_gpu1.QuadPart > ms_gpu0.QuadPart ? (uint64_t)(ms_gpu1.QuadPart - ms_gpu0.QuadPart) : 0;
    c->verify_ticks = ms_ver1.QuadPart > ms_ver0.QuadPart ? (uint64_t)(ms_ver1.QuadPart - ms_ver0.QuadPart) : 0;
    c->ran = ran ? 1 : 0;
    c->verified = verified;
    c->hr = hr;
    if (FAILED(hr) || !texture || !ran)
    {
        if (texture)
            sk_api->object_release(texture);
        return nullptr;
    }
    return texture;
}

static sk_arena_map_entry* sk_materialize_committed_copy(sk_pc_object* device, uint64_t location, const D3D12_RESOURCE_DESC* guest_desc)
{
    sk_committed_copy c;
    sk_pc_object* texture = sk_committed_texture_copy(device, location, guest_desc, nullptr, 0, D3D12_RESOURCE_STATE_COMMON, nullptr, &c);
    if (!texture && c.refuse)
    {
        sk_materialize_refuse_texture(location, c.refuse, c.refuse_a, c.refuse_b);
        return nullptr;
    }
    char line[384];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "materialize: path=committed-copy location=0x%llx dim=%u fmt=%u layout=0x%x subresources=%u bytes=0x%llx create+copy hr=0x%08lx ran=%d verify=%d",
        (unsigned long long)location, (unsigned)guest_desc->Dimension, (unsigned)guest_desc->Format, (unsigned)guest_desc->Layout, c.subresources,
        (unsigned long long)c.total, (unsigned long)c.hr, c.ran, c.verified);
    if (n > 0)
        sk_xbox_log(line);
    sk_memstats_bind(c.total, c.copied, c.cpu_ticks, c.gpu_ticks, c.verify_ticks, 0);
    sk_memstats_maybe_emit();
    if (!texture)
    {
        sk_materialize_counters(true, false);
        return nullptr;
    }
    sk_materialize_counters(true, true);
    sk_arena_map_register(location, c.total, texture, false);
    return sk_arena_map_lookup(location);
}

static sk_arena_map_entry* sk_materialize_location(ID3D12Device* pDevice, uint64_t location, const D3D12_RESOURCE_DESC* pResourceDesc)
{
    sk_kit_window window;
    if (!sk_window_of(location, &window))
    {
        MEMORY_BASIC_INFORMATION mbi;
        memset(&mbi, 0, sizeof(mbi));
        if (!VirtualQuery(reinterpret_cast<const void*>(location), &mbi, sizeof(mbi)) || !mbi.AllocationBase || mbi.State != MEM_COMMIT)
        {
            sk_xbox_log("materialize: the location is not in a committed region, no window to adopt");
            sk_arena_map_observe_external(location, 1, pResourceDesc);
            return nullptr;
        }
        char line[320];
        const ULONG_PTR base = (ULONG_PTR)mbi.AllocationBase;
        if (!sk_window_adopt(base, mbi.RegionSize) || !sk_window_of(location, &window))
        {
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "materialize: xmem refused to adopt base=0x%llx size=0x%llx for location=0x%llx", (unsigned long long)base, (unsigned long long)mbi.RegionSize, (unsigned long long)location);
            if (n > 0)
                sk_xbox_log(line);
            sk_arena_map_observe_external(location, 1, pResourceDesc);
            return nullptr;
        }
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "materialize: adopted window index=%u base=0x%llx size=0x%llx for location=0x%llx", window.index, (unsigned long long)window.base, (unsigned long long)window.size, (unsigned long long)location);
        if (n > 0)
            sk_xbox_log(line);
    }
    D3D12_RESOURCE_DESC desc = *pResourceDesc;
    if (desc.Dimension != D3D12_RESOURCE_DIMENSION_BUFFER)
        return sk_materialize_committed_copy(sk_pc_of(pDevice), location, &desc);
    uint64_t offset = 0;
    sk_pc_object* heap = sk_arena_open_for(sk_pc_of(pDevice), location, &offset);
    if (!heap)
    {
        sk_xbox_log("materialize: the window holding this location is not GPU-visible, no resource");
        sk_arena_map_observe_external(location, 1, pResourceDesc);
        return nullptr;
    }
    const uint64_t asked_alignment = (uint64_t)desc.Alignment;
    if (desc.Width > 65536)
        desc.Alignment = 0;
    else if (desc.Alignment == 0 || desc.Alignment > 4096)
        desc.Alignment = 4096;
    uint64_t info[2] = {};
    sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), 1, 1, &desc, (uint64_t*)info);
    if (info[0] == 0xffffffffffffffffull)
    {
        char fline[224];
        const int fn = _snprintf_s(fline, sizeof(fline), _TRUNCATE, "materialize: the PC refuses the buffer desc (UINT64_MAX), committed copy instead location=0x%llx width=0x%llx align=0x%llx",
            (unsigned long long)location, (unsigned long long)desc.Width, (unsigned long long)desc.Alignment);
        if (fn > 0)
            sk_xbox_log(fline);
        return sk_materialize_committed_copy(sk_pc_of(pDevice), location, pResourceDesc);
    }
    sk_pc_object* resource = nullptr;
    HRESULT hr = sk_api->device_create_placed_resource(sk_pc_of(pDevice), heap, offset, &desc, (UINT)desc.Flags, (UINT)D3D12_RESOURCE_STATE_COMMON, 1, nullptr, &resource);
    char line[360];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "materialize: location=0x%llx offset=0x%llx (offset%%65536=%u) asked_alignment=0x%llx used_alignment=0x%llx pc_size=0x%llx pc_alignment=0x%llx create hr=0x%08lx",
        (unsigned long long)location, (unsigned long long)offset, (unsigned)(offset % 65536), (unsigned long long)asked_alignment, (unsigned long long)desc.Alignment,
        (unsigned long long)info[0], (unsigned long long)info[1], (unsigned long)hr);
    if (n > 0)
        sk_xbox_log(line);
    if (FAILED(hr) || !resource)
    {
        if (sk_arena_map_entry* copied = sk_materialize_copy_fallback(pDevice, location, pResourceDesc))
            return copied;
        sk_arena_map_observe_external(location, info[0] && info[0] != 0xffffffffffffffffULL ? info[0] : 1, pResourceDesc);
        return nullptr;
    }
    if (info[0] && info[0] != 0xffffffffffffffffULL)
        sk_memstats_bind(info[0], 0, 0, 0, 0, info[0]);
    sk_memstats_maybe_emit();
    sk_arena_map_register(location, info[0] && info[0] != 0xffffffffffffffffULL ? info[0] : 1, resource, false);
    sk_arena_map_describe(location, pResourceDesc, SK_PRODUCER_EXTERNAL, SK_PATH_ZERO_COPY);
    return sk_arena_map_lookup(location);
}

void D3DAPI sk_device_CreatePlacedRawShaderResourceViewX(ID3D12Device* pDevice, const D3D12_RESOURCE_DESC* pResourceDesc, const D3D12XBOX_SHADER_RESOURCE_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    if (!pDesc)
        return;
    sk_arena_map_entry* entry = sk_arena_map_lookup(pDesc->ResourceLocation);
    if (!entry && pResourceDesc)
        entry = sk_materialize_location(pDevice, pDesc->ResourceLocation, pResourceDesc);
    if (entry && pResourceDesc)
        sk_refresh_external_entry(pDevice, pDesc->ResourceLocation, pResourceDesc);
    sk_pc_object* view_pc = entry ? entry->pc : nullptr;
    uint64_t view_base = entry ? entry->base : 0;
    if (!view_pc)
        view_pc = sk_cover_pc_for(pDesc->ResourceLocation, &view_base);
    char line[320];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePlacedRawShaderResourceViewX: location=0x%llx fmt=%u dim=%u res_fmt=%u res_dim=%u -> %s dest=0x%llx [caller rva 0x%llx]",
        (unsigned long long)pDesc->ResourceLocation, (unsigned)pDesc->Format, (unsigned)pDesc->ViewDimension, pResourceDesc ? (unsigned)pResourceDesc->Format : 0u,
        pResourceDesc ? (unsigned)pResourceDesc->Dimension : 0u, view_pc ? "mapped to PC resource" : "NOT IN ARENA MAP, not written", (unsigned long long)DestDescriptor.ptr,
        (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
    if (n > 0)
        sk_xbox_log(line);
    if (!view_pc)
    {
        if (!pResourceDesc)
            sk_arena_map_observe_external(pDesc->ResourceLocation, 1, nullptr);
        sk_arena_map_mark_unfilled(pDesc->ResourceLocation, DestDescriptor.ptr);
        InterlockedIncrement(&sk_arena_map_logged_miss);
        return;
    }
    if (pResourceDesc)
        sk_arena_map_note_desc(pDesc->ResourceLocation, pResourceDesc);
    const uint64_t skew = pDesc->ResourceLocation - view_base;
    D3D12XBOX_SHADER_RESOURCE_VIEW_DESC local = *pDesc;
    if (skew)
    {
        const UINT stride = local.Buffer.StructureByteStride;
        const bool byte_offsets = stride == 0 && local.Format == DXGI_FORMAT_UNKNOWN;
        const bool raw = stride == 0 && local.Format == DXGI_FORMAT_R32_TYPELESS && (local.Buffer.Flags & D3D12_BUFFER_SRV_FLAG_RAW) != 0;
        const UINT element = stride ? stride : (raw ? 4 : sk_format_element_bytes(static_cast<uint32_t>(local.Format)));
        if (local.ViewDimension != D3D12_SRV_DIMENSION_BUFFER)
        {
            SK_LOG_ONCE("CreatePlacedRawShaderResourceViewX: a texture-dimension view at an offset inside the block keeps the block base, as main did");
        }
        else
        {
            if (!byte_offsets && (element == 0 || skew % element))
            {
                sk_xbox_log("CreatePlacedRawShaderResourceViewX: the view starts inside a placed page and its format cannot carry that offset, not written");
                sk_arena_map_mark_unfilled(pDesc->ResourceLocation, DestDescriptor.ptr);
                return;
            }
            local.Buffer.FirstElement += byte_offsets ? skew : skew / element;
        }
    }
    sk_api->device_create_shader_resource_view(sk_pc_of(pDevice), view_pc, &local.Format, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreatePlacedRawUnorderedAccessViewX(ID3D12Device* pDevice, const D3D12_RESOURCE_DESC* pResourceDesc, const D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    if (!pDesc)
        return;
    sk_arena_map_entry* entry = sk_arena_map_lookup(pDesc->ResourceLocation);
    if (!entry && pResourceDesc)
        entry = sk_materialize_location(pDevice, pDesc->ResourceLocation, pResourceDesc);
    if (entry && pResourceDesc)
        sk_refresh_external_entry(pDevice, pDesc->ResourceLocation, pResourceDesc);
    sk_pc_object* view_pc = entry ? entry->pc : nullptr;
    uint64_t view_base = entry ? entry->base : 0;
    if (!view_pc)
        view_pc = sk_cover_pc_for(pDesc->ResourceLocation, &view_base);
    char line[320];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePlacedRawUnorderedAccessViewX: location=0x%llx fmt=%u dim=%u res_fmt=%u res_dim=%u -> %s dest=0x%llx [caller rva 0x%llx]",
        (unsigned long long)pDesc->ResourceLocation, (unsigned)pDesc->Format, (unsigned)pDesc->ViewDimension, pResourceDesc ? (unsigned)pResourceDesc->Format : 0u,
        pResourceDesc ? (unsigned)pResourceDesc->Dimension : 0u, view_pc ? "mapped to PC resource" : "NOT IN ARENA MAP, not written", (unsigned long long)DestDescriptor.ptr,
        (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
    if (n > 0)
        sk_xbox_log(line);
    if (!view_pc)
    {
        if (!pResourceDesc)
            sk_arena_map_observe_external(pDesc->ResourceLocation, 1, nullptr);
        sk_arena_map_mark_unfilled(pDesc->ResourceLocation, DestDescriptor.ptr);
        InterlockedIncrement(&sk_arena_map_logged_miss);
        return;
    }
    if (pResourceDesc)
        sk_arena_map_note_desc(pDesc->ResourceLocation, pResourceDesc);
    const uint64_t skew = pDesc->ResourceLocation - view_base;
    D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC local = *pDesc;
    if (skew)
    {
        const UINT stride = local.Buffer.StructureByteStride;
        const bool byte_offsets = stride == 0 && local.Format == DXGI_FORMAT_UNKNOWN;
        const bool raw = stride == 0 && local.Format == DXGI_FORMAT_R32_TYPELESS && (local.Buffer.Flags & D3D12_BUFFER_UAV_FLAG_RAW) != 0;
        const UINT element = stride ? stride : (raw ? 4 : sk_format_element_bytes(static_cast<uint32_t>(local.Format)));
        if (local.ViewDimension != D3D12_UAV_DIMENSION_BUFFER)
        {
            SK_LOG_ONCE("CreatePlacedRawUnorderedAccessViewX: a texture-dimension view at an offset inside the block keeps the block base, as main did");
        }
        else
        {
            if (!byte_offsets && (element == 0 || skew % element))
            {
                sk_xbox_log("CreatePlacedRawUnorderedAccessViewX: the view starts inside a placed page and its format cannot carry that offset, not written");
                sk_arena_map_mark_unfilled(pDesc->ResourceLocation, DestDescriptor.ptr);
                return;
            }
            local.Buffer.FirstElement += byte_offsets ? skew : skew / element;
        }
    }
    sk_api->device_create_unordered_access_view(sk_pc_of(pDevice), view_pc, nullptr, &local.Format, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}


static void sk_x1_half_to_float(uint16_t h, float* out)
{
    const uint32_t sign = (uint32_t)(h >> 15) & 1u;
    const uint32_t exp = (uint32_t)(h >> 10) & 0x1fu;
    const uint32_t man = (uint32_t)h & 0x3ffu;
    float v;
    if (exp == 0)
        v = (float)man / 16777216.0f;
    else if (exp == 31)
        v = 65504.0f;
    else
        v = (1.0f + (float)man / 1024.0f) * (float)(1u << (exp - 15));
    (*out) = sign ? -v : v;
}

static int sk_x1_probe_pixel_match(const uint8_t* px, uint32_t fmt, const float* c)
{
    switch (fmt)
    {
    case 28:
        for (int i = 0; i < 4; ++i)
        {
            const float d = (float)px[i] / 255.0f;
            if (d < c[i] - 0.0025f || d > c[i] + 0.0025f)
                return 0;
        }
        return 1;
    case 87:
        for (int i = 0; i < 4; ++i)
        {
            const uint8_t bgra[4] = { 2, 1, 0, 3 };
            const float d = (float)px[bgra[i]] / 255.0f;
            if (d < c[i] - 0.0025f || d > c[i] + 0.0025f)
                return 0;
        }
        return 1;
    case 10:
        for (int i = 0; i < 4; ++i)
        {
            uint16_t h = 0;
            memcpy(&h, px + 2 * i, 2);
            float d = 0.0f;
            sk_x1_half_to_float(h, &d);
            if (d < c[i] - 0.001f || d > c[i] + 0.001f)
                return 0;
        }
        return 1;
    case 42:
        {
            uint32_t want = 0;
            uint32_t got = 0;
            memcpy(&want, c, 4);
            memcpy(&got, px, 4);
            return want == got ? 1 : 0;
        }
    default:
        return -1;
    }
}

static void sk_x1_clear_probe(sk_pc_object* device, const D3D12_RESOURCE_DESC* desc, uint32_t layout, const D3D12_CLEAR_VALUE* asked)
{
    static volatile LONG once = 0;
    if (desc->Width != 1280 || desc->Height != 720 || desc->MipLevels != 1 || desc->SampleDesc.Count != 1)
        return;
    if (InterlockedCompareExchange(&once, 1, 0) != 0)
        return;
    char line[300];
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp;
    UINT rows = 0;
    UINT64 row_bytes = 0;
    uint64_t total = 0;
    memset(&fp, 0, sizeof(fp));
    sk_api->device_get_copyable_footprints_xs(device, desc, (uint32_t)desc->Flags, 0, 1, 0, &fp, &rows, &row_bytes, &total);
    if (!total || total == ~0ull || total > (uint64_t)SK_TEX_UPLOAD_MAX)
    {
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePlacedResourceX1: clear+readback 1280x720 skipped footprint=0x%llx", (unsigned long long)total);
        if (n > 0)
            sk_xbox_log(line);
        return;
    }
    const D3D12_RESOURCE_STATES initial = (D3D12_RESOURCE_STATES)sk_api->resource_state_from_layout(layout);
    const float teal[4] = { 0.0f, 1.0f, 1.0f, 1.0f };
    const float* color = asked ? asked->Color : teal;
    D3D12_CLEAR_VALUE clear_value;
    memset(&clear_value, 0, sizeof(clear_value));
    clear_value.Format = desc->Format;
    for (int i = 0; i < 4; ++i)
        clear_value.Color[i] = color[i];
    D3D12_RESOURCE_DESC scratch = *desc;
    scratch.Alignment = 0;
    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    props.Type = D3D12_HEAP_TYPE_DEFAULT;
    sk_pc_object* texture = nullptr;
    HRESULT create_hr = sk_api->device_create_committed_resource(device, &props, &scratch, (uint32_t)desc->Flags, (uint32_t)initial, &clear_value, &texture);
    D3D12_HEAP_PROPERTIES props_readback;
    memset(&props_readback, 0, sizeof(props_readback));
    props_readback.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC buffer_desc;
    memset(&buffer_desc, 0, sizeof(buffer_desc));
    buffer_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buffer_desc.Width = total;
    buffer_desc.Height = 1;
    buffer_desc.DepthOrArraySize = 1;
    buffer_desc.MipLevels = 1;
    buffer_desc.Format = DXGI_FORMAT_UNKNOWN;
    buffer_desc.SampleDesc.Count = 1;
    buffer_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    sk_pc_object* back = nullptr;
    HRESULT hr = create_hr;
    if (SUCCEEDED(hr))
        hr = sk_api->device_create_committed_resource(device, &props_readback, &buffer_desc, 0, (uint32_t)D3D12_RESOURCE_STATE_COPY_DEST, nullptr, &back);
    if (FAILED(create_hr) && texture)
    {
        sk_api->object_release(texture);
        texture = nullptr;
    }
    sk_pc_descriptor_heap_desc heap_desc;
    memset(&heap_desc, 0, sizeof(heap_desc));
    heap_desc.Type = (uint32_t)D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    heap_desc.NumDescriptors = 1;
    sk_pc_object* heap = nullptr;
    if (SUCCEEDED(hr))
        hr = sk_api->device_create_descriptor_heap(device, &heap_desc, &heap);
    sk_cpu_descriptor_handle rtv;
    rtv.ptr = 0;
    if (SUCCEEDED(hr))
    {
        rtv = sk_api->heap_get_cpu_start(heap);
        sk_api->device_create_render_target_view(device, texture, nullptr, rtv);
    }
    sk_pc_object* queue = nullptr;
    sk_pc_object* alloc = nullptr;
    sk_pc_object* list = nullptr;
    sk_pc_object* fence = nullptr;
    if (SUCCEEDED(hr))
    {
        sk_pc_command_queue_desc qd;
        memset(&qd, 0, sizeof(qd));
        hr = sk_api->device_create_command_queue(device, &qd, &queue);
    }
    if (SUCCEEDED(hr))
        hr = sk_api->device_create_command_allocator(device, SK_PC_COMMAND_LIST_TYPE_DIRECT, &alloc);
    if (SUCCEEDED(hr))
        hr = sk_api->device_create_command_list(device, 0, SK_PC_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, &list);
    if (SUCCEEDED(hr))
        hr = sk_api->device_create_fence(device, 0, 0, &fence);
    if (SUCCEEDED(hr))
    {
        D3D12_RESOURCE_BARRIER barrier;
        memset(&barrier, 0, sizeof(barrier));
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(texture);
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = initial;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
        sk_api->list_resource_barrier(list, 1, &barrier);
        sk_api->list_clear_render_target_view(list, rtv, color, 0, nullptr);
        memset(&barrier, 0, sizeof(barrier));
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(texture);
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        sk_api->list_resource_barrier(list, 1, &barrier);
        D3D12_TEXTURE_COPY_LOCATION dst;
        D3D12_TEXTURE_COPY_LOCATION src;
        memset(&dst, 0, sizeof(dst));
        memset(&src, 0, sizeof(src));
        dst.pResource = reinterpret_cast<ID3D12Resource*>(back);
        dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        dst.PlacedFootprint = fp;
        src.pResource = reinterpret_cast<ID3D12Resource*>(texture);
        src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        src.SubresourceIndex = 0;
        sk_api->list_copy_texture_region(list, &dst, 0, 0, 0, &src, nullptr);
        memset(&barrier, 0, sizeof(barrier));
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = reinterpret_cast<ID3D12Resource*>(texture);
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
        barrier.Transition.StateAfter = initial;
        sk_api->list_resource_barrier(list, 1, &barrier);
        hr = sk_api->list_close(list);
    }
    int uniform = -1;
    int match = -1;
    uint32_t first = 0;
    if (SUCCEEDED(hr))
    {
        sk_api->queue_execute_command_lists(queue, 1, &list);
        HANDLE ev = nullptr;
        bool ran = false;
        if (SUCCEEDED(sk_api->queue_signal(queue, fence, 1)))
        {
            ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            if (ev && SUCCEEDED(sk_api->fence_set_event_on_completion(fence, 1, ev)))
                ran = WaitForSingleObject(ev, 30000) == WAIT_OBJECT_0;
        }
        void* mapped = nullptr;
        if (ran && SUCCEEDED(sk_api->resource_map(back, &mapped, nullptr)) && mapped)
        {
            const uint32_t per_pixel = desc->Format == 10 ? 8u : 4u;
            const uint8_t* base = static_cast<const uint8_t*>(mapped) + fp.Offset;
            const uint64_t pixels = (uint64_t)desc->Width * desc->Height;
            uniform = 1;
            for (uint64_t i = 1; i < pixels && uniform; ++i)
            {
                const uint8_t* px = base + i * per_pixel;
                if (memcmp(px, base, per_pixel) != 0)
                    uniform = 0;
            }
            memcpy(&first, base, 4);
            match = sk_x1_probe_pixel_match(base, (uint32_t)desc->Format, color);
            sk_api->resource_unmap(back, nullptr);
        }
        if (ev)
            CloseHandle(ev);
    }
    if (fence)
        sk_api->object_release(fence);
    if (list)
        sk_api->object_release(list);
    if (alloc)
        sk_api->object_release(alloc);
    if (queue)
        sk_api->object_release(queue);
    if (heap)
        sk_api->object_release(heap);
    if (back)
        sk_api->object_release(back);
    if (texture)
        sk_api->object_release(texture);
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "CreatePlacedResourceX1: clear+readback 1280x720 fmt=%u asked=%d clear=(%.3f,%.3f,%.3f,%.3f) uniform=%d match=%d first=0x%08x bytes=0x%llx create hr=0x%08lx run hr=0x%08lx",
        (unsigned)desc->Format, asked ? 1 : 0, color[0], color[1], color[2], color[3], uniform, match, first, (unsigned long long)total, (unsigned long)create_hr, (unsigned long)hr);
    if (n > 0)
        sk_xbox_log(line);
}

HRESULT D3DAPI sk_device_CreatePlacedResourceX1(ID3D12Device11* pDevice, D3D12_GPU_VIRTUAL_ADDRESS ResourceLocation, const D3D12_RESOURCE_DESC1* pDesc, D3D12_BARRIER_LAYOUT InitialLayout,
    const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!sk_iid_is_resource(riid))
        return E_NOINTERFACE;
    if (!pDesc)
        return E_INVALIDARG;
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = pDesc->Dimension;
    desc.Alignment = pDesc->Alignment;
    desc.Width = pDesc->Width;
    desc.Height = pDesc->Height;
    desc.DepthOrArraySize = pDesc->DepthOrArraySize;
    desc.MipLevels = pDesc->MipLevels;
    desc.Format = pDesc->Format;
    desc.SampleDesc = pDesc->SampleDesc;
    desc.Layout = pDesc->Layout;
    desc.Flags = pDesc->Flags;
    HRESULT hr = sk_check_resource_desc_for_copy(&desc);
    if (FAILED(hr))
        return hr;
    sk_kit_window window;
    sk_region_view region;
    bool adopted = false;
    const char* claim_reason = nullptr;
    if (!sk_window_claim(ResourceLocation, &window, &region, &claim_reason, &adopted))
    {
        sk_x1_refuse_note(claim_reason, ResourceLocation, &desc, &region, 0xffffffffu, __builtin_return_address(0));
        return E_FAIL;
    }
    if (adopted)
    {
        char line[380];
        const sk_adopt_stats stats = sk_adopt_counters();
        const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "CreatePlacedResourceX1: adopted window index=%u base=0x%llx size=0x%llx for location=0x%llx region state=0x%lx type=0x%lx adopt live=%u regions=%u windows=%u released=%u",
            window.index, (unsigned long long)window.base, (unsigned long long)window.size, (unsigned long long)ResourceLocation,
            (unsigned long)region.state, (unsigned long)region.type, stats.live, stats.regions, stats.windows, stats.released);
        if (n > 0)
            sk_xbox_log(line);
    }
    if (pDesc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER)
    {
        D3D12_RESOURCE_DESC1 local = *pDesc;
        local.Alignment = 0;
        sk_committed_copy c;
        memset(&c, 0, sizeof(c));
        c.hr = E_FAIL;
        c.verified = -1;
        sk_pc_object* texture = nullptr;
        const char* cause = nullptr;
        if (pDesc->SampleDesc.Count > 1)
            cause = "MSAA";
        else
        {
            texture = sk_committed_texture_copy(sk_pc_of(pDevice), ResourceLocation, &desc, &local, (UINT)InitialLayout,
                (D3D12_RESOURCE_STATES)sk_api->resource_state_from_layout((uint32_t)InitialLayout), pOptimizedClearValue, &c);
            if (!texture)
                cause = c.refuse ? c.refuse : "copy failed";
        }
        if (texture)
            hr = c.hr;
        else
        {
            D3D12_HEAP_PROPERTIES props;
            memset(&props, 0, sizeof(props));
            props.Type = D3D12_HEAP_TYPE_DEFAULT;
            hr = sk_api->device_create_committed_resource3(sk_pc_of(pDevice), &props, 0, &local, (UINT)pDesc->Flags, (UINT)InitialLayout, pOptimizedClearValue, &texture);
        }
        char line[360];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "CreatePlacedResourceX1: path=device-committed dim=%u fmt=%u %llux%u offset=0x%llx hr=0x%08lx copied=0x%llx subresources=%u cpu_ms=%.3f gpu_ms=%.3f verify_ms=%.3f ran=%d verify=%d clear=%d cause=%s [caller rva 0x%llx]",
            (unsigned)pDesc->Dimension, (unsigned)pDesc->Format, (unsigned long long)pDesc->Width, (unsigned)pDesc->Height, (unsigned long long)ResourceLocation,
            (unsigned long)hr, (unsigned long long)c.copied, c.subresources, sk_ms_ms(c.cpu_ticks), sk_ms_ms(c.gpu_ticks), sk_ms_ms(c.verify_ticks),
            c.ran, c.verified, pOptimizedClearValue ? 1 : 0, cause ? cause : "none", (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
        if (n > 0)
            sk_xbox_log(line);
        if (FAILED(hr) || !texture)
        {
            if (texture)
                sk_api->object_release(texture);
            return FAILED(hr) ? hr : E_FAIL;
        }
        sk_memstats_bind(c.total, c.copied, c.cpu_ticks, c.gpu_ticks, c.verify_ticks, 0);
        sk_memstats_maybe_emit();
        sk_x1_clear_probe(sk_pc_of(pDevice), &desc, (uint32_t)InitialLayout, pOptimizedClearValue);
        hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, texture, ppvResource);
        if (SUCCEEDED(hr))
        {
            sk_wrap* w = sk_wrap_of(*ppvResource);
            w->xs_flags = (UINT)pDesc->Flags;
            w->arena_address = ResourceLocation;
            uint64_t bytes = c.total;
            if (!bytes)
            {
                uint64_t info[2] = { 0, 0 };
                sk_api->device_get_resource_allocation_info(sk_pc_of(pDevice), 1, 1, &desc, info);
                bytes = info[0];
            }
            if (!bytes || bytes == 0xffffffffffffffffull)
                bytes = desc.Width * desc.Height * desc.DepthOrArraySize * (uint64_t)desc.SampleDesc.Count * 16u;
            sk_arena_map_register(ResourceLocation, bytes, texture, false);
        }
        return hr;
    }
    uint64_t offset = 0;
    sk_pc_object* arena_heap = sk_arena_open_for(sk_pc_of(pDevice), ResourceLocation, &offset);
    if (!arena_heap)
    {
        sk_region_view view;
        if (!sk_region_of(window.base, &view))
            memset(&view, 0, sizeof(view));
        sk_x1_refuse_note("the window holding ResourceLocation is not GPU-visible (heap open, GPU alias probe, or the device window table refused it)", ResourceLocation, &desc, &view, window.index, __builtin_return_address(0));
        return E_FAIL;
    }
    const uint64_t skew = offset & (SK_PLACE_GRANULE - 1);
    const uint64_t page_guest = ResourceLocation - skew;
    const uint64_t page_offset = offset - skew;
    const uint64_t span = skew + pDesc->Width;
    const char* path = "window-placed";
    sk_pc_object* resource = nullptr;
    uint64_t placed_page = 0;
    uint64_t placed_bytes = pDesc->Width;
    int reused = 0;
    {
        sk_pc_object* covered = nullptr;
        uint64_t cover_bytes = 0;
        const uint64_t cover_base = sk_cover_reuse(page_guest, span, &covered, &cover_bytes);
        if (cover_base)
        {
            resource = covered;
            placed_page = cover_base;
            placed_bytes = cover_bytes;
            reused = 1;
            hr = S_OK;
            path = "window-placed covered";
        }
    }
    if (!reused)
    {
        D3D12_RESOURCE_DESC1 local = *pDesc;
        const uint64_t room = window.size - page_offset;
        uint64_t cover_bytes = (span + SK_PLACE_GRANULE - 1) & ~(uint64_t)(SK_PLACE_GRANULE - 1);
        if (cover_bytes > room)
            cover_bytes = room;
        if (cover_bytes < span)
        {
            sk_x1_refuse_note("the window page cannot hold an unaligned buffer", ResourceLocation, &desc, &region, window.index, __builtin_return_address(0));
            return E_INVALIDARG;
        }
        local.Width = cover_bytes;
        local.Alignment = 0;
        placed_bytes = cover_bytes;
        path = skew ? "window-placed page" : "window-placed";
        if (sk_cover_conflicts(page_guest, span))
        {
            sk_x1_refuse_note("the page already holds a placement that does not cover this buffer", ResourceLocation, &desc, &region, window.index, __builtin_return_address(0));
            return E_INVALIDARG;
        }
        hr = sk_api->device_create_placed_resource1(sk_pc_of(pDevice), arena_heap, page_offset, &local, (UINT)pDesc->Flags, (UINT)InitialLayout, pOptimizedClearValue, &resource);
        if (SUCCEEDED(hr) && resource)
            placed_page = sk_cover_place(page_guest, cover_bytes, resource);
        if (SUCCEEDED(hr) && !placed_page)
        {
            sk_xbox_log("CreatePlacedResourceX1: the page registry refused the placement, the resource is released");
            hr = E_FAIL;
        }
    }
    {
        char line[420];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "CreatePlacedResourceX1: path=%s dim=%u offset=0x%llx skew=0x%llx page=0x%llx placed=0x%llx hr=0x%08lx reused=%d copied=0 width=0x%llx window=%u layout=%d",
            path, (unsigned)pDesc->Dimension, (unsigned long long)offset, (unsigned long long)skew, (unsigned long long)page_guest,
            (unsigned long long)placed_bytes, (unsigned long)hr, reused, (unsigned long long)pDesc->Width, window.index, (int)InitialLayout);
        if (n > 0)
            sk_xbox_log(line);
    }
    if (FAILED(hr) || !resource)
    {
        if (placed_page)
            sk_arena_page_release_entry(reinterpret_cast<void*>(static_cast<uintptr_t>(placed_page)));
        if (resource)
            sk_api->object_release(resource);
        return FAILED(hr) ? hr : E_FAIL;
    }
    hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
    if (SUCCEEDED(hr))
    {
        sk_wrap* w = sk_wrap_of(*ppvResource);
        w->xs_flags = (UINT)pDesc->Flags;
        w->arena_address = ResourceLocation;
        w->arena_skew = skew;
        w->guest_bytes = pDesc->Width;
        w->guest_placed = 1;
        w->arena_page = reinterpret_cast<void*>(static_cast<uintptr_t>(placed_page));
    }
    else if (placed_page)
        sk_arena_page_release_entry(reinterpret_cast<void*>(static_cast<uintptr_t>(placed_page)));
    return hr;
}

void D3DAPI sk_list_SyncTopOfPipeX(ID3D12GraphicsCommandList6* pCommandList, D3D12XBOX_SYNC_FLAGS SyncFlags, D3D12XBOX_SYNC_CONTROL_FLAGS ControlFlags, D3D12_GPU_VIRTUAL_ADDRESS BaseAddress, SIZE_T SizeInBytes)
{
    (void)SyncFlags;
    (void)ControlFlags;
    (void)BaseAddress;
    (void)SizeInBytes;
    sk_api->list_global_barrier(sk_pc_of(pCommandList), 1, 1);
}

void D3DAPI sk_list_SyncBottomOfPipeX(ID3D12GraphicsCommandList6* pCommandList, D3D12XBOX_SYNC_FLAGS SyncFlags, D3D12XBOX_SYNC_CONTROL_FLAGS ControlFlags, D3D12_GPU_VIRTUAL_ADDRESS BaseAddress, SIZE_T SizeInBytes)
{
    (void)SyncFlags;
    (void)ControlFlags;
    (void)BaseAddress;
    (void)SizeInBytes;
    sk_api->list_global_barrier(sk_pc_of(pCommandList), 1, 1);
}

static_assert(D3D12_BARRIER_LAYOUT_UNDEFINED == 0xffffffff && D3D12_BARRIER_LAYOUT_COMMON == 0 && D3D12_BARRIER_LAYOUT_COPY_DEST == 8
    && D3D12_BARRIER_LAYOUT_RENDER_TARGET == 2, "layout values passed to CreateCommittedResource3");

enum { SK_DISPLAY_PLANE_ATTRIBUTES = 0x30808000, SK_DISPLAY_PLANE_PAGE = 0x200000, SK_DISPLAY_PLANE_BYTES_PER_PIXEL_GUESS = 4 };

static uint64_t sk_display_plane_bytes(ID3D12Device10* device, const D3D12_RESOURCE_DESC1* desc)
{
    uint64_t info[2] = {};
    sk_api->device_get_resource_allocation_info(sk_pc_of(device), 1, 1, desc, info);
    const uint64_t console_bytes = desc->Width * desc->Height * desc->DepthOrArraySize * SK_DISPLAY_PLANE_BYTES_PER_PIXEL_GUESS;
    const uint64_t pages = (console_bytes + SK_DISPLAY_PLANE_PAGE - 1) / SK_DISPLAY_PLANE_PAGE;
    char line[260];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "display plane size: pc_allocation=0x%llx console_plane(w*h*4)=0x%llx -> XMemAlloc bytes=0x%llx (%llu pages of 2 MiB)",
        (unsigned long long)info[0], (unsigned long long)console_bytes, (unsigned long long)(pages * SK_DISPLAY_PLANE_PAGE), (unsigned long long)pages);
    if (n > 0)
        sk_xbox_log(line);
    return pages * SK_DISPLAY_PLANE_PAGE;
}

static HRESULT sk_create_display_resource_in_scope(ID3D12Device10* device, const D3D12_RESOURCE_DESC1* desc, D3D12_BARRIER_LAYOUT layout, const D3D12_CLEAR_VALUE* clear, sk_pc_object** out_resource, uint64_t* out_arena)
{
    (*out_resource) = nullptr;
    (*out_arena) = 0;
    sk_write_watch_report_all("before next display plane");
    const uint64_t bytes = sk_display_plane_bytes(device, desc);
    void* block = sk_xmem_alloc(static_cast<size_t>(bytes), SK_DISPLAY_PLANE_ATTRIBUTES);
    const uint64_t base = reinterpret_cast<uint64_t>(block);
    char line[300];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "display plane XMemAlloc(bytes=0x%llx, 0x%08x) -> block=0x%llx (identity block: the scope cursor moves, pixels live in a PC texture)",
        (unsigned long long)bytes, SK_DISPLAY_PLANE_ATTRIBUTES, (unsigned long long)base);
    if (n > 0)
        sk_xbox_log(line);
    if (!block)
    {
        sk_xbox_log("CreateCommittedResource3(ALLOW_DISPLAY): XMemAlloc for the display plane identity block failed, E_FAIL");
        return E_FAIL;
    }
    sk_pc_object* resource = nullptr;
    D3D12_HEAP_PROPERTIES heap_properties;
    memset(&heap_properties, 0, sizeof(heap_properties));
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;
    const HRESULT hr = sk_api->device_create_committed_resource3(sk_pc_of(device), &heap_properties, 0, desc, (UINT)desc->Flags, (UINT)layout, clear, &resource);
    if (FAILED(hr))
    {
        n = _snprintf_s(line, sizeof(line), _TRUNCATE, "display plane: PC committed texture failed hr=0x%08lx, releasing the identity block", (unsigned long)hr);
        if (n > 0)
            sk_xbox_log(line);
        sk_xmem_free(block, SK_DISPLAY_PLANE_ATTRIBUTES);
        return hr;
    }
    sk_arena_map_register(base, bytes, resource, true);
    D3D12_RESOURCE_DESC display_desc;
    memset(&display_desc, 0, sizeof(display_desc));
    display_desc.Dimension = desc->Dimension;
    display_desc.Alignment = desc->Alignment;
    display_desc.Width = desc->Width;
    display_desc.Height = desc->Height;
    display_desc.DepthOrArraySize = desc->DepthOrArraySize;
    display_desc.MipLevels = desc->MipLevels;
    display_desc.Format = desc->Format;
    display_desc.SampleDesc = desc->SampleDesc;
    display_desc.Layout = desc->Layout;
    display_desc.Flags = desc->Flags;
    sk_arena_map_describe(base, &display_desc, SK_PRODUCER_DISPLAY, SK_PATH_DEVICE_COPY);
    if (sk_arena_map_entry* mapped = sk_arena_map_lookup(base))
        sk_write_watch_baseline(mapped);
    n = _snprintf_s(line, sizeof(line), _TRUNCATE, "display plane mapped: arena=0x%llx bytes=0x%llx -> pc resource=%p hr=0x%08lx", (unsigned long long)base, (unsigned long long)bytes,
        static_cast<void*>(resource), (unsigned long)S_OK);
    if (n > 0)
        sk_xbox_log(line);
    (*out_resource) = resource;
    (*out_arena) = base;
    return S_OK;
}

HRESULT D3DAPI sk_device_CreateCommittedResource3(ID3D12Device10* pDevice, const D3D12_HEAP_PROPERTIES* pHeapProperties, D3D12_HEAP_FLAGS HeapFlags, const D3D12_RESOURCE_DESC1* pDesc,
    D3D12_BARRIER_LAYOUT InitialLayout, const D3D12_CLEAR_VALUE* pOptimizedClearValue, ID3D12ProtectedResourceSession* pProtectedSession, UINT32 NumCastableFormats,
    DXGI_FORMAT* pCastableFormats, REFIID riidResource, void** ppvResource)
{
    if (!ppvResource)
        return E_POINTER;
    (*ppvResource) = nullptr;
    if (!sk_iid_is_resource(riidResource))
        return E_NOINTERFACE;
    if (!pDesc || !pHeapProperties)
        return E_INVALIDARG;
    if (pProtectedSession)
    {
        sk_stub_log("CreateCommittedResource3: protected resource sessions are not wired, E_NOTIMPL", __builtin_return_address(0));
        return E_NOTIMPL;
    }
    if (NumCastableFormats)
    {
        sk_stub_log("CreateCommittedResource3: castable formats are not wired, E_NOTIMPL", __builtin_return_address(0));
        return E_NOTIMPL;
    }
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = pDesc->Dimension;
    desc.Alignment = pDesc->Alignment;
    desc.Width = pDesc->Width;
    desc.Height = pDesc->Height;
    desc.DepthOrArraySize = pDesc->DepthOrArraySize;
    desc.MipLevels = pDesc->MipLevels;
    desc.Format = pDesc->Format;
    desc.SampleDesc = pDesc->SampleDesc;
    desc.Layout = pDesc->Layout;
    desc.Flags = pDesc->Flags;
    HRESULT hr = sk_check_resource_desc_for_copy(&desc);
    if (FAILED(hr))
        return hr;
    if (desc.SampleDesc.Count > 1)
    {
        char msaa_line[256];
        int msaa_n = _snprintf_s(msaa_line, sizeof(msaa_line), _TRUNCATE, "CreateCommittedResource3: MSAA resource on a device heap samples=%u fmt=%u flags=0x%x w=%llu h=%u [caller rva 0x%llx]",
            (unsigned)desc.SampleDesc.Count, (unsigned)desc.Format, (unsigned)desc.Flags,
            (unsigned long long)desc.Width, (unsigned)desc.Height, (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
        if (msaa_n > 0)
            sk_xbox_log(msaa_line);
    }
    sk_pc_object* resource = nullptr;
    uint64_t arena_address = 0;
    if ((HeapFlags & D3D12_HEAP_FLAG_ALLOW_DISPLAY) != 0)
        hr = sk_create_display_resource_in_scope(pDevice, pDesc, InitialLayout, pOptimizedClearValue, &resource, &arena_address);
    else
    {
        hr = sk_api->device_create_committed_resource3(sk_pc_of(pDevice), pHeapProperties, (UINT)HeapFlags, pDesc, (UINT)pDesc->Flags, (UINT)InitialLayout, pOptimizedClearValue, &resource);
        if (SUCCEEDED(hr))
        {
            static volatile LONG reported;
            if (InterlockedCompareExchange(&reported, 1, 0) == 0)
                sk_write_watch_report_all("after first non-display committed resource (boot passed the display planes)");
        }
    }
    {
        char line[360];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreateCommittedResource3: hr=0x%08lx heap_type=%d heap_flags=0x%x flags=0x%x layout=%u dim=%d fmt=%u w=%llu h=%u d=%u mips=%u samples=%u arena=0x%llx [caller rva 0x%llx]",
            (unsigned long)hr, (int)pHeapProperties->Type, (unsigned)HeapFlags, (unsigned)pDesc->Flags, (unsigned)InitialLayout, (int)pDesc->Dimension, (unsigned)pDesc->Format,
            (unsigned long long)pDesc->Width, (unsigned)pDesc->Height, (unsigned)pDesc->DepthOrArraySize, (unsigned)pDesc->MipLevels, (unsigned)pDesc->SampleDesc.Count, (unsigned long long)arena_address,
            (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
        if (n > 0)
            sk_xbox_log(line);
    }
    if (FAILED(hr))
        return hr;
    hr = sk_create_child(pDevice, SK_KIND_RESOURCE, sizeof(ID3D12Resource), &sk_resource_table, resource, ppvResource);
    if (SUCCEEDED(hr))
    {
        sk_wrap_of(*ppvResource)->xs_flags = (UINT)pDesc->Flags;
        sk_wrap_of(*ppvResource)->arena_address = arena_address;
    }
    return hr;
}

enum { SK_PAGE_POOLS_MAX = 64, SK_PAGE_POOL_HANDLE_TAG = 0x50504c00 };

struct sk_page_pool
{
    uint64_t address;
    uint64_t bytes;
    uint64_t allocation_base;
    uint64_t region_size;
    bool active;
};

static sk_page_pool sk_page_pools[SK_PAGE_POOLS_MAX];

HRESULT D3DAPI sk_device_RegisterPagePoolX(ID3D12Device* pDevice, D3D12_GPU_VIRTUAL_ADDRESS PagePoolAddress, UINT PagePoolPageCount, HANDLE* pPagePoolHandle)
{
    if (!pPagePoolHandle)
        return E_POINTER;
    (*pPagePoolHandle) = nullptr;
    if (!PagePoolAddress || !PagePoolPageCount)
        return E_INVALIDARG;
    MEMORY_BASIC_INFORMATION mbi;
    memset(&mbi, 0, sizeof(mbi));
    const SIZE_T queried = VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(PagePoolAddress)), &mbi, sizeof(mbi));
    const uint64_t allocation_base = queried ? reinterpret_cast<uint64_t>(mbi.AllocationBase) : 0;
    const uint64_t region_size = queried ? static_cast<uint64_t>(mbi.RegionSize) : 0;
    const uint64_t bytes = static_cast<uint64_t>(PagePoolPageCount) * 0x10000ull;
    char line[320];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "RegisterPagePoolX: address=0x%llx pages=%u queried=%llu state=0x%lx type=0x%lx allocation_base=0x%llx region_size=0x%llx [caller rva 0x%llx]",
        (unsigned long long)PagePoolAddress, (unsigned)PagePoolPageCount, (unsigned long long)queried, (unsigned long)(queried ? mbi.State : 0), (unsigned long)(queried ? mbi.Type : 0),
        (unsigned long long)allocation_base, (unsigned long long)region_size, (unsigned long long)sk_caller_rva(__builtin_return_address(0)));
    if (n > 0)
        sk_xbox_log(line);
    if (!queried || mbi.Type != MEM_PRIVATE || (mbi.State != MEM_COMMIT && mbi.State != MEM_RESERVE) || PagePoolAddress < allocation_base)
    {
        sk_xbox_log("RegisterPagePoolX: the page pool address is not private memory the kit knows, E_INVALIDARG (no cookie)");
        return E_INVALIDARG;
    }
    int slot = -1;
    for (int i = 0; i < SK_PAGE_POOLS_MAX; ++i)
    {
        if (!sk_page_pools[i].active)
        {
            slot = i;
            break;
        }
    }
    if (slot < 0)
    {
        sk_xbox_log("RegisterPagePoolX: page pool table full, E_OUTOFMEMORY");
        return E_OUTOFMEMORY;
    }
    sk_page_pools[slot].address = PagePoolAddress;
    sk_page_pools[slot].bytes = bytes;
    sk_page_pools[slot].allocation_base = allocation_base;
    sk_page_pools[slot].region_size = region_size;
    sk_page_pools[slot].active = true;
    (*pPagePoolHandle) = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(SK_PAGE_POOL_HANDLE_TAG | static_cast<unsigned>(slot)));
    n = _snprintf_s(line, sizeof(line), _TRUNCATE, "page pool registered: va=0x%llx pages=%u cookie=%d (registration only; slices are imported when a resource uses them)",
        (unsigned long long)PagePoolAddress, (unsigned)PagePoolPageCount, slot);
    if (n > 0)
        sk_xbox_log(line);
    return S_OK;
}

HRESULT D3DAPI sk_device_UnregisterPagePoolX(ID3D12Device* pDevice, HANDLE PagePoolHandle)
{
    const uintptr_t raw = reinterpret_cast<uintptr_t>(PagePoolHandle);
    if ((raw & ~0xffull) != SK_PAGE_POOL_HANDLE_TAG)
    {
        sk_xbox_log("UnregisterPagePoolX: unknown handle, E_FAIL");
        return E_FAIL;
    }
    const unsigned slot = static_cast<unsigned>(raw & 0xff);
    if (slot >= SK_PAGE_POOLS_MAX || !sk_page_pools[slot].active)
    {
        sk_xbox_log("UnregisterPagePoolX: handle not registered, E_FAIL");
        return E_FAIL;
    }
    char line[200];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "page pool released: va=0x%llx bytes=0x%llx cookie=%u", (unsigned long long)sk_page_pools[slot].address,
        (unsigned long long)sk_page_pools[slot].bytes, slot);
    if (n > 0)
        sk_xbox_log(line);
    sk_page_pools[slot].active = false;
    return S_OK;
}

HRESULT D3DAPI sk_device_CreateCommittedResourceX(ID3D12Device* pDevice, const D3D12_HEAP_PROPERTIES* pHeapProperties, D3D12_HEAP_FLAGS HeapFlags, const D3D12XBOX_RESOURCE_DESC* pResourceDesc, D3D12_RESOURCE_STATES InitialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riidResource, void** ppvResource)
{
    if (!pResourceDesc)
        return E_INVALIDARG;
    if (pResourceDesc->DccOptions.CompressionLevel != D3D12XBOX_DCC_COMPRESSION_LEVEL_DEFAULT || pResourceDesc->DccOptions.ColorTransform != D3D12XBOX_DCC_COLOR_TRANSFORM_AUTO_TEXTURE_COMPATIBLE)
    {
        SK_LOG_ONCE("CreateCommittedResourceX: explicit DCC options are console compression metadata, E_NOTIMPL");
        return E_NOTIMPL;
    }
    D3D12_RESOURCE_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Dimension = pResourceDesc->Dimension;
    desc.Alignment = pResourceDesc->Alignment;
    desc.Width = pResourceDesc->Width;
    desc.Height = pResourceDesc->Height;
    desc.DepthOrArraySize = pResourceDesc->DepthOrArraySize;
    desc.MipLevels = pResourceDesc->MipLevels;
    desc.Format = pResourceDesc->Format;
    desc.SampleDesc = pResourceDesc->SampleDesc;
    desc.Layout = pResourceDesc->Layout;
    desc.Flags = pResourceDesc->Flags;
    return sk_device_CreateCommittedResource(pDevice, pHeapProperties, HeapFlags, &desc, InitialState, pOptimizedClearValue, riidResource, ppvResource);
}

HRESULT D3DAPI sk_device_CreateCommandQueueX(ID3D12Device* pDevice, const D3D12XBOX_COMMAND_QUEUE_DESC* pDesc, REFIID riid, void** ppCommandQueue)
{
    if (!ppCommandQueue)
        return E_POINTER;
    (*ppCommandQueue) = nullptr;
    if (!pDesc)
        return E_INVALIDARG;
    D3D12_COMMAND_QUEUE_DESC pc;
    memset(&pc, 0, sizeof(pc));
    pc.Type = pDesc->Type;
    pc.Priority = 0;
    pc.Flags = pDesc->Flags;
    pc.NodeMask = 0;
    return sk_device_CreateCommandQueue(pDevice, &pc, riid, ppCommandQueue);
}

void D3DAPI sk_list_ClearState(ID3D12GraphicsCommandList* pCommandList, ID3D12PipelineState* pPipelineState)
{
    if (pPipelineState)
    {
        SK_LOG_ONCE("ClearState: a non-null pipeline state is not wired (no PSO exists on the PC side), state not cleared");
        return;
    }
    sk_api->list_clear_state(sk_pc_of(pCommandList), nullptr);
}

void D3DAPI sk_list_DrawInstanced(ID3D12GraphicsCommandList* pCommandList, UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation)
{
    sk_arena_map_report_unfilled_bind("DrawInstanced");
    sk_api->list_draw_instanced(sk_pc_of(pCommandList), VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
}

void D3DAPI sk_list_DrawIndexedInstanced(ID3D12GraphicsCommandList* pCommandList, UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation)
{
    sk_arena_map_report_unfilled_bind("DrawIndexedInstanced");
    sk_api->list_draw_indexed_instanced(sk_pc_of(pCommandList), IndexCountPerInstance, InstanceCount, StartIndexLocation, BaseVertexLocation, StartInstanceLocation);
}

void D3DAPI sk_list_Dispatch(ID3D12GraphicsCommandList* pCommandList, UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ)
{
    sk_arena_map_report_unfilled_bind("Dispatch");
    sk_api->list_dispatch(sk_pc_of(pCommandList), ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
}

void D3DAPI sk_list_CopyBufferRegion(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstBuffer, UINT64 DstOffset, ID3D12Resource* pSrcBuffer, UINT64 SrcOffset, UINT64 NumBytes)
{
    const uint64_t dst_skew = pDstBuffer ? sk_wrap_of(pDstBuffer)->arena_skew : 0;
    const uint64_t src_skew = pSrcBuffer ? sk_wrap_of(pSrcBuffer)->arena_skew : 0;
    sk_api->list_copy_buffer_region(sk_pc_of(pCommandList), sk_pc_of(pDstBuffer), DstOffset + dst_skew, sk_pc_of(pSrcBuffer), SrcOffset + src_skew, NumBytes);
}

static void sk_list_copy_texture_region_common(ID3D12GraphicsCommandList* pCommandList, const D3D12_TEXTURE_COPY_LOCATION* pDst, UINT DstX, UINT DstY, UINT DstZ, const D3D12_TEXTURE_COPY_LOCATION* pSrc, const D3D12_BOX* pSrcBox)
{
    D3D12_TEXTURE_COPY_LOCATION dst;
    D3D12_TEXTURE_COPY_LOCATION src;
    if (!pDst || !pSrc)
        return;
    dst = *pDst;
    src = *pSrc;
    dst.pResource = reinterpret_cast<ID3D12Resource*>(pDst->pResource ? sk_pc_of(pDst->pResource) : nullptr);
    src.pResource = reinterpret_cast<ID3D12Resource*>(pSrc->pResource ? sk_pc_of(pSrc->pResource) : nullptr);
    if (pDst->pResource && pDst->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT)
        dst.PlacedFootprint.Offset += sk_wrap_of(pDst->pResource)->arena_skew;
    if (pSrc->pResource && pSrc->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT)
        src.PlacedFootprint.Offset += sk_wrap_of(pSrc->pResource)->arena_skew;
    sk_api->list_copy_texture_region(sk_pc_of(pCommandList), &dst, DstX, DstY, DstZ, &src, pSrcBox);
}

void D3DAPI sk_list_CopyTextureRegion(ID3D12GraphicsCommandList* pCommandList, const D3D12_TEXTURE_COPY_LOCATION* pDst, UINT DstX, UINT DstY, UINT DstZ, const D3D12_TEXTURE_COPY_LOCATION* pSrc, const D3D12_BOX* pSrcBox)
{
    sk_list_copy_texture_region_common(pCommandList, pDst, DstX, DstY, DstZ, pSrc, pSrcBox);
}

void D3DAPI sk_list_CopyTextureRegionX(ID3D12GraphicsCommandList* pCommandList, const D3D12_TEXTURE_COPY_LOCATION* pDst, UINT DstX, UINT DstY, UINT DstZ, const D3D12_TEXTURE_COPY_LOCATION* pSrc, const D3D12_BOX* pSrcBox, D3D12XBOX_COPY_FLAGS Flags)
{
    const UINT unsupported = D3D12XBOX_COPY_FLAG_FORCE_DECOMPRESS | D3D12XBOX_COPY_FLAG_FORCE_PROPAGATE_COLOR_CLEAR | D3D12XBOX_COPY_FLAG_FORCE_GATHER_COLOR_FMASK
        | D3D12XBOX_COPY_FLAG_FORCE_ELIMINATE_DCC | D3D12XBOX_COPY_FLAG_COPY_DEPTH_SAMPLE_TO_RED | D3D12XBOX_COPY_FLAG_COPY_STENCIL_SAMPLE_TO_RED
        | D3D12XBOX_COPY_FLAG_COPY_STENCIL_SAMPLE_TO_GREEN | D3D12XBOX_COPY_FLAG_COPY_DEPTH_STENCIL_SAMPLES_TO_RED_GREEN | D3D12XBOX_COPY_FLAG_RESUMMARIZE_HTILE | D3D12XBOX_COPY_FLAG_INVALIDATE_HTILE;
    if (Flags & unsupported)
    {
        SK_LOG_ONCE("CopyTextureRegionX: Xbox-only copy flags (decompress / sample-to-RGB / htile) have no PC equivalent, nothing copied");
        return;
    }
    sk_list_copy_texture_region_common(pCommandList, pDst, DstX, DstY, DstZ, pSrc, pSrcBox);
}

static void sk_list_copy_resource_common(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstResource, ID3D12Resource* pSrcResource)
{
    const sk_wrap* dst = pDstResource ? sk_wrap_of(pDstResource) : nullptr;
    const sk_wrap* src = pSrcResource ? sk_wrap_of(pSrcResource) : nullptr;
    if (dst && src && (dst->guest_placed || src->guest_placed))
    {
        uint64_t bytes = dst->guest_bytes ? dst->guest_bytes : src->guest_bytes;
        if (src->guest_bytes && src->guest_bytes < bytes)
            bytes = src->guest_bytes;
        sk_api->list_copy_buffer_region(sk_pc_of(pCommandList), sk_pc_of(pDstResource), dst->arena_skew, sk_pc_of(pSrcResource), src->arena_skew, bytes);
        return;
    }
    sk_api->list_copy_resource(sk_pc_of(pCommandList), sk_pc_of(pDstResource), sk_pc_of(pSrcResource));
}

void D3DAPI sk_list_CopyResource(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstResource, ID3D12Resource* pSrcResource)
{
    sk_list_copy_resource_common(pCommandList, pDstResource, pSrcResource);
}

void D3DAPI sk_list_CopyResourceX(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstResource, ID3D12Resource* pSrcResource, D3D12XBOX_COPY_FLAGS Flags)
{
    const UINT unsupported = D3D12XBOX_COPY_FLAG_FORCE_DECOMPRESS | D3D12XBOX_COPY_FLAG_FORCE_PROPAGATE_COLOR_CLEAR | D3D12XBOX_COPY_FLAG_FORCE_GATHER_COLOR_FMASK
        | D3D12XBOX_COPY_FLAG_FORCE_ELIMINATE_DCC | D3D12XBOX_COPY_FLAG_COPY_DEPTH_SAMPLE_TO_RED | D3D12XBOX_COPY_FLAG_COPY_STENCIL_SAMPLE_TO_RED
        | D3D12XBOX_COPY_FLAG_COPY_STENCIL_SAMPLE_TO_GREEN | D3D12XBOX_COPY_FLAG_COPY_DEPTH_STENCIL_SAMPLES_TO_RED_GREEN | D3D12XBOX_COPY_FLAG_RESUMMARIZE_HTILE | D3D12XBOX_COPY_FLAG_INVALIDATE_HTILE;
    if (Flags & unsupported)
    {
        SK_LOG_ONCE("CopyResourceX: Xbox-only copy flags have no PC equivalent, nothing copied");
        return;
    }
    sk_list_copy_resource_common(pCommandList, pDstResource, pSrcResource);
}

void D3DAPI sk_list_ResolveSubresource(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pDstResource, UINT DstSubresource, ID3D12Resource* pSrcResource, UINT SrcSubresource, DXGI_FORMAT Format)
{
    sk_api->list_resolve_subresource(sk_pc_of(pCommandList), sk_pc_of(pDstResource), DstSubresource, sk_pc_of(pSrcResource), SrcSubresource, (UINT)Format);
}

void D3DAPI sk_list_IASetPrimitiveTopology(ID3D12GraphicsCommandList* pCommandList, D3D12_PRIMITIVE_TOPOLOGY PrimitiveTopology)
{
    sk_api->list_ia_set_primitive_topology(sk_pc_of(pCommandList), (UINT)PrimitiveTopology);
}

void D3DAPI sk_list_RSSetViewports(ID3D12GraphicsCommandList* pCommandList, UINT Count, const D3D12_VIEWPORT* pViewports)
{
    sk_api->list_rs_set_viewports(sk_pc_of(pCommandList), Count, pViewports);
}

void D3DAPI sk_list_RSSetScissorRects(ID3D12GraphicsCommandList* pCommandList, UINT Count, const D3D12_RECT* pRects)
{
    sk_api->list_rs_set_scissor_rects(sk_pc_of(pCommandList), Count, pRects);
}

void D3DAPI sk_list_OMSetBlendFactor(ID3D12GraphicsCommandList* pCommandList, const FLOAT BlendFactor[4])
{
    sk_api->list_om_set_blend_factor(sk_pc_of(pCommandList), BlendFactor);
}

void D3DAPI sk_list_OMSetStencilRef(ID3D12GraphicsCommandList* pCommandList, UINT StencilRef)
{
    sk_api->list_om_set_stencil_ref(sk_pc_of(pCommandList), StencilRef);
}

void D3DAPI sk_list_SetPipelineState(ID3D12GraphicsCommandList* pCommandList, ID3D12PipelineState* pPipelineState)
{
    if (pPipelineState && sk_wrap_of(pPipelineState)->kind != SK_KIND_PIPELINE_STATE)
        return;
    sk_api->list_set_pipeline_state(sk_pc_of(pCommandList), pPipelineState ? sk_pc_of(pPipelineState) : nullptr);
}


static_assert(D3D12_BARRIER_LAYOUT_COMMON == 0 && D3D12_BARRIER_LAYOUT_GENERIC_READ == 1 && D3D12_BARRIER_LAYOUT_VIDEO_QUEUE_COMMON == SK_PC_BARRIER_LAYOUT_LAST_SHARED
    && D3D12_BARRIER_LAYOUT_PRESENT == 31 && D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE == 32
    && static_cast<uint32_t>(D3D12_BARRIER_LAYOUT_UNDEFINED) == SK_PC_BARRIER_LAYOUT_UNDEFINED, "XS barrier layout values");
static_assert(D3D12_BARRIER_TYPE_GLOBAL == 0 && D3D12_BARRIER_TYPE_TEXTURE == 1 && D3D12_BARRIER_TYPE_BUFFER == 2 && D3D12_BARRIER_SYNC_SPLIT == SK_PC_BARRIER_SYNC_SPLIT
    && static_cast<uint32_t>(D3D12_BARRIER_ACCESS_NO_ACCESS) == SK_PC_BARRIER_ACCESS_NO_ACCESS, "XS barrier type, sync and access values");
static_assert(sizeof(D3D12_BARRIER_GROUP) == SK_PC_BARRIER_GROUP_BYTES && sizeof(D3D12_GLOBAL_BARRIER) == SK_PC_GLOBAL_BARRIER_BYTES && sizeof(D3D12_BUFFER_BARRIER) == SK_PC_BUFFER_BARRIER_BYTES
    && sizeof(D3D12_TEXTURE_BARRIER) == SK_PC_TEXTURE_BARRIER_BYTES && offsetof(D3D12_BUFFER_BARRIER, pResource) == 16 && offsetof(D3D12_TEXTURE_BARRIER, pResource) == 24, "XS barrier layout");
static_assert(D3D12_COMPARISON_FUNC_NEVER == 1 && D3D12_COMPARISON_FUNC_ALWAYS == 8, "XS comparison values");

static bool sk_report_occurrence(volatile LONG* counter)
{
    const LONG n = InterlockedIncrement(counter);
    return n <= 64 || (n & (n - 1)) == 0;
}

static bool sk_pc_barrier_layout(D3D12_BARRIER_LAYOUT xs, D3D12_BARRIER_LAYOUT* pc)
{
    const uint32_t v = static_cast<uint32_t>(xs);
    if (v == SK_PC_BARRIER_LAYOUT_UNDEFINED || v <= SK_PC_BARRIER_LAYOUT_LAST_SHARED)
        (*pc) = xs;
    else if (xs == D3D12_BARRIER_LAYOUT_PRESENT)
        (*pc) = static_cast<D3D12_BARRIER_LAYOUT>(SK_PC_BARRIER_LAYOUT_PRESENT);
    else if (xs == D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_GENERIC_READ_COMPUTE_QUEUE_ACCESSIBLE)
        (*pc) = static_cast<D3D12_BARRIER_LAYOUT>(SK_PC_BARRIER_LAYOUT_GENERIC_READ);
    else
        return false;
    return true;
}

static void sk_barrier_reject(const char* what, uint64_t a, uint64_t b, void* return_address)
{
    static volatile LONG count;
    if (!sk_report_occurrence(&count))
        return;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "Barrier: %s (0x%llx, 0x%llx), barrier not issued, rejection %ld", what, (unsigned long long)a, (unsigned long long)b, count);
    if (n > 0)
        sk_stub_log(line, return_address);
}

void D3DAPI sk_list_Barrier(ID3D12GraphicsCommandList7* pCommandList, UINT32 NumBarrierGroups, const D3D12_BARRIER_GROUP* pBarrierGroups)
{
    void* const ra = __builtin_return_address(0);
    if (!NumBarrierGroups)
        return;
    if (!pBarrierGroups)
    {
        sk_barrier_reject("null group array", NumBarrierGroups, 0, ra);
        return;
    }
    size_t bytes = NumBarrierGroups * sizeof(D3D12_BARRIER_GROUP);
    for (UINT32 g = 0; g < NumBarrierGroups; ++g)
        bytes += pBarrierGroups[g].NumBarriers * sizeof(D3D12_TEXTURE_BARRIER);
    alignas(16) uint8_t local[2048];
    uint8_t* storage = bytes <= sizeof(local) ? local : static_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, bytes));
    if (!storage)
    {
        sk_barrier_reject("out of memory", NumBarrierGroups, bytes, ra);
        return;
    }
    D3D12_BARRIER_GROUP* groups = reinterpret_cast<D3D12_BARRIER_GROUP*>(storage);
    uint8_t* items = storage + NumBarrierGroups * sizeof(D3D12_BARRIER_GROUP);
    UINT32 kept = 0;
    for (UINT32 g = 0; g < NumBarrierGroups; ++g)
    {
        const D3D12_BARRIER_GROUP& in = pBarrierGroups[g];
        if (!in.NumBarriers)
            continue;
        if (!in.pGlobalBarriers)
        {
            sk_barrier_reject("null barrier array", g, static_cast<uint32_t>(in.Type), ra);
            continue;
        }
        D3D12_BARRIER_GROUP& out = groups[kept];
        out.Type = in.Type;
        out.NumBarriers = 0;
        if (in.Type == D3D12_BARRIER_TYPE_GLOBAL)
        {
            D3D12_GLOBAL_BARRIER* dst = reinterpret_cast<D3D12_GLOBAL_BARRIER*>(items);
            memcpy(dst, in.pGlobalBarriers, in.NumBarriers * sizeof(*dst));
            out.NumBarriers = in.NumBarriers;
            out.pGlobalBarriers = dst;
            items += in.NumBarriers * sizeof(*dst);
        }
        else if (in.Type == D3D12_BARRIER_TYPE_BUFFER)
        {
            D3D12_BUFFER_BARRIER* dst = reinterpret_cast<D3D12_BUFFER_BARRIER*>(items);
            for (UINT32 i = 0; i < in.NumBarriers; ++i)
            {
                const D3D12_BUFFER_BARRIER& b = in.pBufferBarriers[i];
                if (!b.pResource)
                {
                    sk_barrier_reject("buffer barrier without a resource", g, i, ra);
                    continue;
                }
                dst[out.NumBarriers] = b;
                dst[out.NumBarriers].pResource = reinterpret_cast<ID3D12Resource*>(sk_pc_of(b.pResource));
                ++out.NumBarriers;
            }
            out.pBufferBarriers = dst;
            items += out.NumBarriers * sizeof(*dst);
        }
        else if (in.Type == D3D12_BARRIER_TYPE_TEXTURE)
        {
            D3D12_TEXTURE_BARRIER* dst = reinterpret_cast<D3D12_TEXTURE_BARRIER*>(items);
            for (UINT32 i = 0; i < in.NumBarriers; ++i)
            {
                const D3D12_TEXTURE_BARRIER& t = in.pTextureBarriers[i];
                D3D12_BARRIER_LAYOUT before, after;
                if (!t.pResource)
                {
                    sk_barrier_reject("texture barrier without a resource", g, i, ra);
                    continue;
                }
                if (!sk_pc_barrier_layout(t.LayoutBefore, &before) || !sk_pc_barrier_layout(t.LayoutAfter, &after))
                {
                    sk_barrier_reject("unknown texture layout before/after", static_cast<uint32_t>(t.LayoutBefore), static_cast<uint32_t>(t.LayoutAfter), ra);
                    continue;
                }
                dst[out.NumBarriers] = t;
                dst[out.NumBarriers].pResource = reinterpret_cast<ID3D12Resource*>(sk_pc_of(t.pResource));
                dst[out.NumBarriers].LayoutBefore = before;
                dst[out.NumBarriers].LayoutAfter = after;
                ++out.NumBarriers;
            }
            out.pTextureBarriers = dst;
            items += out.NumBarriers * sizeof(*dst);
        }
        else
            sk_barrier_reject("unknown barrier group type", static_cast<uint32_t>(in.Type), g, ra);
        if (out.NumBarriers)
            ++kept;
    }
    if (kept)
    {
        const sk_hresult hr = sk_api->list_barrier(sk_pc_of(pCommandList), kept, groups);
        if (FAILED(hr))
            sk_barrier_reject("the PC list refused the enhanced barrier groups", static_cast<uint32_t>(hr), kept, ra);
    }
    if (storage != local)
        HeapFree(GetProcessHeap(), 0, storage);
}

enum sk_label_kind : uint32_t
{
    SK_LABEL_WRITE32,
    SK_LABEL_WRITE64,
    SK_LABEL_GPU_TIMESTAMP,
    SK_LABEL_SYSTEM_TIMESTAMP,
    SK_LABEL_WAIT
};

struct sk_label_op
{
    sk_label_kind kind;
    D3D12_COMPARISON_FUNC comparison;
    uint64_t address;
    uint64_t value;
};

struct sk_label_list
{
    uint32_t count;
    uint32_t capacity;
    uint32_t waits;
    uint32_t writes;
    sk_label_op ops[1];
};

struct sk_label_job
{
    sk_label_job* next;
    bool wait;
    uint64_t gate_value;
    uint64_t complete_value;
    void* return_address;
    uint32_t count;
    sk_label_op ops[1];
};

struct sk_label_queue
{
    sk_pc_object* queue;
    sk_pc_object* complete_fence;
    sk_pc_object* gate_fence;
    uint64_t complete_value;
    uint64_t gate_value;
    sk_label_job* head;
    sk_label_job* tail;
    uint64_t head_since;
    bool head_reported;
};

enum { SK_LABEL_QUEUES = 32, SK_TIMESTAMP_RING = 4096, SK_LABEL_STALL_MS = 2000 };
static sk_label_queue sk_label_queues[SK_LABEL_QUEUES];
static SRWLOCK sk_label_lock = SRWLOCK_INIT;
static HANDLE sk_label_wake;
static volatile LONG sk_label_worker_started;
static sk_pc_object* sk_timestamp_heap;
static sk_pc_object* sk_timestamp_readback;
static const volatile uint64_t* sk_timestamp_values;
static sk_pc_object* sk_timestamp_device;
static volatile LONG sk_timestamp_next;

static void sk_labels_free(void* labels)
{
    if (labels)
        HeapFree(GetProcessHeap(), 0, labels);
}

static void sk_labels_reset(void* list)
{
    sk_label_list* l = static_cast<sk_label_list*>(sk_wrap_of(list)->labels);
    if (l)
        l->count = l->waits = l->writes = 0;
}

static void sk_label_reject(const char* what, uint64_t a, uint64_t b, void* return_address)
{
    static volatile LONG count;
    if (!sk_report_occurrence(&count))
        return;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "label: %s (0x%llx, 0x%llx), operation dropped, rejection %ld", what, (unsigned long long)a, (unsigned long long)b, count);
    if (n > 0)
        sk_stub_log(line, return_address);
}

static bool sk_label_memory_ok(uint64_t address, uint32_t bytes, bool write)
{
    MEMORY_BASIC_INFORMATION info;
    if (!address || (address & (bytes - 1)) || !VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info)) || info.State != MEM_COMMIT)
        return false;
    const DWORD writable = PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    const DWORD readable = writable | PAGE_READONLY | PAGE_EXECUTE_READ;
    return (info.Protect & (write ? writable : readable)) != 0 && !(info.Protect & PAGE_GUARD);
}

static void sk_label_push(void* list, const sk_label_op& op)
{
    sk_wrap* w = sk_wrap_of(list);
    sk_label_list* l = static_cast<sk_label_list*>(w->labels);
    if (!l || l->count == l->capacity)
    {
        const uint32_t capacity = l ? l->capacity * 2 : 16;
        sk_label_list* grown = static_cast<sk_label_list*>(HeapAlloc(GetProcessHeap(), 0, sizeof(sk_label_list) + (capacity - 1) * sizeof(sk_label_op)));
        if (!grown)
        {
            sk_label_reject("out of memory", op.address, op.value, __builtin_return_address(0));
            return;
        }
        if (l)
            memcpy(grown, l, sizeof(sk_label_list) + (l->count - 1) * sizeof(sk_label_op));
        else
            grown->count = grown->waits = grown->writes = 0;
        grown->capacity = capacity;
        sk_labels_free(l);
        w->labels = grown;
        l = grown;
    }
    l->ops[l->count++] = op;
    if (op.kind == SK_LABEL_WAIT)
        ++l->waits;
    else
        ++l->writes;
}

static bool sk_label_compare(D3D12_COMPARISON_FUNC comparison, uint64_t current, uint64_t reference)
{
    switch (comparison)
    {
    case D3D12_COMPARISON_FUNC_NEVER: return false;
    case D3D12_COMPARISON_FUNC_LESS: return current < reference;
    case D3D12_COMPARISON_FUNC_EQUAL: return current == reference;
    case D3D12_COMPARISON_FUNC_LESS_EQUAL: return current <= reference;
    case D3D12_COMPARISON_FUNC_GREATER: return current > reference;
    case D3D12_COMPARISON_FUNC_NOT_EQUAL: return current != reference;
    case D3D12_COMPARISON_FUNC_GREATER_EQUAL: return current >= reference;
    default: return true;
    }
}

static void sk_label_store(const sk_label_op& op)
{
    if (op.kind == SK_LABEL_WRITE32)
    {
        InterlockedExchange(reinterpret_cast<volatile LONG*>(op.address), static_cast<LONG>(op.value));
        return;
    }
    uint64_t value = op.value;
    if (op.kind == SK_LABEL_GPU_TIMESTAMP)
        value = sk_timestamp_values[op.value];
    else if (op.kind == SK_LABEL_SYSTEM_TIMESTAMP)
    {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        value = static_cast<uint64_t>(now.QuadPart);
    }
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(op.address), static_cast<LONG64>(value));
}

static bool sk_label_job_ready(sk_label_queue& q, uint64_t now)
{
    sk_label_job* job = q.head;
    if (!job->wait)
    {
        const uint64_t done = sk_api->fence_get_completed_value(q.complete_fence);
        if (done == UINT64_MAX)
        {
            sk_label_reject("device removed while label writes were pending", job->complete_value, job->count, job->return_address);
            return true;
        }
        if (done < job->complete_value)
            return false;
        for (uint32_t i = 0; i < job->count; ++i)
            sk_label_store(job->ops[i]);
        return true;
    }
    const sk_label_op& op = job->ops[0];
    const uint64_t current = static_cast<uint64_t>(*reinterpret_cast<const volatile LONG64*>(op.address));
    if (sk_label_compare(op.comparison, current, op.value))
        return true;
    if (now - q.head_since < SK_LABEL_STALL_MS)
        return false;
    char line[256];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "Wait64BitValueX: released after %u ms without the condition: address=0x%llx comparison=%u reference=0x%llx current=0x%llx",
        (unsigned)SK_LABEL_STALL_MS, (unsigned long long)op.address, (unsigned)op.comparison, (unsigned long long)op.value, (unsigned long long)current);
    if (n > 0)
        sk_stub_log(line, job->return_address);
    return true;
}

static DWORD WINAPI sk_label_worker(void*)
{
    for (;;)
    {
        bool pending = false;
        const uint64_t now = GetTickCount64();
        AcquireSRWLockExclusive(&sk_label_lock);
        for (int i = 0; i < SK_LABEL_QUEUES; ++i)
        {
            sk_label_queue& q = sk_label_queues[i];
            while (q.head && sk_label_job_ready(q, now))
            {
                sk_label_job* done = q.head;
                sk_api->fence_signal(q.gate_fence, done->gate_value);
                q.head = done->next;
                if (!q.head)
                    q.tail = nullptr;
                q.head_since = now;
                HeapFree(GetProcessHeap(), 0, done);
            }
            pending |= q.head != nullptr;
        }
        ReleaseSRWLockExclusive(&sk_label_lock);
        WaitForSingleObject(sk_label_wake, pending ? 1 : INFINITE);
    }
}

static sk_label_queue* sk_label_queue_of(ID3D12CommandQueue* pQueue)
{
    sk_pc_object* pc = sk_pc_of(pQueue);
    sk_pc_object* device = sk_pc_of(static_cast<IGraphicsUnknown*>(sk_wrap_of(pQueue)->owner));
    for (int i = 0; i < SK_LABEL_QUEUES; ++i)
    {
        sk_label_queue& q = sk_label_queues[i];
        if (q.queue == pc)
            return &q;
        if (q.queue)
            continue;
        if (FAILED(sk_api->device_create_fence(device, 0, 0, &q.complete_fence)) || FAILED(sk_api->device_create_fence(device, 0, 0, &q.gate_fence)))
            return nullptr;
        q.queue = pc;
        if (InterlockedCompareExchange(&sk_label_worker_started, 1, 0) == 0)
        {
            sk_label_wake = CreateEventA(nullptr, FALSE, FALSE, nullptr);
            HANDLE thread = CreateThread(nullptr, 0, sk_label_worker, nullptr, 0, nullptr);
            if (thread)
                CloseHandle(thread);
        }
        return &q;
    }
    return nullptr;
}

static void sk_label_enqueue_locked(sk_label_queue& q, sk_label_job* job)
{
    job->next = nullptr;
    job->gate_value = ++q.gate_value;
    if (q.tail)
        q.tail->next = job;
    else
    {
        q.head = job;
        q.head_since = GetTickCount64();
    }
    q.tail = job;
    sk_api->queue_wait(q.queue, q.gate_fence, job->gate_value);
}

static bool sk_label_write_pending_locked(uint64_t address)
{
    for (int i = 0; i < SK_LABEL_QUEUES; ++i)
        for (const sk_label_job* job = sk_label_queues[i].head; job; job = job->next)
            for (uint32_t k = 0; !job->wait && k < job->count; ++k)
                if (job->ops[k].address >> 3 == address >> 3)
                    return true;
    return false;
}

static void sk_labels_execute(ID3D12CommandQueue* pQueue, UINT Count, ID3D12CommandList* const* ppCommandLists, sk_pc_object** raw, void* return_address)
{
    UINT start = 0;
    sk_label_queue* q = nullptr;
    for (UINT i = 0; i < Count; ++i)
    {
        const sk_label_list* l = static_cast<const sk_label_list*>(sk_wrap_of(ppCommandLists[i])->labels);
        if (!l || !l->count)
            continue;
        if (!q)
        {
            AcquireSRWLockExclusive(&sk_label_lock);
            q = sk_label_queue_of(pQueue);
            ReleaseSRWLockExclusive(&sk_label_lock);
        }
        if (!q)
        {
            sk_label_reject("no label fences for this queue, labels of the batch ignored", reinterpret_cast<uint64_t>(pQueue), Count, return_address);
            break;
        }
        if (l->waits)
        {
            if (i > start)
                sk_api->queue_execute_command_lists(sk_pc_of(pQueue), i - start, raw + start);
            start = i;
            AcquireSRWLockExclusive(&sk_label_lock);
            for (uint32_t k = 0; k < l->count; ++k)
            {
                const sk_label_op& op = l->ops[k];
                if (op.kind != SK_LABEL_WAIT)
                    continue;
                const uint64_t current = static_cast<uint64_t>(*reinterpret_cast<const volatile LONG64*>(op.address));
                if (sk_label_compare(op.comparison, current, op.value) && !sk_label_write_pending_locked(op.address))
                    continue;
                sk_label_job* job = static_cast<sk_label_job*>(HeapAlloc(GetProcessHeap(), 0, sizeof(sk_label_job)));
                if (!job)
                {
                    sk_label_reject("out of memory for a wait", op.address, op.value, return_address);
                    continue;
                }
                job->wait = true;
                job->return_address = return_address;
                job->count = 1;
                job->ops[0] = op;
                sk_label_enqueue_locked(*q, job);
            }
            ReleaseSRWLockExclusive(&sk_label_lock);
            SetEvent(sk_label_wake);
        }
        if (l->writes)
        {
            sk_api->queue_execute_command_lists(sk_pc_of(pQueue), i + 1 - start, raw + start);
            start = i + 1;
            sk_label_job* job = static_cast<sk_label_job*>(HeapAlloc(GetProcessHeap(), 0, sizeof(sk_label_job) + l->writes * sizeof(sk_label_op)));
            if (!job)
            {
                sk_label_reject("out of memory for label writes", l->writes, 0, return_address);
                continue;
            }
            job->wait = false;
            job->return_address = return_address;
            job->count = 0;
            for (uint32_t k = 0; k < l->count; ++k)
                if (l->ops[k].kind != SK_LABEL_WAIT)
                    job->ops[job->count++] = l->ops[k];
            AcquireSRWLockExclusive(&sk_label_lock);
            job->complete_value = ++q->complete_value;
            sk_api->queue_signal(q->queue, q->complete_fence, job->complete_value);
            sk_label_enqueue_locked(*q, job);
            ReleaseSRWLockExclusive(&sk_label_lock);
            SetEvent(sk_label_wake);
        }
    }
    if (start < Count)
        sk_api->queue_execute_command_lists(sk_pc_of(pQueue), Count - start, raw + start);
}

void D3DAPI sk_queue_ExecuteCommandLists2X(ID3D12CommandQueue* pQueue, UINT Count, ID3D12CommandList* const* ppCommandLists, D3D12XBOX_FRAME_PIPELINE_TOKEN Token, D3D12XBOX_EXECUTE_COMMAND_LIST_FLAGS Flags)
{
    const UINT known = static_cast<UINT>(D3D12XBOX_EXECUTE_COMMAND_LIST_FLAGS_NO_SWITCH_BUFFER) | static_cast<UINT>(D3D12XBOX_EXECUTE_COMMAND_LIST_FLAGS_CHAIN_SEGMENTS);
    if (static_cast<UINT>(Flags) & ~known)
    {
        static volatile LONG count;
        if (sk_report_occurrence(&count))
        {
            char line[192];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "ExecuteCommandLists2X: unknown flags 0x%x (token 0x%llx), lists executed without them", (unsigned)Flags, (unsigned long long)Token);
            if (n > 0)
                sk_stub_log(line, __builtin_return_address(0));
        }
    }
    sk_queue_ExecuteCommandLists(pQueue, Count, ppCommandLists);
}

static bool sk_timestamp_ring_for(ID3D12GraphicsCommandList* pCommandList)
{
    sk_pc_object* device = sk_pc_of(static_cast<IGraphicsUnknown*>(sk_wrap_of(pCommandList)->owner));
    AcquireSRWLockExclusive(&sk_label_lock);
    if (!sk_timestamp_device && SUCCEEDED(sk_api->timestamp_ring_create(device, SK_TIMESTAMP_RING, &sk_timestamp_heap, &sk_timestamp_readback, &sk_timestamp_values)))
        sk_timestamp_device = device;
    const bool ok = sk_timestamp_device == device;
    ReleaseSRWLockExclusive(&sk_label_lock);
    return ok;
}

static void sk_label_write(ID3D12GraphicsCommandList* pCommandList, sk_label_kind kind, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 Value, UINT32 Flags, void* ra)
{
    const uint32_t bytes = kind == SK_LABEL_WRITE32 ? 4u : 8u;
    const UINT32 known = static_cast<UINT32>(D3D12XBOX_WRITE_VALUE_BOP_FLAG_GPU_TIMESTAMP) | static_cast<UINT32>(D3D12XBOX_WRITE_VALUE_BOP_FLAG_SYSTEM_TIMESTAMP);
    if ((Flags & ~known) || (Flags && kind == SK_LABEL_WRITE32) || Flags == known)
    {
        sk_label_reject("bottom-of-pipe write with unsupported flags", Destination, Flags, ra);
        return;
    }
    if (!sk_label_memory_ok(Destination, bytes, true))
    {
        sk_label_reject("bottom-of-pipe write to memory that is not writable CPU memory", Destination, bytes, ra);
        return;
    }
    sk_label_op op = { kind, D3D12_COMPARISON_FUNC_ALWAYS, Destination, Value };
    if (Flags == D3D12XBOX_WRITE_VALUE_BOP_FLAG_GPU_TIMESTAMP)
    {
        if (!sk_timestamp_ring_for(pCommandList))
        {
            sk_label_reject("no timestamp query ring for this device", Destination, Flags, ra);
            return;
        }
        op.kind = SK_LABEL_GPU_TIMESTAMP;
        op.value = static_cast<uint32_t>(InterlockedIncrement(&sk_timestamp_next)) % SK_TIMESTAMP_RING;
        sk_api->list_write_timestamp(sk_pc_of(pCommandList), sk_timestamp_heap, sk_timestamp_readback, static_cast<uint32_t>(op.value));
    }
    else if (Flags == D3D12XBOX_WRITE_VALUE_BOP_FLAG_SYSTEM_TIMESTAMP)
    {
        op.kind = SK_LABEL_SYSTEM_TIMESTAMP;
        SK_LOG_ONCE("Write64BitValueBottomOfPipeX: SYSTEM_TIMESTAMP is the CPU counter read when the list has completed");
    }
    sk_label_push(pCommandList, op);
}

void D3DAPI sk_list_Write32BitValueBottomOfPipeX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT Value, D3D12XBOX_FLUSH Flush, D3D12XBOX_WRITE_VALUE_BOP_FLAGS Flags)
{
    sk_label_write(pCommandList, SK_LABEL_WRITE32, Destination, Value, static_cast<UINT32>(Flags), __builtin_return_address(0));
}

void D3DAPI sk_list_Write64BitValueBottomOfPipeX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Destination, UINT64 Value, D3D12XBOX_FLUSH Flush, D3D12XBOX_WRITE_VALUE_BOP_FLAGS Flags)
{
    sk_label_write(pCommandList, SK_LABEL_WRITE64, Destination, Value, static_cast<UINT32>(Flags), __builtin_return_address(0));
}

void D3DAPI sk_list_Wait64BitValueX(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_VIRTUAL_ADDRESS Address, D3D12_COMPARISON_FUNC ComparisonFunction, UINT64 ReferenceValue, D3D12XBOX_WAIT_FLAGS Flags)
{
    void* const ra = __builtin_return_address(0);
    if (ComparisonFunction < D3D12_COMPARISON_FUNC_NEVER || ComparisonFunction > D3D12_COMPARISON_FUNC_ALWAYS)
    {
        sk_label_reject("wait with an unknown comparison", Address, static_cast<uint32_t>(ComparisonFunction), ra);
        return;
    }
    if (static_cast<UINT32>(Flags) & ~(static_cast<UINT32>(D3D12XBOX_WAIT_FLAG_SELECT_ENGINE_PFP) | static_cast<UINT32>(D3D12XBOX_WAIT_FLAG_SELECT_ENGINE_CE)))
        sk_label_reject("wait flags beyond the engine selection are not known; the wait is kept", Address, static_cast<uint32_t>(Flags), ra);
    if (!sk_label_memory_ok(Address, 8, false))
    {
        sk_label_reject("wait on memory that is not readable CPU memory", Address, ReferenceValue, ra);
        return;
    }
    if (ComparisonFunction == D3D12_COMPARISON_FUNC_ALWAYS)
        return;
    const sk_label_op op = { SK_LABEL_WAIT, ComparisonFunction, Address, ReferenceValue };
    sk_label_push(pCommandList, op);
}

D3D12XBOX_RESOURCE_BARRIER_ACTIONS D3DAPI sk_list_ResourceBarrier(ID3D12GraphicsCommandList* pCommandList, UINT NumBarriers, const D3D12_RESOURCE_BARRIER* pBarriers)
{
    if (!NumBarriers || !pBarriers)
        return D3D12XBOX_RESOURCE_BARRIER_ACTION_NONE;
    const UINT xs_prevent_flush = 0x10000u;
    D3D12_RESOURCE_BARRIER chunk[64];
    UINT kept = 0;
    for (UINT i = 0; i < NumBarriers; ++i)
    {
        chunk[kept] = pBarriers[i];
        chunk[kept].Flags = static_cast<D3D12_RESOURCE_BARRIER_FLAGS>(chunk[kept].Flags & ~static_cast<D3D12_RESOURCE_BARRIER_FLAGS>(xs_prevent_flush));
        if (chunk[kept].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION)
            chunk[kept].Transition.pResource = reinterpret_cast<ID3D12Resource*>(pBarriers[i].Transition.pResource ? sk_pc_of(pBarriers[i].Transition.pResource) : nullptr);
        else if (chunk[kept].Type == D3D12_RESOURCE_BARRIER_TYPE_ALIASING)
        {
            chunk[kept].Aliasing.pResourceBefore = reinterpret_cast<ID3D12Resource*>(pBarriers[i].Aliasing.pResourceBefore ? sk_pc_of(pBarriers[i].Aliasing.pResourceBefore) : nullptr);
            chunk[kept].Aliasing.pResourceAfter = reinterpret_cast<ID3D12Resource*>(pBarriers[i].Aliasing.pResourceAfter ? sk_pc_of(pBarriers[i].Aliasing.pResourceAfter) : nullptr);
        }
        else
            chunk[kept].UAV.pResource = reinterpret_cast<ID3D12Resource*>(pBarriers[i].UAV.pResource ? sk_pc_of(pBarriers[i].UAV.pResource) : nullptr);
        ++kept;
        if (kept == 64)
        {
            sk_api->list_resource_barrier(sk_pc_of(pCommandList), kept, chunk);
            kept = 0;
        }
    }
    if (kept)
        sk_api->list_resource_barrier(sk_pc_of(pCommandList), kept, chunk);
    return D3D12XBOX_RESOURCE_BARRIER_ACTION_NONE;
}

void D3DAPI sk_list_ResourceBarrierX(ID3D12GraphicsCommandList6* pCommandList, UINT NumBarriers, const D3D12_RESOURCE_BARRIER* pBarriers, D3D12XBOX_RESOURCE_BARRIER_SHARED_FLAGS Flags, D3D12XBOX_RESOURCE_BARRIER_SUMMARY_ACTIONS* pActions)
{
    if (pActions)
        memset(pActions, 0, sizeof(*pActions));
    if (Flags & ~D3D12XBOX_RESOURCE_BARRIER_SHARED_FLAG_PREVENT_PIPELINE_SYNC)
    {
        SK_LOG_ONCE("ResourceBarrierX: unknown shared flags, no barrier issued");
        return;
    }
    sk_list_ResourceBarrier(pCommandList, NumBarriers, pBarriers);
}

void D3DAPI sk_list_BeginQuery(ID3D12GraphicsCommandList* pCommandList, ID3D12QueryHeap* pQueryHeap, D3D12_QUERY_TYPE Type, UINT Index)
{
    sk_api->list_begin_query(sk_pc_of(pCommandList), sk_pc_of(pQueryHeap), (UINT)Type, Index);
}

void D3DAPI sk_list_EndQuery(ID3D12GraphicsCommandList* pCommandList, ID3D12QueryHeap* pQueryHeap, D3D12_QUERY_TYPE Type, UINT Index)
{
    sk_api->list_end_query(sk_pc_of(pCommandList), sk_pc_of(pQueryHeap), (UINT)Type, Index);
}

void D3DAPI sk_list_ResolveQueryData(ID3D12GraphicsCommandList* pCommandList, ID3D12QueryHeap* pQueryHeap, D3D12_QUERY_TYPE Type, UINT StartIndex, UINT NumQueries, ID3D12Resource* pDestinationBuffer, UINT64 AlignedDestinationBufferOffset)
{
    const uint64_t skew = pDestinationBuffer ? sk_wrap_of(pDestinationBuffer)->arena_skew : 0;
    sk_api->list_resolve_query_data(sk_pc_of(pCommandList), sk_pc_of(pQueryHeap), (UINT)Type, StartIndex, NumQueries, sk_pc_of(pDestinationBuffer), AlignedDestinationBufferOffset + skew);
}

void D3DAPI sk_list_SetPredication(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pBuffer, UINT64 AlignedBufferOffset, D3D12_PREDICATION_OP Operation)
{
    const uint64_t skew = pBuffer ? sk_wrap_of(pBuffer)->arena_skew : 0;
    sk_api->list_set_predication(sk_pc_of(pCommandList), pBuffer ? sk_pc_of(pBuffer) : nullptr, AlignedBufferOffset + skew, (UINT)Operation);
}

void D3DAPI sk_list_SetDescriptorHeaps(ID3D12GraphicsCommandList* pCommandList, UINT NumDescriptorHeaps, ID3D12DescriptorHeap* const* pDescriptorHeaps)
{
    sk_pc_object* heaps[16];
    if (!NumDescriptorHeaps)
        return;
    if (!pDescriptorHeaps)
    {
        SK_LOG_ONCE("SetDescriptorHeaps: null heap array with a non-zero count, nothing set");
        return;
    }
    if (NumDescriptorHeaps > 16)
    {
        SK_LOG_ONCE("SetDescriptorHeaps: more than 16 heaps in one call has no valid D3D12 meaning, nothing set");
        return;
    }
    for (UINT i = 0; i < NumDescriptorHeaps; ++i)
    {
        if (!pDescriptorHeaps[i] || sk_wrap_of(pDescriptorHeaps[i])->kind != SK_KIND_DESCRIPTOR_HEAP)
        {
            SK_LOG_ONCE("SetDescriptorHeaps: null or foreign heap, nothing set");
            return;
        }
        heaps[i] = sk_pc_of(pDescriptorHeaps[i]);
    }
    sk_arena_map_report_unfilled_bind("SetDescriptorHeaps");
    sk_api->list_set_descriptor_heaps(sk_pc_of(pCommandList), NumDescriptorHeaps, heaps);
}

void D3DAPI sk_list_SetComputeRootSignature(ID3D12GraphicsCommandList* pCommandList, ID3D12RootSignature* pRootSignature)
{
    if (pRootSignature && sk_wrap_of(pRootSignature)->kind != SK_KIND_ROOT_SIGNATURE)
        return;
    sk_api->list_set_compute_root_signature(sk_pc_of(pCommandList), pRootSignature ? sk_pc_of(pRootSignature) : nullptr);
}

void D3DAPI sk_list_SetGraphicsRootSignature(ID3D12GraphicsCommandList* pCommandList, ID3D12RootSignature* pRootSignature)
{
    if (pRootSignature && sk_wrap_of(pRootSignature)->kind != SK_KIND_ROOT_SIGNATURE)
        return;
    sk_api->list_set_graphics_root_signature(sk_pc_of(pCommandList), pRootSignature ? sk_pc_of(pRootSignature) : nullptr);
}

void D3DAPI sk_list_SetComputeRootDescriptorTable(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_DESCRIPTOR_HANDLE BaseDescriptor)
{
    sk_api->list_set_compute_root_descriptor_table(sk_pc_of(pCommandList), RootParameterIndex, sk_gpu_descriptor_handle{ BaseDescriptor.ptr });
}

void D3DAPI sk_list_SetGraphicsRootDescriptorTable(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_DESCRIPTOR_HANDLE BaseDescriptor)
{
    sk_api->list_set_graphics_root_descriptor_table(sk_pc_of(pCommandList), RootParameterIndex, sk_gpu_descriptor_handle{ BaseDescriptor.ptr });
}

void D3DAPI sk_list_SetComputeRoot32BitConstant(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, UINT SrcData, UINT DestOffsetIn32BitValues)
{
    sk_api->list_set_compute_root_32bit_constant(sk_pc_of(pCommandList), RootParameterIndex, SrcData, DestOffsetIn32BitValues);
}

void D3DAPI sk_list_SetGraphicsRoot32BitConstant(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, UINT SrcData, UINT DestOffsetIn32BitValues)
{
    sk_api->list_set_graphics_root_32bit_constant(sk_pc_of(pCommandList), RootParameterIndex, SrcData, DestOffsetIn32BitValues);
}

void D3DAPI sk_list_SetComputeRoot32BitConstants(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, UINT Num32BitValuesToSet, const void* pSrcData, UINT DestOffsetIn32BitValues)
{
    sk_api->list_set_compute_root_32bit_constants(sk_pc_of(pCommandList), RootParameterIndex, Num32BitValuesToSet, pSrcData, DestOffsetIn32BitValues);
}

void D3DAPI sk_list_SetGraphicsRoot32BitConstants(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, UINT Num32BitValuesToSet, const void* pSrcData, UINT DestOffsetIn32BitValues)
{
    sk_api->list_set_graphics_root_32bit_constants(sk_pc_of(pCommandList), RootParameterIndex, Num32BitValuesToSet, pSrcData, DestOffsetIn32BitValues);
}

void D3DAPI sk_list_SetComputeRootConstantBufferView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    sk_api->list_set_compute_root_cbv(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetGraphicsRootConstantBufferView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    sk_api->list_set_graphics_root_cbv(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetComputeRootShaderResourceView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    sk_api->list_set_compute_root_srv(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetGraphicsRootShaderResourceView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    sk_api->list_set_graphics_root_srv(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetComputeRootUnorderedAccessView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    sk_api->list_set_compute_root_uav(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_SetGraphicsRootUnorderedAccessView(ID3D12GraphicsCommandList* pCommandList, UINT RootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS BufferLocation)
{
    sk_api->list_set_graphics_root_uav(sk_pc_of(pCommandList), RootParameterIndex, sk_guest_to_pc(BufferLocation));
}

void D3DAPI sk_list_IASetIndexBuffer(ID3D12GraphicsCommandList* pCommandList, const D3D12_INDEX_BUFFER_VIEW* pView)
{
    if (!pView)
    {
        sk_api->list_ia_set_index_buffer(sk_pc_of(pCommandList), nullptr);
        return;
    }
    D3D12_INDEX_BUFFER_VIEW view = *pView;
    view.BufferLocation = sk_guest_to_pc(view.BufferLocation);
    sk_api->list_ia_set_index_buffer(sk_pc_of(pCommandList), &view);
}

void D3DAPI sk_list_IASetVertexBuffers(ID3D12GraphicsCommandList* pCommandList, UINT StartSlot, UINT NumViews, const D3D12_VERTEX_BUFFER_VIEW* pViews)
{
    if (!pViews || !NumViews)
    {
        sk_api->list_ia_set_vertex_buffers(sk_pc_of(pCommandList), StartSlot, NumViews, pViews);
        return;
    }
    D3D12_VERTEX_BUFFER_VIEW views[32];
    const UINT count = NumViews < 32 ? NumViews : 32;
    for (UINT i = 0; i < count; ++i)
    {
        views[i] = pViews[i];
        views[i].BufferLocation = sk_guest_to_pc(views[i].BufferLocation);
    }
    sk_api->list_ia_set_vertex_buffers(sk_pc_of(pCommandList), StartSlot, count, views);
}

void D3DAPI sk_list_SOSetTargets(ID3D12GraphicsCommandList* pCommandList, UINT StartSlot, UINT NumViews, const D3D12_STREAM_OUTPUT_BUFFER_VIEW* pViews)
{
    if (!pViews || !NumViews)
    {
        sk_api->list_so_set_targets(sk_pc_of(pCommandList), StartSlot, NumViews, pViews);
        return;
    }
    D3D12_STREAM_OUTPUT_BUFFER_VIEW views[4];
    const UINT count = NumViews < 4 ? NumViews : 4;
    for (UINT i = 0; i < count; ++i)
    {
        views[i] = pViews[i];
        views[i].BufferLocation = sk_guest_to_pc(views[i].BufferLocation);
        views[i].BufferFilledSizeLocation = sk_guest_to_pc(views[i].BufferFilledSizeLocation);
    }
    sk_api->list_so_set_targets(sk_pc_of(pCommandList), StartSlot, count, views);
}

void D3DAPI sk_list_ClearDepthStencilView(ID3D12GraphicsCommandList* pCommandList, D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilView, D3D12_CLEAR_FLAGS ClearFlags, FLOAT Depth, UINT8 Stencil, UINT NumRects, const D3D12_RECT* pRect)
{
    sk_api->list_clear_depth_stencil_view(sk_pc_of(pCommandList), sk_cpu_descriptor_handle{ DepthStencilView.ptr }, (UINT)ClearFlags, Depth, Stencil, NumRects, pRect);
}

void D3DAPI sk_list_ClearUnorderedAccessViewUint(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_DESCRIPTOR_HANDLE ViewGPUHandleInCurrentHeap, D3D12_CPU_DESCRIPTOR_HANDLE ViewCPUHandle, ID3D12Resource* pResource, const UINT Values[4], UINT NumRects, const D3D12_RECT* pRects)
{
    sk_api->list_clear_uav_uint(sk_pc_of(pCommandList), sk_gpu_descriptor_handle{ ViewGPUHandleInCurrentHeap.ptr }, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ ViewCPUHandle.ptr }), sk_pc_of(pResource), Values, NumRects, pRects);
}

void D3DAPI sk_list_ClearUnorderedAccessViewFloat(ID3D12GraphicsCommandList* pCommandList, D3D12_GPU_DESCRIPTOR_HANDLE ViewGPUHandleInCurrentHeap, D3D12_CPU_DESCRIPTOR_HANDLE ViewCPUHandle, ID3D12Resource* pResource, const FLOAT Values[4], UINT NumRects, const D3D12_RECT* pRects)
{
    sk_api->list_clear_uav_float(sk_pc_of(pCommandList), sk_gpu_descriptor_handle{ ViewGPUHandleInCurrentHeap.ptr }, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ ViewCPUHandle.ptr }), sk_pc_of(pResource), Values, NumRects, pRects);
}

void D3DAPI sk_list_DiscardResource(ID3D12GraphicsCommandList* pCommandList, ID3D12Resource* pResource, const D3D12_DISCARD_REGION* pDesc)
{
    sk_api->list_discard_resource(sk_pc_of(pCommandList), sk_pc_of(pResource), pDesc);
}

void D3DAPI sk_list_ExecuteIndirect(ID3D12GraphicsCommandList* pCommandList, ID3D12CommandSignature* pCommandSignature, UINT MaxCommandCount, ID3D12Resource* pArgumentBuffer, UINT64 ArgumentBufferOffset, ID3D12Resource* pCountBuffer, UINT64 CountBufferOffset)
{
    if (!pCommandSignature || sk_wrap_of(pCommandSignature)->kind != SK_KIND_COMMAND_SIGNATURE)
        return;
    const uint64_t argument_skew = pArgumentBuffer ? sk_wrap_of(pArgumentBuffer)->arena_skew : 0;
    const uint64_t count_skew = pCountBuffer ? sk_wrap_of(pCountBuffer)->arena_skew : 0;
    sk_api->list_execute_indirect(sk_pc_of(pCommandList), sk_pc_of(pCommandSignature), MaxCommandCount, sk_pc_of(pArgumentBuffer), ArgumentBufferOffset + argument_skew, pCountBuffer ? sk_pc_of(pCountBuffer) : nullptr, CountBufferOffset + count_skew);
}

void D3DAPI sk_list_ExecuteBundle(ID3D12GraphicsCommandList* pCommandList, ID3D12GraphicsCommandList* pBundle)
{
    if (!pBundle || sk_wrap_of(pBundle)->kind != SK_KIND_COMMAND_LIST)
        return;
    sk_api->list_execute_bundle(sk_pc_of(pCommandList), sk_pc_of(pBundle));
}

void D3DAPI sk_list_SetMarker(ID3D12GraphicsCommandList* pCommandList, UINT Metadata, const void* pData, UINT Size)
{
    sk_api->list_set_marker(sk_pc_of(pCommandList), Metadata, pData, Size);
}

void D3DAPI sk_list_BeginEvent(ID3D12GraphicsCommandList* pCommandList, UINT Metadata, const void* pData, UINT Size)
{
    sk_api->list_begin_event(sk_pc_of(pCommandList), Metadata, pData, Size);
}

void D3DAPI sk_list_EndEvent(ID3D12GraphicsCommandList* pCommandList)
{
    sk_api->list_end_event(sk_pc_of(pCommandList));
}

void D3DAPI sk_list_WriteBufferImmediate(ID3D12GraphicsCommandList2* pCommandList, UINT Count, const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER* pParams, const D3D12_WRITEBUFFERIMMEDIATE_MODE* pModes)
{
    if (!Count)
        return;
    if (!pParams)
        return;
    for (UINT done = 0; done < Count;)
    {
        const UINT chunk = (Count - done) < 64 ? (Count - done) : 64;
        D3D12_WRITEBUFFERIMMEDIATE_PARAMETER params[64];
        for (UINT i = 0; i < chunk; ++i)
        {
            params[i] = pParams[done + i];
            params[i].Dest = sk_guest_to_pc(params[i].Dest);
        }
        sk_api->list_write_buffer_immediate(sk_pc_of(pCommandList), chunk, params, pModes ? pModes + done : nullptr);
        done += chunk;
    }
}

void D3DAPI sk_list_DispatchX(ID3D12GraphicsCommandList* pCommandList, UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ, D3D12XBOX_DISPATCH_FLAGS Flags)
{
    const UINT unsupported = D3D12XBOX_DISPATCH_FLAG_USE_THREAD_DIMENSIONS | D3D12XBOX_DISPATCH_FLAG_ENABLE_ORDERED_APPEND;
    if (Flags & unsupported)
    {
        SK_LOG_ONCE("DispatchX: USE_THREAD_DIMENSIONS / ENABLE_ORDERED_APPEND need the shader thread dimensions, nothing dispatched");
        return;
    }
    sk_api->list_dispatch(sk_pc_of(pCommandList), ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
}

void D3DAPI sk_list_DispatchMeshX(ID3D12GraphicsCommandList* pCommandList, UINT ThreadGroupCountX, UINT64 Flags, UINT64 IndirectArgsPointer, UINT64 PayloadPointer)
{
    if (Flags || IndirectArgsPointer || PayloadPointer)
    {
        SK_LOG_ONCE("DispatchMeshX: indirect args / payload / flags have no PC equivalent, nothing dispatched");
        return;
    }
    sk_api->list_dispatch_mesh(sk_pc_of(pCommandList), ThreadGroupCountX, 1, 1);
}

void D3DAPI sk_list_OMSetDepthBoundsX(ID3D12GraphicsCommandList* pCommandList, FLOAT Min, FLOAT Max)
{
    sk_api->list_om_set_depth_bounds(sk_pc_of(pCommandList), Min, Max);
}

HRESULT D3DAPI sk_list_ResetX(ID3D12GraphicsCommandList* pCommandList, ID3D12CommandAllocator* pAllocator, ID3D12PipelineState* pInitialState, D3D12XBOX_COMMAND_LIST_RESET_FLAGS Flags)
{
    if (Flags)
    {
        SK_LOG_ONCE("ResetX: non-zero reset flags have no PC equivalent, E_NOTIMPL");
        return E_NOTIMPL;
    }
    return sk_list_Reset(pCommandList, pAllocator, pInitialState);
}

D3D12_HEAP_PROPERTIES D3DAPI sk_device_GetCustomHeapProperties(ID3D12Device* pDevice, UINT nodeMask, D3D12_HEAP_TYPE HeapType)
{
    D3D12_HEAP_PROPERTIES props;
    memset(&props, 0, sizeof(props));
    sk_api->device_get_custom_heap_properties(sk_pc_of(pDevice), nodeMask, (uint32_t)HeapType, &props);
    return props;
}

static_assert(D3D12XBOX_FRAME_EVENT_ORIGIN == 0 && D3D12XBOX_FRAME_EVENT_DISPLAY_VBLANK == 1 && D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP == 2, "frame event types index the per-type grid");

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

struct sk_frame_clock
{
    SRWLOCK lock;
    bool started;
    LONGLONG freq;
    LONGLONG origin;
    LONGLONG interval;
    LONGLONG offset[3];
    LONGLONG last_fired[3];
};

static volatile LONG sk_frame_token;
static sk_frame_clock sk_clock = { SRWLOCK_INIT, false, 0, 0, 0, { 0, 0, 0 }, { INT64_MIN, INT64_MIN, INT64_MIN } };
static const LONGLONG sk_frame_default_interval_us = 16666;

static LONGLONG sk_frame_now_ticks(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

static LONGLONG sk_floor_div(LONGLONG a, LONGLONG b)
{
    const LONGLONG q = a / b;
    return (a % b != 0 && a < 0) ? q - 1 : q;
}

static void sk_frame_clock_start_locked(void)
{
    if (sk_clock.started)
        return;
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    sk_clock.freq = f.QuadPart;
    sk_clock.origin = sk_frame_now_ticks();
    sk_clock.interval = sk_frame_default_interval_us * sk_clock.freq / 1000000;
    sk_clock.started = true;
}

static LONGLONG sk_frame_tick_at_or_before(UINT type, LONGLONG t)
{
    const LONGLONG base = sk_clock.origin + sk_clock.offset[type];
    return base + sk_floor_div(t - base, sk_clock.interval) * sk_clock.interval;
}

static bool sk_frame_clock_poll_locked(UINT type, LONGLONG now, LONGLONG* next)
{
    const LONGLONG tick = sk_frame_tick_at_or_before(type, now);
    if (tick > sk_clock.last_fired[type])
    {
        sk_clock.last_fired[type] = tick;
        return true;
    }
    (*next) = sk_frame_tick_at_or_before(type, sk_clock.last_fired[type]) + sk_clock.interval;
    return false;
}

static void sk_frame_sleep_until(LONGLONG target, LONGLONG freq)
{
    HANDLE timer = nullptr;
    const LONGLONG spin = freq / 500;
    for (;;)
    {
        const LONGLONG left = target - sk_frame_now_ticks();
        if (left <= 0)
            break;
        if (left <= spin)
        {
            YieldProcessor();
            continue;
        }
        if (!timer)
            timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        LARGE_INTEGER due;
        due.QuadPart = -((left - spin) * 10000000 / freq);
        if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
            WaitForSingleObject(timer, INFINITE);
        else
            Sleep(1);
    }
    if (timer)
        CloseHandle(timer);
}

static bool sk_frame_event_type_valid(D3D12XBOX_FRAME_EVENT_TYPE type)
{
    return type == D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP || type == D3D12XBOX_FRAME_EVENT_DISPLAY_VBLANK || type == D3D12XBOX_FRAME_EVENT_ORIGIN;
}

HRESULT D3DAPI sk_device_SetFrameIntervalX(ID3D12Device* pDevice, IDXGIOutput* pOutputSyncTarget, UINT LengthInMicroseconds, UINT PeriodInIntervals, D3D12XBOX_FRAME_INTERVAL_FLAGS Flags)
{
    (void)pDevice;
    (void)pOutputSyncTarget;
    (void)Flags;
    if (LengthInMicroseconds == 0 || PeriodInIntervals == 0)
        return E_INVALIDARG;
    AcquireSRWLockExclusive(&sk_clock.lock);
    sk_frame_clock_start_locked();
    const LONGLONG interval = (LONGLONG)LengthInMicroseconds * PeriodInIntervals * sk_clock.freq / 1000000;
    if (interval > 0 && interval != sk_clock.interval)
    {
        sk_clock.interval = interval;
        sk_clock.origin = sk_frame_now_ticks();
    }
    ReleaseSRWLockExclusive(&sk_clock.lock);
    return S_OK;
}

HRESULT D3DAPI sk_device_ScheduleFrameEventX(ID3D12Device* pDevice, D3D12XBOX_FRAME_EVENT_TYPE Type, UINT IntervalOffsetInMicroseconds, D3D12XBOX_SCHEDULE_FRAME_OBJECT_LIST* pAncillarySignalList, D3D12XBOX_SCHEDULE_FRAME_EVENT_FLAGS Flags)
{
    (void)pDevice;
    (void)Flags;
    if (!sk_frame_event_type_valid(Type))
        return E_INVALIDARG;
    if (pAncillarySignalList)
    {
        SK_LOG_ONCE("ScheduleFrameEventX: ancillary signal lists have no PC equivalent yet, objects not signalled");
        return E_NOTIMPL;
    }
    AcquireSRWLockExclusive(&sk_clock.lock);
    sk_frame_clock_start_locked();
    sk_clock.offset[Type] = (LONGLONG)IntervalOffsetInMicroseconds * sk_clock.freq / 1000000;
    ReleaseSRWLockExclusive(&sk_clock.lock);
    return S_OK;
}

HRESULT D3DAPI sk_device_WaitFrameEventX(ID3D12Device* pDevice, D3D12XBOX_FRAME_EVENT_TYPE Type, UINT TimeOutInMs, D3D12XBOX_WAIT_FRAME_OBJECT_LIST* pAncillaryWaitList, D3D12XBOX_WAIT_FRAME_EVENT_FLAGS Flags, D3D12XBOX_FRAME_PIPELINE_TOKEN* pToken)
{
    (void)pDevice;
    if (!pToken)
        return E_POINTER;
    if (!sk_frame_event_type_valid(Type))
        return E_INVALIDARG;
    if (pAncillaryWaitList)
    {
        SK_LOG_ONCE("WaitFrameEventX: ancillary wait lists have no PC equivalent yet");
        return E_NOTIMPL;
    }
    const LONGLONG start = sk_frame_now_ticks();
    for (;;)
    {
        AcquireSRWLockExclusive(&sk_clock.lock);
        sk_frame_clock_start_locked();
        const LONGLONG freq = sk_clock.freq;
        LONGLONG next = 0;
        const bool fired = sk_frame_clock_poll_locked(Type, sk_frame_now_ticks(), &next);
        ReleaseSRWLockExclusive(&sk_clock.lock);
        if (fired)
        {
            (*pToken) = (UINT64)InterlockedIncrement(&sk_frame_token);
            return S_OK;
        }
        if (TimeOutInMs != INFINITE)
        {
            const LONGLONG deadline = start + (LONGLONG)TimeOutInMs * freq / 1000;
            if (next > deadline)
            {
                sk_frame_sleep_until(deadline, freq);
                if ((Flags & D3D12XBOX_WAIT_FRAME_EVENT_FLAG_PROCESS_TOKEN_ON_TIMEOUT) == 0)
                    return E_FAIL;
                (*pToken) = (UINT64)InterlockedIncrement(&sk_frame_token);
                return S_OK;
            }
        }
        sk_frame_sleep_until(next, freq);
    }
}

HRESULT D3DAPI sk_device_GetFrameStatisticsX(ID3D12Device* pDevice, D3D12XBOX_FRAME_PIPELINE_TOKEN Token, D3D12XBOX_FRAME_STATISTICS_TYPE TypeSet, UINT* pCount, D3D12XBOX_FRAME_STATISTICS* pStatistics)
{
    (void)pDevice;
    (void)Token;
    (void)TypeSet;
    (void)pCount;
    (void)pStatistics;
    SK_LOG_ONCE("GetFrameStatisticsX: frame statistics are not measured on PC, E_NOTIMPL");
    return E_NOTIMPL;
}

struct sk_window_search
{
    HWND found;
    DWORD pid;
};

static BOOL CALLBACK sk_enum_windows(HWND hwnd, LPARAM param)
{
    sk_window_search* search = reinterpret_cast<sk_window_search*>(param);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != search->pid || !IsWindowVisible(hwnd))
        return TRUE;
    search->found = hwnd;
    return FALSE;
}

static HWND sk_present_window(void)
{
    sk_window_search search;
    search.found = nullptr;
    search.pid = GetCurrentProcessId();
    EnumWindows(sk_enum_windows, reinterpret_cast<LPARAM>(&search));
    return search.found;
}

static HRESULT sk_present_logged(LONGLONG frame, HRESULT hr)
{
    if ((frame & (frame - 1)) == 0 || FAILED(hr))
    {
        static volatile LONG failures_logged;
        if (SUCCEEDED(hr) || InterlockedIncrement(&failures_logged) <= 8)
        {
            char line[96];
            const int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "PresentX #%lld hr=0x%08lx", (long long)frame, (unsigned long)hr);
            if (n > 0)
                sk_xbox_log(line);
        }
    }
    return hr;
}

HRESULT D3DAPI sk_queue_PresentX(ID3D12CommandQueue* pQueue, UINT PlaneCount, const D3D12XBOX_PRESENT_PLANE_PARAMETERS* pPlaneParameters, const D3D12XBOX_PRESENT_PARAMETERS* pPresentParameters)
{
    const LONGLONG frame = InterlockedIncrement64(&sk_ms_frames);
    sk_memstats_maybe_emit();
    const UINT sync_interval = (pPresentParameters && (pPresentParameters->Flags & D3D12XBOX_PRESENT_FLAG_IMMEDIATE) != 0) ? 0 : 1;
    if (PlaneCount == 0)
    {
        if (!sk_api->present_ready())
        {
            SK_LOG_ONCE("PresentX: no present window bound yet (no plane was ever presented), E_FAIL");
            return E_FAIL;
        }
        return sk_present_logged(frame, S_OK);
    }
    if (!pPlaneParameters)
        return E_INVALIDARG;
    const D3D12XBOX_PRESENT_PLANE_PARAMETERS& plane = pPlaneParameters[0];
    if (plane.ResourceCount == 0 || !plane.ppResources || !plane.ppResources[0])
        return E_INVALIDARG;
    IGraphicsUnknown* resource = static_cast<IGraphicsUnknown*>(static_cast<void*>(plane.ppResources[0]));
    if (sk_wrap_of(resource)->kind != SK_KIND_RESOURCE)
        return E_INVALIDARG;
    char desc_bytes[56];
    sk_api->resource_get_desc(sk_pc_of(resource), desc_bytes);
    const uint32_t format = *reinterpret_cast<const uint32_t*>(desc_bytes + 32);
    const uint64_t width = *reinterpret_cast<const uint64_t*>(desc_bytes + 16);
    const uint32_t height = *reinterpret_cast<const uint32_t*>(desc_bytes + 24);
    if (width == 0 || height == 0 || width > 65535)
        return E_INVALIDARG;
    HWND window = sk_present_window();
    if (!window)
    {
        SK_LOG_ONCE("PresentX: no visible top-level window in this process, frame not presented, E_FAIL");
        return E_FAIL;
    }
    IGraphicsUnknown* device_xs = static_cast<IGraphicsUnknown*>(sk_wrap_of(pQueue)->owner);
    HRESULT hr = sk_api->present_create(sk_pc_of(device_xs), window, (uint32_t)width, height, format);
    if (FAILED(hr))
        return hr;
    hr = sk_api->present_copy_resource(sk_pc_of(resource), sk_pc_of(pQueue));
    if (FAILED(hr))
        return sk_present_logged(frame, hr);
    if (sk_probe_copy_stats())
    {
        static uint32_t present_count = 0;
        static uint64_t last_bytes = 0;
        static long long last_calls = 0;
        static long long last_bytes_alloc = 0;
        const uint64_t total = sk_copy_bytes();
        const long long calls = sk_alloc_counter_calls(&sk_gfx_alloc);
        const long long bytes = sk_alloc_counter_bytes(&sk_gfx_alloc);
        ++present_count;
        char line[256];
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "copy stats: present #%u: %llu bytes since last present, %llu total", present_count, (unsigned long long)(total - last_bytes), (unsigned long long)total);
        if (n > 0)
            sk_xbox_log(line);
        n = _snprintf_s(line, sizeof(line), _TRUNCATE, "alloc stats: present #%u: %lld calls, %lld bytes since last present, %lld total calls, %lld total bytes", present_count, calls - last_calls, bytes - (long long)last_bytes_alloc, calls, bytes);
        if (n > 0)
            sk_xbox_log(line);
        last_bytes = total;
        last_calls = calls;
        last_bytes_alloc = bytes;
    }
    return sk_present_logged(frame, sk_api->present_show(sync_interval, 0));
}


HRESULT D3DAPI sk_queue_SuspendX(ID3D12CommandQueue* pQueue, UINT Flags)
{
    (void)Flags;
    IGraphicsUnknown* device_xs = static_cast<IGraphicsUnknown*>(sk_wrap_of(pQueue)->owner);
    return sk_api->command_queue_wait_idle(sk_pc_of(pQueue), sk_pc_of(device_xs));
}

HRESULT D3DAPI sk_queue_ResumeX(ID3D12CommandQueue* pQueue)
{
    (void)pQueue;
    return S_OK;
}

HRESULT D3DAPI sk_queue_Signal(ID3D12CommandQueue* pQueue, ID3D12Fence* pFence, UINT64 Value)
{
    if (!pFence || sk_wrap_of(pFence)->kind != SK_KIND_FENCE)
        return E_INVALIDARG;
    const HRESULT hr = sk_api->queue_signal(sk_pc_of(pQueue), sk_pc_of(pFence), Value);
    if (SUCCEEDED(hr))
        sk_fence_cell_publish(pFence);
    return hr;
}

HRESULT D3DAPI sk_queue_Wait(ID3D12CommandQueue* pQueue, ID3D12Fence* pFence, UINT64 Value)
{
    if (!pFence || sk_wrap_of(pFence)->kind != SK_KIND_FENCE)
        return E_INVALIDARG;
    const HRESULT hr = sk_api->queue_wait(sk_pc_of(pQueue), sk_pc_of(pFence), Value);
    if (SUCCEEDED(hr))
        sk_fence_cell_publish(pFence);
    return hr;
}

HRESULT D3DAPI sk_queue_GetTimestampFrequency(ID3D12CommandQueue* pQueue, UINT64* pFrequency)
{
    if (!pFrequency)
        return E_INVALIDARG;
    return sk_api->queue_get_timestamp_frequency(sk_pc_of(pQueue), pFrequency);
}

void D3DAPI sk_queue_GetDesc(ID3D12CommandQueue* pQueue, D3D12_COMMAND_QUEUE_DESC* pDesc)
{
    if (!pDesc)
        return;
    pDesc->Type = pQueue->m_Type;
    pDesc->Priority = 0;
    pDesc->Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    pDesc->NodeMask = 0;
}

D3D12_FENCE_FLAGS D3DAPI sk_fence_GetCreationFlags(ID3D12Fence1* pFence)
{
    return static_cast<D3D12_FENCE_FLAGS>(sk_wrap_of(pFence)->xs_flags);
}

D3D12_GPU_VIRTUAL_ADDRESS D3DAPI sk_fence_GetGpuAddressX(ID3D12Fence1* pFence)
{
    ID3D12Fence* fence = static_cast<ID3D12Fence*>(static_cast<void*>(pFence));
    sk_fence_cell_publish(fence);
    uint64_t* cell = sk_fence_cell(fence);
    static volatile LONG logged = 0;
    if (InterlockedCompareExchange(&logged, 1, 0) == 0)
    {
        DWORDLONG rva = 0;
        sk_module_tag(__builtin_return_address(0), &rva);
        char line[256];
        if (_snprintf_s(line, sizeof(line), _TRUNCATE, "GetGpuAddressX: cell=0x%llx value=0x%llx [caller rva 0x%llx]", reinterpret_cast<unsigned long long>(cell), *cell, static_cast<unsigned long long>(rva)) > 0)
            sk_xbox_log(line);
    }
    return reinterpret_cast<D3D12_GPU_VIRTUAL_ADDRESS>(cell);
}

UINT64 D3DAPI sk_fence_GetCompletedValue(ID3D12Fence* pFence)
{
    const uint64_t completed = sk_api->fence_get_completed_value(sk_pc_of(pFence));
    sk_fence_cell_raise(sk_fence_cell(pFence), completed);
    return completed;
}

HRESULT D3DAPI sk_fence_SetEventOnCompletion(ID3D12Fence* pFence, UINT64 Value, HANDLE hEvent)
{
    const HRESULT hr = sk_api->fence_set_event_on_completion(sk_pc_of(pFence), Value, hEvent);
    if (SUCCEEDED(hr))
        sk_fence_cell_publish(pFence);
    return hr;
}

HRESULT D3DAPI sk_fence_Signal(ID3D12Fence* pFence, UINT64 Value)
{
    const HRESULT hr = sk_api->fence_signal(sk_pc_of(pFence), Value);
    if (SUCCEEDED(hr))
        sk_fence_cell_raise(sk_fence_cell(pFence), Value);
    return hr;
}

void D3DAPI sk_d3d12heap_GetDesc(ID3D12Heap* pHeap, D3D12_HEAP_DESC* pDesc)
{
    if (!pDesc)
        return;
    sk_api->d3d12_heap_get_desc(sk_pc_of(pHeap), pDesc);
}

HRESULT D3DAPI sk_allocator_Reset(ID3D12CommandAllocator* pAllocator)
{
    return sk_api->allocator_reset(sk_pc_of(pAllocator));
}

HRESULT D3DAPI sk_resource_Map(ID3D12Resource* pResource, UINT Subresource, const D3D12_RANGE* pReadRange, void** ppData)
{
    if (!ppData)
        return E_POINTER;
    (*ppData) = nullptr;
    if (Subresource != 0)
    {
        SK_LOG_ONCE("Map: only subresource 0 is wired");
        return E_NOTIMPL;
    }
    void* data = nullptr;
    HRESULT hr = sk_api->resource_map(sk_pc_of(pResource), &data, pReadRange);
    if (FAILED(hr))
        return hr;
    const uint64_t skew = sk_wrap_of(pResource)->arena_skew;
    if (skew)
        data = static_cast<uint8_t*>(data) + skew;
    (*ppData) = data;
    sk_wrap_of(pResource)->mapped_data = data;
    return S_OK;
}

void D3DAPI sk_resource_Unmap(ID3D12Resource* pResource, UINT Subresource, const D3D12_RANGE* pWrittenRange)
{
    if (Subresource != 0)
        return;
    sk_api->resource_unmap(sk_pc_of(pResource), pWrittenRange);
    sk_wrap_of(pResource)->mapped_data = nullptr;
}

HRESULT D3DAPI sk_resource_WriteToSubresource(ID3D12Resource* pResource, UINT DstSubresource, const D3D12_BOX* pDstBox, const void* pSrcData, UINT SrcRowPitch, UINT SrcDepthPitch)
{
    return sk_api->resource_write_to_subresource(sk_pc_of(pResource), DstSubresource, pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch);
}

HRESULT D3DAPI sk_resource_ReadFromSubresource(ID3D12Resource* pResource, void* pDstData, UINT DstRowPitch, UINT DstDepthPitch, UINT SrcSubresource, const D3D12_BOX* pSrcBox)
{
    return sk_api->resource_read_from_subresource(sk_pc_of(pResource), pDstData, DstRowPitch, DstDepthPitch, SrcSubresource, pSrcBox);
}

HRESULT D3DAPI sk_rootsig_GetComputeDescriptorX(ID3D12RootSignature* pRootSignature, void* pDescriptor, UINT* pDescriptorSize)
{
    SK_LOG_ONCE("GetComputeDescriptorX: the Xbox compute shader ABI descriptor has no PC equivalent, E_NOTIMPL");
    return E_NOTIMPL;
}

HRESULT D3DAPI sk_pso_GetCachedBlob(ID3D12PipelineState* pPipelineState, ID3DBlob** ppBlob)
{
    if (!ppBlob)
        return E_POINTER;
    (*ppBlob) = nullptr;
    SK_LOG_ONCE("GetCachedBlob: no PSO exists on the PC side, E_NOTIMPL");
    return E_NOTIMPL;
}

}
