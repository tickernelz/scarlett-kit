#define SK_FT_BUCKETS 159
#define SK_FT_EDGE_COUNT 160
#define SK_FT_LINE 2048

struct sk_ft_sample
{
    double t_ms;
    double win_ms;
    double first_ok_ms;
    uint64_t present_calls;
    uint64_t present_ok;
    uint64_t present_fail;
    uint64_t ok_total;
    uint64_t ecl;
    uint64_t ecl_total;
    uint64_t ft_n;
    double ft_sum;
    double ft_sumsq;
    double ft_max;
    uint64_t gt33;
    uint64_t gt34;
    uint64_t gt50;
    uint64_t gt100;
    uint64_t pso_calls;
    uint32_t hist[SK_FT_BUCKETS];
};

static double sk_ft_edges[SK_FT_EDGE_COUNT];
static volatile LONG sk_ft_state = -1;
static LONG64 sk_ft_interval_ms = 1000;
static LARGE_INTEGER sk_ft_freq;
static volatile LONG sk_ft_lock;
static int sk_ft_started;
static int sk_ft_have_ok;
static uint64_t sk_ft_origin;
static uint64_t sk_ft_window;
static uint64_t sk_ft_last_ok;
static uint64_t sk_ft_first_ok;
static uint64_t sk_ft_pso_seen;
static volatile LONG64 sk_ft_ok_total;
static volatile LONG64 sk_ft_ecl_total;
static uint64_t sk_ft_present_calls;
static uint64_t sk_ft_present_ok;
static uint64_t sk_ft_present_fail;
static uint64_t sk_ft_ecl;
static uint64_t sk_ft_ft_n;
static uint64_t sk_ft_gt33;
static uint64_t sk_ft_gt34;
static uint64_t sk_ft_gt50;
static uint64_t sk_ft_gt100;
static double sk_ft_sum;
static double sk_ft_sumsq;
static double sk_ft_max;
static uint32_t sk_ft_hist[SK_FT_BUCKETS];

static void sk_ft_emit(const char* body);
static uint64_t sk_ft_pso_now(void);

static double sk_ft_ms(uint64_t ticks)
{
    return sk_ft_freq.QuadPart ? (double)ticks * 1000.0 / (double)sk_ft_freq.QuadPart : 0.0;
}

static void sk_ft_build_edges(void)
{
    int k = 0;
    for (int i = 0; i <= 20; ++i)
        sk_ft_edges[k++] = (double)i;
    for (int i = 81; i <= 200; ++i)
        sk_ft_edges[k++] = (double)i / 4.0;
    for (int i = 55; i <= 100; i += 5)
        sk_ft_edges[k++] = (double)i;
    sk_ft_edges[k++] = 125.0;
    sk_ft_edges[k++] = 150.0;
    sk_ft_edges[k++] = 175.0;
    sk_ft_edges[k++] = 200.0;
    sk_ft_edges[k++] = 225.0;
    sk_ft_edges[k++] = 250.0;
    sk_ft_edges[k++] = 500.0;
    sk_ft_edges[k++] = 1000.0;
    sk_ft_edges[k++] = __builtin_inf();
}

static int sk_ft_bucket(double ft)
{
    int lo = 0;
    int hi = SK_FT_EDGE_COUNT;
    while (lo < hi)
    {
        const int mid = (lo + hi) / 2;
        if (sk_ft_edges[mid] < ft)
            lo = mid + 1;
        else
            hi = mid;
    }
    int index = lo - 1;
    if (index < 0)
        index = 0;
    if (index >= SK_FT_BUCKETS)
        index = SK_FT_BUCKETS - 1;
    return index;
}

static bool sk_ft_on(void)
{
    LONG state = (LONG)InterlockedCompareExchange(&sk_ft_state, 0, 0);
    if (state >= 0)
        return state != 0;
    char text[24];
    const DWORD off_len = GetEnvironmentVariableA("SK_FRAMETIME", text, sizeof(text));
    const bool on = !(off_len == 1 && text[0] == '0');
    LONG64 interval = 1000;
    const DWORD iv_len = GetEnvironmentVariableA("SK_FRAMETIME_INTERVAL_MS", text, sizeof(text));
    if (iv_len > 0 && iv_len < sizeof(text))
    {
        LONG64 value = 0;
        DWORD k = 0;
        for (; k < iv_len && text[k] >= '0' && text[k] <= '9'; ++k)
            value = value * 10 + (text[k] - '0');
        if (k == iv_len && value >= 100 && value <= 600000)
            interval = value;
    }
    while (InterlockedCompareExchange(&sk_ft_lock, 1, 0) != 0)
        YieldProcessor();
    if ((LONG)InterlockedCompareExchange(&sk_ft_state, 0, 0) < 0)
    {
        sk_ft_interval_ms = interval;
        if (on)
        {
            sk_ft_build_edges();
            QueryPerformanceFrequency(&sk_ft_freq);
        }
        InterlockedExchange(&sk_ft_state, on ? 1 : 0);
    }
    InterlockedExchange(&sk_ft_lock, 0);
    return on;
}

static void sk_ft_reset_window(void)
{
    sk_ft_present_calls = 0;
    sk_ft_present_ok = 0;
    sk_ft_present_fail = 0;
    sk_ft_ecl = 0;
    sk_ft_ft_n = 0;
    sk_ft_sum = 0.0;
    sk_ft_sumsq = 0.0;
    sk_ft_max = 0.0;
    sk_ft_gt33 = 0;
    sk_ft_gt34 = 0;
    sk_ft_gt50 = 0;
    sk_ft_gt100 = 0;
    memset(sk_ft_hist, 0, sizeof(sk_ft_hist));
}

