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
            w->guest_format = (uint32_t)pDesc->Format;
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
        hr = sk_api->device_create_placed_resource1(sk_pc_of(pDevice), arena_heap, page_offset, &local, (UINT)pDesc->Flags, (UINT)InitialLayout, pOptimizedClearValue, &resource);
        uint32_t aliases = 0;
        int refusal = SK_COVER_TAKEN;
        if (SUCCEEDED(hr) && resource)
            placed_page = sk_cover_place(page_guest, cover_bytes, resource, &aliases, &refusal);
        if (SUCCEEDED(hr) && !placed_page)
        {
            const char* reason = "the cover registry refused the placement for an unknown reason";
            if (refusal == SK_COVER_REFUSED_MISMATCH)
                reason = "the cover registry refused the placement, its heap mapping disagrees with a live cover on the same bytes";
            else if (refusal == SK_COVER_REFUSED_FULL)
                reason = "the cover registry is full, no slot is left for this placement";
            else if (refusal == SK_COVER_REFUSED_COVERED)
                reason = "a cover with the same base already holds at least these bytes, the new placement was not recorded";
            sk_x1_refuse_note(reason, ResourceLocation, &desc, &region, window.index, __builtin_return_address(0));
            hr = E_FAIL;
        }
        else if (aliases)
        {
            char alias_line[220];
            const int an = _snprintf_s(alias_line, sizeof(alias_line), _TRUNCATE,
                "CreatePlacedResourceX1: alias base=0x%llx bytes=0x%llx overlaps=%u live cover(s) in the same heap",
                (unsigned long long)page_guest, (unsigned long long)cover_bytes, aliases);
            if (an > 0)
                sk_xbox_log(alias_line);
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
        w->guest_format = (uint32_t)pDesc->Format;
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
        sk_wrap_of(*ppvResource)->guest_format = (uint32_t)pDesc->Format;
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
