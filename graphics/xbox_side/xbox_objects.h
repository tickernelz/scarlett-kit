#pragma once
#include <windows.h>
#include <stdint.h>
#include "../neutral/neutral_api.h"

enum sk_kind
{
    SK_KIND_DEVICE,
    SK_KIND_COMMAND_QUEUE,
    SK_KIND_COMMAND_ALLOCATOR,
    SK_KIND_COMMAND_LIST,
    SK_KIND_DESCRIPTOR_HEAP,
    SK_KIND_RESOURCE,
    SK_KIND_HEAP,
    SK_KIND_FENCE,
    SK_KIND_ROOT_SIGNATURE,
    SK_KIND_COMMAND_SIGNATURE,
    SK_KIND_QUERY_HEAP,
    SK_KIND_PIPELINE_STATE
};

struct sk_wrap
{
    volatile LONG refs;
    sk_kind kind;
    sk_pc_object* pc;
    void* owner;
    uint32_t xs_flags;
    uint32_t compute_threads_x;
    uint32_t compute_threads_y;
    uint32_t compute_threads_z;
    void* heap;
    uint64_t arena_address;
    volatile LONG cpu_start_logged;
    void* mapped_data;
    uint64_t arena_base;
    uint64_t arena_count;
    uint64_t arena_skew;
    uint64_t guest_bytes;
    uint32_t guest_placed;
    void* arena_page;
    void* labels;
};

sk_wrap* sk_wrap_of(void* self);
void* sk_alloc_wrapped(sk_kind kind, size_t object_bytes, sk_pc_object* pc, void* owner);
void* sk_alloc_device(size_t object_bytes, sk_pc_object* pc);

extern "C" {
sk_pc_object* sk_arena_open(sk_pc_object* device);
}
