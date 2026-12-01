#include <cstdio>
#include <cstdint>

#include "shim.h"
#include "kit_timestamp.h"

static int checks;
static int failures;

static void check(bool ok, const char *name, const char *detail)
{
    checks++;
    if (!ok)
        failures++;
    std::printf("%s %-58s %s\n", ok ? "ok  " : "FAIL", name, detail ? detail : "");
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    check(kit_counter_to_microseconds(0, 0) == 0, "a zero counter is zero microseconds", "");
    check(kit_counter_to_microseconds(500, 1000) == 500000, "half a millisecond is 500000 us", "");
    check(kit_counter_to_microseconds(999, 1000) == 999000, "999 ticks of a 1000 Hz clock", "");
    check(kit_counter_to_microseconds(5000000000ULL, 1000000000ULL) == 5000000ULL, "five seconds stay exact", "");
    check(kit_counter_to_microseconds(2000000000ULL, 1000000000ULL) - kit_counter_to_microseconds(1000000000ULL, 1000000000ULL) == 1000000ULL,
          "one second of ticks is exactly 1000000 us", "");
    check(kit_counter_to_microseconds(1ULL << 63, 1000000000ULL) > kit_counter_to_microseconds((1ULL << 63) - 1000000000ULL, 1000000000ULL),
          "the conversion stays monotonic across 2^63", "");
    check(kit_counter_to_microseconds((1ULL << 63) - 1000000000ULL, 1000000000ULL) == 9223372035854775ULL,
          "2^63-1e9 ticks convert exactly", "");

    {
        const uint64_t freq = 10000ULL;
        uint64_t failures_seen = 0;
        for (uint64_t i = 0; i < 64; i++) {
            uint64_t low = kit_counter_to_microseconds(i, freq);
            uint64_t high = kit_counter_to_microseconds(i + 1, freq);
            if (high != low + 100 || high < low)
                failures_seen++;
        }
        std::printf("gameinput-timestamp freq=%llu step_us=100\n", (unsigned long long)freq);
        check(failures_seen == 0, "a 10 kHz clock advances 100 us per tick", "");
    }

    std::printf("gameinput-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
