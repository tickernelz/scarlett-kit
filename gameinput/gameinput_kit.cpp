#include <windows.h>
#include <unknwn.h>
#include <new>
#include <string.h>
#include "GameInput.h"
#include "kit_timestamp.h"

static const GUID kit_iid_iunknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

struct KitRef
{
    volatile LONG refs;
};

static void kit_ref_init(KitRef * r) { r->refs = 1; }
static ULONG kit_ref_add(KitRef * r) { return (ULONG)InterlockedIncrement(&r->refs); }

#ifdef KIT_TRACE
static void kit_trace(const char * name, const void * self)
{
    char line[96];
    int n = wsprintfA(line, "[gameinput_kit] %s self=%p\n", name, self);
    DWORD w;
    HANDLE h = GetStdHandle(STD_ERROR_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE) WriteFile(h, line, (DWORD)n, &w, NULL);
    OutputDebugStringA(line);
}
#else
static void kit_trace(const char *, const void *) {}
#endif

static uint64_t kit_timestamp()
{
    static LARGE_INTEGER freq;
    LARGE_INTEGER now;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    return kit_counter_to_microseconds((uint64_t)now.QuadPart, (uint64_t)freq.QuadPart);
}

static const GUID kit_iid_igameinput = {0x11BE2A7E, 0x4254, 0x445A, {0x9C, 0x09, 0xFF, 0xC4, 0x0F, 0x00, 0x69, 0x18}};
static const GUID kit_iid_idispatcher = {0x415EED2E, 0x98CB, 0x42C2, {0x8F, 0x28, 0xB9, 0x46, 0x01, 0x07, 0x4E, 0x31}};

static const GUID * kit_iid_of(IGameInput *) { return &kit_iid_igameinput; }
static const GUID * kit_iid_of(IGameInputDispatcher *) { return &kit_iid_idispatcher; }

