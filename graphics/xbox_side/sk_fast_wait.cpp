#include "sk_fast_wait.h"

#ifdef __cplusplus
extern "C" {
#endif

volatile unsigned long long sk_fast_wait_calls;
volatile unsigned long long sk_fast_wait_changed;
volatile unsigned long long sk_fast_wait_timeouts;
unsigned long long sk_fast_wait_cap = 2000000ull;
unsigned long long sk_fast_wait_back;

#ifdef SK_FAST_WAIT_NOOP
unsigned long long sk_fast_wait(unsigned long long address, unsigned long long expected, unsigned long long timeout_ticks, unsigned long long extensions)
{
    (void)expected;
    (void)timeout_ticks;
    (void)extensions;
    return *reinterpret_cast<volatile const unsigned long long*>(static_cast<unsigned long long>(address));
}
#else
__attribute__((naked, used)) unsigned long long sk_fast_wait(unsigned long long address, unsigned long long expected, unsigned long long timeout_ticks, unsigned long long extensions)
{
    __asm__(
        "lock incq sk_fast_wait_calls(%rip)\n"
        "mov %rcx, %r10\n"
        "mov %rdx, %r11\n"
        "mov sk_fast_wait_cap(%rip), %rax\n"
        "cmp %rax, %r8\n"
        "cmova %rax, %r8\n"
        "test %r9, %r9\n"
        "jnz 1f\n"
        "mov %rax, %r8\n"
        "1:\n"
        "test %r8, %r8\n"
        "jnz 2f\n"
        "mov %rax, %r8\n"
        "2:\n"
        "rdtsc\n"
        "shl $32, %rdx\n"
        "or %rdx, %rax\n"
        "add %r8, %rax\n"
        "mov %rax, %r8\n"
        "3:\n"
        "mov (%r10), %rax\n"
        "cmp %r11, %rax\n"
        "jne 5f\n"
        "pause\n"
        "rdtsc\n"
        "shl $32, %rdx\n"
        "or %rdx, %rax\n"
        "cmp %r8, %rax\n"
        "jb 3b\n"
        "lock incq sk_fast_wait_timeouts(%rip)\n"
        "jmp 6f\n"
        "5:\n"
        "lock incq sk_fast_wait_changed(%rip)\n"
        "6:\n"
        "mov (%r10), %rax\n"
        "ret\n");
}
#endif

__attribute__((naked, used)) void sk_fast_wait_site(void)
{
    __asm__(
        "push %rax\n"
        "push %rcx\n"
        "push %r8\n"
        "push %r9\n"
        "push %r10\n"
        "push %r11\n"
        "pushfq\n"
        "mov %ecx, %r11d\n"
        "mov %rdi, %r10\n"
        "mov (%r10), %rdx\n"
        "mov %r10, %rcx\n"
        "mov %ebx, %r8d\n"
        "mov %r11d, %r9d\n"
        "sub $0x28, %rsp\n"
        "lea sk_fast_wait(%rip), %rax\n"
        "call *%rax\n"
        "add $0x28, %rsp\n"
        "popfq\n"
        "pop %r11\n"
        "pop %r10\n"
        "pop %r9\n"
        "pop %r8\n"
        "pop %rcx\n"
        "pop %rax\n"
        "mov (%rdi), %rdx\n"
        "jmp *sk_fast_wait_back(%rip)\n");
}

static const unsigned char k_monitor[SK_FAST_WAIT_EXPECT] = {0x0f, 0x01, 0xfa, 0x48, 0x8b, 0x17};
static const unsigned char k_mwait[SK_FAST_WAIT_EXPECT] = {0x0f, 0x01, 0xfb, 0x48, 0x8b, 0x17};

int sk_fast_wait_signature(const unsigned char* bytes, int mwait)
{
    const unsigned char* want = mwait ? k_mwait : k_monitor;
    for (int i = 0; i < SK_FAST_WAIT_EXPECT; ++i)
    {
        if (bytes[i] != want[i])
            return 0;
    }
    return 1;
}

int sk_fast_wait_blob(unsigned char* out, unsigned long long target)
{
    out[0] = 0x48;
    out[1] = 0xb8;
    for (int i = 0; i < 8; ++i)
        out[2 + i] = static_cast<unsigned char>(target >> (8 * i));
    out[10] = 0xff;
    out[11] = 0xe0;
    return 12;
}

#ifdef __cplusplus
}
#endif
