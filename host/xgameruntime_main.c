#include <stdio.h>

#include "shim.h"

typedef HRESULT (WINAPI *xr_can_unload)(void);
typedef HRESULT (WINAPI *xr_init)(unsigned long long, unsigned long long);
typedef HRESULT (WINAPI *xr_init_ex)(unsigned long long, unsigned long long, unsigned int);
typedef HRESULT (WINAPI *xr_init_ex2)(unsigned long long, unsigned long long, unsigned int, void *);
typedef HRESULT (WINAPI *xr_query)(const void *, void *, void **);
typedef HRESULT (WINAPI *xr_uninit)(void);
typedef void (WINAPI *xr_error_report)(HRESULT, const char *);

HRESULT WINAPI DllCanUnloadNow(void);
HRESULT WINAPI InitializeApiImpl(unsigned long long, unsigned long long);
HRESULT WINAPI InitializeApiImplEx(unsigned long long, unsigned long long, unsigned int);
HRESULT WINAPI InitializeApiImplEx2(unsigned long long, unsigned long long, unsigned int, void *);
HRESULT WINAPI QueryApiImpl(const void *, void *, void **);
HRESULT WINAPI UninitializeApiImpl(void);
void WINAPI XErrorReport(HRESULT, const char *);

#define XR_NOT_SUPPORTED ((HRESULT)0x80070032L)
#define XR_VERSION_MISMATCH ((HRESULT)0x89240102L)
#define GAME_SDK 0x633600002712ULL
#define GAME_FLAGS 0x6u
#define FLAG_SPLIT_VERSION 0x2u

static int checks;
static int failures;

static void check(int ok, const char *name, const char *detail)
{
    checks++;
    if (!ok)
        failures++;
    printf("%s %-56s %s\n", ok ? "ok  " : "FAIL", name, detail ? detail : "");
}

int main(void)
{
    void *api = (void *)0x1;

    check(DllCanUnloadNow() == S_OK, "unloads before any initialize call", "");
    check(InitializeApiImplEx2(GAME_SDK, 0, 0x10u, NULL) == E_INVALIDARG, "flags outside bits 0-3 are rejected", "");
    check(InitializeApiImpl(GAME_SDK, 0) == XR_VERSION_MISMATCH, "an unsplit SDK value above the answered one is rejected", "");
    check(InitializeApiImplEx(GAME_SDK | FLAG_SPLIT_VERSION, 0, FLAG_SPLIT_VERSION) == S_OK, "the title's split SDK version is accepted", "");
    check(DllCanUnloadNow() == S_FALSE, "stays loaded once initialized", "");
        {
        static const unsigned char unknown_id[16] = {0x87, 0xfe, 0x36, 0x88, 0xb9, 0xed, 0xe3, 0x4f, 0x8d, 0xad, 0x05, 0xf0, 0xd2, 0xcd, 0x5b, 0x40};
        check(QueryApiImpl(unknown_id, NULL, &api) == XR_NOT_SUPPORTED && api == (void *)0x1, "no API implementation is provided", "");
    }
    XErrorReport(E_FAIL, "host test");
    check(UninitializeApiImpl() == S_OK, "uninitialize succeeds", "");
    check(DllCanUnloadNow() == S_OK, "unloads after uninitialize", "");
    check(InitializeApiImplEx(GAME_SDK | FLAG_SPLIT_VERSION, 0, FLAG_SPLIT_VERSION) == S_OK, "reinitialize after uninitialize", "");
    check(UninitializeApiImpl() == S_OK, "second uninitialize succeeds", "");
    printf("xgameruntime-host: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
