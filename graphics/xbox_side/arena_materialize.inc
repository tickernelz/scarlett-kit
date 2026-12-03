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
    if (sk_xg_guest_desc(guest_desc))
    {
        c->refuse = "the GDKX depth/stencil planes differ from the PC depth image, no guest copy";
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
        uint64_t extent_base = 0;
        uint64_t extent_bytes = 0;
        const ULONG_PTR base = (ULONG_PTR)mbi.AllocationBase;
        if (!sk_allocation_extent(location, &extent_base, &extent_bytes) || extent_base != base)
        {
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "materialize: no committed allocation extent base=0x%llx region=0x%llx for location=0x%llx", (unsigned long long)base, (unsigned long long)mbi.RegionSize, (unsigned long long)location);
            if (n > 0)
                sk_xbox_log(line);
            sk_arena_map_observe_external(location, 1, pResourceDesc);
            return nullptr;
        }
        if (!sk_window_adopt(extent_base, extent_bytes) || !sk_window_of(location, &window))
        {
            int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "materialize: xmem refused to adopt base=0x%llx extent=0x%llx region=0x%llx for location=0x%llx", (unsigned long long)base, (unsigned long long)extent_bytes, (unsigned long long)mbi.RegionSize, (unsigned long long)location);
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
    sk_perf_view_call(SK_PERF_VIEW_PLACED, __builtin_return_address(0));
    if (!pDesc)
        return;
    if (!pDesc->ResourceLocation)
    {
        sk_null_shader_resource_view(pDevice, pDesc, DestDescriptor);
        return;
    }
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
        if (local.ViewDimension != D3D12_SRV_DIMENSION_BUFFER)
        {
            SK_LOG_ONCE("CreatePlacedRawShaderResourceViewX: a texture-dimension view at an offset inside the block keeps the block base, as main did");
        }
        else
        {
            sk_buffer_view_fields fields = { local.Format, local.Buffer.Flags, local.Buffer.FirstElement, local.Buffer.NumElements, local.Buffer.StructureByteStride };
            if (!sk_buffer_view_shift(&fields, skew, D3D12_BUFFER_SRV_FLAG_RAW, D3D12XBOX_BUFFER_SRV_FLAG_STRIDED_TYPED, false, "CreatePlacedRawShaderResourceViewX", __builtin_return_address(0)))
            {
                sk_arena_map_mark_unfilled(pDesc->ResourceLocation, DestDescriptor.ptr);
                return;
            }
            local.Format = fields.format;
            local.Buffer.Flags = static_cast<D3D12_BUFFER_SRV_FLAGS>(fields.flags);
            local.Buffer.FirstElement = fields.first_element;
            local.Buffer.NumElements = fields.num_elements;
            local.Buffer.StructureByteStride = fields.structure_byte_stride;
        }
    }
    sk_api->device_create_shader_resource_view(sk_pc_of(pDevice), view_pc, &local.Format, sk_translate_cpu_handle(sk_cpu_descriptor_handle{ DestDescriptor.ptr }));
}

void D3DAPI sk_device_CreatePlacedRawUnorderedAccessViewX(ID3D12Device* pDevice, const D3D12_RESOURCE_DESC* pResourceDesc, const D3D12XBOX_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor)
{
    sk_perf_view_call(SK_PERF_VIEW_PLACED, __builtin_return_address(0));
    if (!pDesc)
        return;
    if (!pDesc->ResourceLocation)
    {
        sk_null_unordered_access_view(pDevice, pDesc, DestDescriptor);
        return;
    }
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
        if (local.ViewDimension != D3D12_UAV_DIMENSION_BUFFER)
        {
            SK_LOG_ONCE("CreatePlacedRawUnorderedAccessViewX: a texture-dimension view at an offset inside the block keeps the block base, as main did");
        }
        else
        {
            sk_buffer_view_fields fields = { local.Format, local.Buffer.Flags, local.Buffer.FirstElement, local.Buffer.NumElements, local.Buffer.StructureByteStride };
            if (!sk_buffer_view_shift(&fields, skew, D3D12_BUFFER_UAV_FLAG_RAW, D3D12XBOX_BUFFER_UAV_FLAG_STRIDED_TYPED, pDesc->CounterResourceLocation != 0, "CreatePlacedRawUnorderedAccessViewX", __builtin_return_address(0)))
            {
                sk_arena_map_mark_unfilled(pDesc->ResourceLocation, DestDescriptor.ptr);
                return;
            }
            local.Format = fields.format;
            local.Buffer.Flags = static_cast<D3D12_BUFFER_UAV_FLAGS>(fields.flags);
            local.Buffer.FirstElement = fields.first_element;
            local.Buffer.NumElements = fields.num_elements;
            local.Buffer.StructureByteStride = fields.structure_byte_stride;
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