static void sk_ft_emit_line(const sk_ft_sample* s)
{
    char body[SK_FT_LINE];
    const int n = _snprintf_s(body, sizeof(body), _TRUNCATE,
        "frametime v=1 t_ms=%.3f win_ms=%.3f first_ok_ms=%.3f present_calls=%llu present_ok=%llu present_fail=%llu "
        "ok_total=%llu ecl=%llu ecl_total=%llu ft_n=%llu ft_sum_ms=%.3f ft_sumsq_ms2=%.3f ft_max_ms=%.3f "
        "ft_gt33=%llu ft_gt34=%llu ft_gt50=%llu ft_gt100=%llu pso_calls=%llu h=",
        s->t_ms, s->win_ms, s->first_ok_ms,
        (unsigned long long)s->present_calls, (unsigned long long)s->present_ok, (unsigned long long)s->present_fail,
        (unsigned long long)s->ok_total, (unsigned long long)s->ecl, (unsigned long long)s->ecl_total,
        (unsigned long long)s->ft_n, s->ft_sum, s->ft_sumsq, s->ft_max,
        (unsigned long long)s->gt33, (unsigned long long)s->gt34, (unsigned long long)s->gt50, (unsigned long long)s->gt100,
        (unsigned long long)s->pso_calls);
    if (n <= 0)
        return;
    size_t len = strlen(body);
    int used = 0;
    for (int i = 0; i < SK_FT_BUCKETS; ++i)
    {
        if (!s->hist[i])
            continue;
        if (len + 24 >= sizeof(body))
            break;
        const int m = _snprintf_s(body + len, sizeof(body) - len, _TRUNCATE, "%d:%u,", i, (unsigned)s->hist[i]);
        if (m <= 0)
            break;
        len += (size_t)m;
        ++used;
    }
    if (!used)
        _snprintf_s(body + len, sizeof(body) - len, _TRUNCATE, "-");
    else if (body[len - 1] == ',')
        body[len - 1] = 0;
    sk_ft_emit(body);
}

static void sk_ft_hook(int is_present, int ok)
{
    if (!sk_ft_on())
        return;
    sk_ft_sample sample;
    bool emit = false;
    while (InterlockedCompareExchange(&sk_ft_lock, 1, 0) != 0)
        YieldProcessor();
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const uint64_t ticks = (uint64_t)now.QuadPart;
    if (is_present)
    {
        ++sk_ft_present_calls;
        if (ok)
        {
            ++sk_ft_present_ok;
            InterlockedIncrement64(&sk_ft_ok_total);
            if (!sk_ft_have_ok)
            {
                sk_ft_have_ok = 1;
                sk_ft_first_ok = ticks;
            }
            else
            {
                const double ft = sk_ft_ms(ticks - sk_ft_last_ok);
                ++sk_ft_ft_n;
                sk_ft_sum += ft;
                sk_ft_sumsq += ft * ft;
                if (ft > sk_ft_max)
                    sk_ft_max = ft;
                if (ft > 1000.0 / 30.0)
                    ++sk_ft_gt33;
                if (ft > 34.0)
                    ++sk_ft_gt34;
                if (ft > 50.0)
                    ++sk_ft_gt50;
                if (ft > 100.0)
                    ++sk_ft_gt100;
                ++sk_ft_hist[sk_ft_bucket(ft)];
            }
            sk_ft_last_ok = ticks;
        }
        else
        {
            ++sk_ft_present_fail;
        }
    }
    else
    {
        ++sk_ft_ecl;
        InterlockedIncrement64(&sk_ft_ecl_total);
    }
    if (!sk_ft_started)
    {
        sk_ft_started = 1;
        sk_ft_origin = ticks;
        sk_ft_window = ticks;
        sk_ft_pso_seen = sk_ft_pso_now();
    }
    else if (sk_ft_ms(ticks - sk_ft_window) >= (double)sk_ft_interval_ms)
    {
        const uint64_t pso = sk_ft_pso_now();
        sample.t_ms = sk_ft_ms(ticks - sk_ft_origin);
        sample.win_ms = sk_ft_ms(ticks - sk_ft_window);
        sample.first_ok_ms = sk_ft_have_ok ? sk_ft_ms(sk_ft_first_ok - sk_ft_origin) : 0.0;
        sample.present_calls = sk_ft_present_calls;
        sample.present_ok = sk_ft_present_ok;
        sample.present_fail = sk_ft_present_fail;
        sample.ok_total = (uint64_t)InterlockedCompareExchange64(&sk_ft_ok_total, 0, 0);
        sample.ecl = sk_ft_ecl;
        sample.ecl_total = (uint64_t)InterlockedCompareExchange64(&sk_ft_ecl_total, 0, 0);
        sample.ft_n = sk_ft_ft_n;
        sample.ft_sum = sk_ft_sum;
        sample.ft_sumsq = sk_ft_sumsq;
        sample.ft_max = sk_ft_max;
        sample.gt33 = sk_ft_gt33;
        sample.gt34 = sk_ft_gt34;
        sample.gt50 = sk_ft_gt50;
        sample.gt100 = sk_ft_gt100;
        sample.pso_calls = pso - sk_ft_pso_seen;
        memcpy(sample.hist, sk_ft_hist, sizeof(sample.hist));
        sk_ft_pso_seen = pso;
        sk_ft_window = ticks;
        sk_ft_reset_window();
        emit = true;
    }
    InterlockedExchange(&sk_ft_lock, 0);
    if (emit)
        sk_ft_emit_line(&sample);
}
