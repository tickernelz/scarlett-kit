HRESULT D3DAPI sk_device_CreateGraphicsPipelineState(ID3D12Device* pDevice, const D3D12_GRAPHICS_PIPELINE_STATE_DESC* pDesc, REFIID riid, void** ppPipelineState)
{
    if (!ppPipelineState)
        return E_POINTER;
    (*ppPipelineState) = nullptr;
    if (!sk_iid_is_pso(riid))
        return E_NOINTERFACE;
    SK_LOG_ONCE("CreateGraphicsPipelineState: shader bytecode is RDNA2 machine code, no PC equivalent until the shader lifter provides DXIL, E_NOTIMPL");
    return E_NOTIMPL;
}

HRESULT D3DAPI sk_device_CreateComputePipelineState(ID3D12Device* pDevice, const D3D12_COMPUTE_PIPELINE_STATE_DESC* pDesc, REFIID riid, void** ppPipelineState)
{
    if (!ppPipelineState)
        return E_POINTER;
    (*ppPipelineState) = nullptr;
    if (!sk_iid_is_pso(riid))
        return E_NOINTERFACE;
    SK_LOG_ONCE("CreateComputePipelineState: shader bytecode is RDNA2 machine code, no PC equivalent until the shader lifter provides DXIL, E_NOTIMPL");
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
static volatile LONG sk_pso_blocked_cache_miss;
static volatile LONG sk_pso_blocked_not_lifted;
static volatile LONG sk_pso_blocked_dxil_refused;
static volatile LONG sk_pso_blocked_other;
static volatile LONG sk_pso_blocked_rect_gs;
static volatile LONG sk_pso_rect_gs;
static uint64_t sk_pso_block_keys[256];
static volatile LONG sk_pso_block_key_count;
static volatile LONG sk_pso_block_key_lock;
static HRESULT sk_pso_create_failed_hr[16];
static volatile LONG sk_pso_create_failed_hr_count;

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
    struct sk_pso_resolved resolved;
    sk_pso_resolve_payloads(stream, subobjects, subobject_count, &resolved);
    const void* rs_object = resolved.root_signature;
    const void* vs_blob = resolved.vs;
    const void* ps_blob = resolved.ps;
    const uint64_t vs_bytes64 = resolved.vs_bytes;
    const uint64_t ps_bytes64 = resolved.ps_bytes;
    sk_pso_resolvers resolvers;
    memset(&resolvers, 0, sizeof(resolvers));
    resolvers.root_signature = rs_object ? sk_pc_of(reinterpret_cast<IGraphicsUnknown*>(const_cast<void*>(rs_object))) : nullptr;
    sk_dxil_outcome vs_outcome = SK_DXIL_BAD_BLOB;
    sk_dxil_outcome ps_outcome = SK_DXIL_BAD_BLOB;
    if (vs_blob && vs_bytes64 <= 0xffffffffull)
        vs_outcome = sk_dxil_resolve(vs_blob, static_cast<uint32_t>(vs_bytes64), &resolvers.vs, &resolvers.vs_bytes);
    if (ps_blob && ps_bytes64 <= 0xffffffffull)
        ps_outcome = sk_dxil_resolve(ps_blob, static_cast<uint32_t>(ps_bytes64), &resolvers.ps, &resolvers.ps_bytes);
    uint32_t topology_type = 0;
    for (size_t i = 0; i < subobject_count; i++)
        if (subobjects[i].type == 14)
            memcpy(&topology_type, stream + subobjects[i].offset + subobjects[i].payload_offset, sizeof(topology_type));
    unsigned char rect_gs_source[SK_RECT_GS_SOURCE_MAX];
    uint32_t rect_gs_source_bytes = 0;
    sk_dxil_outcome rect_gs_outcome = SK_DXIL_HIT;
    if (topology_type == D3D12XBOX_PRIMITIVE_TOPOLOGY_TYPE_RECT && resolvers.vs)
    {
        rect_gs_source_bytes = sk_rect_gs_source(resolvers.vs, resolvers.vs_bytes, rect_gs_source, sizeof(rect_gs_source));
        rect_gs_outcome = rect_gs_source_bytes ? sk_dxil_resolve(rect_gs_source, rect_gs_source_bytes, &resolvers.rect_gs, &resolvers.rect_gs_bytes) : SK_DXIL_BAD_BLOB;
    }
    const bool rect_gs_missing = topology_type == D3D12XBOX_PRIMITIVE_TOPOLOGY_TYPE_RECT && resolvers.vs && !resolvers.rect_gs;
    unsigned char pc_stream[SK_PSO_OUT_CAPACITY];
    size_t pc_bytes = 0;
    sk_pso_report translate_report;
    const bool translated = sk_pso_translate(stream, pDesc->SizeInBytes, &resolvers, pc_stream, sizeof(pc_stream), &pc_bytes, &translate_report);
    HRESULT result = E_NOTIMPL;
    if (!translated)
    {
        InterlockedIncrement(&sk_pso_blocked);
        uint32_t probe = 0;
        const bool vs_missing = resolvers.vs == nullptr;
        const void* missing_blob = vs_missing ? vs_blob : (resolvers.ps ? nullptr : ps_blob);
        uint64_t missing_bytes = vs_missing ? vs_bytes64 : (resolvers.ps ? 0 : ps_bytes64);
        sk_dxil_outcome missing_outcome = !missing_blob ? SK_DXIL_HIT : (vs_missing ? vs_outcome : ps_outcome);
        if (!missing_blob && rect_gs_missing && rect_gs_source_bytes)
        {
            missing_blob = rect_gs_source;
            missing_bytes = rect_gs_source_bytes;
            missing_outcome = rect_gs_outcome;
        }
        const uint64_t block_key = missing_blob ? sk_dxil_key(missing_blob, (uint32_t)(missing_bytes <= 0xffffffffull ? missing_bytes : 0), &probe) : 0;
        if (rect_gs_missing && missing_blob == rect_gs_source)
            InterlockedIncrement(&sk_pso_blocked_rect_gs);
        else if (missing_outcome == SK_DXIL_CACHE_MISS)
            InterlockedIncrement(&sk_pso_blocked_cache_miss);
        else if (missing_outcome == SK_DXIL_NOT_LIFTED)
            InterlockedIncrement(&sk_pso_blocked_not_lifted);
        else if (missing_outcome == SK_DXIL_REFUSED)
            InterlockedIncrement(&sk_pso_blocked_dxil_refused);
        else
            InterlockedIncrement(&sk_pso_blocked_other);
        bool fresh = false;
        while (InterlockedCompareExchange(&sk_pso_block_key_lock, 1, 0) != 0)
            YieldProcessor();
        const LONG key_count = sk_pso_block_key_count;
        bool seen = false;
        for (LONG k = 0; k < key_count; ++k)
            if (sk_pso_block_keys[k] == block_key)
                seen = true;
        if (!seen && key_count < 256)
        {
            sk_pso_block_keys[key_count] = block_key;
            InterlockedIncrement(&sk_pso_block_key_count);
            fresh = true;
        }
        InterlockedExchange(&sk_pso_block_key_lock, 0);
        if (fresh)
        {
            n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: translation blocked: %s (kept=%u replaced=%u blocked=%u vs=%u ps=%u key=%016llx dxil=%s)",
                translate_report.first_block[0] ? translate_report.first_block : "no component translated",
                (unsigned)translate_report.kept, (unsigned)translate_report.replaced, (unsigned)translate_report.blocked,
                (unsigned)resolvers.vs_bytes, (unsigned)resolvers.ps_bytes, (unsigned long long)block_key,
                missing_blob ? sk_dxil_outcome_name(missing_outcome) : "-");
            if (n > 0)
                sk_xbox_log(line);
        }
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
                if (resolvers.rect_gs && InterlockedIncrement(&sk_pso_rect_gs) == 1)
                    SK_LOG_ONCE("CreatePipelineState: first rect-list pipeline created with its rect geometry shader");
                result = S_OK;
            }
            else
            {
                InterlockedIncrement(&sk_pso_create_failed);
                n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: wrap failed for the PC pipeline state");
                if (n > 0)
                    sk_xbox_log(line);
                result = E_FAIL;
            }
        }
        else
        {
            InterlockedIncrement(&sk_pso_create_failed);
            result = hr;
        }
        if (FAILED(hr))
        {
            bool fresh_hr = false;
            while (InterlockedCompareExchange(&sk_pso_block_key_lock, 1, 0) != 0)
                YieldProcessor();
            const LONG seen_hr = sk_pso_create_failed_hr_count;
            bool known = false;
            for (LONG k = 0; k < seen_hr; ++k)
                if (sk_pso_create_failed_hr[k] == hr)
                    known = true;
            if (!known && seen_hr < 16)
            {
                sk_pso_create_failed_hr[seen_hr] = hr;
                InterlockedIncrement(&sk_pso_create_failed_hr_count);
                fresh_hr = true;
            }
            InterlockedExchange(&sk_pso_block_key_lock, 0);
            if (fresh_hr)
            {
                n = _snprintf_s(line, sizeof(line), _TRUNCATE, "CreatePipelineState: pc create hr=0x%08lx bytes=0x%zx vs=%u ps=%u",
                    (unsigned long)hr, pc_bytes, (unsigned)resolvers.vs_bytes, (unsigned)resolvers.ps_bytes);
                if (n > 0)
                    sk_xbox_log(line);
            }
        }
    }
    if ((InterlockedCompareExchange(&sk_pso_created, 0, 0) + InterlockedCompareExchange(&sk_pso_blocked, 0, 0) + InterlockedCompareExchange(&sk_pso_create_failed, 0, 0)) % 64 == 0)
    {
        n = _snprintf_s(line, sizeof(line), _TRUNCATE,
            "CreatePipelineState: translate summary ok=%ld blocked=%ld cache_miss=%ld not_lifted=%ld dxil_refused=%ld other=%ld create_failed=%ld rect_gs=%ld rect_gs_missing=%ld",
            (long)InterlockedCompareExchange(&sk_pso_created, 0, 0), (long)InterlockedCompareExchange(&sk_pso_blocked, 0, 0),
            (long)InterlockedCompareExchange(&sk_pso_blocked_cache_miss, 0, 0), (long)InterlockedCompareExchange(&sk_pso_blocked_not_lifted, 0, 0),
            (long)InterlockedCompareExchange(&sk_pso_blocked_dxil_refused, 0, 0), (long)InterlockedCompareExchange(&sk_pso_blocked_other, 0, 0),
            (long)InterlockedCompareExchange(&sk_pso_create_failed, 0, 0), (long)InterlockedCompareExchange(&sk_pso_rect_gs, 0, 0),
            (long)InterlockedCompareExchange(&sk_pso_blocked_rect_gs, 0, 0));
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
    SK_LOG_ONCE("CreateGraphicsPipelineStateX: shader bytecode is RDNA2 machine code, no PC equivalent until the shader lifter provides DXIL, E_NOTIMPL");
    return E_NOTIMPL;
}

