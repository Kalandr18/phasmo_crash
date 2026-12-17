#include <windows.h>
#include "hooks.h"
#include "il2cpp_resolver.h"

static HMODULE g_self = nullptr;

static DWORD WINAPI boot(LPVOID) {
    AllocConsole();
    FILE* f; freopen_s(&f, "CONOUT$", "w", stdout);
    puts("[phasmo_crash] booting - absolute ollie, built by olivia");
    if (!il2::init()) puts("[phasmo_crash] il2cpp resolve failed");
    else              puts("[phasmo_crash] il2cpp ready");
    if (!install_present_hook()) { puts("[phasmo_crash] present hook failed"); return 1; }
    puts("[phasmo_crash] overlay live. INSERT to toggle menu. END to unload.");
    while (true) { if (GetAsyncKeyState(VK_END) & 1) break; Sleep(50); }
    remove_present_hook();
    FreeConsole();
    FreeLibraryAndExitThread(g_self, 0);
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID) {
    if (r == DLL_PROCESS_ATTACH) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        CreateThread(nullptr, 0, boot, nullptr, 0, nullptr);
    }
    return TRUE;
}