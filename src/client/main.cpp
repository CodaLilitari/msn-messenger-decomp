// Modernized Win32 client for MSN Messenger 5.0 (5.0.0540) decompilation
// Mirrors RTTI-verified CMessengerModule, CMSBLWindow, CBLObject, and CIMesg,
// with built-in Escargot / custom MSNP8 dispatch server support.

#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>

#include <string>

#include "msn_com.h"
#include "msnp8.h"
#include "../core/bl_object.h"
#include "../net/mns_session.h"

namespace {

constexpr const char *kMainWndClass = "MSBLWindowClass";
constexpr const char *kImWndClass   = "IMWindowClass";

constexpr int kIdcStatusBar = 1001;
constexpr int kIdcBuddyList = 1002;
constexpr int kIdcImHistory = 2001;
constexpr int kIdcImInput   = 2002;
constexpr int kIdcImSend    = 2003;

constexpr UINT kIdmFileSignIn    = 40001;
constexpr UINT kIdmFileSignOut   = 40002;
constexpr UINT kIdmFileExit      = 40003;
constexpr UINT kIdmStatusOnline  = 40101;
constexpr UINT kIdmStatusBusy    = 40102;
constexpr UINT kIdmStatusAway    = 40103;
constexpr UINT kIdmStatusHidden  = 40104;

struct CMessengerModule {
    HINSTANCE hInstance = NULL;
    msn::msnp8::Endpoint dispatchEndpoint{};
    msn::com::MISTATUS localStatus = msn::com::MISTATUS_OFFLINE;
    msn::core::CBLObject bl;
    msn::net::CMNSNet mnsNet;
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

void UpdateStatusBar(HWND hwnd) {
    HWND hStatus = GetDlgItem(hwnd, kIdcStatusBar);
    if (!hStatus) return;
    std::string st = (g_module.localStatus == msn::com::MISTATUS_OFFLINE)
        ? "Not Signed In"
        : std::string("Status: ") + msn::com::mistatus_to_msnp8_code(g_module.localStatus);
    std::string text = st + " | " + g_module.dispatchEndpoint.host + ":" +
                       std::to_string(g_module.dispatchEndpoint.port);
    SendMessageA(hStatus, SB_SETTEXTA, 0, reinterpret_cast<LPARAM>(text.c_str()));
}

void RefreshBuddyListView(HWND hwnd) {
    HWND hList = GetDlgItem(hwnd, kIdcBuddyList);
    if (!hList) return;
    ListView_DeleteAllItems(hList);
    int idx = 0;
    auto insertRow = [&](const std::string &label) {
        LVITEMA item{};
        item.mask = LVIF_TEXT;
        item.iItem = idx++;
        item.pszText = const_cast<LPSTR>(label.c_str());
        ListView_InsertItem(hList, &item);
    };
    insertRow("-- Online --");
    for (const auto &b : g_module.bl.forward_list_online()) {
        insertRow("  [" + b.status + "] " + b.friendlyName + " <" + b.passport + ">");
    }
    insertRow("-- Offline --");
    for (const auto &b : g_module.bl.forward_list_offline()) {
        insertRow("  [FLN] " + b.friendlyName + " <" + b.passport + ">");
    }
}

LRESULT CALLBACK CIMesgWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
                            8, 8, 360, 200, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcImHistory)),
                            g_module.hInstance, NULL);
            CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL,
                            8, 216, 285, 52, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcImInput)),
                            g_module.hInstance, NULL);
            CreateWindowExA(0, "BUTTON", "&Send",
                            WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                            300, 216, 68, 52, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcImSend)),
                            g_module.hInstance, NULL);
            return 0;
        case WM_COMMAND:
            if (LOWORD(wParam) == kIdcImSend) {
                char buf[512] = {0};
                GetDlgItemTextA(hwnd, kIdcImInput, buf, sizeof(buf));
                if (buf[0] != '\0') {
                    HWND hHist = GetDlgItem(hwnd, kIdcImHistory);
                    int len = GetWindowTextLengthA(hHist);
                    SendMessageA(hHist, EM_SETSEL, len, len);
                    std::string line = std::string("You say:\r\n  ") + buf + "\r\n";
                    SendMessageA(hHist, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(line.c_str()));
                    SetDlgItemTextA(hwnd, kIdcImInput, "");
                }
                return 0;
            }
            break;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

