// Decompiled from MSN Messenger 5.0.0540 msmsgs.exe (dgstub)
// Original PDB path: e:\messenger\clientv5.0\client\dgstub\obj\i386\msmsgs.pdb
// Reference main @ 0x00401F60..0x00401FA2 (100% instruction-verified)

#include <windows.h>

int WINAPI WinMain(HINSTANCE /*hInstance*/,
                   HINSTANCE /*hPrevInstance*/,
                   LPSTR /*lpCmdLine*/,
                   int /*nCmdShow*/) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si)); // 0x44 bytes (17 dwords)
    ZeroMemory(&pi, sizeof(pi)); // 0x10 bytes (4 dwords)
    si.cb = sizeof(si);

    BOOL ok = CreateProcessA(
        "msnmsgr.exe",
        NULL,
        NULL,
        NULL,
        FALSE,
        0,
        NULL,
        NULL,
        &si,
        &pi);

    return ok ? 0 : 1; // matches `neg eax; sbb eax, eax; inc eax`
}
