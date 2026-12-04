#ifndef SK_NEUTRAL_API_H
#define SK_NEUTRAL_API_H

#include "neutral.h"

typedef struct sk_pc_object sk_pc_object;

#define SK_PC_BARRIER_LAYOUT_PRESENT 0u
#define SK_PC_BARRIER_LAYOUT_GENERIC_READ 1u
#define SK_PC_BARRIER_LAYOUT_LAST_SHARED 30u
#define SK_PC_BARRIER_LAYOUT_UNDEFINED 0xffffffffu
#define SK_PC_BARRIER_SYNC_SPLIT 0x80000000u
#define SK_PC_BARRIER_ACCESS_NO_ACCESS 0x80000000u
#define SK_PC_BARRIER_GROUP_BYTES 16
#define SK_PC_GLOBAL_BARRIER_BYTES 16
#define SK_PC_BUFFER_BARRIER_BYTES 40
#define SK_PC_TEXTURE_BARRIER_BYTES 64
#define SK_PC_LIFT_TABLE_MEM_SRV 0u
#define SK_PC_LIFT_TABLE_OUT_UAV 1u
#define SK_PC_LIFT_TABLE_DESCRIPTORS 2u

typedef struct sk_pc_descriptor_heap_desc
{
    uint32_t Type;
    uint32_t NumDescriptors;
    uint32_t Flags;
    uint32_t NodeMask;
} sk_pc_descriptor_heap_desc;

typedef struct sk_pc_command_queue_desc
{
    uint32_t Type;
    int32_t Priority;
    uint32_t Flags;
    uint32_t NodeMask;
} sk_pc_command_queue_desc;

typedef enum sk_pc_command_list_type
{
    SK_PC_COMMAND_LIST_TYPE_DIRECT = 0,
    SK_PC_COMMAND_LIST_TYPE_BUNDLE = 1,
    SK_PC_COMMAND_LIST_TYPE_COMPUTE = 2,
    SK_PC_COMMAND_LIST_TYPE_COPY = 3
} sk_pc_command_list_type;

typedef struct sk_pc_rtv_buffer { uint64_t FirstElement; uint32_t NumElements; } sk_pc_rtv_buffer;
typedef struct sk_pc_rtv_tex1d { uint32_t MipSlice; } sk_pc_rtv_tex1d;
typedef struct sk_pc_rtv_tex1d_array { uint32_t MipSlice; uint32_t ArraySize; } sk_pc_rtv_tex1d_array;
typedef struct sk_pc_rtv_tex2d { uint32_t MipSlice; uint32_t PlaneSlice; } sk_pc_rtv_tex2d;
typedef struct sk_pc_rtv_tex2d_array { uint32_t MipSlice; uint32_t FirstArraySlice; uint32_t ArraySize; uint32_t PlaneSlice; } sk_pc_rtv_tex2d_array;
typedef struct sk_pc_rtv_tex2dms_array { uint32_t FirstArraySlice; uint32_t ArraySize; } sk_pc_rtv_tex2dms_array;
typedef struct sk_pc_rtv_tex3d { uint32_t MipSlice; uint32_t FirstWSlice; uint32_t WSize; } sk_pc_rtv_tex3d;

typedef struct sk_pc_rtv_desc
{
    uint32_t Format;
    uint32_t ViewDimension;
    union
    {
        sk_pc_rtv_buffer Buffer;
        sk_pc_rtv_tex1d Texture1D;
        sk_pc_rtv_tex1d_array Texture1DArray;
        sk_pc_rtv_tex2d Texture2D;
        sk_pc_rtv_tex2d_array Texture2DArray;
        struct { uint32_t Unused; } Texture2DMS;
        sk_pc_rtv_tex2dms_array Texture2DMSArray;
        sk_pc_rtv_tex3d Texture3D;
    } u;
} sk_pc_rtv_desc;

