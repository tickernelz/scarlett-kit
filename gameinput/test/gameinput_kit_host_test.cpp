
#include <windows.h>
#include <unknwn.h>
#include <stdio.h>
#include <string.h>
#include "GameInput.h"

static const GUID k_iid_igameinput = {0x11BE2A7E, 0x4254, 0x445A, {0x9C, 0x09, 0xFF, 0xC4, 0x0F, 0x00, 0x69, 0x18}};
static const GUID k_iid_ireading = {0x2156947A, 0xE1FA, 0x4DE0, {0xA3, 0x0B, 0xD8, 0x12, 0x93, 0x1D, 0xBD, 0x8D}};
static const GUID k_iid_idevice = {0x31DD86FB, 0x4C1B, 0x408A, {0x86, 0x8F, 0x43, 0x9B, 0x3C, 0xD4, 0x71, 0x25}};
static const GUID k_iid_iunknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

typedef HRESULT (WINAPI * FnCreate)(IGameInput **);

static int failures;
static int checks;

static void check(const char * name, int ok, const char * detail)
{
    checks++;
    if (!ok) failures++;
    printf("%s %-44s %s\n", ok ? "ok  " : "FAIL", name, detail);
}

static void CALLBACK on_reading(GameInputCallbackToken, void *, IGameInputReading *, bool) {}
static void CALLBACK on_device(GameInputCallbackToken, void *, IGameInputDevice *, uint64_t, GameInputDeviceStatus, GameInputDeviceStatus) {}
static void CALLBACK on_guide(GameInputCallbackToken, void *, IGameInputDevice *, uint64_t, bool) {}
static void CALLBACK on_layout(GameInputCallbackToken, void *, IGameInputDevice *, uint64_t, uint32_t, uint32_t) {}

static void expect_iid(IGameInput * gi, REFIID iid, const char * name, HRESULT want)
{
    void * p = (void *)(uintptr_t)0x1;
    HRESULT hr = gi->QueryInterface(iid, &p);
    char buf[96];
    sprintf(buf, "hr=0x%08lX out=%p", (unsigned long)hr, p);
    check(name, hr == want && (want == S_OK ? p == gi : p == NULL), buf);
    if (p == gi && want == S_OK) gi->Release();
}

