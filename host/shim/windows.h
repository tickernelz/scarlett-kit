#ifndef SK_HOST_WINDOWS_H
#define SK_HOST_WINDOWS_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

#if !defined(_WIN32)
#define WINAPI
#define APIENTRY
#define CALLBACK
#define __cdecl
#define __stdcall
#endif

typedef uint32_t DWORD;
typedef int32_t LONG;
typedef int BOOL;
typedef void VOID;
typedef void *PVOID;
typedef void *LPVOID;
typedef void *HANDLE;
typedef void *HMODULE;
typedef void *HINSTANCE;
typedef void *HGLOBAL;
typedef char CHAR;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef const void *LPCVOID;
typedef wchar_t WCHAR;
typedef const wchar_t *LPCWSTR;
typedef wchar_t *LPWSTR;
typedef unsigned char BYTE;
typedef unsigned char UCHAR;
typedef unsigned char *PUCHAR;
typedef unsigned short WORD;
typedef unsigned short USHORT;
typedef unsigned int UINT;
typedef uint32_t ULONG;
typedef int8_t INT8;
typedef int16_t INT16;
typedef int32_t INT32;
typedef uint32_t UINT32;
typedef uint16_t UINT16;
typedef uint8_t UINT8;
typedef int64_t INT64;
typedef uint64_t UINT64;
typedef uint64_t ULONGLONG;
typedef unsigned long long DWORD64;
typedef unsigned long long ULONG64;
typedef long long LONG64;
typedef intptr_t INT_PTR;
typedef uintptr_t UINT_PTR;
typedef uintptr_t ULONG_PTR;
typedef uintptr_t SIZE_T;
typedef intptr_t SSIZE_T;
typedef uint32_t DWORD32;

typedef int32_t HRESULT;
typedef long LONG_PTR;
typedef BOOL *PBOOL;
typedef DWORD *PDWORD;
typedef ULONG *PULONG;
typedef ULONG_PTR *PULONG_PTR;
typedef SIZE_T *PSIZE_T;
typedef void **PVOID_;

typedef struct _GUID {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} GUID;
typedef GUID IID;
typedef GUID CLSID;
typedef const GUID *REFGUID;
typedef const IID *REFIID;
typedef const CLSID *REFCLSID;

#ifndef S_OK
#define S_OK ((HRESULT)0L)
#define S_FALSE ((HRESULT)1L)
#define E_NOTIMPL ((HRESULT)0x80004001L)
#define E_NOINTERFACE ((HRESULT)0x80004002L)
#define E_POINTER ((HRESULT)0x80004003L)
#define E_FAIL ((HRESULT)0x80004005L)
#define E_ABORT ((HRESULT)0x80004004L)
#define E_UNEXPECTED ((HRESULT)0x8000FFFFL)
#define E_ACCESSDENIED ((HRESULT)0x80070005L)
#define E_OUTOFMEMORY ((HRESULT)0x8007000EL)
#define E_INVALIDARG ((HRESULT)0x80070057L)
#define E_NOT_SUPPORTED ((HRESULT)0x80070032L)
#define E_HANDLE ((HRESULT)0x80070006L)
#define E_PENDING ((HRESULT)0x8000000AL)
#define E_FILE_NOT_FOUND ((HRESULT)0x80070002L)
#define E_BOUNDS ((HRESULT)0x8000000BL)
#endif

#define ERROR_SUCCESS 0
#define ERROR_INVALID_FUNCTION 1
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_ACCESS_DENIED 5
#define ERROR_INVALID_HANDLE 6
#define ERROR_NOT_ENOUGH_MEMORY 8
#define ERROR_ALREADY_EXISTS 183
#define ERROR_OUTOFMEMORY 14
#define ERROR_INVALID_PARAMETER 87
#define ERROR_INSUFFICIENT_BUFFER 122
#define ERROR_CALL_NOT_IMPLEMENTED 120
#define ERROR_ALREADY_EXISTS 183
#define ERROR_INVALID_ADDRESS 487
#define ERROR_OPERATION_ABORTED 995
#define ERROR_IO_PENDING 997
#define ERROR_NOT_SUPPORTED 50
#define ERROR_BUSY 170
#define ERROR_TIMEOUT_VALUE 1460
#define ERROR_HANDLE_EOF 38
#define ERROR_NOT_CAPABLE 775

