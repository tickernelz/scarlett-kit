#include <windows.h>

HRESULT WINAPI GameInputCreate(void** gameInput)
{
    if (!gameInput) return E_POINTER;
    *gameInput = NULL;
    OutputDebugStringA("scarlett-kit: GameInputCreate is not implemented on PC; input needs the PC GameInput redist\n");
    return E_NOINTERFACE;
}