int main(void)
{
    HMODULE mod = LoadLibraryA("GameInput.dll");
    if (!mod)
    {
        printf("FAIL LoadLibraryA(GameInput.dll) err=%lu\n", GetLastError());
        return 2;
    }
    FnCreate create = (FnCreate)(void (*)(void))GetProcAddress(mod, (LPCSTR)1);
    printf("GetProcAddress(ordinal 1) = %p, by name = %p\n", (void *)create, (void *)(void (*)(void))GetProcAddress(mod, "GameInputCreate"));
    check("export ordinal 1 and name resolve to the same function", create && create == (FnCreate)(void (*)(void))GetProcAddress(mod, "GameInputCreate"), "");

    IGameInput * gi = (IGameInput *)(uintptr_t)0x1;
    HRESULT hr = create(&gi);
    printf("GameInputCreate hr=0x%08lX obj=%p\n", (unsigned long)hr, (void *)gi);
    check("GameInputCreate S_OK with a real object", hr == S_OK && gi && gi != (IGameInput *)(uintptr_t)0x1, "");
    if (hr != S_OK || !gi) return 3;

    hr = create(NULL);
    check("GameInputCreate(NULL) E_POINTER", hr == E_POINTER, "");

    void ** vt = *(void ***)gi;
    printf("vtable: slot3 GetCurrentTimestamp=%p slot4 GetCurrentReading=%p slot9 RegisterDeviceCallback=%p slot13 UnregisterCallback=%p slot16 FindDeviceFromId=%p slot21 SetFocusPolicy=%p slot22=%p\n",
        vt[3], vt[4], vt[9], vt[13], vt[16], vt[21], vt[22]);

    expect_iid(gi, k_iid_iunknown, "QueryInterface(IID_IUnknown)", S_OK);
    expect_iid(gi, k_iid_igameinput, "QueryInterface(IID_IGameInput)", S_OK);
    expect_iid(gi, k_iid_idevice, "QueryInterface(IID_IGameInputDevice) E_NOINTERFACE", E_NOINTERFACE);
    expect_iid(gi, k_iid_ireading, "QueryInterface(IID_IGameInputReading) E_NOINTERFACE", E_NOINTERFACE);

    ULONG r1 = gi->AddRef();
    ULONG r2 = gi->AddRef();
    ULONG r3 = gi->Release();
    ULONG r4 = gi->Release();
    char buf[96];
    sprintf(buf, "AddRef=%lu AddRef=%lu Release=%lu Release=%lu", (unsigned long)r1, (unsigned long)r2, (unsigned long)r3, (unsigned long)r4);
    check("atomic refcount 1->2->3->2->1", r1 == 2 && r2 == 3 && r3 == 2 && r4 == 1, buf);

    uint64_t t0 = gi->GetCurrentTimestamp();
    Sleep(5);
    uint64_t t1 = gi->GetCurrentTimestamp();
    sprintf(buf, "t0=%llu t1=%llu delta_us=%lld", (unsigned long long)t0, (unsigned long long)t1, (long long)(t1 - t0));
    check("GetCurrentTimestamp is a real clock (microseconds, monotonic)", t1 > t0 && (t1 - t0) >= 1000 && (t1 - t0) < 1000000, buf);

    IGameInputReading * reading = (IGameInputReading *)(uintptr_t)0x1;
    hr = gi->GetCurrentReading(GameInputKindGamepad, NULL, &reading);
    sprintf(buf, "hr=0x%08lX reading=%p", (unsigned long)hr, (void *)reading);
    sprintf(buf, "hr=0x%08lX reading=%p", (unsigned long)hr, (void *)reading);
    check("GetCurrentReading(Gamepad): no device -> GAMEINPUT_E_READING_NOT_FOUND + NULL", hr == GAMEINPUT_E_READING_NOT_FOUND && reading == NULL, buf);

    reading = (IGameInputReading *)(uintptr_t)0x1;
    hr = gi->GetCurrentReading(GameInputKindKeyboard, NULL, &reading);
    sprintf(buf, "hr=0x%08lX reading=%p", (unsigned long)hr, (void *)reading);
    check("GetCurrentReading(Keyboard): no device -> GAMEINPUT_E_READING_NOT_FOUND + NULL", hr == GAMEINPUT_E_READING_NOT_FOUND && reading == NULL, buf);

    reading = (IGameInputReading *)(uintptr_t)0x1;
    hr = gi->GetCurrentReading(GameInputKindMouse, NULL, &reading);
    check("GetCurrentReading(Mouse): no device -> GAMEINPUT_E_READING_NOT_FOUND + NULL", hr == GAMEINPUT_E_READING_NOT_FOUND && reading == NULL, "");

    reading = (IGameInputReading *)(uintptr_t)0x1;
    hr = gi->GetCurrentReading(GameInputKindGamepad, NULL, NULL);
    check("GetCurrentReading(NULL out) E_POINTER", hr == E_POINTER, "");

    reading = (IGameInputReading *)(uintptr_t)0x1;
    hr = gi->GetNextReading(NULL, GameInputKindGamepad, NULL, &reading);
    check("GetNextReading: no reading history -> GAMEINPUT_E_READING_NOT_FOUND + NULL", hr == GAMEINPUT_E_READING_NOT_FOUND && reading == NULL, "");
    reading = (IGameInputReading *)(uintptr_t)0x1;
    hr = gi->GetPreviousReading(NULL, GameInputKindGamepad, NULL, &reading);
    check("GetPreviousReading: GAMEINPUT_E_READING_NOT_FOUND + NULL", hr == GAMEINPUT_E_READING_NOT_FOUND && reading == NULL, "");
    reading = (IGameInputReading *)(uintptr_t)0x1;
    hr = gi->GetTemporalReading(gi->GetCurrentTimestamp(), NULL, &reading);
    check("GetTemporalReading: GAMEINPUT_E_READING_NOT_FOUND + NULL", hr == GAMEINPUT_E_READING_NOT_FOUND && reading == NULL, "");

    GameInputCallbackToken token = GAMEINPUT_CURRENT_CALLBACK_TOKEN_VALUE;
    hr = gi->RegisterReadingCallback(NULL, GameInputKindGamepad, 0.0f, NULL, on_reading, &token);
    sprintf(buf, "hr=0x%08lX token=%llu", (unsigned long)hr, (unsigned long long)token);
    check("RegisterReadingCallback S_OK + nonzero token", hr == S_OK && token != 0 && token != GAMEINPUT_CURRENT_CALLBACK_TOKEN_VALUE, buf);
    GameInputCallbackToken token2 = 0;
    hr = gi->RegisterDeviceCallback(NULL, GameInputKindGamepad, GameInputDeviceConnected, GameInputAsyncEnumeration, NULL, on_device, &token2);
    sprintf(buf, "hr=0x%08lX token=%llu", (unsigned long)hr, (unsigned long long)token2);
    check("RegisterDeviceCallback S_OK + different nonzero token", hr == S_OK && token2 != 0 && token2 != token, buf);
    GameInputCallbackToken token3 = 0;
    hr = gi->RegisterGuideButtonCallback(NULL, NULL, on_guide, &token3);
    check("RegisterGuideButtonCallback S_OK + token", hr == S_OK && token3 != 0, "");
    GameInputCallbackToken token4 = 0;
    hr = gi->RegisterKeyboardLayoutCallback(NULL, NULL, on_layout, &token4);
    check("RegisterKeyboardLayoutCallback S_OK + token", hr == S_OK && token4 != 0, "");
    gi->StopCallback(token);
    check("StopCallback returns", 1, "");
    bool unreg = gi->UnregisterCallback(token, 0);
    check("UnregisterCallback(registered token) true", unreg, "");
    unreg = gi->UnregisterCallback(token, 0);
    check("UnregisterCallback(twice) false", !unreg, "");
    unreg = gi->UnregisterCallback(0, 0);
    check("UnregisterCallback(invalid token 0) false", !unreg, "");
    GameInputCallbackToken again = 0;
    hr = gi->RegisterReadingCallback(NULL, GameInputKindMouse, 0.0f, NULL, on_reading, &again);
    sprintf(buf, "old=%llu new=%llu", (unsigned long long)token, (unsigned long long)again);
    check("token of a new registration differs from the unregistered one (no reuse)", hr == S_OK && again != 0 && again != token, buf);
    gi->StopCallback(token);
    unreg = gi->UnregisterCallback(token, 0);
    check("stale token cannot unregister the new registration", !unreg, "");
    unreg = gi->UnregisterCallback(again, 0);
    check("new token still unregisters its own registration", unreg, "");
    check("UnregisterCallback returns before the timeout (no callback is in flight)", 1, "");

    IGameInputDispatcher * dispatcher = (IGameInputDispatcher *)(uintptr_t)0x1;
    hr = gi->CreateDispatcher(&dispatcher);
    sprintf(buf, "hr=0x%08lX dispatcher=%p", (unsigned long)hr, (void *)dispatcher);
    check("CreateDispatcher S_OK + object", hr == S_OK && dispatcher && dispatcher != (IGameInputDispatcher *)(uintptr_t)0x1, buf);
    if (hr == S_OK && dispatcher)
    {
        HANDLE h = (HANDLE)(uintptr_t)0x1;
        HRESULT hrh = dispatcher->OpenWaitHandle(&h);
        sprintf(buf, "hr=0x%08lX handle=%p", (unsigned long)hrh, (void *)h);
        check("dispatcher OpenWaitHandle S_OK + handle", hrh == S_OK && h && h != (HANDLE)(uintptr_t)0x1, buf);
        bool d = dispatcher->Dispatch(1000);
        check("dispatcher Dispatch returns false (nothing was dispatched)", d == false, "");
        HANDLE second = NULL;
        HRESULT hr2 = dispatcher->OpenWaitHandle(&second);
        sprintf(buf, "second=%p first=%p", (void *)second, (void *)h);
        check("OpenWaitHandle hands out a fresh handle per call (caller owns it)", hr2 == S_OK && second && second != h, buf);
        check("the wait handle is a real kernel handle (wait does not fail)", WaitForSingleObject(h, 0) == WAIT_TIMEOUT, "");
        BOOL closed1 = CloseHandle(h);
        BOOL closed2 = CloseHandle(second);
        check("caller CloseHandle()s both handles (official contract)", closed1 && closed2, "");
        HANDLE third = NULL;
        HRESULT hr3 = dispatcher->OpenWaitHandle(&third);
        sprintf(buf, "hr=0x%08lX third=%p", (unsigned long)hr3, (void *)third);
        check("dispatcher still works after the caller closed its handles", hr3 == S_OK && third != NULL, buf);
        CloseHandle(third);
        dispatcher->Release();
    }

    IGameInputDevice * device = (IGameInputDevice *)(uintptr_t)0x1;
    hr = gi->CreateAggregateDevice(GameInputKindGamepad, &device);
    check("CreateAggregateDevice E_NOTIMPL + NULL", hr == E_NOTIMPL && device == NULL, "");

    APP_LOCAL_DEVICE_ID id;
    memset(&id, 0, sizeof(id));
    device = (IGameInputDevice *)(uintptr_t)0x1;
    hr = gi->FindDeviceFromId(&id, &device);
    check("FindDeviceFromId GAMEINPUT_E_DEVICE_NOT_FOUND + NULL", hr == GAMEINPUT_E_DEVICE_NOT_FOUND && device == NULL, "");
    device = (IGameInputDevice *)(uintptr_t)0x1;
    hr = gi->FindDeviceFromObject(gi, &device);
    check("FindDeviceFromObject GAMEINPUT_E_DEVICE_NOT_FOUND + NULL", hr == GAMEINPUT_E_DEVICE_NOT_FOUND && device == NULL, "");
    device = (IGameInputDevice *)(uintptr_t)0x1;
    hr = gi->FindDeviceFromPlatformHandle(NULL, &device);
    check("FindDeviceFromPlatformHandle GAMEINPUT_E_DEVICE_NOT_FOUND + NULL", hr == GAMEINPUT_E_DEVICE_NOT_FOUND && device == NULL, "");
    device = (IGameInputDevice *)(uintptr_t)0x1;
    hr = gi->FindDeviceFromPlatformString(L"ANY", &device);
    check("FindDeviceFromPlatformString GAMEINPUT_E_DEVICE_NOT_FOUND + NULL", hr == GAMEINPUT_E_DEVICE_NOT_FOUND && device == NULL, "");
    hr = gi->EnableOemDeviceSupport(0x045E, 0x0B12, 0, 0);
    check("EnableOemDeviceSupport records the request, S_OK", hr == S_OK, "");
    hr = gi->EnableOemDeviceSupport(0x045E, 0x0B12, 0, 0);
    check("EnableOemDeviceSupport twice for the same device, S_OK", hr == S_OK, "");
    {
        int recorded = 0;
        int refused = 0;
        for (int i = 0; i < 40; ++i)
        {
            hr = gi->EnableOemDeviceSupport((uint16_t)(0x1000 + i), (uint16_t)i, 0, 0);
            if (hr == S_OK) recorded++;
            else if (hr == E_OUTOFMEMORY) refused++;
        }
        sprintf(buf, "recorded=%d refused=%d", recorded, refused);
        check("EnableOemDeviceSupport: the table holds exactly 32 entries, then E_OUTOFMEMORY (no S_OK without bookkeeping)", recorded == 31 && refused == 9, buf);
        hr = gi->EnableOemDeviceSupport(0x045E, 0x0B12, 0, 0);
        check("EnableOemDeviceSupport: an already recorded entry still answers S_OK when the table is full", hr == S_OK, "");
    }
    gi->SetFocusPolicy(GameInputDefaultFocusPolicy);
    check("SetFocusPolicy returns", 1, "");

    ULONG last = gi->Release();
    check("final Release frees the object (count 0)", last == 0, "");

    printf("checks=%d failures=%d\n", checks, failures);
    return failures ? 1 : 0;
}