enum sk_compute_pso_reason
{
    SK_COMPUTE_PSO_OK = 0,
    SK_COMPUTE_PSO_CACHE,
    SK_COMPUTE_PSO_PC,
    SK_COMPUTE_PSO_INVALID,
    SK_COMPUTE_PSO_EXT,
    SK_COMPUTE_PSO_WRAP,
    SK_COMPUTE_PSO_REASON_COUNT
};

static volatile LONG sk_compute_pso_ok_count;
static volatile LONG sk_compute_pso_miss_count;
static volatile LONG sk_compute_pso_reason_counts[SK_COMPUTE_PSO_REASON_COUNT];

static void sk_compute_pso_note(const sk_pso_probe_compute_info& info, HRESULT result, sk_compute_pso_reason reason,
    const char* reason_name, HRESULT detail_hr, const uint32_t threads[3], uint32_t dxil_bytes, bool shader_limits,
    unsigned long long caller)
{
    if (!info.fresh)
        return;
    LONG ok = 0;
    LONG miss = 0;
    if (result == S_OK)
    {
        ok = InterlockedIncrement(&sk_compute_pso_ok_count);
        miss = InterlockedCompareExchange(&sk_compute_pso_miss_count, 0, 0);
        InterlockedIncrement(&sk_compute_pso_reason_counts[SK_COMPUTE_PSO_OK]);
    }
    else
    {
        miss = InterlockedIncrement(&sk_compute_pso_miss_count);
        ok = InterlockedCompareExchange(&sk_compute_pso_ok_count, 0, 0);
        InterlockedIncrement(&sk_compute_pso_reason_counts[reason]);
    }
    char line[640];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "CreateComputePipelineStateX: sha256=%s result=%s reason=%s detail_hr=0x%08lx dxil_bytes=%u numthreads=%u,%u,%u shader_limits=%s rs_sha256=%s [caller rva 0x%llx]",
        info.sha_hex, result == S_OK ? "S_OK" : "E_NOTIMPL", reason_name, (unsigned long)detail_hr, dxil_bytes,
        threads[0], threads[1], threads[2], shader_limits ? "discarded" : "none", info.rs_hex, caller);
    if (n > 0)
        sk_xbox_log(line);
    n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "CreateComputePipelineStateX: S_OK %ld / E_NOTIMPL %ld (cache=%ld pc=%ld invalid=%ld extended=%ld wrap=%ld)",
        (long)ok, (long)miss,
        (long)InterlockedCompareExchange(&sk_compute_pso_reason_counts[SK_COMPUTE_PSO_CACHE], 0, 0),
        (long)InterlockedCompareExchange(&sk_compute_pso_reason_counts[SK_COMPUTE_PSO_PC], 0, 0),
        (long)InterlockedCompareExchange(&sk_compute_pso_reason_counts[SK_COMPUTE_PSO_INVALID], 0, 0),
        (long)InterlockedCompareExchange(&sk_compute_pso_reason_counts[SK_COMPUTE_PSO_EXT], 0, 0),
        (long)InterlockedCompareExchange(&sk_compute_pso_reason_counts[SK_COMPUTE_PSO_WRAP], 0, 0));
    if (n > 0)
        sk_xbox_log(line);
}

