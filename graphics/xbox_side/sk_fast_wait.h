#ifndef SK_FAST_WAIT_H
#define SK_FAST_WAIT_H

#include <windows.h>

#define SK_FAST_WAIT_MONITOR_RVA 0x4fb0bd7u
#define SK_FAST_WAIT_MWAIT_RVA 0x4fb0c00u
#define SK_FAST_WAIT_EXPECT 6
#define SK_FAST_WAIT_SITE_SIZE 14

enum sk_fast_wait_patch_result
{
    SK_FAST_WAIT_PATCHED = 0,
    SK_FAST_WAIT_NO_SITE = 1,
    SK_FAST_WAIT_NO_PAGE = 2,
    SK_FAST_WAIT_NO_WRITE = 3,
    SK_FAST_WAIT_NO_SUSPEND = 4
};

#ifdef __cplusplus
extern "C" {
#endif

extern volatile unsigned long long sk_fast_wait_calls;
extern volatile unsigned long long sk_fast_wait_changed;
extern volatile unsigned long long sk_fast_wait_timeouts;
extern unsigned long long sk_fast_wait_cap;
extern unsigned long long sk_fast_wait_back;
extern unsigned long long sk_fast_wait_monitor_site;
extern unsigned long long sk_fast_wait_mwait_site;
extern volatile LONG sk_cpu_clzero_emulated;
extern volatile LONG sk_cpu_clzero_batched;
extern volatile LONG sk_cpu_clzero_unmapped;
extern volatile LONG sk_cpu_illegal_rejected;
extern volatile LONG sk_cpu_monitorx_emulated;
extern volatile LONG sk_cpu_mwaitx_emulated;
extern volatile LONG sk_fast_wait_suspend_failed;
extern volatile LONG sk_fast_wait_suspended_threads;

unsigned long long sk_fast_wait(unsigned long long address, unsigned long long expected, unsigned long long timeout_ticks, unsigned long long extensions);
void sk_fast_wait_site(void);
int sk_fast_wait_signature(const unsigned char* bytes, int mwait);
int sk_fast_wait_blob(unsigned char* out, unsigned long long target);
int sk_fast_wait_patch_sites(unsigned char* monitor, unsigned char* mwait, unsigned char* entry);
int sk_fast_wait_install(unsigned char* monitor, unsigned char* mwait, unsigned char* entry);
int sk_fast_wait_suspend(HANDLE* threads, unsigned char* monitor, unsigned char* mwait);
void sk_fast_wait_resume(HANDLE* threads, int count);
LONG CALLBACK sk_cpu_illegal_instruction(EXCEPTION_POINTERS* info);

#ifdef __cplusplus
}
#endif

#endif
