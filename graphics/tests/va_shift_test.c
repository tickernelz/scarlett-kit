#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "../xbox_side/arena_shift.inc"

enum { REF_COVERS = 4096, REF_WINDOWS = 8 };

struct ref_cover { uint64_t base, end, pc; };
struct ref_window { uint64_t base, size, indexed; };

static struct ref_cover ref_covers[REF_COVERS];
static int ref_count;
static struct ref_window ref_windows[REF_WINDOWS];
static int ref_windows_count;

static int ref_lookup(uint64_t address, uint64_t* pc)
{
    for (int i = 0; i < ref_count; ++i)
    {
        if (address >= ref_covers[i].base && address < ref_covers[i].end)
        {
            (*pc) = ref_covers[i].pc + (address - ref_covers[i].base);
            return SK_VA_SHIFT_MAPPED;
        }
    }
    for (int i = 0; i < ref_windows_count; ++i)
    {
        const struct ref_window* w = &ref_windows[i];
        if (w->indexed && address >= w->base && address < w->base + w->size)
            return SK_VA_SHIFT_ABSENT;
    }
    return SK_VA_SHIFT_UNKNOWN;
}

static int ref_cover_at(uint64_t base)
{
    for (int i = 0; i < ref_count; ++i)
        if (ref_covers[i].base == base)
            return i;
    return -1;
}

