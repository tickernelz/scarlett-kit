#include <windows.h>
#include <stdio.h>
#include <stdint.h>

typedef HRESULT (WINAPI *fn_can_unload)(void);
typedef HRESULT (WINAPI *fn_init)(unsigned long long, unsigned long long);
typedef HRESULT (WINAPI *fn_init_ex)(unsigned long long, unsigned long long, unsigned int);
typedef HRESULT (WINAPI *fn_init_ex2)(unsigned long long, unsigned long long, unsigned int, void *);
typedef HRESULT (WINAPI *fn_query)(const void *, void *, void **);
typedef HRESULT (WINAPI *fn_uninit)(void);
typedef void (WINAPI *fn_error_report)(HRESULT, const char *);
typedef HRESULT (WINAPI *fn_id)(void *, size_t, char *, size_t *);

typedef struct XR_OPTIONS {
  unsigned int size;
  unsigned char flags[4];
} XR_OPTIONS;

static const char *const k_names[] = {
  "DllCanUnloadNow",
  "InitializeApiImpl",
  "InitializeApiImplEx",
  "InitializeApiImplEx2",
  "QueryApiImpl",
  "UninitializeApiImpl",
  "XErrorReport",
};
#define NAME_COUNT ((int)(sizeof k_names / sizeof k_names[0]))
#define GAME_SDK   0x633600002712ULL
#define GAME_GDK   0x65f400001eddULL
#define GAME_FLAGS 0x6u
#define NOT_SUPPORTED ((HRESULT)0x80070032L)
#define VERSION_MISMATCH ((HRESULT)0x89240102L)
#define POISON_U64  0xDEADBEEFCAFEBABEULL

static int g_fail;

static void report(const char *name, int ok, const char *detail) {
  if (!ok) g_fail++;
  printf("%s %-56s %s\n", ok ? "ok  " : "FAIL", name, detail);
}

static void check_hr(const char *name, HRESULT got, HRESULT want) {
  char detail[96];
  wsprintfA(detail, "hr=0x%08lX want=0x%08lX", (unsigned long)got, (unsigned long)want);
  report(name, got == want, detail);
}

