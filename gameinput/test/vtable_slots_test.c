
#include <windows.h>
#include <unknwn.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#define CINTERFACE
#define COBJMACROS
#include "GameInput.h"

#define SLOT(T, M) ((long)(((char *)&((T ##Vtbl *)0)->M - (char *)0) / (long)sizeof(void *)))

static int failures;
static int checks_total;

static void expect(const char * name, long got, long want)
{
    if (got != want)
    {
        failures++;
        printf("FAIL slot %-30s got=%ld want=%ld\n", name, got, want);
    }
    else
    {
        printf("ok   slot %-30s = %ld\n", name, got);
        checks_total++;
    }
}

#include "kit_timestamp.h"

static void timestamp_cases(void)
{
    struct { uint64_t q; uint64_t f; } cases[] = {
        {0ULL, 10000000ULL},
        {1ULL, 10000000ULL},
        {260926406096ULL, 10000000ULL},
        {1844674407370ULL, 10000000ULL},
        {18446744073709551615ULL, 10000000ULL},
        {18446744073709ULL, 1ULL},
        {18446744073709551615ULL, 3000000000ULL}
    };
    unsigned __int128 naive_overflow = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        unsigned __int128 ref = ((unsigned __int128)cases[i].q * 1000000ULL) / cases[i].f;
        if ((unsigned __int128)cases[i].q * 1000000ULL > (unsigned __int128)0xFFFFFFFFFFFFFFFFULL) naive_overflow++;
        uint64_t got = kit_counter_to_microseconds(cases[i].q, cases[i].f);
        char name[96];
        sprintf(name, "timestamp us(q=%llu, f=%llu)", (unsigned long long)cases[i].q, (unsigned long long)cases[i].f);
        if (ref != got)
        {
            printf("FAIL %-44s got=%llu want=%llu\n", name, (unsigned long long)got, (unsigned long long)ref);
            failures++;
        }
        else
        {
            printf("ok   %-44s = %llu\n", name, (unsigned long long)got);
            checks_total++;
        }
    }
    if (naive_overflow == 0)
    {
        printf("FAIL negative control: the naive product does not overflow in these cases, the test cannot detect the old formula\n");
        failures++;
    }
    else
    {
        printf("ok   negative control: naive q*1000000 overflows uint64 in %llu of %zu cases\n", (unsigned long long)naive_overflow, sizeof(cases) / sizeof(cases[0]));
        checks_total++;
    }
}

int main(void)
{
    printf("sizeof(void*)=%zu sizeof(IGameInputVtbl)=%zu slots=%zu\n", sizeof(void *), sizeof(IGameInputVtbl), sizeof(IGameInputVtbl) / sizeof(void *));
    expect("IGameInput.QueryInterface", SLOT(IGameInput, QueryInterface), 0);
    expect("IGameInput.AddRef", SLOT(IGameInput, AddRef), 1);
    expect("IGameInput.Release", SLOT(IGameInput, Release), 2);
    expect("IGameInput.GetCurrentTimestamp", SLOT(IGameInput, GetCurrentTimestamp), 3);
    expect("IGameInput.GetCurrentReading", SLOT(IGameInput, GetCurrentReading), 4);
    expect("IGameInput.GetNextReading", SLOT(IGameInput, GetNextReading), 5);
    expect("IGameInput.GetPreviousReading", SLOT(IGameInput, GetPreviousReading), 6);
    expect("IGameInput.GetTemporalReading", SLOT(IGameInput, GetTemporalReading), 7);
    expect("IGameInput.RegisterReadingCallback", SLOT(IGameInput, RegisterReadingCallback), 8);
    expect("IGameInput.RegisterDeviceCallback", SLOT(IGameInput, RegisterDeviceCallback), 9);
    expect("IGameInput.RegisterGuideButtonCallback", SLOT(IGameInput, RegisterGuideButtonCallback), 10);
    expect("IGameInput.RegisterKeyboardLayoutCallback", SLOT(IGameInput, RegisterKeyboardLayoutCallback), 11);
    expect("IGameInput.StopCallback", SLOT(IGameInput, StopCallback), 12);
    expect("IGameInput.UnregisterCallback", SLOT(IGameInput, UnregisterCallback), 13);
    expect("IGameInput.CreateDispatcher", SLOT(IGameInput, CreateDispatcher), 14);
    expect("IGameInput.CreateAggregateDevice", SLOT(IGameInput, CreateAggregateDevice), 15);
    expect("IGameInput.FindDeviceFromId", SLOT(IGameInput, FindDeviceFromId), 16);
    expect("IGameInput.FindDeviceFromObject", SLOT(IGameInput, FindDeviceFromObject), 17);
    expect("IGameInput.FindDeviceFromPlatformHandle", SLOT(IGameInput, FindDeviceFromPlatformHandle), 18);
    expect("IGameInput.FindDeviceFromPlatformString", SLOT(IGameInput, FindDeviceFromPlatformString), 19);
    expect("IGameInput.EnableOemDeviceSupport", SLOT(IGameInput, EnableOemDeviceSupport), 20);
    expect("IGameInput.SetFocusPolicy", SLOT(IGameInput, SetFocusPolicy), 21);
    expect("IGameInput vtable ends here", (long)(sizeof(IGameInputVtbl) / sizeof(void *)), 22);
    expect("IGameInputReading.GetGamepadState", SLOT(IGameInputReading, GetGamepadState), 22);
    expect("IGameInputReading.GetUiNavigationState", SLOT(IGameInputReading, GetUiNavigationState), 24);
    expect("IGameInputReading vtable ends here", (long)(sizeof(IGameInputReadingVtbl) / sizeof(void *)), 25);
    expect("IGameInputDevice.GetDeviceInfo", SLOT(IGameInputDevice, GetDeviceInfo), 3);
    expect("IGameInputDevice.GetDeviceStatus", SLOT(IGameInputDevice, GetDeviceStatus), 4);
    expect("IGameInputDevice.ReleaseExclusiveRawDeviceAccess", SLOT(IGameInputDevice, ReleaseExclusiveRawDeviceAccess), 21);
    expect("IGameInputDevice vtable ends here", (long)(sizeof(IGameInputDeviceVtbl) / sizeof(void *)), 22);
    expect("IGameInputDispatcher.OpenWaitHandle", SLOT(IGameInputDispatcher, OpenWaitHandle), 4);
    expect("IGameInputDispatcher vtable ends here", (long)(sizeof(IGameInputDispatcherVtbl) / sizeof(void *)), 5);
    expect("IGameInputForceFeedbackEffect.SetState", SLOT(IGameInputForceFeedbackEffect, SetState), 10);
    expect("IGameInputRawDeviceReport.ResetAllItems", SLOT(IGameInputRawDeviceReport, ResetAllItems), 11);
    printf("sizeof GameInputGamepadState=%zu GameInputMouseState=%zu GameInputKeyState=%zu GameInputDeviceInfo=%zu\n",
        sizeof(GameInputGamepadState), sizeof(GameInputMouseState), sizeof(GameInputKeyState), sizeof(GameInputDeviceInfo));
    timestamp_cases();
    printf("checks=%d failures=%d\n", checks_total, failures);
    return failures ? 1 : 0;
}
