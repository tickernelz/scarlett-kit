#ifndef SK_FAST_WAIT_H
#define SK_FAST_WAIT_H

#define SK_FAST_WAIT_MONITOR_RVA 0x4fb0bd7u
#define SK_FAST_WAIT_MWAIT_RVA 0x4fb0c00u
#define SK_FAST_WAIT_EXPECT 6

#ifdef __cplusplus
extern "C" {
#endif

extern volatile unsigned long long sk_fast_wait_calls;
extern volatile unsigned long long sk_fast_wait_changed;
extern volatile unsigned long long sk_fast_wait_timeouts;
extern unsigned long long sk_fast_wait_cap;
extern unsigned long long sk_fast_wait_back;

unsigned long long sk_fast_wait(unsigned long long address, unsigned long long expected, unsigned long long timeout_ticks, unsigned long long extensions);
void sk_fast_wait_site(void);
int sk_fast_wait_signature(const unsigned char* bytes, int mwait);
int sk_fast_wait_blob(unsigned char* out, unsigned long long target);

#ifdef __cplusplus
}
#endif

#endif