#define DLL_PROCESS_ATTACH 1
#define DLL_PROCESS_DETACH 0
#define DLL_THREAD_ATTACH 2
#define DLL_THREAD_DETACH 3

#define TRUE 1
#define FALSE 0
#define INFINITE 0xFFFFFFFFUL
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258
#define WAIT_FAILED 0xFFFFFFFFUL

#define GENERIC_READ 0x80000000UL
#define GENERIC_WRITE 0x40000000UL
#define FILE_SHARE_READ 0x1UL
#define FILE_SHARE_WRITE 0x2UL
#define OPEN_ALWAYS 4
#define FILE_END 2
#define FILE_SHARE_DELETE 0x4UL
#define OPEN_EXISTING 3
#define FILE_FLAG_NO_BUFFERING 0x20000000UL
#define FILE_FLAG_OVERLAPPED 0x40000000UL
#define FILE_ATTRIBUTE_NORMAL 0x80UL
#define FILE_ATTRIBUTE_DIRECTORY 0x10UL
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFUL
#define CREATE_ALWAYS 2
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define INVALID_FILE_SIZE 0xFFFFFFFFUL

#ifndef MEM_COMMIT
#define MEM_COMMIT 0x00001000UL
#define MEM_RESERVE 0x00002000UL
#define MEM_DECOMMIT 0x00004000UL
#define MEM_RELEASE 0x00008000UL
#define MEM_FREE 0x00010000UL
#define MEM_PRIVATE 0x00020000UL
#define MEM_IMAGE 0x01000000UL
#define MEM_MAPPED 0x00040000UL
#define MEM_RESET 0x00080000UL
#define MEM_TOP_DOWN 0x00100000UL
#define MEM_LARGE_PAGES 0x20000000UL
#define MEM_PHYSICAL 0x00400000UL
#define MEM_REPLACE_PLACEHOLDER 0x00004000UL
#define MEM_RESERVE_PLACEHOLDER 0x00040000UL
#define MEM_COALESCE_PLACEHOLDERS 0x00000001UL
#define MEM_PRESERVE_PLACEHOLDER 0x00000002UL
#define MEM_4MB_PAGES 0x80000000UL
#endif

#define PAGE_NOACCESS 0x01UL
#define PAGE_READONLY 0x02UL
#define PAGE_READWRITE 0x04UL
#define PAGE_WRITECOPY 0x08UL
#define PAGE_EXECUTE 0x10UL
#define PAGE_EXECUTE_READ 0x20UL
#define PAGE_EXECUTE_READWRITE 0x40UL
#define PAGE_EXECUTE_WRITECOPY 0x80UL
#define PAGE_GUARD 0x100UL
#define PAGE_NOCACHE 0x200UL
#define PAGE_WRITECOMBINE 0x400UL

#define HEAP_NO_SERIALIZE 0x1UL
#define HEAP_ZERO_MEMORY 0x8UL
#define HEAP_REALLOC_IN_PLACE_ONLY 0x10UL

typedef struct _MEMORY_BASIC_INFORMATION {
    PVOID BaseAddress;
    PVOID AllocationBase;
    DWORD AllocationProtect;
    SIZE_T RegionSize;
    DWORD State;
    DWORD Protect;
    DWORD Type;
} MEMORY_BASIC_INFORMATION, *PMEMORY_BASIC_INFORMATION;

