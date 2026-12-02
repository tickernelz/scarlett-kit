#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>

#define XR_NOT_SUPPORTED            ((HRESULT)0x80070032L)
#define XR_FLAGS_MASK               0xFu
#define XR_FLAG_SPLIT_VERSION       0x2u
#define XR_SDK_HI                   0x6336ull
#define XR_SDK_LO                   0x2712ull
#define XR_VERSION_MISMATCH          ((HRESULT)0x89240102L)
#define XR_LINE_MAX                 192

typedef struct XR_OPTIONS {
  unsigned int size;
  unsigned char flags[4];
} XR_OPTIONS;

static LONG g_initialized;

#define XR_E_NOINTERFACE            ((HRESULT)0x80004002L)
#define XR_E_INSUFFICIENT_BUFFER    ((HRESULT)0x8007007AL)
#define XR_CONSOLE_ID_BYTES         39
#define XR_SANDBOX_ID_BYTES         16
#define XR_SYSTEM_SLOTS             12

static const GUID xr_system_class = {0xe349bd1a, 0xfc20, 0x4e40, {0xb9, 0x9c, 0x41, 0x78, 0xcc, 0x6b, 0x40, 0x9f}};
static const GUID xr_system_iid = {0x1861cf2e, 0xe18b, 0x4834, {0xa9, 0xf5, 0xb4, 0xa4, 0xe6, 0xef, 0xb4, 0xcf}};
static const GUID xr_unknown_iid = {0x00000000, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

typedef struct XR_SYSTEM {
  const void *const *vtbl;
} XR_SYSTEM;

static LONG g_sandbox_reported;

static void xr_trace_code(const char *api, const char *what, unsigned long code) {
  char line[XR_LINE_MAX];
  DWORD saved = GetLastError();
  int n = _snprintf(line, sizeof line - 1, "[xgameruntime_kit] %s: %s (0x%08lX)", api, what, code);
  line[n > 0 && n < (int)sizeof line ? n : (int)sizeof line - 1] = 0;
  OutputDebugStringA(line);
  SetLastError(saved);
}

static void xr_sandbox_load(char sandbox[XR_SANDBOX_ID_BYTES]) {
  char value[64];
  DWORD n = GetEnvironmentVariableA("SCARLETT_SANDBOX_ID", value, sizeof value);
  DWORD i;
  BOOL ok = n > 0 && n < XR_SANDBOX_ID_BYTES;
  for (i = 0; ok && i < n; i++) {
    char c = value[i];
    ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
  }
  memset(sandbox, 0, XR_SANDBOX_ID_BYTES);
  memcpy(sandbox, ok ? value : "RETAIL", ok ? n : sizeof "RETAIL" - 1);
  if (n > 0 && !ok) xr_trace_code("XSystemGetXboxLiveSandboxId", "SCARLETT_SANDBOX_ID is not 1-15 characters of A-Z a-z 0-9 . - _, answering RETAIL", (unsigned long)E_INVALIDARG);
  if (InterlockedExchange(&g_sandbox_reported, 1) == 0) {
    char what[96];
    _snprintf(what, sizeof what - 1, ok ? "answering %s from SCARLETT_SANDBOX_ID" : "answering %s, the retail console value", sandbox);
    what[sizeof what - 1] = 0;
    xr_trace_code("XSystemGetXboxLiveSandboxId", what, (unsigned long)S_OK);
  }
}

static HRESULT WINAPI xr_system_query(XR_SYSTEM *self, const GUID *iid, void **out) {
  if (!out) return E_POINTER;
  *out = NULL;
  if (!iid || (memcmp(iid, &xr_system_iid, sizeof *iid) != 0 && memcmp(iid, &xr_unknown_iid, sizeof *iid) != 0)) return XR_E_NOINTERFACE;
  *out = self;
  return S_OK;
}

static ULONG WINAPI xr_system_add_ref(XR_SYSTEM *self) {
  (void)self;
  return 2;
}

static ULONG WINAPI xr_system_release(XR_SYSTEM *self) {
  (void)self;
  return 1;
}

static HRESULT xr_copy_id(const char *id, size_t need, size_t size, char *buffer, size_t *used) {
  if (size < need || !buffer) return XR_E_INSUFFICIENT_BUFFER;
  memcpy(buffer, id, need);
  if (used) *used = strlen(id) + 1;
  return S_OK;
}

static HRESULT WINAPI xr_system_console_id(XR_SYSTEM *self, size_t size, char *buffer, size_t *used) {
  (void)self;
  return xr_copy_id("00000000.00000000.00000000.00000000.00", XR_CONSOLE_ID_BYTES, size, buffer, used);
}

static HRESULT WINAPI xr_system_sandbox_id(XR_SYSTEM *self, size_t size, char *buffer, size_t *used) {
  char sandbox[XR_SANDBOX_ID_BYTES];
  (void)self;
  xr_sandbox_load(sandbox);
  return xr_copy_id(sandbox, XR_SANDBOX_ID_BYTES, size, buffer, used);
}

static HRESULT WINAPI xr_system_not_implemented(XR_SYSTEM *self) {
  (void)self;
  xr_trace_code("XSystem", "slot past XSystemGetXboxLiveSandboxId called, not implemented", (unsigned long)E_NOTIMPL);
  return E_NOTIMPL;
}

static const void *const xr_system_vtbl[XR_SYSTEM_SLOTS] = {
  (const void *)xr_system_query, (const void *)xr_system_add_ref, (const void *)xr_system_release,
  (const void *)xr_system_console_id, (const void *)xr_system_sandbox_id,
  (const void *)xr_system_not_implemented, (const void *)xr_system_not_implemented, (const void *)xr_system_not_implemented,
  (const void *)xr_system_not_implemented, (const void *)xr_system_not_implemented, (const void *)xr_system_not_implemented,
  (const void *)xr_system_not_implemented
};

static XR_SYSTEM g_system = {xr_system_vtbl};

__declspec(dllexport) HRESULT WINAPI DllCanUnloadNow(void) {
  return InterlockedCompareExchange(&g_initialized, 0, 0) ? S_FALSE : S_OK;
}

__declspec(dllexport) HRESULT WINAPI InitializeApiImplEx2(unsigned long long sdk, unsigned long long gdk, unsigned int flags, XR_OPTIONS *options) {
  unsigned long long sdk_hi;
  unsigned long long sdk_lo;
  if ((flags & ~XR_FLAGS_MASK) != 0) {
    xr_trace_code("InitializeApiImplEx2", "flags outside bits 0-3 rejected, not initialized", (unsigned long)E_INVALIDARG);
    return E_INVALIDARG;
  }
  if ((flags & XR_FLAG_SPLIT_VERSION) != 0) {
    sdk_hi = sdk >> 32;
    sdk_lo = sdk & 0xffffffffull;
  } else {
    sdk_hi = sdk;
    sdk_lo = 0;
  }
  (void)gdk;
  (void)options;
  if (sdk_hi > XR_SDK_HI || (sdk_hi == XR_SDK_HI && sdk_lo > XR_SDK_LO)) {
    xr_trace_code("InitializeApiImplEx2", "requested SDK version is above the one this DLL answers for, not initialized", (unsigned long)XR_VERSION_MISMATCH);
    return XR_VERSION_MISMATCH;
  }
  InterlockedExchange(&g_initialized, 1);
  xr_trace_code("InitializeApiImplEx2", "bookkeeping plus the XSystem API (console id, sandbox id); every other QueryApiImpl answers not supported", (unsigned long)S_OK);
  return S_OK;
}

__declspec(dllexport) HRESULT WINAPI InitializeApiImpl(unsigned long long sdk, unsigned long long gdk) {
  return InitializeApiImplEx2(sdk, gdk, 0, NULL);
}

__declspec(dllexport) HRESULT WINAPI InitializeApiImplEx(unsigned long long sdk, unsigned long long gdk, unsigned int flags) {
  return InitializeApiImplEx2(sdk, gdk, flags, NULL);
}

__declspec(dllexport) HRESULT WINAPI QueryApiImpl(const void *api_id, void *unknown, void **api) {
  const GUID *id = (const GUID *)api_id;
  char what[96];
  if (id && api && memcmp(id, &xr_system_class, sizeof *id) == 0) return xr_system_query(&g_system, (const GUID *)unknown, api);
  if (id) _snprintf(what, sizeof what - 1, "no API implementation is provided for id %08lx-%04x, not supported", (unsigned long)id->Data1, (unsigned)id->Data2);
  else _snprintf(what, sizeof what - 1, "no API implementation is provided for a NULL id, not supported");
  what[sizeof what - 1] = 0;
  xr_trace_code("QueryApiImpl", what, (unsigned long)XR_NOT_SUPPORTED);
  return XR_NOT_SUPPORTED;
}

__declspec(dllexport) HRESULT WINAPI UninitializeApiImpl(void) {
  InterlockedExchange(&g_initialized, 0);
  xr_trace_code("UninitializeApiImpl", "bookkeeping released, nothing else was held", (unsigned long)S_OK);
  return S_OK;
}

__declspec(dllexport) void WINAPI XErrorReport(HRESULT error, const char *message) {
  xr_trace_code("XErrorReport", message ? message : "no message", (unsigned long)error);
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
  (void)instance; (void)reason; (void)reserved;
  return TRUE;
}