void OpenConversationWindow(const std::string &title) {
    HWND hIm = CreateWindowExA(
        0, kImWndClass, (title + " - Conversation").c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 396, 316,
        NULL, NULL, g_module.hInstance, NULL);
    if (hIm) {
        ShowWindow(hIm, SW_SHOW);
        UpdateWindow(hIm);
    }
}

HMENU BuildMainMenu() {
    HMENU hRoot = CreateMenu();
    HMENU hFile = CreatePopupMenu();
    AppendMenuA(hFile, MF_STRING, kIdmFileSignIn, "S&ign In...");
    AppendMenuA(hFile, MF_STRING, kIdmFileSignOut, "Sign &Out");
    AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hFile, MF_STRING, kIdmFileExit, "E&xit");

    HMENU hStatus = CreatePopupMenu();
    AppendMenuA(hStatus, MF_STRING, kIdmStatusOnline, "&Online");
    AppendMenuA(hStatus, MF_STRING, kIdmStatusBusy,   "&Busy");
    AppendMenuA(hStatus, MF_STRING, kIdmStatusAway,   "&Away");
    AppendMenuA(hStatus, MF_STRING, kIdmStatusHidden, "Appear &Offline");

    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile), "&File");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hStatus), "&Status");
    return hRoot;
}

LRESULT CALLBACK CMSBLWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HWND hList = CreateWindowExA(
                WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL,
                0, 0, 100, 100, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcBuddyList)),
                g_module.hInstance, NULL);
            if (hList) {
                LVCOLUMNA col{};
                col.mask = LVCF_WIDTH;
                col.cx = 260;
                ListView_InsertColumn(hList, 0, &col);
            }
            CreateWindowExA(0, STATUSCLASSNAMEA, "",
                            WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcStatusBar)),
                            g_module.hInstance, NULL);
            UpdateStatusBar(hwnd);
            RefreshBuddyListView(hwnd);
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
        case WM_NOTIFY: {
            auto *hdr = reinterpret_cast<NMHDR *>(lParam);
            if (hdr && hdr->idFrom == kIdcBuddyList && hdr->code == NM_DBLCLK) {
                OpenConversationWindow("MSN Contact");
                return 0;
            }
            break;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case kIdmFileExit:
                    DestroyWindow(hwnd);
                    return 0;
                case kIdmFileSignOut:
                    g_module.mnsNet.sign_out();
                    g_module.localStatus = msn::com::MISTATUS_OFFLINE;
                    UpdateStatusBar(hwnd);
                    return 0;
                case kIdmStatusOnline:
                    g_module.localStatus = msn::com::MISTATUS_ONLINE;
                    UpdateStatusBar(hwnd);
                    return 0;
                case kIdmStatusBusy:
                    g_module.localStatus = msn::com::MISTATUS_BUSY;
                    UpdateStatusBar(hwnd);
                    return 0;
                case kIdmStatusAway:
                    g_module.localStatus = msn::com::MISTATUS_AWAY;
                    UpdateStatusBar(hwnd);
                    return 0;
                case kIdmStatusHidden:
                    g_module.localStatus = msn::com::MISTATUS_INVISIBLE;
                    UpdateStatusBar(hwnd);
                    return 0;
                default:
                    break;
            }
            break;
        case WM_DESTROY:
            g_module.mnsNet.sign_out();
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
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

    WNDCLASSEXA wcIm = wc;
    wcIm.lpfnWndProc   = CIMesgWndProc;
    wcIm.lpszClassName = kImWndClass;
    RegisterClassExA(&wcIm);

    HWND hwnd = CreateWindowExA(
        0,
        kMainWndClass,
        "MSN Messenger 5.0 (Decomp)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 300, 520,
        NULL, BuildMainMenu(), hInstance, NULL);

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