typedef struct _MEM_ADDRESS_REQUIREMENTS {
    PVOID LowestStartingAddress;
    PVOID HighestEndingAddress;
    SIZE_T Alignment;
} MEM_ADDRESS_REQUIREMENTS, *PMEM_ADDRESS_REQUIREMENTS;

typedef enum MEM_EXTENDED_PARAMETER_TYPE {
    MemExtendedParameterInvalidType = 0,
    MemExtendedParameterAddressRequirements = 1,
    MemExtendedParameterNumaNode = 2,
    MemExtendedParameterPartitionHandle = 3,
    MemExtendedParameterUserPhysicalHandle = 4
} MEM_EXTENDED_PARAMETER_TYPE;

#define DUMMYSTRUCTNAME
#define DUMMYUNIONNAME

typedef struct MEM_EXTENDED_PARAMETER {
    struct {
        DWORD64 Type : 8;
        DWORD64 Reserved : 56;
    } DUMMYSTRUCTNAME;
    union {
        DWORD64 ULong64;
        PVOID Pointer;
        SIZE_T Size;
        HANDLE Handle;
    } DUMMYUNIONNAME;
} MEM_EXTENDED_PARAMETER, *PMEM_EXTENDED_PARAMETER;

typedef union _LARGE_INTEGER {
    struct { DWORD LowPart; LONG HighPart; };
    long long QuadPart;
} LARGE_INTEGER, *PLARGE_INTEGER;

typedef struct _OVERLAPPED {
    ULONG_PTR Internal;
    ULONG_PTR InternalHigh;
    union { struct { DWORD Offset; DWORD OffsetHigh; }; PVOID Pointer; };
    HANDLE hEvent;
} OVERLAPPED, *LPOVERLAPPED;

typedef struct _CRITICAL_SECTION {
    pthread_mutex_t mutex;
    int ready;
} CRITICAL_SECTION, *LPCRITICAL_SECTION;

typedef struct _MEMORYSTATUSEX {
    DWORD dwLength;
    DWORD dwMemoryLoad;
    DWORD64 ullTotalPhys;
    DWORD64 ullAvailPhys;
    DWORD64 ullTotalPageFile;
    DWORD64 ullAvailPageFile;
    DWORD64 ullTotalVirtual;
    DWORD64 ullAvailVirtual;
    DWORD64 ullAvailExtendedVirtual;
} MEMORYSTATUSEX, *LPMEMORYSTATUSEX;

typedef struct _PERFORMANCE_INFORMATION {
    DWORD cb;
    SIZE_T CommitTotal;
    SIZE_T CommitLimit;
    SIZE_T CommitPeak;
    SIZE_T PhysicalTotal;
    SIZE_T PhysicalAvailable;
    SIZE_T SystemCache;
    SIZE_T KernelTotal;
    SIZE_T KernelPaged;
    SIZE_T KernelNonpaged;
    SIZE_T PageSize;
    DWORD HandleCount;
    DWORD ProcessCount;
    DWORD ThreadCount;
} PERFORMANCE_INFORMATION, *PPERFORMANCE_INFORMATION;

typedef struct _PROCESS_MEMORY_COUNTERS {
    DWORD cb;
    DWORD PageFaultCount;
    SIZE_T PeakWorkingSetSize;
    SIZE_T WorkingSetSize;
    SIZE_T QuotaPeakPagedPoolUsage;
    SIZE_T QuotaPagedPoolUsage;
    SIZE_T QuotaPeakNonPagedPoolUsage;
    SIZE_T QuotaNonPagedPoolUsage;
    SIZE_T PagefileUsage;
    SIZE_T PeakPagefileUsage;
} PROCESS_MEMORY_COUNTERS, *PPROCESS_MEMORY_COUNTERS;

#define MAX_PATH 260

#define GET_MODULE_HANDLE_EX_FLAG_PIN 0x00000001UL
#define GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT 0x00000002UL
#define GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS 0x00000004UL
#define EXCEPTION_ACCESS_VIOLATION 0xC0000005UL
#define EXCEPTION_BREAKPOINT 0x80000003UL
#define EXCEPTION_CONTINUE_EXECUTION (-1)
#define EXCEPTION_CONTINUE_SEARCH 0
#define EXCEPTION_EXECUTE_HANDLER 1

