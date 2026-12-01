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

static void xr_trace_code(const char *api, const char *what, unsigned long code) {
  char line[XR_LINE_MAX];
  DWORD saved = GetLastError();
  int n = _snprintf(line, sizeof line - 1, "[xgameruntime_kit] %s: %s (0x%08lX)", api, what, code);
  line[n > 0 && n < (int)sizeof line ? n : (int)sizeof line - 1] = 0;
  OutputDebugStringA(line);
  SetLastError(saved);
}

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
  xr_trace_code("InitializeApiImplEx2", "bookkeeping only, no API implementation is provided; every QueryApiImpl answers not supported", (unsigned long)S_OK);
  return S_OK;
}

__declspec(dllexport) HRESULT WINAPI InitializeApiImpl(unsigned long long sdk, unsigned long long gdk) {
  return InitializeApiImplEx2(sdk, gdk, 0, NULL);
}

__declspec(dllexport) HRESULT WINAPI InitializeApiImplEx(unsigned long long sdk, unsigned long long gdk, unsigned int flags) {
  return InitializeApiImplEx2(sdk, gdk, flags, NULL);
}

__declspec(dllexport) HRESULT WINAPI QueryApiImpl(const void *api_id, void *unknown, void **api) {
  (void)api_id; (void)unknown; (void)api;
  xr_trace_code("QueryApiImpl", "no API implementation is provided for this id, not supported", (unsigned long)XR_NOT_SUPPORTED);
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
