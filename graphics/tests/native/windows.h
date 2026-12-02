#ifndef SK_NATIVE_WINDOWS_SHIM_H
#define SK_NATIVE_WINDOWS_SHIM_H
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef void* PVOID;
typedef void* LPVOID;
typedef long LONG;
typedef unsigned long ULONG_PTR;

static LPVOID GetProcessHeap(void)
{
    return nullptr;
}

static LPVOID HeapAlloc(LPVOID heap, unsigned long flags, size_t bytes)
{
    (void)heap;
    (void)flags;
    return malloc(bytes);
}

static PVOID InterlockedCompareExchangePointer(PVOID volatile* dest, PVOID exchange, PVOID comperand)
{
    PVOID old;
    __atomic_load(dest, &old, __ATOMIC_SEQ_CST);
    if (old == comperand)
        __atomic_store(dest, &exchange, __ATOMIC_SEQ_CST);
    return old;
}

static PVOID InterlockedExchangePointer(PVOID volatile* dest, PVOID exchange)
{
    PVOID old;
    __atomic_load(dest, &old, __ATOMIC_SEQ_CST);
    __atomic_store(dest, &exchange, __ATOMIC_SEQ_CST);
    return old;
}

#endif