typedef struct _EXCEPTION_RECORD {
    DWORD ExceptionCode;
    DWORD ExceptionFlags;
    struct _EXCEPTION_RECORD *ExceptionRecord;
    PVOID ExceptionAddress;
    DWORD NumberParameters;
    ULONG_PTR ExceptionInformation[15];
} EXCEPTION_RECORD, *PEXCEPTION_RECORD;

typedef struct _EXCEPTION_POINTERS {
    PEXCEPTION_RECORD ExceptionRecord;
    PVOID ContextRecord;
} EXCEPTION_POINTERS, *PEXCEPTION_POINTERS;

typedef LONG (CALLBACK *PVECTORED_EXCEPTION_HANDLER)(PEXCEPTION_POINTERS ExceptionPointers);
PVOID AddVectoredExceptionHandler(ULONG First, PVECTORED_EXCEPTION_HANDLER Handler);
ULONG RemoveVectoredExceptionHandler(PVOID Handle);

typedef struct _CONDITION_VARIABLE {
    pthread_cond_t cond;
    int ready;
} CONDITION_VARIABLE, *PCONDITION_VARIABLE;
void InitializeConditionVariable(CONDITION_VARIABLE *cv);
BOOL SleepConditionVariableCS(CONDITION_VARIABLE *cv, CRITICAL_SECTION *cs, DWORD milliseconds);
void WakeConditionVariable(CONDITION_VARIABLE *cv);
void WakeAllConditionVariable(CONDITION_VARIABLE *cv);

typedef struct _INIT_ONCE {
    pthread_mutex_t mutex;
    int done;
} INIT_ONCE, *PINIT_ONCE;
typedef BOOL (WINAPI *PINIT_ONCE_FN)(PINIT_ONCE, void *, void **);
#define INIT_ONCE_STATIC_INIT { PTHREAD_MUTEX_INITIALIZER, 0 }
BOOL InitOnceExecuteOnce(INIT_ONCE *once, PINIT_ONCE_FN callback, void *parameter, void **context);

typedef struct _RTL_SRWLOCK {
    pthread_mutex_t mutex;
    int ready;
} RTL_SRWLOCK, SRWLOCK, *PSRWLOCK;
#define SRWLOCK_INIT { PTHREAD_MUTEX_INITIALIZER, 1 }
void InitializeSRWLock(SRWLOCK *lock);
void AcquireSRWLockExclusive(SRWLOCK *lock);
void ReleaseSRWLockExclusive(SRWLOCK *lock);
void AcquireSRWLockShared(SRWLOCK *lock);
void ReleaseSRWLockShared(SRWLOCK *lock);

typedef struct _SYSTEM_INFO {
    union { DWORD dwOemId; struct { WORD wProcessorArchitecture; WORD wReserved; }; };
    DWORD dwPageSize;
    PVOID lpMinimumApplicationAddress;
    PVOID lpMaximumApplicationAddress;
    ULONG_PTR dwActiveProcessorMask;
    DWORD dwNumberOfProcessors;
    DWORD dwProcessorType;
    DWORD dwAllocationGranularity;
    WORD wProcessorLevel;
    WORD wProcessorRevision;
} SYSTEM_INFO, *LPSYSTEM_INFO;

#define SEVERITY_SUCCESS 0
#define SEVERITY_ERROR 1
#define MAKE_HRESULT(sev, fac, code) ((HRESULT)(((DWORD)(sev) << 31) | ((DWORD)(fac) << 16) | ((DWORD)(code))))
#define SUCCEEDED(hr) ((HRESULT)(hr) >= 0)
#define FACILITY_WIN32 7
#define HRESULT_FROM_WIN32(x) ((HRESULT)((x) <= 0 ? (x) : (((x) & 0xFFFF) | (FACILITY_WIN32 << 16) | 0x80000000)))
#define FAILED(hr) ((HRESULT)(hr) < 0)
int IsEqualGUID(REFGUID a, REFGUID b);
#define IsEqualIID(a, b) IsEqualGUID((a), (b))

