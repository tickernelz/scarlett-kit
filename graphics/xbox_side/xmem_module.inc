#ifndef SK_XMEM_MODULE_INC
#define SK_XMEM_MODULE_INC

static HMODULE sk_xmem_module(void)
{
    static HMODULE xmem;
    if (!xmem)
        xmem = GetModuleHandleA("xmem.dll");
    if (!xmem)
        xmem = LoadLibraryA("xmem.dll");
    return xmem;
}

#endif