template <class I, class D> struct KitCom : I
{
    KitRef kit_ref;
    virtual ~KitCom() {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void ** ppv) override
    {
        kit_trace("QueryInterface", this);
        if (!ppv) return E_POINTER;
        *ppv = NULL;
        if (riid == kit_iid_iunknown || riid == *kit_iid_of((I *)0))
        {
            *ppv = static_cast<I *>(this);
            kit_ref_add(&kit_ref);
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { kit_trace("AddRef", this); return kit_ref_add(&kit_ref); }

    ULONG STDMETHODCALLTYPE Release() override
    {
        kit_trace("Release", this);
        LONG n = InterlockedDecrement(&kit_ref.refs);
        if (n == 0) D::destroy(static_cast<D *>(this));
        return (ULONG)n;
    }
};

struct KitDispatcher : KitCom<IGameInputDispatcher, KitDispatcher>
{
    HANDLE event;

    static void destroy(KitDispatcher * self) { delete self; }

    static KitDispatcher * create()
    {
        KitDispatcher * self = new (std::nothrow) KitDispatcher();
        if (!self) return NULL;
        self->event = CreateEventW(NULL, TRUE, FALSE, NULL);
        if (!self->event)
        {
            delete self;
            return NULL;
        }
        kit_ref_init(&self->kit_ref);
        return self;
    }

    ~KitDispatcher() { if (event) CloseHandle(event); }

    bool Dispatch(uint64_t) override { return false; }
    HRESULT OpenWaitHandle(HANDLE * waitHandle) override
    {
        kit_trace("OpenWaitHandle", this);
        if (!waitHandle) return E_POINTER;
        *waitHandle = NULL;
        HANDLE copy = NULL;
        if (!DuplicateHandle(GetCurrentProcess(), event, GetCurrentProcess(), &copy, 0, FALSE, DUPLICATE_SAME_ACCESS))
            return HRESULT_FROM_WIN32(GetLastError());
        *waitHandle = copy;
        return S_OK;
    }
};

struct KitRegistration
{
    bool used;
    bool stopped;
    uint32_t kind;
    uint64_t serial;
    IGameInputDevice * device;
    void * context;
    void * callback;
};

struct KitToken
{
    uint32_t index;
    uint32_t serial;
};

static GameInputCallbackToken kit_token_pack(KitToken t)
{
    return ((uint64_t)t.serial << 32) | (uint64_t)(t.index + 1);
}

static KitToken kit_token_unpack(GameInputCallbackToken token)
{
    KitToken t;
    t.index = (uint32_t)(token & 0xFFFFFFFFULL) - 1u;
    t.serial = (uint32_t)(token >> 32);
    return t;
}

enum
{
    KIT_MAX_REGISTRATIONS = 64,
    KIT_MAX_OEM = 32
};

struct KitOemDevice
{
    bool used;
    uint16_t vendorId;
    uint16_t productId;
    uint8_t interfaceNumber;
    uint8_t collectionNumber;
};

struct KitInput : KitCom<IGameInput, KitInput>
{
    CRITICAL_SECTION lock;
    KitRegistration regs[KIT_MAX_REGISTRATIONS];
    KitOemDevice oem[KIT_MAX_OEM];

    static void destroy(KitInput * self) { delete self; }

    static KitInput * create()
    {
        KitInput * self = new (std::nothrow) KitInput();
        if (!self) return NULL;
        InitializeCriticalSection(&self->lock);
        ZeroMemory(self->regs, sizeof(self->regs));
        ZeroMemory(self->oem, sizeof(self->oem));
        kit_ref_init(&self->kit_ref);
        return self;
    }

    ~KitInput() { DeleteCriticalSection(&lock); }

    uint64_t GetCurrentTimestamp() override { kit_trace("GetCurrentTimestamp", this); return kit_timestamp(); }

    HRESULT GetCurrentReading(GameInputKind, IGameInputDevice *, IGameInputReading ** reading) override
    {
        kit_trace("GetCurrentReading", this);
        if (!reading) return E_POINTER;
        *reading = NULL;
        return GAMEINPUT_E_READING_NOT_FOUND;
    }

    HRESULT GetNextReading(IGameInputReading *, GameInputKind, IGameInputDevice *, IGameInputReading ** reading) override
    {
        kit_trace("GetNextReading", this);
        if (!reading) return E_POINTER;
        *reading = NULL;
        return GAMEINPUT_E_READING_NOT_FOUND;
    }

    HRESULT GetPreviousReading(IGameInputReading *, GameInputKind, IGameInputDevice *, IGameInputReading ** reading) override
    {
        kit_trace("GetPreviousReading", this);
        if (!reading) return E_POINTER;
        *reading = NULL;
        return GAMEINPUT_E_READING_NOT_FOUND;
    }

    HRESULT GetTemporalReading(uint64_t, IGameInputDevice *, IGameInputReading ** reading) override
    {
        kit_trace("GetTemporalReading", this);
        if (!reading) return E_POINTER;
        *reading = NULL;
        return GAMEINPUT_E_READING_NOT_FOUND;
    }

    HRESULT kit_register(GameInputCallbackToken * token, uint32_t kind, IGameInputDevice * device, void * context, void * callback)
    {
        KitRegistration * slot = NULL;
        GameInputCallbackToken id = 0;
        EnterCriticalSection(&lock);
        for (int i = 0; i < KIT_MAX_REGISTRATIONS; ++i)
        {
            if (!regs[i].used)
            {
                slot = &regs[i];
                slot->used = true;
                slot->stopped = false;
                slot->kind = kind;
                slot->serial += 1u;
                slot->device = device;
                slot->context = context;
                slot->callback = callback;
                id = kit_token_pack(KitToken{(uint32_t)i, (uint32_t)slot->serial});
                break;
            }
        }
        LeaveCriticalSection(&lock);
        if (!slot) return E_OUTOFMEMORY;
        if (token) *token = id;
        return S_OK;
    }

    HRESULT RegisterReadingCallback(IGameInputDevice * device, GameInputKind kind, float, void * context, GameInputReadingCallback callback, GameInputCallbackToken * token) override
    {
        kit_trace("RegisterReadingCallback", this);
        return kit_register(token, (uint32_t)kind, device, context, (void *)callback);
    }

    HRESULT RegisterDeviceCallback(IGameInputDevice * device, GameInputKind kind, GameInputDeviceStatus, GameInputEnumerationKind, void * context, GameInputDeviceCallback callback, GameInputCallbackToken * token) override
    {
        kit_trace("RegisterDeviceCallback", this);
        return kit_register(token, (uint32_t)kind, device, context, (void *)callback);
    }

    HRESULT RegisterGuideButtonCallback(IGameInputDevice * device, void * context, GameInputGuideButtonCallback callback, GameInputCallbackToken * token) override
    {
        kit_trace("RegisterGuideButtonCallback", this);
        return kit_register(token, 0, device, context, (void *)callback);
    }

    HRESULT RegisterKeyboardLayoutCallback(IGameInputDevice * device, void * context, GameInputKeyboardLayoutCallback callback, GameInputCallbackToken * token) override
    {
        kit_trace("RegisterKeyboardLayoutCallback", this);
        return kit_register(token, 0, device, context, (void *)callback);
    }

    KitRegistration * kit_lookup(GameInputCallbackToken token)
    {
        KitToken t = kit_token_unpack(token);
        if (t.index >= KIT_MAX_REGISTRATIONS) return NULL;
        KitRegistration * r = &regs[t.index];
        if (!r->used || r->serial != t.serial) return NULL;
        return r;
    }

    void StopCallback(GameInputCallbackToken token) override
    {
        kit_trace("StopCallback", this);
        EnterCriticalSection(&lock);
        KitRegistration * r = kit_lookup(token);
        if (r) r->stopped = true;
        LeaveCriticalSection(&lock);
    }

    bool UnregisterCallback(GameInputCallbackToken token, uint64_t) override
    {
        kit_trace("UnregisterCallback", this);
        bool found = false;
        EnterCriticalSection(&lock);
        KitRegistration * r = kit_lookup(token);
        if (r)
        {
            r->used = false;
            found = true;
        }
        LeaveCriticalSection(&lock);
        return found;
    }

    HRESULT CreateDispatcher(IGameInputDispatcher ** dispatcher) override
    {
        kit_trace("CreateDispatcher", this);
        if (!dispatcher) return E_POINTER;
        *dispatcher = KitDispatcher::create();
        return *dispatcher ? S_OK : E_OUTOFMEMORY;
    }

    HRESULT CreateAggregateDevice(GameInputKind, IGameInputDevice ** device) override
    {
        kit_trace("CreateAggregateDevice", this);
        if (!device) return E_POINTER;
        *device = NULL;
        return E_NOTIMPL;
    }

    HRESULT FindDeviceFromId(APP_LOCAL_DEVICE_ID const *, IGameInputDevice ** device) override
    {
        kit_trace("FindDeviceFromId", this);
        if (!device) return E_POINTER;
        *device = NULL;
        return GAMEINPUT_E_DEVICE_NOT_FOUND;
    }

    HRESULT FindDeviceFromObject(IUnknown *, IGameInputDevice ** device) override
    {
        kit_trace("FindDeviceFromObject", this);
        if (!device) return E_POINTER;
        *device = NULL;
        return GAMEINPUT_E_DEVICE_NOT_FOUND;
    }

    HRESULT FindDeviceFromPlatformHandle(HANDLE, IGameInputDevice ** device) override
    {
        kit_trace("FindDeviceFromPlatformHandle", this);
        if (!device) return E_POINTER;
        *device = NULL;
        return GAMEINPUT_E_DEVICE_NOT_FOUND;
    }

    HRESULT FindDeviceFromPlatformString(LPCWSTR, IGameInputDevice ** device) override
    {
        kit_trace("FindDeviceFromPlatformString", this);
        if (!device) return E_POINTER;
        *device = NULL;
        return GAMEINPUT_E_DEVICE_NOT_FOUND;
    }

    HRESULT EnableOemDeviceSupport(uint16_t vendorId, uint16_t productId, uint8_t interfaceNumber, uint8_t collectionNumber) override
    {
        kit_trace("EnableOemDeviceSupport", this);
        bool recorded = false;
        EnterCriticalSection(&lock);
        for (int i = 0; i < KIT_MAX_OEM; ++i)
        {
            if (!oem[i].used)
            {
                oem[i].used = true;
                oem[i].vendorId = vendorId;
                oem[i].productId = productId;
                oem[i].interfaceNumber = interfaceNumber;
                oem[i].collectionNumber = collectionNumber;
                recorded = true;
                break;
            }
            if (oem[i].vendorId == vendorId && oem[i].productId == productId
                && oem[i].interfaceNumber == interfaceNumber && oem[i].collectionNumber == collectionNumber)
            {
                recorded = true;
                break;
            }
        }
        LeaveCriticalSection(&lock);
        return recorded ? S_OK : E_OUTOFMEMORY;
    }
    void SetFocusPolicy(GameInputFocusPolicy) override { kit_trace("SetFocusPolicy", this); }
};

extern "C" HRESULT WINAPI GameInputCreate(IGameInput ** gameInput);

HRESULT WINAPI GameInputCreate(IGameInput ** gameInput)
{
    kit_trace("GameInputCreate", gameInput);
    if (!gameInput) return E_POINTER;
    *gameInput = NULL;
    KitInput * self = KitInput::create();
    if (!self) return E_OUTOFMEMORY;
    *gameInput = self;
    return S_OK;
}