#define ZeroMemory(dest, len) memset((dest), 0, (len))
#define RtlZeroMemory(dest, len) memset((dest), 0, (len))
#define CopyMemory(dest, src, len) memcpy((dest), (src), (len))
#define RtlCopyMemory(dest, src, len) memcpy((dest), (src), (len))
#define FillMemory(dest, len, ch) memset((dest), (ch), (len))
#define MoveMemory(dest, src, len) memmove((dest), (src), (len))

#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif
int _snprintf_s(char *buffer, size_t sizeOfBuffer, size_t count, const char *format, ...);
int _snprintf(char *buffer, size_t count, const char *format, ...);
int wsprintfA(char *buffer, const char *format, ...);

int lstrcmpA(const char *a, const char *b);
int lstrcmpiA(const char *a, const char *b);
HMODULE LoadLibraryA(const char *name);
HMODULE LoadLibraryW(const WCHAR *name);
HMODULE GetModuleHandleA(const char *name);
HMODULE GetModuleHandleW(const WCHAR *name);
BOOL GetModuleHandleExA(DWORD flags, const char *name, HMODULE *module);
typedef void (*sk_host_export_fn)(void);
void sk_host_register_export(const char *name, void *address);
void *sk_host_lookup_export(const char *name);
void *GetProcAddress(HMODULE module, const char *name);


HANDLE GetCurrentProcess(void);
HANDLE GetProcessHeap(void);
HANDLE HeapCreate(DWORD flags, SIZE_T initial, SIZE_T maximum);
BOOL HeapDestroy(HANDLE heap);
void *HeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes);
BOOL HeapFree(HANDLE heap, DWORD flags, void *block);
void *HeapReAlloc(HANDLE heap, DWORD flags, void *block, SIZE_T bytes);

DWORD GetLastError(void);
void SetLastError(DWORD error);
DWORD GetEnvironmentVariableA(const char *name, char *buffer, DWORD size);
BOOL SetEnvironmentVariableA(const char *name, const char *value);
DWORD GetEnvironmentVariableW(const WCHAR *name, WCHAR *buffer, DWORD size);
void OutputDebugStringA(const char *text);
void Sleep(DWORD milliseconds);
BOOL SwitchToThread(void);
#define STD_INPUT_HANDLE ((DWORD)-10)
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#define STD_ERROR_HANDLE ((DWORD)-12)
HANDLE GetStdHandle(DWORD which);
SIZE_T lstrlenA(const char *text);
BOOL WriteFile(HANDLE file, const void *buffer, DWORD bytes, DWORD *written, void *overlapped);
BOOL TerminateProcess(HANDLE process, UINT exit_code);
BOOL DisableThreadLibraryCalls(HMODULE module);
void InitializeCriticalSection(CRITICAL_SECTION *cs);
void EnterCriticalSection(CRITICAL_SECTION *cs);
void LeaveCriticalSection(CRITICAL_SECTION *cs);
void DeleteCriticalSection(CRITICAL_SECTION *cs);

LONG InterlockedIncrement(LONG volatile *value);
LONG InterlockedDecrement(LONG volatile *value);
LONG InterlockedExchange(LONG volatile *target, LONG value);
LONG InterlockedCompareExchange(LONG volatile *dest, LONG exchange, LONG comparand);
LONG64 InterlockedIncrement64(LONG64 volatile *value);
LONG64 InterlockedDecrement64(LONG64 volatile *value);
LONG64 InterlockedExchange64(LONG64 volatile *target, LONG64 value);
LONG64 InterlockedCompareExchange64(LONG64 volatile *dest, LONG64 exchange, LONG64 comparand);
LONG64 InterlockedExchangeAdd64(LONG64 volatile *target, LONG64 value);
LONG InterlockedExchangeAdd(LONG volatile *target, LONG value);
void *InterlockedCompareExchangePointer(void *volatile *dest, void *exchange, void *comparand);
void *InterlockedExchangePointer(void *volatile *target, void *value);