HRESULT D3DAPI sk_device_CreateComputePipelineStateX(ID3D12Device* pDevice, const D3D12_COMPUTE_PIPELINE_STATE_DESC* pBaseDesc, UINT NumExtendedDescs, const D3D12XBOX_EXTENDED_COMPUTE_PIPELINE_STATE_DESC* pExtendedDescs, REFIID riid, void** ppPipelineState)
{
    if (!ppPipelineState)
        return E_POINTER;
    (*ppPipelineState) = nullptr;
    if (!sk_iid_is_pso(riid))
        return E_NOINTERFACE;
    if (!pDevice || !pBaseDesc)
        return E_INVALIDARG;
    const unsigned long long caller = (unsigned long long)sk_caller_rva(__builtin_return_address(0));
    sk_pso_probe_compute_info info;
    sk_pso_probe_compute(pBaseDesc, NumExtendedDescs, pExtendedDescs, caller, &info);
    HRESULT result = E_NOTIMPL;
    sk_compute_pso_reason reason = SK_COMPUTE_PSO_INVALID;
    const char* reason_name = "invalid_shader";
    HRESULT detail_hr = S_OK;
    uint32_t threads[3] = {};
    const void* dxil = nullptr;
    uint32_t dxil_bytes = 0;
    bool shader_limits = false;
    do
    {
        const void* source = pBaseDesc->CS.pShaderBytecode;
        const SIZE_T source_bytes = source ? pBaseDesc->CS.BytecodeLength : 0;
        if (!source || source_bytes < 32 || source_bytes > 0xffffffffu)
            break;
        if (!sk_compute_numthreads(source, source_bytes, threads))
        {
            reason_name = "numthreads_missing_or_invalid";
            break;
        }
        if (NumExtendedDescs && !pExtendedDescs)
        {
            reason = SK_COMPUTE_PSO_EXT;
            reason_name = "invalid_extended_desc";
            break;
        }
        bool extended_ok = true;
        for (UINT i = 0; i < NumExtendedDescs; ++i)
        {
            if (pExtendedDescs[i].Type != D3D12XBOX_EXTENDED_COMPUTE_PIPELINE_STATE_SHADER_LIMITS)
            {
                extended_ok = false;
                break;
            }
            shader_limits = true;
        }
        if (!extended_ok)
        {
            reason = SK_COMPUTE_PSO_EXT;
            reason_name = "unsupported_extended_desc";
            break;
        }
        sk_pc_object* pc_root_signature = nullptr;
        if (pBaseDesc->pRootSignature)
        {
            if (sk_wrap_of(pBaseDesc->pRootSignature)->kind != SK_KIND_ROOT_SIGNATURE)
            {
                reason_name = "invalid_root_signature";
                break;
            }
            pc_root_signature = sk_pc_of(pBaseDesc->pRootSignature);
            if (!pc_root_signature)
            {
                reason_name = "invalid_root_signature";
                break;
            }
        }
        if (!sk_dxil_lookup(source, static_cast<uint32_t>(source_bytes), &dxil, &dxil_bytes) || !dxil || !dxil_bytes)
        {
            reason = SK_COMPUTE_PSO_CACHE;
            reason_name = "dxil_cache_miss_or_refused";
            break;
        }
        D3D12_COMPUTE_PIPELINE_STATE_DESC pc_desc = *pBaseDesc;
        pc_desc.pRootSignature = reinterpret_cast<ID3D12RootSignature*>(pc_root_signature);
        pc_desc.CS.pShaderBytecode = dxil;
        pc_desc.CS.BytecodeLength = dxil_bytes;
        pc_desc.CachedPSO.pCachedBlob = nullptr;
        pc_desc.CachedPSO.CachedBlobSizeInBytes = 0;
        pc_desc.Flags = static_cast<D3D12_PIPELINE_STATE_FLAGS>(sk_compute_pc_flags(static_cast<uint32_t>(pBaseDesc->Flags)));
        sk_pc_object* pc_pso = nullptr;
        detail_hr = sk_api->device_create_compute_pipeline_state(sk_pc_of(pDevice), &pc_desc, &pc_pso);
        if (FAILED(detail_hr) || !pc_pso)
        {
            reason = SK_COMPUTE_PSO_PC;
            reason_name = "pc_create_failed";
            if (SUCCEEDED(detail_hr))
                detail_hr = E_FAIL;
            break;
        }
        detail_hr = sk_create_child(pDevice, SK_KIND_PIPELINE_STATE, sizeof(ID3D12PipelineState), &sk_pso_table, pc_pso, ppPipelineState);
        if (FAILED(detail_hr) || !(*ppPipelineState))
        {
            reason = SK_COMPUTE_PSO_WRAP;
            reason_name = "wrap_failed";
            if (SUCCEEDED(detail_hr))
                detail_hr = E_FAIL;
            break;
        }
        sk_wrap* wrap = sk_wrap_of(*ppPipelineState);
        wrap->compute_threads_x = threads[0];
        wrap->compute_threads_y = threads[1];
        wrap->compute_threads_z = threads[2];
        reason = SK_COMPUTE_PSO_OK;
        reason_name = "ok";
        detail_hr = S_OK;
        result = S_OK;
    } while (false);
    sk_compute_pso_note(info, result, reason, reason_name, detail_hr, threads, dxil_bytes, shader_limits, caller);
    return result;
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
