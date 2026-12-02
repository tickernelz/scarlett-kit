struct sk_frame_clock
{
    SRWLOCK lock;
    bool started;
    sk_frame_grid grid;
};

static volatile LONG sk_frame_token;
static sk_frame_clock sk_clock = { SRWLOCK_INIT, false, { 0, 0, 0, { 0, 0, 0 }, { INT64_MIN, INT64_MIN, INT64_MIN } } };
static const UINT sk_frame_default_interval_us = 16666;

static LONGLONG sk_frame_now_ticks(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

static void sk_frame_clock_start_locked(void)
{
    if (sk_clock.started)
        return;
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    sk_frame_grid_start(&sk_clock.grid, f.QuadPart, sk_frame_now_ticks(), sk_frame_us_to_ticks(sk_frame_default_interval_us, f.QuadPart));
    sk_clock.started = true;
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

static const LONG sk_pacing_logged_calls = 16;
static const LONGLONG sk_pacing_summary_frames = 100;

struct sk_pacing_window
{
    volatile LONG set_calls;
    volatile LONG schedule_calls;
    volatile LONG wait_calls[SK_FRAME_EVENT_TYPES];
    volatile LONG64 wait_ticks[SK_FRAME_EVENT_TYPES];
    volatile LONG64 wait_max_ticks[SK_FRAME_EVENT_TYPES];
    volatile LONG length_us;
    volatile LONG period;
    LONGLONG start_ticks;
    LONGLONG start_frame;
};

static sk_pacing_window sk_pacing;
static volatile LONG sk_pacing_set_total;
static volatile LONG sk_pacing_schedule_total;
static volatile LONG sk_pacing_wait_total;

static double sk_pacing_ms(LONGLONG ticks)
{
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return f.QuadPart > 0 ? (double)ticks * 1000.0 / (double)f.QuadPart : 0.0;
}

static void sk_pacing_raise(volatile LONG64* slot, LONG64 value)
{
    LONG64 seen = *slot;
    while (value > seen)
    {
        const LONG64 prior = InterlockedCompareExchange64(slot, value, seen);
        if (prior == seen)
            break;
        seen = prior;
    }
}

static void sk_pacing_summary(LONGLONG frame)
{
    const LONGLONG now = sk_frame_now_ticks();
    if (sk_pacing.start_frame == 0)
    {
        sk_pacing.start_frame = frame;
        sk_pacing.start_ticks = now;
        return;
    }
    if (frame % sk_pacing_summary_frames != 0)
        return;
    const LONGLONG frames = frame - sk_pacing.start_frame;
    const double present_ms = frames > 0 ? sk_pacing_ms(now - sk_pacing.start_ticks) / (double)frames : 0.0;
    sk_pacing.start_frame = frame;
    sk_pacing.start_ticks = now;
    LONGLONG interval_ticks = 0;
    LONGLONG freq = 0;
    AcquireSRWLockShared(&sk_clock.lock);
    interval_ticks = sk_clock.grid.interval;
    freq = sk_clock.grid.freq;
    ReleaseSRWLockShared(&sk_clock.lock);
    char waits[SK_FRAME_EVENT_TYPES][64];
    for (uint32_t t = 0; t < SK_FRAME_EVENT_TYPES; ++t)
    {
        const LONG n = InterlockedExchange(&sk_pacing.wait_calls[t], 0);
        const LONG64 ticks = InterlockedExchange64(&sk_pacing.wait_ticks[t], 0);
        const LONG64 max_ticks = InterlockedExchange64(&sk_pacing.wait_max_ticks[t], 0);
        _snprintf_s(waits[t], sizeof(waits[t]), _TRUNCATE, "%ld/%.3f/%.3f", (long)n, n > 0 ? sk_pacing_ms(ticks) / n : 0.0, sk_pacing_ms(max_ticks));
    }
    char line[400];
    const int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "pacing v=1 frame=%lld frames=%lld present_ms=%.3f interval_us=%.1f length_us=%ld period=%ld set=%ld schedule=%ld wait_n/avg_ms/max_ms origin=%s vblank=%s flip=%s",
        (long long)frame, (long long)frames, present_ms, freq > 0 ? (double)interval_ticks * 1000000.0 / (double)freq : 0.0, (long)sk_pacing.length_us, (long)sk_pacing.period,
        (long)InterlockedExchange(&sk_pacing.set_calls, 0), (long)InterlockedExchange(&sk_pacing.schedule_calls, 0), waits[D3D12XBOX_FRAME_EVENT_ORIGIN],
        waits[D3D12XBOX_FRAME_EVENT_DISPLAY_VBLANK], waits[D3D12XBOX_FRAME_EVENT_DISPLAY_FLIP]);
    if (n > 0)
        sk_xbox_log(line);
}

HRESULT D3DAPI sk_device_SetFrameIntervalX(ID3D12Device* pDevice, IDXGIOutput* pOutputSyncTarget, UINT LengthInMicroseconds, UINT PeriodInIntervals, D3D12XBOX_FRAME_INTERVAL_FLAGS Flags)
{
    (void)pDevice;
    InterlockedIncrement(&sk_pacing.set_calls);
    InterlockedExchange(&sk_pacing.length_us, (LONG)LengthInMicroseconds);
    InterlockedExchange(&sk_pacing.period, (LONG)PeriodInIntervals);
    const LONG call = InterlockedIncrement(&sk_pacing_set_total);
    const bool valid = sk_frame_interval_valid(LengthInMicroseconds, PeriodInIntervals) != 0;
    double interval_us = 0.0;
    if (valid)
    {
        AcquireSRWLockExclusive(&sk_clock.lock);
        sk_frame_clock_start_locked();
        sk_frame_grid_set_interval(&sk_clock.grid, sk_frame_interval_ticks(LengthInMicroseconds, PeriodInIntervals, sk_clock.grid.freq), sk_frame_now_ticks());
        interval_us = (double)sk_clock.grid.interval * 1000000.0 / (double)sk_clock.grid.freq;
        ReleaseSRWLockExclusive(&sk_clock.lock);
    }
    if (call <= sk_pacing_logged_calls)
    {
        char line[200];
        if (_snprintf_s(line, sizeof(line), _TRUNCATE, "SetFrameIntervalX #%ld length_us=%u period=%u flags=0x%x output=%d interval_us=%.1f [caller rva 0x%llx]", (long)call, LengthInMicroseconds,
                PeriodInIntervals, (unsigned)Flags, pOutputSyncTarget ? 1 : 0, interval_us, (unsigned long long)sk_caller_rva(__builtin_return_address(0))) > 0)
            sk_xbox_log(line);
    }
    return valid ? S_OK : E_INVALIDARG;
}

HRESULT D3DAPI sk_device_ScheduleFrameEventX(ID3D12Device* pDevice, D3D12XBOX_FRAME_EVENT_TYPE Type, UINT IntervalOffsetInMicroseconds, D3D12XBOX_SCHEDULE_FRAME_OBJECT_LIST* pAncillarySignalList, D3D12XBOX_SCHEDULE_FRAME_EVENT_FLAGS Flags)
{
    (void)pDevice;
    InterlockedIncrement(&sk_pacing.schedule_calls);
    const LONG call = InterlockedIncrement(&sk_pacing_schedule_total);
    if (call <= sk_pacing_logged_calls)
    {
        char line[200];
        if (_snprintf_s(line, sizeof(line), _TRUNCATE, "ScheduleFrameEventX #%ld type=%u offset_us=%u flags=0x%x signals=%d [caller rva 0x%llx]", (long)call, (unsigned)Type, IntervalOffsetInMicroseconds,
                (unsigned)Flags, pAncillarySignalList ? 1 : 0, (unsigned long long)sk_caller_rva(__builtin_return_address(0))) > 0)
            sk_xbox_log(line);
    }
    if (!sk_frame_event_type_valid(Type))
        return E_INVALIDARG;
    if (pAncillarySignalList)
    {
        SK_LOG_ONCE("ScheduleFrameEventX: ancillary signal lists have no PC equivalent yet, objects not signalled");
        return E_NOTIMPL;
    }
    AcquireSRWLockExclusive(&sk_clock.lock);
    sk_frame_clock_start_locked();
    sk_frame_grid_schedule(&sk_clock.grid, (uint32_t)Type, IntervalOffsetInMicroseconds);
    ReleaseSRWLockExclusive(&sk_clock.lock);
    return S_OK;
}

static HRESULT sk_frame_wait(D3D12XBOX_FRAME_EVENT_TYPE Type, UINT TimeOutInMs, D3D12XBOX_WAIT_FRAME_OBJECT_LIST* pAncillaryWaitList, D3D12XBOX_WAIT_FRAME_EVENT_FLAGS Flags, D3D12XBOX_FRAME_PIPELINE_TOKEN* pToken)
{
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
        const LONGLONG freq = sk_clock.grid.freq;
        int64_t next = 0;
        const bool fired = sk_frame_grid_poll(&sk_clock.grid, (uint32_t)Type, sk_frame_now_ticks(), &next) != 0;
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

HRESULT D3DAPI sk_device_WaitFrameEventX(ID3D12Device* pDevice, D3D12XBOX_FRAME_EVENT_TYPE Type, UINT TimeOutInMs, D3D12XBOX_WAIT_FRAME_OBJECT_LIST* pAncillaryWaitList, D3D12XBOX_WAIT_FRAME_EVENT_FLAGS Flags, D3D12XBOX_FRAME_PIPELINE_TOKEN* pToken)
{
    (void)pDevice;
    const LONGLONG start = sk_frame_now_ticks();
    const HRESULT hr = sk_frame_wait(Type, TimeOutInMs, pAncillaryWaitList, Flags, pToken);
    const LONGLONG waited = sk_frame_now_ticks() - start;
    if ((UINT)Type < SK_FRAME_EVENT_TYPES)
    {
        InterlockedIncrement(&sk_pacing.wait_calls[Type]);
        InterlockedExchangeAdd64(&sk_pacing.wait_ticks[Type], waited);
        sk_pacing_raise(&sk_pacing.wait_max_ticks[Type], waited);
    }
    const LONG call = InterlockedIncrement(&sk_pacing_wait_total);
    if (call <= sk_pacing_logged_calls)
    {
        char line[220];
        if (_snprintf_s(line, sizeof(line), _TRUNCATE, "WaitFrameEventX #%ld type=%u timeout_ms=%u flags=0x%x waited_ms=%.3f hr=0x%08lx token=%llu [caller rva 0x%llx]", (long)call, (unsigned)Type,
                TimeOutInMs, (unsigned)Flags, sk_pacing_ms(waited), (unsigned long)hr, pToken ? (unsigned long long)(*pToken) : 0ull,
                (unsigned long long)sk_caller_rva(__builtin_return_address(0))) > 0)
            sk_xbox_log(line);
    }
    return hr;
}

HRESULT D3DAPI sk_device_GetFrameStatisticsX(ID3D12Device* pDevice, D3D12XBOX_FRAME_PIPELINE_TOKEN Token, D3D12XBOX_FRAME_STATISTICS_TYPE TypeSet, UINT* pCount, D3D12XBOX_FRAME_STATISTICS* pStatistics)
{
    (void)pDevice;
    (void)Token;
    (void)TypeSet;
    (void)pCount;
    (void)pStatistics;
    SK_LOG_ONCE("GetFrameStatisticsX: frame statistics are not measured on PC, E_NOTIMPL");
    sk_perf_frame_stats_call(false);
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

static HRESULT sk_queue_PresentX_impl(ID3D12CommandQueue* pQueue, UINT PlaneCount, const D3D12XBOX_PRESENT_PLANE_PARAMETERS* pPlaneParameters, const D3D12XBOX_PRESENT_PARAMETERS* pPresentParameters)
{
    const LONGLONG frame = InterlockedIncrement64(&sk_ms_frames);
    sk_memstats_maybe_emit();
    sk_pacing_summary(frame);
    sk_perf_frame_tick();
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


HRESULT D3DAPI sk_queue_PresentX(ID3D12CommandQueue* pQueue, UINT PlaneCount, const D3D12XBOX_PRESENT_PLANE_PARAMETERS* pPlaneParameters, const D3D12XBOX_PRESENT_PARAMETERS* pPresentParameters)
{
    const uint64_t perf_start = sk_perf_present_call();
    const HRESULT hr = sk_queue_PresentX_impl(pQueue, PlaneCount, pPlaneParameters, pPresentParameters);
    sk_perf_present_finish(perf_start, hr);
    sk_ft_hook(1, SUCCEEDED(hr) ? 1 : 0);
    return hr;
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

static volatile LONG64 sk_fence_wait_cell_address;
static volatile LONG64 sk_fence_wait_target;

void sk_fence_wait_seen(uint64_t cell_address, uint64_t target)
{
    InterlockedExchange64(&sk_fence_wait_cell_address, static_cast<LONG64>(cell_address));
    InterlockedExchange64(&sk_fence_wait_target, static_cast<LONG64>(target));
}

static void sk_fence_wait_writer(ID3D12Fence* pFence, const char* how, int queue_type, uint64_t value, void* return_address)
{
    const uint64_t* cell = sk_fence_cell(pFence);
    if (reinterpret_cast<LONG64>(cell) != InterlockedCompareExchange64(&sk_fence_wait_cell_address, 0, 0))
        return;
    static volatile LONG writes;
    static volatile LONG reported_writes;
    static volatile LONG64 last_ms;
    const LONG n = InterlockedIncrement(&writes);
    const LONG64 now = static_cast<LONG64>(GetTickCount64());
    const LONG64 last = InterlockedCompareExchange64(&last_ms, 0, 0);
    if (n > 8 && last && now - last < 1000)
        return;
    if (InterlockedCompareExchange64(&last_ms, now, last) != last && n > 8)
        return;
    const LONG since = n - InterlockedExchange(&reported_writes, n);
    char line[288];
    const int len = _snprintf_s(line, sizeof(line), _TRUNCATE, "fence wait writer: %s queue_type=%d value=0x%llx cell=0x%llx waiter_target=0x%llx writes=%ld since_last=%ld",
        how, queue_type, static_cast<unsigned long long>(value), static_cast<unsigned long long>(*reinterpret_cast<const volatile LONG64*>(cell)),
        static_cast<unsigned long long>(InterlockedCompareExchange64(&sk_fence_wait_target, 0, 0)), n, since);
    if (len > 0)
        sk_stub_log(line, return_address);
}

HRESULT D3DAPI sk_queue_Signal(ID3D12CommandQueue* pQueue, ID3D12Fence* pFence, UINT64 Value)
{
    if (!pFence || sk_wrap_of(pFence)->kind != SK_KIND_FENCE)
        return E_INVALIDARG;
    const HRESULT hr = sk_api->queue_signal(sk_pc_of(pQueue), sk_pc_of(pFence), Value);
    if (SUCCEEDED(hr))
    {
        sk_fence_cell_publish(pFence);
        sk_fence_watch(pFence, Value);
        sk_fence_wait_writer(pFence, "queue Signal", static_cast<int>(pQueue->m_Type), Value, __builtin_return_address(0));
    }
    return hr;
}

HRESULT D3DAPI sk_queue_Wait(ID3D12CommandQueue* pQueue, ID3D12Fence* pFence, UINT64 Value)
{
    if (!pFence || sk_wrap_of(pFence)->kind != SK_KIND_FENCE)
        return E_INVALIDARG;
    const HRESULT hr = sk_api->queue_wait(sk_pc_of(pQueue), sk_pc_of(pFence), Value);
    if (SUCCEEDED(hr))
    {
        sk_fence_cell_publish(pFence);
        sk_fence_wait_writer(pFence, "queue Wait", static_cast<int>(pQueue->m_Type), Value, __builtin_return_address(0));
    }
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
    {
        sk_fence_cell_raise(sk_fence_cell(pFence), Value);
        sk_fence_wait_writer(pFence, "CPU Signal", -1, Value, __builtin_return_address(0));
    }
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
