// Modernized Win32 shell for MSN Messenger 5.0 (5.0.0540) decompilation
// Mirrors the RTTI-verified CMessengerModule / CMSBLWindow entry structure,
// with built-in Escargot / custom dispatch server registry override support.

#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>

#include <string>

#include "msn_com.h"
#include "msnp8.h"

namespace {

constexpr const char *kMainWndClass = "MSBLWindowClass";
constexpr int kIdcStatusBar = 1001;
constexpr int kIdcBuddyList = 1002;

struct CMessengerModule {
    HINSTANCE hInstance = NULL;
    msn::msnp8::Endpoint dispatchEndpoint{};
    msn::com::MISTATUS localStatus = msn::com::MISTATUS_OFFLINE;
};

CMessengerModule g_module;

void LoadDispatchEndpoint(msn::msnp8::Endpoint &ep) {
    ep.host = msn::msnp8::kEscargotHost;
    ep.port = msn::msnp8::kDefaultPort;

    HKEY hKey = NULL;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, msn::msnp8::kRegKeyMsn, 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        char buf[256] = {0};
        DWORD cb = sizeof(buf);
        DWORD type = 0;
        if (RegQueryValueExA(hKey, msn::msnp8::kRegValServer, NULL, &type,
                             reinterpret_cast<LPBYTE>(buf), &cb) == ERROR_SUCCESS &&
            type == REG_SZ && buf[0] != '\0') {
            msn::msnp8::parse_endpoint(buf, ep);
        }
        RegCloseKey(hKey);
    }
}

LRESULT CALLBACK CMSBLWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HWND hList = CreateWindowExA(
                WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_NOCOLUMNHEADER,
                0, 0, 100, 100, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcBuddyList)),
                g_module.hInstance, NULL);
            if (hList) {
                LVCOLUMNA col{};
                col.mask = LVCF_WIDTH;
                col.cx = 260;
                ListView_InsertColumn(hList, 0, &col);
            }
            HWND hStatus = CreateWindowExA(
                0, STATUSCLASSNAMEA, "",
                WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcStatusBar)),
                g_module.hInstance, NULL);
            if (hStatus) {
                std::string text = "Not Signed In (" + g_module.dispatchEndpoint.host + ":" +
                                   std::to_string(g_module.dispatchEndpoint.port) + ")";
                SendMessageA(hStatus, SB_SETTEXTA, 0, reinterpret_cast<LPARAM>(text.c_str()));
            }
            return 0;
        }
        case WM_SIZE: {
            HWND hStatus = GetDlgItem(hwnd, kIdcStatusBar);
            HWND hList   = GetDlgItem(hwnd, kIdcBuddyList);
            int statusH = 0;
            if (hStatus) {
                SendMessageA(hStatus, WM_SIZE, 0, 0);
                RECT sr{};
                GetWindowRect(hStatus, &sr);
                statusH = sr.bottom - sr.top;
            }
            if (hList) {
                RECT cr{};
                GetClientRect(hwnd, &cr);
                MoveWindow(hList, 0, 0, cr.right, (cr.bottom > statusH) ? (cr.bottom - statusH) : 0, TRUE);
            }
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance,
                   HINSTANCE /*hPrevInstance*/,
                   LPSTR /*lpCmdLine*/,
                   int nCmdShow) {
    g_module.hInstance = hInstance;
    LoadDispatchEndpoint(g_module.dispatchEndpoint);

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&icc);

    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);

    WNDCLASSEXA wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = CMSBLWindowProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kMainWndClass;
    RegisterClassExA(&wc);

    HWND hwnd = CreateWindowExA(
        0,
        kMainWndClass,
        "MSN Messenger 5.0 (Decomp)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 300, 520,
        NULL, NULL, hInstance, NULL);

    if (hwnd) {
        ShowWindow(hwnd, nCmdShow);
        UpdateWindow(hwnd);

        MSG msg{};
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    WSACleanup();
    return 0;
}