int main(void) {
  HMODULE m = LoadLibraryExW(L"xgameruntime.dll", NULL, 0);
  int resolved = 0;
  int i;
  char detail[96];
  fn_can_unload can_unload;
  fn_init init;
  fn_init_ex init_ex;
  fn_init_ex2 init_ex2;
  fn_query query;
  fn_uninit uninit;
  fn_error_report error_report;
  printf("test: LoadLibraryExW(L\"xgameruntime.dll\",0,0), DLL beside the exe\n");
  if (!m) {
    printf("FAIL LoadLibraryExW = NULL err=%lu\n", (unsigned long)GetLastError());
    return 2;
  }
  printf("loaded xgameruntime.dll at %p\n", (void *)m);
  for (i = 0; i < NAME_COUNT; i++) {
    FARPROC p = GetProcAddress(m, k_names[i]);
    if (p) resolved++;
    wsprintfA(detail, "proc=%p", (void *)p);
    report(k_names[i], p != NULL, detail);
  }
  printf("exports resolved by name: %d of %d\n", resolved, NAME_COUNT);
  if (resolved != NAME_COUNT) {
    printf("result: FAIL (%d failures)\n", g_fail);
    return 1;
  }
  can_unload = (fn_can_unload)(void (*)(void))GetProcAddress(m, "DllCanUnloadNow");
  init = (fn_init)(void (*)(void))GetProcAddress(m, "InitializeApiImpl");
  init_ex = (fn_init_ex)(void (*)(void))GetProcAddress(m, "InitializeApiImplEx");
  init_ex2 = (fn_init_ex2)(void (*)(void))GetProcAddress(m, "InitializeApiImplEx2");
  query = (fn_query)(void (*)(void))GetProcAddress(m, "QueryApiImpl");
  uninit = (fn_uninit)(void (*)(void))GetProcAddress(m, "UninitializeApiImpl");
  error_report = (fn_error_report)(void (*)(void))GetProcAddress(m, "XErrorReport");

  check_hr("DllCanUnloadNow before any init", can_unload(), S_OK);
  check_hr("QueryApiImpl before init is still an honest not supported", query(NULL, NULL, NULL), NOT_SUPPORTED);
  {
    unsigned long long api = POISON_U64;
    HRESULT hr = query((const void *)&api, (void *)&api, (void **)&api);
    wsprintfA(detail, "hr=0x%08lX out untouched=%s", (unsigned long)hr, api == POISON_U64 ? "yes" : "NO");
    report("QueryApiImpl does not write through its out pointer", hr == NOT_SUPPORTED && api == POISON_U64, detail);
  }
  check_hr("InitializeApiImplEx2(game version, flags 6, NULL) -> S_OK", init_ex2(GAME_SDK, GAME_GDK, GAME_FLAGS, NULL), S_OK);
  check_hr("DllCanUnloadNow after init stays loaded (S_FALSE)", can_unload(), S_FALSE);
  check_hr("InitializeApiImplEx2(game version, flags 2) -> S_OK", init_ex2(GAME_SDK, GAME_GDK, 0x2u, NULL), S_OK);
  check_hr("InitializeApiImplEx2(flags 0x10, outside bits 0-3) -> E_INVALIDARG", init_ex2(GAME_SDK, GAME_GDK, 0x10u, NULL), E_INVALIDARG);
  check_hr("InitializeApiImplEx2(SDK build one above) -> E_GAMERUNTIME_VERSION_MISMATCH", init_ex2(GAME_SDK + 1, GAME_GDK, GAME_FLAGS, NULL), VERSION_MISMATCH);
  check_hr("InitializeApiImplEx2(SDK branch one above) -> E_GAMERUNTIME_VERSION_MISMATCH", init_ex2(GAME_SDK + 0x100000000ULL, GAME_GDK, GAME_FLAGS, NULL), VERSION_MISMATCH);
  check_hr("InitializeApiImplEx2(SDK build one below) -> S_OK", init_ex2(GAME_SDK - 1, GAME_GDK, GAME_FLAGS, NULL), S_OK);
  check_hr("InitializeApiImplEx2(GDK above, the reference does not check it) -> S_OK", init_ex2(GAME_SDK, GAME_GDK + 1, GAME_FLAGS, NULL), S_OK);
  uninit();
  {
    XR_OPTIONS options;
    options.size = sizeof options;
    options.flags[0] = 2;
    options.flags[1] = 0;
    options.flags[2] = 0;
    options.flags[3] = 0;
    check_hr("InitializeApiImplEx2(game version, flags 6, options) -> S_OK, options not written", init_ex2(GAME_SDK, GAME_GDK, GAME_FLAGS, &options), S_OK);
    wsprintfA(detail, "size=%lu f0=%u", (unsigned long)options.size, (unsigned)options.flags[0]);
    report("options struct is left as the caller filled it", options.size == sizeof options && options.flags[0] == 2, detail);
  }
  check_hr("InitializeApiImplEx(0x6336, 0x2712, flags 2) -> S_OK (Ex fallback path)", init_ex(0x6336ULL, 0x2712ULL, 0x2u), S_OK);
  check_hr("InitializeApiImpl(0x6336, 0x2712) -> S_OK", init(0x6336ULL, 0x2712ULL), S_OK);
  {
    static const unsigned char k_game_id[16] = {
      0x87, 0xfe, 0x36, 0x88, 0xb9, 0xed, 0xe3, 0x4f,
      0x8d, 0xad, 0x05, 0xf0, 0xd2, 0xcd, 0x5b, 0x40,
    };
    void *api_out = (void *)(uintptr_t)0x1;
    HRESULT hr = query(k_game_id, NULL, &api_out);
    wsprintfA(detail, "hr=0x%08lX out untouched=%s", (unsigned long)hr, api_out == (void *)(uintptr_t)0x1 ? "yes" : "NO");
    report("QueryApiImpl with a GUID the game passes (0x145f41050) -> not supported, out untouched", hr == NOT_SUPPORTED && api_out == (void *)(uintptr_t)0x1, detail);
  }
  {
    static const unsigned char k_system_class[16] = {0x1a, 0xbd, 0x49, 0xe3, 0x20, 0xfc, 0x40, 0x4e, 0xb9, 0x9c, 0x41, 0x78, 0xcc, 0x6b, 0x40, 0x9f};
    static const unsigned char k_system_iid[16] = {0x2e, 0xcf, 0x61, 0x18, 0x8b, 0xe1, 0x34, 0x48, 0xa9, 0xf5, 0xb4, 0xa4, 0xe6, 0xef, 0xb4, 0xcf};
    void **system = NULL;
    void *other = (void *)(uintptr_t)0x1;
    char text[64];
    size_t used = 0;
    char expect[16];
    DWORD n = GetEnvironmentVariableA("SCARLETT_SANDBOX_ID", expect, sizeof expect);
    int override = n > 0 && n < 16 && strspn(expect, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.-_") == n;
    if (!override) lstrcpyA(expect, "RETAIL");
    check_hr("QueryApiImpl(XSystem class, XSystem iid) -> S_OK", query(k_system_class, (void *)k_system_iid, (void **)&system), S_OK);
    report("  and returns an object", system != NULL, "");
    check_hr("QueryApiImpl(XSystem class, game GUID as iid) -> E_NOINTERFACE", query(k_system_class, (void *)k_system_class, &other), (HRESULT)0x80004002L);
    if (system) {
      fn_id console_id = (fn_id)(void (*)(void))((void **)*system)[3];
      fn_id sandbox_id = (fn_id)(void (*)(void))((void **)*system)[4];
      check_hr("XSystem slot 4 sandbox id with 15 bytes -> insufficient buffer", sandbox_id(system, 15, text, &used), (HRESULT)0x8007007AL);
      memset(text, 0x5a, sizeof text);
      check_hr("XSystem slot 4 sandbox id with 32 bytes (the game's size) -> S_OK", sandbox_id(system, 32, text, &used), S_OK);
      wsprintfA(detail, "id=%s used=%lu", text, (unsigned long)used);
      report(override ? "  sandbox id is the SCARLETT_SANDBOX_ID override" : "  sandbox id defaults to RETAIL", lstrcmpA(text, expect) == 0 && used == (size_t)lstrlenA(expect) + 1, detail);
      check_hr("XSystem slot 3 console id with 39 bytes -> S_OK", console_id(system, 39, text, &used), S_OK);
      wsprintfA(detail, "id=%s used=%lu", text, (unsigned long)used);
      report("  console id is the reference DLL's zero id", lstrcmpA(text, "00000000.00000000.00000000.00000000.00") == 0 && used == 39, detail);
    }
  }
  check_hr("UninitializeApiImpl -> S_OK", uninit(), S_OK);
  check_hr("DllCanUnloadNow after uninit -> S_OK", can_unload(), S_OK);
  error_report(0x89240107, "kit test XErrorReport");
  report("XErrorReport(HRESULT, message) returns", 1, "no crash");
  error_report(0x89240107, NULL);
  report("XErrorReport(HRESULT, NULL) returns", 1, "no crash");
  FreeLibrary(m);
  printf("result: %s (%d failures)\n", g_fail ? "FAIL" : "PASS", g_fail);
  return g_fail ? 1 : 0;
}