DWORD GetTickCount(void);
DWORD GetCurrentProcessId(void);
HANDLE CreateMutexA(void *attributes, BOOL initial_owner, const char *name);
DWORD SetFilePointer(HANDLE file, LONG distance, LONG *high, DWORD method);
USHORT RtlCaptureStackBackTrace(ULONG skip, ULONG count, PVOID *frames, PULONG hash);
ULONGLONG GetTickCount64(void);
BOOL QueryPerformanceCounter(LARGE_INTEGER *counter);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *frequency);

void *VirtualAlloc(void *address, SIZE_T size, DWORD allocation_type, DWORD protect);
void *VirtualAlloc2(HANDLE process, void *address, SIZE_T size, DWORD allocation_type,
                    DWORD protect, MEM_EXTENDED_PARAMETER *parameters, DWORD count);
BOOL VirtualFree(void *address, SIZE_T size, DWORD free_type);
SIZE_T VirtualQuery(const void *address, MEMORY_BASIC_INFORMATION *info, SIZE_T length);
BOOL VirtualProtect(void *address, SIZE_T size, DWORD new_protect, DWORD *old_protect);
BOOL IsBadWritePtr(void *address, UINT_PTR size);
BOOL FlushInstructionCache(HANDLE process, const void *address, SIZE_T size);
void GetSystemInfo(SYSTEM_INFO *info);
BOOL GlobalMemoryStatusEx(MEMORYSTATUSEX *status);
BOOL GetPerformanceInfo(PERFORMANCE_INFORMATION *info, DWORD size);
BOOL GetProcessMemoryInfo(HANDLE process, PROCESS_MEMORY_COUNTERS *counters, DWORD size);
void GetNativeSystemInfo(SYSTEM_INFO *info);

HANDLE CreateFileW(const WCHAR *name, DWORD access, DWORD share, void *security,
                   DWORD disposition, DWORD flags, HANDLE template_file);
HANDLE CreateFileA(const char *name, DWORD access, DWORD share, void *security,
                   DWORD disposition, DWORD flags, HANDLE template_file);
BOOL ReadFile(HANDLE file, void *buffer, DWORD bytes, DWORD *bytes_read, OVERLAPPED *overlapped);
BOOL GetOverlappedResult(HANDLE file, OVERLAPPED *overlapped, DWORD *transferred, BOOL wait);
BOOL GetFileSizeEx(HANDLE file, LARGE_INTEGER *size);
typedef struct _WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    char cFileName[MAX_PATH];
} WIN32_FIND_DATAA;
DWORD GetFileAttributesA(const char *path);
HANDLE FindFirstFileA(const char *pattern, WIN32_FIND_DATAA *found);
BOOL FindNextFileA(HANDLE find, WIN32_FIND_DATAA *found);
BOOL FindClose(HANDLE find);
typedef DWORD (WINAPI *LPTHREAD_START_ROUTINE)(LPVOID);
HANDLE CreateThread(void *attributes, SIZE_T stack_size, LPTHREAD_START_ROUTINE start, void *parameter, DWORD flags, DWORD *thread_id);
DWORD GetModuleFileNameW(HMODULE module, WCHAR *buffer, DWORD capacity);
HANDLE CreateEventW(void *attributes, BOOL manual_reset, BOOL initial_state, const WCHAR *name);
BOOL SetEvent(HANDLE event);
BOOL ResetEvent(HANDLE event);
DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds);
BOOL CloseHandle(HANDLE handle);

#ifdef __cplusplus
}
#endif

#endif
