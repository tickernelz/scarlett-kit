static volatile LONG sk_guest_pc_absent;
static volatile LONG sk_guest_pc_unmapped;
static volatile LONG sk_guest_pc_oracle_checked;
static volatile LONG sk_guest_pc_oracle_bad;

static int sk_guest_pc_oracle_mode(void)
{
    static int mode = -1;
    if (mode < 0)
        mode = GetEnvironmentVariableA("SK_VA_SHIFT_ORACLE", nullptr, 0) > 0 ? 1 : 0;
    return mode != 0;
}

static __declspec(thread) long sk_guest_pc_refused_local;

static void sk_guest_pc_refuse_note(volatile LONG* counter, const char* reason, uint64_t address)
{
    ++sk_guest_pc_refused_local;
    if ((sk_guest_pc_refused_local & 4095) != 1)
        return;
    const LONG n = InterlockedAdd(counter, 4096);
    char line[220];
    const int len = _snprintf_s(line, sizeof(line), _TRUNCATE, "guest va refused: %s address=0x%llx count=%ld, returned unchanged",
        reason, (unsigned long long)address, (long)n);
    if (len > 0)
        sk_xbox_log(line);
}

static void sk_guest_pc_oracle(uint64_t address, int shifted, uint64_t shifted_pc)
{
    uint64_t expected = 0;
    uint64_t expected_base = 0;
    const sk_cover_lookup state = sk_cover_find_read(address, &expected, &expected_base);
    if (state == SK_COVER_LOOKUP_RETRY)
        return;
    const LONG checked = InterlockedIncrement(&sk_guest_pc_oracle_checked);
    if (checked == 1 || (checked % 4096) == 0)
    {
        char line[200];
        const int len = _snprintf_s(line, sizeof(line), _TRUNCATE, "va shift oracle: %ld addresses compared, %ld mismatches",
            (long)checked, (long)sk_guest_pc_oracle_bad);
        if (len > 0)
            sk_xbox_log(line);
    }
    if (state == SK_COVER_LOOKUP_FOUND && shifted == SK_VA_SHIFT_MAPPED && expected == shifted_pc)
        return;
    if (state == SK_COVER_LOOKUP_ABSENT && shifted == SK_VA_SHIFT_ABSENT)
        return;
    const LONG bad = InterlockedIncrement(&sk_guest_pc_oracle_bad);
    if (bad > 16)
        return;
    char line[260];
    const int len = _snprintf_s(line, sizeof(line), _TRUNCATE,
        "va shift oracle mismatch #%ld address=0x%llx table=0x%llx cover=%s pc=0x%llx base=0x%llx",
        (long)bad, (unsigned long long)address, (unsigned long long)shifted_pc,
        state == SK_COVER_LOOKUP_FOUND ? "found" : "absent",
        (unsigned long long)expected, (unsigned long long)expected_base);
    if (len > 0)
        sk_xbox_log(line);
}

static uint64_t sk_guest_to_pc(uint64_t address)
{
    if (!address)
        return address;
    uint64_t pc = 0;
    uint64_t base = 0;
    const int shifted = sk_va_shift_read(address, &pc);
    if (shifted == SK_VA_SHIFT_MAPPED)
    {
        if (sk_guest_pc_oracle_mode())
            sk_guest_pc_oracle(address, shifted, pc);
        return pc;
    }
    if (shifted == SK_VA_SHIFT_ABSENT)
    {
        if (sk_guest_pc_oracle_mode())
            sk_guest_pc_oracle(address, shifted, 0);
        sk_guest_pc_refuse_note(&sk_guest_pc_absent, "inside a tracked arena window with no cover", address);
        return address;
    }
    if (sk_page_cover_count == 0)
        return address;
    for (int attempt = 0; attempt < 4; ++attempt)
    {
        const sk_cover_lookup state = sk_cover_find_read(address, &pc, &base);
        if (state == SK_COVER_LOOKUP_FOUND)
        {
            if (sk_guest_pc_oracle_mode())
                sk_guest_pc_oracle(address, SK_VA_SHIFT_MAPPED, pc);
            return pc;
        }
        if (state == SK_COVER_LOOKUP_ABSENT)
        {
            sk_guest_pc_refuse_note(&sk_guest_pc_unmapped, "outside every tracked arena window", address);
            return address;
        }
    }
    AcquireSRWLockShared(&sk_window_table_lock);
    const sk_cover_lookup state = sk_cover_find_read(address, &pc, &base);
    ReleaseSRWLockShared(&sk_window_table_lock);
    if (state == SK_COVER_LOOKUP_FOUND)
        return pc;
    sk_guest_pc_refuse_note(&sk_guest_pc_unmapped, "outside every tracked arena window", address);
    return address;
}
