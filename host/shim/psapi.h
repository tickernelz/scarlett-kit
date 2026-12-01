#ifndef SK_HOST_PSAPI_H
#define SK_HOST_PSAPI_H
#include "windows.h"
DWORD GetModuleBaseNameA(HANDLE process, HMODULE module, char *name, DWORD size);
#endif