static uint64_t rng_state = 0xc0ffee123456789ull;
static uint64_t rnd(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static long failures;
static long checks;
static char op_log[6][160];
static int op_log_at;
static void op_note(const char* fmt, uint64_t a, uint64_t b)
{
    snprintf(op_log[op_log_at % 6], sizeof(op_log[0]), fmt, (unsigned long long)a, (unsigned long long)b);
    ++op_log_at;
}
static void op_dump(void)
{
    for (int i = 0; i < 6; ++i)
        printf("  op[-%d] %s\n", 6 - i, op_log[(op_log_at + i) % 6]);
}

static void check(uint64_t address, const char* what)
{
    uint64_t pc = 0;
    const int got = sk_va_shift_read(address, &pc);
    uint64_t want_pc = 0;
    const int want = ref_lookup(address, &want_pc);
    ++checks;
    if (got == want && (got != SK_VA_SHIFT_MAPPED || pc == want_pc))
        return;
    if (failures < 10)
    {
        printf("MISMATCH %s address=0x%llx got=%d pc=0x%llx want=%d pc=0x%llx\n", what,
            (unsigned long long)address, got, (unsigned long long)pc, want, (unsigned long long)want_pc);
        op_dump();
    }
    ++failures;
}

static struct ref_window window_pool[3] = {
    { 0x7fff0000ull, 0x7ff00000ull, 0 },
    { 0x800000000ull, 0x89800000ull, 0 },
    { 0x127c00000ull, 0x1400000ull, 0 },
};

static int overlaps(uint64_t base, uint64_t bytes)
{
    const uint64_t end = base + bytes;
    for (int i = 0; i < ref_count; ++i)
    {
        if (ref_covers[i].base == base)
            continue;
        if (ref_covers[i].base < end && base < ref_covers[i].end)
            return 1;
    }
    return 0;
}

static void publish(uint64_t base, uint64_t bytes, uint64_t pc, const struct ref_window* w)
{
    const int live = ref_cover_at(base);
    if (live >= 0 && ref_covers[live].end >= base + bytes)
    {
        op_note("skip shrink base=0x%llx bytes=0x%llx", base, bytes);
        return;
    }
    if (overlaps(base, bytes))
    {
        op_note("skip publish base=0x%llx bytes=0x%llx", base, bytes);
        return;
    }
    if (!sk_va_shift_publish(base, bytes, pc, w->base, w->size))
        return;
    op_note("publish base=0x%llx bytes=0x%llx", base, bytes);
    const int at = ref_cover_at(base);
    if (at >= 0)
    {
        ref_covers[at].end = base + bytes;
        ref_covers[at].pc = pc;
        return;
    }
    if (ref_count >= REF_COVERS)
        return;
    ref_covers[ref_count].base = base;
    ref_covers[ref_count].end = base + bytes;
    ref_covers[ref_count].pc = pc;
    ++ref_count;
    for (int i = 0; i < ref_windows_count; ++i)
    {
        if (ref_windows[i].base == w->base && ref_windows[i].size == w->size)
        {
            ref_windows[i].indexed = 1;
            return;
        }
    }
}

static void withdraw(uint64_t base, uint64_t bytes)
{
    const int at = ref_cover_at(base);
    if (at < 0)
        return;
    memmove(&ref_covers[at], &ref_covers[at + 1], (size_t)(ref_count - at - 1) * sizeof(ref_covers[0]));
    --ref_count;
    op_note("withdraw base=0x%llx bytes=0x%llx", base, bytes);
    sk_va_shift_withdraw(base, bytes);
}

static void sweep(const struct ref_window* w, const char* what)
{
    for (uint64_t a = w->base; a < w->base + w->size; a += 0x10000)
    {
        check(a, what);
        check(a + 0xfff8, what);
    }
    check(w->base - 1, what);
    check(w->base + w->size, what);
    check(w->base + w->size + 7, what);
}

static uint64_t race_pc_old;
static uint64_t race_pc_now;
static long race_absent;
static long race_bad;
static long race_mapped;
static long race_reads;
static long race_unknown;
static int race_stop;

static void* race_reader(void* param)
{
    const long id = (long)(intptr_t)param;
    uint64_t state = 0x9e3779b97f4a7c15ull * (uint64_t)(id + 1);
    long absent = 0;
    long bad = 0;
    long mapped = 0;
    long reads = 0;
    long unknown = 0;
    while (!__atomic_load_n(&race_stop, __ATOMIC_ACQUIRE))
    {
        for (int i = 0; i < 32; ++i)
        {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            const uint64_t address = 0x127c00000ull + (state & 0x3ff8ull);
            uint64_t pc = 0;
            const int got = sk_va_shift_read(address, &pc);
            ++reads;
            if (got == SK_VA_SHIFT_UNKNOWN)
                ++unknown;
            else if (got == SK_VA_SHIFT_ABSENT)
                ++absent;
            else if (got == SK_VA_SHIFT_MAPPED)
            {
                ++mapped;
                const uint64_t delta = pc - address;
                if (delta != race_pc_old && delta != race_pc_now)
                {
                    if (bad < 10)
                        printf("RACE address=0x%llx pc=0x%llx delta=0x%llx\n", (unsigned long long)address,
                            (unsigned long long)pc, (unsigned long long)delta);
                    ++bad;
                }
            }
        }
    }
    __atomic_fetch_add(&race_absent, absent, __ATOMIC_RELAXED);
    __atomic_fetch_add(&race_bad, bad, __ATOMIC_RELAXED);
    __atomic_fetch_add(&race_mapped, mapped, __ATOMIC_RELAXED);
    __atomic_fetch_add(&race_reads, reads, __ATOMIC_RELAXED);
    __atomic_fetch_add(&race_unknown, unknown, __ATOMIC_RELAXED);
    return 0;
}

struct overlap_run
{
    uint64_t base;
    uint64_t bytes;
};

struct overlap_state
{
    uint64_t live_base;
    uint64_t live_end;
    uint64_t delta;
    struct overlap_run runs[64];
    int run_count;
    long shared_absent;
    long shared_wrong;
    long shared_unknown;
    long shared_reads;
    int stop;
};

static int overlap_live(uint64_t base, uint64_t end, void* context)
{
    struct overlap_state* state = (struct overlap_state*)context;
    return state->live_base < end && state->live_end > base;
}

static void overlap_drop(uint64_t base, uint64_t bytes, void* context)
{
    struct overlap_state* state = (struct overlap_state*)context;
    if (state->run_count < 64)
    {
        state->runs[state->run_count].base = base;
        state->runs[state->run_count].bytes = bytes;
        ++state->run_count;
    }
    sk_va_shift_withdraw(base, bytes);
}

static void* overlap_reader(void* param)
{
    struct overlap_state* state = (struct overlap_state*)param;
    while (!__atomic_load_n(&state->stop, __ATOMIC_ACQUIRE))
    {
        for (uint64_t address = state->live_base; address < state->live_end; address += 0x10000)
        {
            uint64_t pc = 0;
            const int got = sk_va_shift_read(address + 0x40, &pc);
            __atomic_fetch_add(&state->shared_reads, 1, __ATOMIC_RELAXED);
            if (got == SK_VA_SHIFT_ABSENT)
                __atomic_fetch_add(&state->shared_absent, 1, __ATOMIC_RELAXED);
            else if (got == SK_VA_SHIFT_UNKNOWN)
                __atomic_fetch_add(&state->shared_unknown, 1, __ATOMIC_RELAXED);
            else if (pc != address + 0x40 + state->delta)
                __atomic_fetch_add(&state->shared_wrong, 1, __ATOMIC_RELAXED);
        }
    }
    return 0;
}

static int overlap_release(void)
{
    const struct ref_window* w = &window_pool[1];
    const uint64_t delta = 0x770000000000ull;
    const uint64_t outer_base = w->base + 0x100000;
    const uint64_t outer_bytes = 0x210000;
    const uint64_t inner_base = w->base + 0x180000;
    const uint64_t inner_bytes = 0x100000;
    struct overlap_state state;
    memset(&state, 0, sizeof(state));
    state.live_base = inner_base;
    state.live_end = inner_base + inner_bytes;
    state.delta = delta;
    int ok = 1;
    uint64_t pc = 0;
    sk_va_shift_publish(outer_base, outer_bytes, outer_base + delta, w->base, w->size);
    sk_va_shift_publish(inner_base, inner_bytes, inner_base + delta, w->base, w->size);
    sk_va_shift_withdraw(outer_base, outer_bytes);
    const int old_got = sk_va_shift_read(inner_base + 0x40, &pc);
    const int old_detected = old_got == SK_VA_SHIFT_ABSENT;
    printf("overlap old path: a shared granule reads %d after the whole released range is withdrawn (ABSENT=%d)\n",
        old_got, SK_VA_SHIFT_ABSENT);
    sk_va_shift_publish(outer_base, outer_bytes, outer_base + delta, w->base, w->size);
    sk_va_shift_publish(inner_base, inner_bytes, inner_base + delta, w->base, w->size);
    sk_va_shift_withdraw_unshared(outer_base, outer_bytes, overlap_live, overlap_drop, &state);
    const uint64_t want_runs[2][2] = {
        { outer_base, inner_base - outer_base },
        { inner_base + inner_bytes, outer_base + outer_bytes - inner_base - inner_bytes },
    };
    int runs_ok = state.run_count == 2;
    for (int i = 0; i < state.run_count && i < 2; ++i)
        if (state.runs[i].base != want_runs[i][0] || state.runs[i].bytes != want_runs[i][1])
            runs_ok = 0;
    int shared_ok = 1;
    for (uint64_t address = outer_base; address < outer_base + outer_bytes; address += 0x10000)
    {
        const int shared = address >= inner_base && address < inner_base + inner_bytes;
        pc = 0;
        const int got = sk_va_shift_read(address + 0x40, &pc);
        if (shared)
        {
            if (got != SK_VA_SHIFT_MAPPED || pc != address + 0x40 + delta)
            {
                printf("overlap shared granule 0x%llx got=%d pc=0x%llx\n", (unsigned long long)address, got, (unsigned long long)pc);
                shared_ok = 0;
            }
        }
        else if (got != SK_VA_SHIFT_ABSENT)
        {
            printf("overlap released granule 0x%llx got=%d want ABSENT\n", (unsigned long long)address, got);
            shared_ok = 0;
        }
    }
    printf("overlap release: runs=%d runs_ok=%d shared_ok=%d\n", state.run_count, runs_ok, shared_ok);
    state.stop = 0;
    state.run_count = 0;
    pthread_t threads[2];
    for (long i = 0; i < 2; ++i)
        pthread_create(&threads[i], 0, overlap_reader, &state);
    for (int op = 0; op < 400000; ++op)
    {
        sk_va_shift_publish(outer_base, outer_bytes, outer_base + delta, w->base, w->size);
        sk_va_shift_publish(inner_base, inner_bytes, inner_base + delta, w->base, w->size);
        state.run_count = 0;
        sk_va_shift_withdraw_unshared(outer_base, outer_bytes, overlap_live, overlap_drop, &state);
        if (op >= 2000 && __atomic_load_n(&state.shared_reads, __ATOMIC_RELAXED) >= 20000)
            break;
    }
    __atomic_store_n(&state.stop, 1, __ATOMIC_RELEASE);
    for (int i = 0; i < 2; ++i)
        pthread_join(threads[i], 0);
    const int race_ok = state.shared_absent == 0 && state.shared_wrong == 0 && state.shared_reads > 0;
    printf("overlap race: reads=%ld absent_on_shared=%ld wrong_pc=%ld unknown=%ld ok=%d\n",
        state.shared_reads, state.shared_absent, state.shared_wrong, state.shared_unknown, race_ok);
    ok = runs_ok && shared_ok && race_ok;
    return old_detected ? ok : 0;
}

int main(void)
{
    sk_va_shift_set_log(0);
    sk_va_shift_set_alloc(0);
    for (int i = 0; i < 3; ++i)
    {
        ref_windows[ref_windows_count++] = window_pool[i];
        const uint64_t pages = window_pool[i].size / 0x10000;
        for (uint64_t p = 1; p < pages; p += 97)
        {
            const uint64_t base = window_pool[i].base + p * 0x10000;
            uint64_t bytes = 0x10000 * (1 + (rnd() % 3));
            if (p + bytes / 0x10000 >= pages)
                bytes = 0x10000;
            publish(base, bytes, base + 0x770000000000ull, &window_pool[i]);
        }
    }
    for (int i = 0; i < 3; ++i)
        sweep(&window_pool[i], "initial");
    for (uint64_t a = 0x100000000ull; a < 0x100100000ull; a += 0x10000)
        check(a, "initial outside");
    printf("initial: checks=%ld failures=%ld covers=%d windows=%d\n", checks, failures, ref_count, ref_windows_count);

    for (int op = 0; op < 600; ++op)
    {
        const int w = (int)(rnd() % 3);
        const struct ref_window* win = &window_pool[w];
        const uint64_t pages = win->size / 0x10000;
        const uint64_t page = 1 + rnd() % (pages - 1);
        const uint64_t base = win->base + page * 0x10000;
        uint64_t bytes = 0x10000 * (1 + (rnd() % 4));
        if (page + bytes / 0x10000 >= pages)
            bytes = 0x10000;
        if ((rnd() % 3) == 0 && ref_count)
        {
            const int at = (int)(rnd() % (uint64_t)ref_count);
            withdraw(ref_covers[at].base, ref_covers[at].end - ref_covers[at].base);
        }
        else
        {
            publish(base, bytes, base + ((rnd() & 1) ? 0x770000000000ull : 0x780000000000ull), win);
        }
        check(base, "op base");
        check(base + 0xfff8, "op last page byte");
        check(base - 1, "op before");
        check(base + bytes, "op after");
    }
    for (int i = 0; i < 3; ++i)
        sweep(&window_pool[i], "after ops");
    printf("operations: checks=%ld failures=%ld covers=%d windows=%d\n", checks, failures, ref_count, ref_windows_count);

    for (int i = 0; i < 3; ++i)
    {
        sk_va_shift_withdraw_window(window_pool[i].base, window_pool[i].size);
        for (int k = 0; k < ref_windows_count; ++k)
        {
            if (ref_windows[k].base == window_pool[i].base && ref_windows[k].size == window_pool[i].size)
            {
                ref_windows[k].indexed = 0;
                break;
            }
        }
    }
    ref_count = 0;
    for (int i = 0; i < 3; ++i)
        sweep(&window_pool[i], "after window release");
    const long normal_failures = failures;
    printf("window release: checks=%ld failures=%ld\n", checks, failures);

    uint64_t pc = 0;
    const uint64_t control_base = 0x127c00000ull;
    const uint64_t control_pc = control_base + 0x770000000000ull;
    publish(control_base, 0x10000, control_pc, &window_pool[2]);
    const int before = sk_va_shift_read(control_base + 8, &pc);
    sk_va_shift_page[control_base >> 16] = control_base + 0x1234000ull;
    const int after = sk_va_shift_read(control_base + 8, &pc);
    const long control_failures = failures;
    check(control_base + 8, "negative control");
    const int detected = before == SK_VA_SHIFT_MAPPED && after == SK_VA_SHIFT_MAPPED
        && pc == control_base + 8 + 0x1234000ull && failures == control_failures + 1;
    printf("negative control: before=%d after=%d pc=0x%llx check_failures=+%ld detected=%d\n", before, after,
        (unsigned long long)pc, failures - control_failures, detected);

    race_pc_old = 0x770000000000ull;
    race_pc_now = 0x780000000000ull;
    sk_va_shift_publish(control_base, 0x10000, control_base + race_pc_old, window_pool[2].base, window_pool[2].size);
    pthread_t threads[6];
    for (long i = 0; i < 6; ++i)
        pthread_create(&threads[i], 0, race_reader, (void*)(intptr_t)i);
    for (int op = 0; op < 20000; ++op)
    {
        sk_va_shift_withdraw_window(window_pool[2].base, window_pool[2].size);
        sk_va_shift_publish(control_base, 0x10000, control_base + ((op & 1) ? race_pc_old : race_pc_now), window_pool[2].base, window_pool[2].size);
    }
    __atomic_store_n(&race_stop, 1, __ATOMIC_RELEASE);
    for (int i = 0; i < 6; ++i)
        pthread_join(threads[i], 0);
    const int final = sk_va_shift_read(control_base + 0x40, &pc);
    const int race_ok = race_bad == 0 && race_absent == 0 && final == SK_VA_SHIFT_MAPPED && pc == control_base + race_pc_old + 0x40;
    printf("concurrency: reads=%ld mapped=%ld unknown=%ld absent_on_covered_page=%ld wrong_pc=%ld final=%d pc=0x%llx ok=%d\n",
        race_reads, race_mapped, race_unknown, race_absent, race_bad, final, (unsigned long long)pc, race_ok);

    const int overlap_ok = overlap_release();
    const long unintended = failures - (detected == 1 ? 1 : 0);
    const int ok = normal_failures == 0 && detected == 1 && race_ok && overlap_ok;
    printf("%s checks=%ld failures=%ld\n", ok ? "PASS" : "FAIL", checks, unintended);
    return ok ? 0 : 1;
}