typedef struct sk_pc_clear_value
{
    uint32_t Format;
    union
    {
        float Color[4];
        struct
        {
            float Depth;
            uint8_t Stencil;
        } DS;
    } u;
} sk_pc_clear_value;

typedef struct sk_pc_api
{
    sk_hresult (*create_device)(sk_pc_object** out_device);
    uint32_t (*device_max_version)(sk_pc_object* device);

    uint32_t (*device_get_node_count)(sk_pc_object* device);
    sk_hresult (*device_create_command_queue)(sk_pc_object* device, const sk_pc_command_queue_desc* desc, sk_pc_object** out);
    sk_hresult (*device_create_command_allocator)(sk_pc_object* device, sk_pc_command_list_type type, sk_pc_object** out);
    sk_hresult (*device_create_command_list)(sk_pc_object* device, uint32_t node_mask, sk_pc_command_list_type type, sk_pc_object* allocator, sk_pc_object* initial_state, sk_pc_object** out);
    sk_hresult (*device_create_descriptor_heap)(sk_pc_object* device, const sk_pc_descriptor_heap_desc* desc, sk_pc_object** out);
    uint32_t (*device_get_descriptor_handle_increment_size)(sk_pc_object* device, uint32_t heap_type);
    void (*device_get_resource_allocation_info)(sk_pc_object* device, uint32_t visible_mask, uint32_t num_descs, const void* descs_56_bytes, uint64_t out_16_bytes[2]);
    sk_hresult (*device_create_committed_resource)(sk_pc_object* device, const void* heap_properties_20_bytes, const void* resource_desc_56_bytes, uint32_t xs_flags, uint32_t xs_initial_state, const void* clear_value_20_bytes_or_null, sk_pc_object** out);
    void (*device_create_render_target_view)(sk_pc_object* device, sk_pc_object* resource_or_null, const sk_pc_rtv_desc* desc_or_null, sk_cpu_descriptor_handle dest);
    void (*device_copy_descriptors_simple)(sk_pc_object* device, uint32_t count, sk_cpu_descriptor_handle dest, sk_cpu_descriptor_handle src, uint32_t heap_type);
    sk_hresult (*device_check_feature_support)(sk_pc_object* device, uint32_t feature, void* data, uint32_t size);
    sk_hresult (*device_get_device_removed_reason)(sk_pc_object* device);
    void (*device_get_adapter_luid)(sk_pc_object* device, uint8_t luid_out[8]);

    sk_cpu_descriptor_handle (*heap_get_cpu_start)(sk_pc_object* heap);
    sk_gpu_descriptor_handle (*heap_get_gpu_start)(sk_pc_object* heap);
    void (*heap_get_desc)(sk_pc_object* heap, sk_pc_descriptor_heap_desc* out_desc);

    sk_hresult (*list_close)(sk_pc_object* list);
    sk_hresult (*list_reset)(sk_pc_object* list, sk_pc_object* allocator, sk_pc_object* initial_state);
    void (*list_om_set_render_targets)(sk_pc_object* list, uint32_t count, const sk_cpu_descriptor_handle* rtv, sk_bool32 single_handle_to_descriptor_range, const sk_cpu_descriptor_handle* dsv);
    void (*list_clear_render_target_view)(sk_pc_object* list, sk_cpu_descriptor_handle rtv, const float color[4], uint32_t num_rects, const void* rects);
    sk_pc_command_list_type (*list_get_type)(sk_pc_object* list);

    sk_hresult (*queue_execute_command_lists)(sk_pc_object* queue, uint32_t count, sk_pc_object* const* lists);

    uint64_t (*resource_get_gpu_virtual_address)(sk_pc_object* resource);
    void (*resource_get_desc)(sk_pc_object* resource, void* out_desc_56_bytes);

    uint32_t (*object_add_ref)(sk_pc_object* obj);
    uint32_t (*object_release)(sk_pc_object* obj);
    sk_hresult (*object_get_private_data)(sk_pc_object* obj, const sk_guid* guid, sk_uint* size, void* data);
    sk_hresult (*object_set_private_data)(sk_pc_object* obj, const sk_guid* guid, sk_uint size, const void* data);
    sk_hresult (*object_set_private_data_interface_null)(sk_pc_object* obj, const sk_guid* guid);
    sk_hresult (*object_set_name)(sk_pc_object* obj, const wchar_t* name);

    sk_hresult (*serialize_versioned_root_signature)(const void* desc_48_bytes, sk_pc_object** out_blob, sk_pc_object** out_error_blob);
    void* (*blob_get_buffer)(sk_pc_object* blob);
    size_t (*blob_get_size)(sk_pc_object* blob);

    sk_hresult (*device_create_root_signature)(sk_pc_object* device, uint32_t node_mask, const void* blob, size_t blob_bytes, sk_pc_object** out, uint32_t* out_lift_params);
    sk_hresult (*device_create_graphics_pipeline_state)(sk_pc_object* device, const void* desc_656_bytes, sk_pc_object** out);
    sk_hresult (*device_create_pipeline_state_stream)(sk_pc_object* device, const void* stream, size_t bytes, sk_pc_object** out);
    sk_hresult (*device_create_compute_pipeline_state)(sk_pc_object* device, const void* desc_56_bytes, sk_pc_object** out);
    void (*device_create_constant_buffer_view)(sk_pc_object* device, const void* desc_16_bytes_or_null, sk_cpu_descriptor_handle dest);
    void (*device_create_shader_resource_view)(sk_pc_object* device, sk_pc_object* resource_or_null, const void* desc_40_bytes_or_null, sk_cpu_descriptor_handle dest);
    void (*device_create_unordered_access_view)(sk_pc_object* device, sk_pc_object* resource_or_null, sk_pc_object* counter_or_null, const void* desc_40_bytes_or_null, sk_cpu_descriptor_handle dest);
    void (*device_create_depth_stencil_view)(sk_pc_object* device, sk_pc_object* resource_or_null, const void* desc_24_bytes_or_null, sk_cpu_descriptor_handle dest);
    void (*device_create_sampler)(sk_pc_object* device, const void* desc_52_bytes, sk_cpu_descriptor_handle dest);
    void (*device_copy_descriptors)(sk_pc_object* device, uint32_t num_dest_ranges, const sk_cpu_descriptor_handle* dest_starts, const uint32_t* dest_sizes, uint32_t num_src_ranges, const sk_cpu_descriptor_handle* src_starts, const uint32_t* src_sizes, uint32_t heap_type);
    sk_hresult (*device_create_heap)(sk_pc_object* device, const void* desc_48_bytes, sk_pc_object** out);
    sk_hresult (*device_create_placed_resource)(sk_pc_object* device, sk_pc_object* heap, uint64_t heap_offset, const void* desc_56_bytes, uint32_t xs_flags, uint32_t xs_initial_state, sk_bool32 on_arena_heap, const void* clear_value_20_bytes_or_null, sk_pc_object** out);
    sk_hresult (*device_create_committed_resource3)(sk_pc_object* device, const void* heap_properties_20_bytes, uint32_t heap_flags, const void* desc1_64_bytes, uint32_t xs_flags, uint32_t xs_layout, const void* clear_value_20_bytes_or_null, sk_pc_object** out);
    sk_hresult (*device_create_placed_resource1)(sk_pc_object* device, sk_pc_object* heap, uint64_t heap_offset, const void* desc1_64_bytes, uint32_t xs_flags, uint32_t xs_layout, const void* clear_value_20_bytes_or_null, sk_pc_object** out);
    uint32_t (*resource_state_from_layout)(uint32_t xs_layout);
    sk_hresult (*device_create_reserved_resource)(sk_pc_object* device, const void* desc_56_bytes, uint32_t xs_flags, uint32_t xs_initial_state, const void* clear_value_20_bytes_or_null, sk_pc_object** out);
    sk_hresult (*device_create_fence)(sk_pc_object* device, uint64_t initial_value, uint32_t flags, sk_pc_object** out);
    sk_hresult (*device_create_query_heap)(sk_pc_object* device, const void* desc_12_bytes, sk_pc_object** out);
    sk_hresult (*device_create_command_signature)(sk_pc_object* device, const void* desc_24_bytes, sk_pc_object* root_signature_or_null, sk_pc_object** out);
    sk_hresult (*device_open_existing_heap_from_address)(sk_pc_object* device, const void* address, sk_pc_object** out);
    void (*device_get_copyable_footprints)(sk_pc_object* device, const void* desc_56_bytes, uint32_t first_subresource, uint32_t num_subresources, uint64_t base_offset, void* layouts_or_null, uint32_t* num_rows_or_null, uint64_t* row_sizes_or_null, uint64_t* total_bytes_or_null);
    void (*device_get_copyable_footprints_xs)(sk_pc_object* device, const void* desc_56_bytes, uint32_t xs_flags, uint32_t first_subresource, uint32_t num_subresources, uint64_t base_offset, void* layouts_or_null, uint32_t* num_rows_or_null, uint64_t* row_sizes_or_null, uint64_t* total_bytes_or_null);

    sk_hresult (*list_clear_state)(sk_pc_object* list, sk_pc_object* pipeline_state_or_null);
    void (*list_draw_instanced)(sk_pc_object* list, uint32_t vertex_count_per_instance, uint32_t instance_count, uint32_t start_vertex_location, uint32_t start_instance_location);
    void (*list_draw_indexed_instanced)(sk_pc_object* list, uint32_t index_count_per_instance, uint32_t instance_count, uint32_t start_index_location, int32_t base_vertex_location, uint32_t start_instance_location);
    void (*list_dispatch)(sk_pc_object* list, uint32_t x, uint32_t y, uint32_t z);
    void (*list_copy_buffer_region)(sk_pc_object* list, sk_pc_object* dst, uint64_t dst_offset, sk_pc_object* src, uint64_t src_offset, uint64_t num_bytes);
    void (*list_copy_texture_region)(sk_pc_object* list, const void* dst_48_bytes, uint32_t dst_x, uint32_t dst_y, uint32_t dst_z, const void* src_48_bytes, const void* src_box_24_bytes_or_null);
    void (*list_copy_resource)(sk_pc_object* list, sk_pc_object* dst, sk_pc_object* src);
    void (*list_resolve_subresource)(sk_pc_object* list, sk_pc_object* dst, uint32_t dst_subresource, sk_pc_object* src, uint32_t src_subresource, uint32_t format);
    void (*list_ia_set_primitive_topology)(sk_pc_object* list, uint32_t topology);
    void (*list_rs_set_viewports)(sk_pc_object* list, uint32_t count, const void* viewports_24_bytes);
    void (*list_rs_set_scissor_rects)(sk_pc_object* list, uint32_t count, const void* rects_16_bytes);
    void (*list_om_set_blend_factor)(sk_pc_object* list, const float factor[4]);
    void (*list_om_set_stencil_ref)(sk_pc_object* list, uint32_t stencil_ref);
    void (*list_set_pipeline_state)(sk_pc_object* list, sk_pc_object* pipeline_state);
    void (*list_resource_barrier)(sk_pc_object* list, uint32_t count, const void* xs_barriers_32_bytes);
    void (*list_global_barrier)(sk_pc_object* list, sk_bool32 wait_shader, sk_bool32 flush_memory);
    void (*list_begin_query)(sk_pc_object* list, sk_pc_object* query_heap, uint32_t type, uint32_t index);
    void (*list_end_query)(sk_pc_object* list, sk_pc_object* query_heap, uint32_t type, uint32_t index);
    void (*list_resolve_query_data)(sk_pc_object* list, sk_pc_object* query_heap, uint32_t type, uint32_t start_index, uint32_t num_queries, sk_pc_object* dst, uint64_t dst_offset);
    void (*list_set_predication)(sk_pc_object* list, sk_pc_object* buffer_or_null, uint64_t offset, uint32_t operation);
    void (*list_set_descriptor_heaps)(sk_pc_object* list, uint32_t count, sk_pc_object* const* heaps);
    void (*list_set_compute_root_signature)(sk_pc_object* list, sk_pc_object* root_signature_or_null);
    void (*list_set_graphics_root_signature)(sk_pc_object* list, sk_pc_object* root_signature_or_null);
    void (*list_set_compute_root_descriptor_table)(sk_pc_object* list, uint32_t index, sk_gpu_descriptor_handle base);
    void (*list_set_graphics_root_descriptor_table)(sk_pc_object* list, uint32_t index, sk_gpu_descriptor_handle base);
    void (*list_set_compute_root_32bit_constant)(sk_pc_object* list, uint32_t index, uint32_t data, uint32_t offset);
    void (*list_set_graphics_root_32bit_constant)(sk_pc_object* list, uint32_t index, uint32_t data, uint32_t offset);
    void (*list_set_compute_root_32bit_constants)(sk_pc_object* list, uint32_t index, uint32_t count, const void* data, uint32_t offset);
    void (*list_set_graphics_root_32bit_constants)(sk_pc_object* list, uint32_t index, uint32_t count, const void* data, uint32_t offset);
    void (*list_set_compute_root_cbv)(sk_pc_object* list, uint32_t index, uint64_t address);
    void (*list_set_graphics_root_cbv)(sk_pc_object* list, uint32_t index, uint64_t address);
    void (*list_set_compute_root_srv)(sk_pc_object* list, uint32_t index, uint64_t address);
    void (*list_set_graphics_root_srv)(sk_pc_object* list, uint32_t index, uint64_t address);
    void (*list_set_compute_root_uav)(sk_pc_object* list, uint32_t index, uint64_t address);
    void (*list_set_graphics_root_uav)(sk_pc_object* list, uint32_t index, uint64_t address);
    void (*list_ia_set_index_buffer)(sk_pc_object* list, const void* view_16_bytes_or_null);
    void (*list_ia_set_vertex_buffers)(sk_pc_object* list, uint32_t start_slot, uint32_t count, const void* views_16_bytes_or_null);
    void (*list_so_set_targets)(sk_pc_object* list, uint32_t start_slot, uint32_t count, const void* views_24_bytes_or_null);
    void (*list_clear_depth_stencil_view)(sk_pc_object* list, sk_cpu_descriptor_handle dsv, uint32_t clear_flags, float depth, uint8_t stencil, uint32_t num_rects, const void* rects);
    void (*list_clear_uav_uint)(sk_pc_object* list, sk_gpu_descriptor_handle gpu, sk_cpu_descriptor_handle cpu, sk_pc_object* resource, const uint32_t values[4], uint32_t num_rects, const void* rects);
    void (*list_clear_uav_float)(sk_pc_object* list, sk_gpu_descriptor_handle gpu, sk_cpu_descriptor_handle cpu, sk_pc_object* resource, const float values[4], uint32_t num_rects, const void* rects);
    void (*list_discard_resource)(sk_pc_object* list, sk_pc_object* resource, const void* region_24_bytes_or_null);
    void (*list_execute_indirect)(sk_pc_object* list, sk_pc_object* command_signature, uint32_t max_count, sk_pc_object* argument_buffer, uint64_t argument_offset, sk_pc_object* count_buffer_or_null, uint64_t count_offset);
    void (*list_execute_bundle)(sk_pc_object* list, sk_pc_object* bundle);
    void (*list_set_marker)(sk_pc_object* list, uint32_t metadata, const void* data, uint32_t size);
    void (*list_begin_event)(sk_pc_object* list, uint32_t metadata, const void* data, uint32_t size);
    void (*list_end_event)(sk_pc_object* list);
    void (*list_om_set_depth_bounds)(sk_pc_object* list, float min, float max);
    void (*list_write_buffer_immediate)(sk_pc_object* list, uint32_t count, const void* params_16_bytes, const void* modes_4_bytes_or_null);
    void (*list_dispatch_mesh)(sk_pc_object* list, uint32_t x, uint32_t y, uint32_t z);

    void (*d3d12_heap_get_desc)(sk_pc_object* heap, void* out_desc_48_bytes);
    sk_hresult (*resource_map)(sk_pc_object* resource, void** out_data, const void* read_range_16_bytes_or_null);
    void (*resource_unmap)(sk_pc_object* resource, const void* written_range_16_bytes_or_null);
    uint64_t (*fence_get_completed_value)(sk_pc_object* fence);
    sk_hresult (*fence_set_event_on_completion)(sk_pc_object* fence, uint64_t value, void* event);
    sk_hresult (*fence_signal)(sk_pc_object* fence, uint64_t value);
    sk_hresult (*queue_signal)(sk_pc_object* queue, sk_pc_object* fence, uint64_t value);
    sk_hresult (*queue_wait)(sk_pc_object* queue, sk_pc_object* fence, uint64_t value);
    sk_hresult (*command_queue_wait_idle)(sk_pc_object* queue, sk_pc_object* device);
    sk_hresult (*queue_get_timestamp_frequency)(sk_pc_object* queue, uint64_t* out_frequency);
    sk_hresult (*allocator_reset)(sk_pc_object* allocator);
    sk_hresult (*resource_write_to_subresource)(sk_pc_object* resource, uint32_t dst_subresource, const void* dst_box_24_bytes_or_null, const void* src_data, uint32_t src_row_pitch, uint32_t src_depth_pitch);
    sk_hresult (*resource_read_from_subresource)(sk_pc_object* resource, void* dst_data, uint32_t dst_row_pitch, uint32_t dst_depth_pitch, uint32_t src_subresource, const void* src_box_24_bytes_or_null);

    void (*device_get_custom_heap_properties)(sk_pc_object* device, uint32_t node_mask, uint32_t heap_type, void* out_20_bytes);
    void (*device_get_adapter_name)(sk_pc_object* device, char* out_name, uint32_t out_bytes);

    sk_hresult (*present_create)(sk_pc_object* device, void* window, uint32_t width, uint32_t height, uint32_t format);
    sk_bool32 (*present_ready)(void);
    sk_hresult (*present_copy_resource)(sk_pc_object* source, sk_pc_object* title_queue);
    sk_hresult (*present_show)(uint32_t sync_interval, uint32_t flags);

    sk_hresult (*list_barrier)(sk_pc_object* list, uint32_t group_count, const void* groups_16_bytes);
    sk_hresult (*timestamp_ring_create)(sk_pc_object* device, uint32_t count, sk_pc_object** out_query_heap, sk_pc_object** out_readback, const volatile uint64_t** out_values);
    void (*list_write_timestamp)(sk_pc_object* list, sk_pc_object* query_heap, sk_pc_object* readback, uint32_t index);
    sk_hresult (*list_draw_topology)(sk_pc_object* list, uint32_t kind, uint32_t vertex_count, uint32_t instance_count, uint32_t start_vertex, uint32_t start_instance);
    sk_hresult (*device_rt_prebuild_info)(sk_pc_object* device, const void* inputs_24_bytes, uint32_t instance_override, void* out_info_24_bytes);
    sk_hresult (*list_rt_build)(sk_pc_object* list, const void* desc_48_bytes, uint32_t num_postbuild, const void* postbuild_descs_16_bytes_or_null);
    sk_hresult (*list_rt_emit_postbuild)(sk_pc_object* list, const void* desc_16_bytes, uint32_t num_sources, const void* sources_8_bytes);
    sk_hresult (*list_rt_copy)(sk_pc_object* list, uint64_t dst, uint64_t src, uint32_t mode);
} sk_pc_api;

sk_pc_api* sk_pc_api_get(void);

#endif
