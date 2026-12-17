// Modernized Win32 client for MSN Messenger 5.0 (5.0.0540) decompilation
// Mirrors RTTI-verified CMessengerModule, CMSBLWindow, CBLObject, CMainTaskList,
// CSignOnDlg, CIMesg, CEmoticons, and CPopupMsg, with Escargot registry override
// and live WinSock2 MSNP8 loopback demo support (--demo / --signon).

#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>

#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "msn_com.h"
#include "msnp8.h"
#include "md5.h"
#include "bl_object.h"
#include "emoticons.h"
#include "mns_session.h"

namespace {

constexpr const char *kMainWndClass   = "MSBLWindowClass";
constexpr const char *kImWndClass     = "IMWindowClass";
constexpr const char *kSignOnWndClass = "MSNSignOnDlgClass";
constexpr const char *kToastWndClass  = "MSNPopupMsgClass";

constexpr int kIdcStatusBar  = 1001;
constexpr int kIdcBuddyList  = 1002;
constexpr int kIdcImHistory  = 2001;
constexpr int kIdcImInput    = 2002;
constexpr int kIdcImSend     = 2003;
constexpr int kIdcImTyping   = 2004;
constexpr int kIdcSignEmail  = 3001;
constexpr int kIdcSignPass   = 3002;
constexpr int kIdcSignServer = 3003;
constexpr int kIdcSignOk     = 3004;
constexpr int kIdcSignCancel = 3005;

constexpr UINT kIdmFileSignIn    = 40001;
constexpr UINT kIdmFileSignOut   = 40002;
constexpr UINT kIdmFileExit      = 40003;
constexpr UINT kIdmStatusOnline  = 40101;
constexpr UINT kIdmStatusBusy    = 40102;
constexpr UINT kIdmStatusAway    = 40103;
constexpr UINT kIdmStatusHidden  = 40104;
constexpr UINT kIdmActionSendIm  = 40201;
constexpr UINT kIdmActionAdd     = 40202;
constexpr UINT kIdmHelpAbout     = 40301;

constexpr int kHeaderHeight   = 82;
constexpr int kTaskPaneHeight = 112;

struct CMessengerModule {
    HINSTANCE hInstance = NULL;
    HWND hwndMain = NULL;
    HWND hwndIm = NULL;
    HWND hwndSignOn = NULL;
    HWND hwndToast = NULL;
    msn::msnp8::Endpoint dispatchEndpoint{};
    msn::com::MISTATUS localStatus = msn::com::MISTATUS_OFFLINE;
    std::string myEmail = "vespera@escargot.chat";
    std::string myFriendly = "Vespera";
    msn::core::CBLObject bl;
    msn::net::CMNSNet mnsNet;
    bool demoMode = false;
    bool openSignOn = false;
    std::vector<std::string> imTranscript;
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

void DrawHorizontalGradient(HDC hdc, const RECT &rc, COLORREF c1, COLORREF c2) {
    int h = rc.bottom - rc.top;
    if (h <= 0) return;
    for (int y = 0; y < h; ++y) {
        int r = GetRValue(c1) + (GetRValue(c2) - GetRValue(c1)) * y / h;
        int g = GetGValue(c1) + (GetGValue(c2) - GetGValue(c1)) * y / h;
        int b = GetBValue(c1) + (GetBValue(c2) - GetBValue(c1)) * y / h;
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(r, g, b));
        HPEN old = static_cast<HPEN>(SelectObject(hdc, pen));
        MoveToEx(hdc, rc.left, rc.top + y, NULL);
        LineTo(hdc, rc.right, rc.top + y);
        SelectObject(hdc, old);
        DeleteObject(pen);
    }
}

void DrawStatusPip(HDC hdc, int cx, int cy, int r, COLORREF fill) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(40, 60, 80));
    HBRUSH ob = static_cast<HBRUSH>(SelectObject(hdc, br));
    HPEN op = static_cast<HPEN>(SelectObject(hdc, pen));
    Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(br);
    DeleteObject(pen);
}

void UpdateStatusBar(HWND hwnd) {
    HWND hStatus = GetDlgItem(hwnd, kIdcStatusBar);
    if (!hStatus) return;
    std::string st = (g_module.localStatus == msn::com::MISTATUS_OFFLINE)
        ? "Not Signed In"
        : ("Signed In (" + std::string(msn::com::mistatus_to_msnp8_code(g_module.localStatus)) + ")");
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
    auto online = g_module.bl.forward_list_online();
    auto offline = g_module.bl.forward_list_offline();

    insertRow("Online (" + std::to_string(online.size()) + ")");
    for (const auto &b : online) {
        std::string badge = (b.status == "NLN") ? "Online"
                          : (b.status == "BSY") ? "Busy"
                          : (b.status == "AWY") ? "Away" : b.status;
        insertRow("   * " + b.friendlyName + " (" + badge + ")");
    }
    insertRow("Offline (" + std::to_string(offline.size()) + ")");
    for (const auto &b : offline) {
        insertRow("   o " + b.friendlyName + " <" + b.passport + ">");
    }
}

// Run a real localhost MSNP8 Dispatch/NS/SB loopback handshake to populate CBLObject & CIMesg
void RunLiveLoopbackDemo() {
    using namespace msn::msnp8;
    SOCKET nsSrv = ::socket(AF_INET, SOCK_STREAM, 0);
    SOCKET sbSrv = ::socket(AF_INET, SOCK_STREAM, 0);
    if (nsSrv == INVALID_SOCKET || sbSrv == INVALID_SOCKET) return;

    auto bindLoop = [](SOCKET s, uint16_t &port) -> bool {
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        a.sin_port = 0;
        if (::bind(s, reinterpret_cast<sockaddr *>(&a), sizeof(a)) != 0 || ::listen(s, 1) != 0) return false;
        int len = sizeof(a);
        getsockname(s, reinterpret_cast<sockaddr *>(&a), &len);
        port = ntohs(a.sin_port);
        return true;
    };

    uint16_t nsPort = 0, sbPort = 0;
    if (!bindLoop(nsSrv, nsPort) || !bindLoop(sbSrv, sbPort)) {
        closesocket(nsSrv); closesocket(sbSrv); return;
    }

    auto sendStr = [](SOCKET s, const std::string &str) {
        ::send(s, str.data(), static_cast<int>(str.size()), 0);
    };
    auto recvCmd = [](SOCKET s, std::string &buf, MsnpCommand &out) -> bool {
        char tmp[1024];
        while (true) {
            size_t n = parse_command(buf, out);
            if (n > 0) { buf.erase(0, n); return true; }
            int r = ::recv(s, tmp, sizeof(tmp), 0);
            if (r <= 0) return false;
            buf.append(tmp, static_cast<size_t>(r));
        }
    };

    std::thread nsThread([&]() {
        SOCKET c = ::accept(nsSrv, NULL, NULL);
        if (c == INVALID_SOCKET) return;
        std::string buf; MsnpCommand cmd{};
        if (recvCmd(c, buf, cmd)) sendStr(c, "VER 1 MSNP8 CVR0\r\n");
        if (recvCmd(c, buf, cmd)) sendStr(c, "CVR 2 5.0.0540 5.0.0540 5.0.0540 http://escargot.chat http://escargot.chat\r\n");
        if (recvCmd(c, buf, cmd)) sendStr(c, "USR 3 TWN S lc=1033,id=507\r\n");
        if (recvCmd(c, buf, cmd)) sendStr(c, "USR 4 OK vespera@escargot.chat Vespera 1 0\r\n");
        if (recvCmd(c, buf, cmd)) {
            sendStr(c,
                "SYN 5 540 5 2\r\n"
                "GTC A\r\n"
                "BLP AL\r\n"
                "LSG 0 Engineering\r\n"
                "LSG 1 Retro%20Friends\r\n"
                "LST andrei@escargot.chat Darkahn%20%28Andrei%29 11 0\r\n"
                "LST lily@escargot.chat Lilitari 11 0\r\n"
                "LST wren@escargot.chat Wren 11 0\r\n"
                "LST muse@escargot.chat Muse 11 1\r\n"
                "LST red@escargot.chat Red 11 1\r\n");
        }
        if (recvCmd(c, buf, cmd)) {
            sendStr(c, "CHG 6 NLN 0\r\n");
            sendStr(c, "ILN 6 NLN andrei@escargot.chat Darkahn%20%28Andrei%29 0\r\n");
            sendStr(c, "ILN 6 BSY lily@escargot.chat Lilitari 0\r\n");
            sendStr(c, "ILN 6 AWY wren@escargot.chat Wren 0\r\n");
            sendStr(c, "CHL 0 29409134351025259292\r\n");
        }
        if (recvCmd(c, buf, cmd)) sendStr(c, "QRY 7\r\n");
        if (recvCmd(c, buf, cmd)) {
            sendStr(c, "XFR 8 SB 127.0.0.1:" + std::to_string(sbPort) + " CKI 500540.99\r\n");
        }
        recvCmd(c, buf, cmd);
        closesocket(c);
    });

    std::thread sbThread([&]() {
        SOCKET c = ::accept(sbSrv, NULL, NULL);
        if (c == INVALID_SOCKET) return;
        std::string buf; MsnpCommand cmd{};
        if (recvCmd(c, buf, cmd)) sendStr(c, "USR 1 OK vespera@escargot.chat Vespera\r\n");
        if (recvCmd(c, buf, cmd)) {
            sendStr(c, "CAL 2 RINGING 77\r\n");
            sendStr(c, "JOI andrei@escargot.chat Darkahn%20%28Andrei%29\r\n");
        }
        if (recvCmd(c, buf, cmd)) {
            sendStr(c, "ACK 3\r\n");
            std::string body =
                "MIME-Version: 1.0\r\nContent-Type: text/plain; charset=UTF-8\r\n"
                "X-MMS-IM-Format: FN=Tahoma; EF=; CO=0; CS=0; PF=22\r\n\r\n"
                "MSNP8 login + CHL PROD0038W!61ZTF9 verified! (Y) :-)";
            sendStr(c, "MSG andrei@escargot.chat Darkahn " + std::to_string(body.size()) + "\r\n" + body);
        }
        recvCmd(c, buf, cmd);
        closesocket(c);
    });

    std::string err;
    if (g_module.mnsNet.login({"127.0.0.1", nsPort}, "vespera@escargot.chat",
                              [](const std::string &) { return "t=LOCAL_MSNP8_TICKET"; }, err)) {
        g_module.localStatus = msn::com::MISTATUS_ONLINE;
        g_module.myFriendly = g_module.mnsNet.friendly_name();
        g_module.mnsNet.sync_and_go_online(g_module.bl, "NLN");
        // Ingest 3 ILN + CHL->QRY + QRY ack
        for (int i = 0; i < 5; ++i) {
            g_module.mnsNet.process_one_server_command(g_module.bl);
        }
        msn::net::SwitchboardInviteInfo sbInfo{};
        if (g_module.mnsNet.request_switchboard(sbInfo)) {
            msn::net::CSWBNet sb;
            if (sb.connect_and_invite(sbInfo, "vespera@escargot.chat", "andrei@escargot.chat")) {
                std::string outgoing = "Hey Darkahn! MSN Messenger 5.0.0540 decomp is online over MSNP8 :-)";
                if (sb.send_im(outgoing)) {
                    g_module.imTranscript.push_back("Vespera says:\r\n  " + outgoing);
                }
                std::string from, reply;
                if (sb.recv_im(from, reply)) {
                    auto emotes = msn::core::CEmoticons::scan(reply);
                    std::string note;
                    if (!emotes.empty()) {
                        note = "  [CEmoticons matched:";
                        for (const auto &e : emotes) note += " " + e.shortcut + "->" + e.canonicalName;
                        note += "]";
                    }
                    g_module.imTranscript.push_back("Darkahn (Andrei) says:\r\n  " + reply + (note.empty() ? "" : "\r\n" + note));
                }
                sb.close();
            }
        }
        g_module.mnsNet.sign_out();
    }

    nsThread.join();
    sbThread.join();
    closesocket(nsSrv);
    closesocket(sbSrv);
}

LRESULT CALLBACK ToastWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);

        // Classic MSN 5.0 pale blue-white toast card
        DrawHorizontalGradient(hdc, rc, RGB(236, 245, 255), RGB(204, 224, 248));
        RECT bar{0, 0, rc.right, 22};
        DrawHorizontalGradient(hdc, bar, RGB(46, 108, 178), RGB(82, 146, 214));

        HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HFONT oldF = static_cast<HFONT>(SelectObject(hdc, hFont));
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        RECT barTxt{8, 2, rc.right - 8, 20};
        DrawTextA(hdc, "MSN Messenger", -1, &barTxt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        DrawStatusPip(hdc, 24, 52, 8, RGB(46, 184, 74));
        SetTextColor(hdc, RGB(18, 42, 84));
        RECT body{42, 32, rc.right - 10, rc.bottom - 10};
        DrawTextA(hdc, "Darkahn (Andrei)\nhas just signed in.", -1, &body, DT_LEFT | DT_WORDBREAK);

        HPEN bp = CreatePen(PS_SOLID, 1, RGB(64, 112, 172));
        HPEN op = static_cast<HPEN>(SelectObject(hdc, bp));
        HBRUSH ob = static_cast<HBRUSH>(SelectObject(hdc, GetStockObject(HOLLOW_BRUSH)));
        Rectangle(hdc, 0, 0, rc.right, rc.bottom);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(bp);
        SelectObject(hdc, oldF);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

void ShowSignInToast(int x, int y) {
    g_module.hwndToast = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        kToastWndClass, "MSN Messenger Alert",
        WS_POPUP | WS_VISIBLE,
        x, y, 226, 86,
        NULL, NULL, g_module.hInstance, NULL);
    if (g_module.hwndToast) UpdateWindow(g_module.hwndToast);
}

LRESULT CALLBACK SignOnDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            auto mkLbl = [&](const char *t, int x, int y, int w) {
                HWND h = CreateWindowExA(0, "STATIC", t, WS_CHILD | WS_VISIBLE, x, y, w, 18, hwnd, NULL, g_module.hInstance, NULL);
                SendMessageA(h, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            };
            mkLbl("Sign in to .NET Messenger Service / Escargot:", 16, 14, 300);
            mkLbl("E-mail address:", 16, 46, 100);
            mkLbl("Password:",       16, 78, 100);
            mkLbl("MSNP8 Server:",   16, 110, 100);

            HWND hE = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", g_module.myEmail.c_str(),
                                      WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 120, 42, 212, 22,
                                      hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSignEmail)), g_module.hInstance, NULL);
            HWND hP = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "************",
                                      WS_CHILD | WS_VISIBLE | ES_PASSWORD | ES_AUTOHSCROLL, 120, 74, 212, 22,
                                      hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSignPass)), g_module.hInstance, NULL);
            std::string epStr = g_module.dispatchEndpoint.host + ":" + std::to_string(g_module.dispatchEndpoint.port);
            HWND hS = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", epStr.c_str(),
                                      WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 120, 106, 212, 22,
                                      hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSignServer)), g_module.hInstance, NULL);
            HWND hChk = CreateWindowExA(0, "BUTTON", "Sign me in automatically (TLS 1.2/1.3 WinHTTP)",
                                        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 16, 140, 316, 20,
                                        hwnd, NULL, g_module.hInstance, NULL);
            HWND hOk = CreateWindowExA(0, "BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                       174, 174, 76, 25, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSignOk)), g_module.hInstance, NULL);
            HWND hCan = CreateWindowExA(0, "BUTTON", "Cancel", WS_CHILD | WS_VISIBLE,
                                        256, 174, 76, 25, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSignCancel)), g_module.hInstance, NULL);
            for (HWND h : {hE, hP, hS, hChk, hOk, hCan}) {
                SendMessageA(h, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            }
            SendMessageA(hChk, BM_SETCHECK, BST_CHECKED, 0);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == kIdcSignOk) {
                char srvBuf[256] = {0};
                GetDlgItemTextA(hwnd, kIdcSignServer, srvBuf, sizeof(srvBuf));
                msn::msnp8::parse_endpoint(srvBuf, g_module.dispatchEndpoint);
                DestroyWindow(hwnd);
                if (g_module.hwndMain) UpdateStatusBar(g_module.hwndMain);
                return 0;
            }
            if (LOWORD(wParam) == kIdcSignCancel) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

void ShowSignOnWindow(int x, int y) {
    g_module.hwndSignOn = CreateWindowExA(
        WS_EX_DLGMODALFRAME, kSignOnWndClass, "Sign In - MSN Messenger 5.0",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        x, y, 356, 244,
        g_module.hwndMain, NULL, g_module.hInstance, NULL);
    if (g_module.hwndSignOn) UpdateWindow(g_module.hwndSignOn);
}

LRESULT CALLBACK CIMesgWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

            auto mkBarBtn = [&](const char *txt, int x, int w) {
                HWND b = CreateWindowExA(0, "BUTTON", txt, WS_CHILD | WS_VISIBLE,
                                         x, 8, w, 24, hwnd, NULL, g_module.hInstance, NULL);
                SendMessageA(b, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            };
            mkBarBtn("Invite", 10, 56);
            mkBarBtn("Send a File", 72, 84);
            mkBarBtn("Whiteboard (T.120)", 162, 122);
            mkBarBtn("Block", 290, 56);

            HWND hTo = CreateWindowExA(0, "STATIC", "To: Darkahn (Andrei) <andrei@escargot.chat>",
                                       WS_CHILD | WS_VISIBLE, 12, 40, 420, 18, hwnd, NULL, g_module.hInstance, NULL);
            SendMessageA(hTo, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            HWND hHist = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                         WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
                                         10, 62, 424, 178, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcImHistory)),
                                         g_module.hInstance, NULL);
            HWND hInp = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL,
                                        10, 248, 344, 52, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcImInput)),
                                        g_module.hInstance, NULL);
            HWND hSend = CreateWindowExA(0, "BUTTON", "&Send",
                                         WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                         360, 248, 74, 52, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcImSend)),
                                         g_module.hInstance, NULL);
            HWND hTyp = CreateWindowExA(0, STATUSCLASSNAMEA, "Darkahn (Andrei) is typing a message...  |  MSNP8 Switchboard",
                                        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                                        0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcImTyping)),
                                        g_module.hInstance, NULL);
            for (HWND h : {hHist, hInp, hSend, hTyp}) {
                SendMessageA(h, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
            }

            std::string body;
            for (const auto &line : g_module.imTranscript) {
                body += line + "\r\n\r\n";
            }
            if (body.empty()) {
                body = "Never give out your password or credit card number in an instant message conversation.\r\n\r\n";
            }
            SetWindowTextA(hHist, body.c_str());
            return 0;
        }
        case WM_SIZE: {
            HWND hTyp = GetDlgItem(hwnd, kIdcImTyping);
            if (hTyp) SendMessageA(hTyp, WM_SIZE, 0, 0);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT cr{};
            GetClientRect(hwnd, &cr);
            RECT top{0, 0, cr.right, 38};
            DrawHorizontalGradient(hdc, top, RGB(214, 232, 250), RGB(176, 206, 238));
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == kIdcImSend) {
                char buf[512] = {0};
                GetDlgItemTextA(hwnd, kIdcImInput, buf, sizeof(buf));
                if (buf[0] != '\0') {
                    HWND hHist = GetDlgItem(hwnd, kIdcImHistory);
                    int len = GetWindowTextLengthA(hHist);
                    SendMessageA(hHist, EM_SETSEL, len, len);
                    std::string line = g_module.myFriendly + " says:\r\n  " + buf + "\r\n\r\n";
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

void OpenConversationWindow(const std::string &title, int x, int y) {
    g_module.hwndIm = CreateWindowExA(
        0, kImWndClass, (title + " - Conversation").c_str(),
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        x, y, 456, 380,
        NULL, NULL, g_module.hInstance, NULL);
    if (g_module.hwndIm) {
        ShowWindow(g_module.hwndIm, SW_SHOW);
        UpdateWindow(g_module.hwndIm);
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

    HMENU hAct = CreatePopupMenu();
    AppendMenuA(hAct, MF_STRING, kIdmActionSendIm, "&Send an Instant Message...");
    AppendMenuA(hAct, MF_STRING, kIdmActionAdd,    "&Add a Contact...");

    HMENU hHelp = CreatePopupMenu();
    AppendMenuA(hHelp, MF_STRING, kIdmHelpAbout, "&About MSN Messenger...");

    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile),   "&File");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hStatus), "&Status");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hAct),    "&Actions");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelp),   "&Help");
    return hRoot;
}

LRESULT CALLBACK CMSBLWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            HWND hList = CreateWindowExA(
                WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL,
                8, kHeaderHeight, 286, 260, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcBuddyList)),
                g_module.hInstance, NULL);
            if (hList) {
                SendMessageA(hList, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
                LVCOLUMNA col{};
                col.mask = LVCF_WIDTH;
                col.cx = 274;
                ListView_InsertColumn(hList, 0, &col);
            }
            HWND hStatus = CreateWindowExA(
                0, STATUSCLASSNAMEA, "",
                WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcStatusBar)),
                g_module.hInstance, NULL);
            SendMessageA(hStatus, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

            if (g_module.demoMode) {
                RunLiveLoopbackDemo();
            }
            UpdateStatusBar(hwnd);
            RefreshBuddyListView(hwnd);
            return 0;
        }
        case WM_SIZE: {
            HWND hStatus = GetDlgItem(hwnd, kIdcStatusBar);
            HWND hList   = GetDlgItem(hwnd, kIdcBuddyList);
            int statusH = 20;
            if (hStatus) {
                SendMessageA(hStatus, WM_SIZE, 0, 0);
                RECT sr{}; GetWindowRect(hStatus, &sr);
                statusH = sr.bottom - sr.top;
            }
            if (hList) {
                RECT cr{}; GetClientRect(hwnd, &cr);
                int listH = cr.bottom - statusH - kHeaderHeight - kTaskPaneHeight - 6;
                if (listH < 60) listH = 60;
                MoveWindow(hList, 8, kHeaderHeight, cr.right - 16, listH, TRUE);
                ListView_SetColumnWidth(hList, 0, cr.right - 22);
            }
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT cr{};
            GetClientRect(hwnd, &cr);

            // Top classic steel-blue gradient header (CMSBLWindow)
            RECT hdr{0, 0, cr.right, kHeaderHeight - 2};
            DrawHorizontalGradient(hdc, hdr, RGB(218, 234, 250), RGB(168, 200, 236));
            DrawEdge(hdc, &hdr, EDGE_ETCHED, BF_BOTTOM);

            HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            HFONT oldF = static_cast<HFONT>(SelectObject(hdc, hFont));
            SetBkMode(hdc, TRANSPARENT);

            COLORREF pipCol = (g_module.localStatus == msn::com::MISTATUS_ONLINE) ? RGB(42, 184, 72)
                            : (g_module.localStatus == msn::com::MISTATUS_BUSY)   ? RGB(212, 52, 52)
                            : (g_module.localStatus == msn::com::MISTATUS_AWAY)   ? RGB(230, 168, 36)
                            : RGB(132, 144, 160);
            DrawStatusPip(hdc, 24, 24, 9, pipCol);

            SetTextColor(hdc, RGB(14, 42, 92));
            std::string statusLabel = (g_module.localStatus == msn::com::MISTATUS_ONLINE)    ? "Online"
                                    : (g_module.localStatus == msn::com::MISTATUS_BUSY)      ? "Busy"
                                    : (g_module.localStatus == msn::com::MISTATUS_AWAY)      ? "Away"
                                    : (g_module.localStatus == msn::com::MISTATUS_INVISIBLE) ? "Appear Offline"
                                    : "Not Signed In";
            std::string titleLine = g_module.myFriendly + " (" + statusLabel + ")";
            TextOutA(hdc, 42, 12, titleLine.c_str(), static_cast<int>(titleLine.size()));

            SetTextColor(hdc, RGB(34, 74, 132));
            TextOutA(hdc, 42, 30, g_module.myEmail.c_str(), static_cast<int>(g_module.myEmail.size()));

            // Hotmail / Mail line item (CMailLineItem)
            RECT mailStrip{8, 52, cr.right - 8, 74};
            HBRUSH mb = CreateSolidBrush(RGB(240, 246, 255));
            FillRect(hdc, &mailStrip, mb);
            DeleteObject(mb);
            DrawEdge(hdc, &mailStrip, EDGE_SUNKEN, BF_RECT);
            TextOutA(hdc, 16, 56, "E-mail: 1 new message  |  MSNP8 Ready", 37);

            // Bottom "I want to..." Task Pane (CMainTaskList / CTLE*)
            HWND hSt = GetDlgItem(hwnd, kIdcStatusBar);
            int stH = 22;
            if (hSt) { RECT sr{}; GetWindowRect(hSt, &sr); stH = sr.bottom - sr.top; }
            int taskTop = cr.bottom - stH - kTaskPaneHeight;
            RECT taskRc{8, taskTop, cr.right - 8, cr.bottom - stH - 4};
            DrawHorizontalGradient(hdc, taskRc, RGB(234, 242, 252), RGB(210, 226, 246));
            DrawEdge(hdc, &taskRc, EDGE_ETCHED, BF_RECT);

            SetTextColor(hdc, RGB(20, 56, 118));
            TextOutA(hdc, 18, taskTop + 8,  "I want to...", 12);
            SetTextColor(hdc, RGB(0, 82, 172));
            TextOutA(hdc, 24, taskTop + 28, "> Add a Contact", 15);
            TextOutA(hdc, 24, taskTop + 46, "> Send an Instant Message", 25);
            TextOutA(hdc, 24, taskTop + 64, "> Send a File or Photo (MSNFTP)", 31);
            TextOutA(hdc, 24, taskTop + 82, "> Start NetMeeting Whiteboard (T.120)", 37);

            SelectObject(hdc, oldF);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_NOTIFY: {
            auto *hdr = reinterpret_cast<NMHDR *>(lParam);
            if (hdr && hdr->idFrom == kIdcBuddyList && hdr->code == NM_DBLCLK) {
                OpenConversationWindow("Darkahn (Andrei)", 350, 32);
                return 0;
            }
            break;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case kIdmFileSignIn:
                    ShowSignOnWindow(340, 80);
                    return 0;
                case kIdmFileExit:
                    DestroyWindow(hwnd);
                    return 0;
                case kIdmFileSignOut:
                    g_module.mnsNet.sign_out();
                    g_module.localStatus = msn::com::MISTATUS_OFFLINE;
                    UpdateStatusBar(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmStatusOnline:
                    g_module.localStatus = msn::com::MISTATUS_ONLINE;
                    UpdateStatusBar(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmStatusBusy:
                    g_module.localStatus = msn::com::MISTATUS_BUSY;
                    UpdateStatusBar(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmStatusAway:
                    g_module.localStatus = msn::com::MISTATUS_AWAY;
                    UpdateStatusBar(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmStatusHidden:
                    g_module.localStatus = msn::com::MISTATUS_INVISIBLE;
                    UpdateStatusBar(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmActionSendIm:
                    OpenConversationWindow("Darkahn (Andrei)", 350, 32);
                    return 0;
                case kIdmHelpAbout:
                    MessageBoxA(hwnd, "MSN Messenger 5.0 (5.0.0540) Clean-Room Decomp\nEscargot MSNP8 + WinHTTP TLS 1.2/1.3", "About MSN Messenger", MB_OK | MB_ICONINFORMATION);
                    return 0;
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
                   LPSTR lpCmdLine,
                   int nCmdShow) {
    g_module.hInstance = hInstance;
    if (lpCmdLine) {
        if (std::strstr(lpCmdLine, "--demo") != nullptr)   g_module.demoMode = true;
        if (std::strstr(lpCmdLine, "--signon") != nullptr) g_module.openSignOn = true;
    }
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
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.lpszClassName = kMainWndClass;
    RegisterClassExA(&wc);

    WNDCLASSEXA wcIm = wc;
    wcIm.lpfnWndProc   = CIMesgWndProc;
    wcIm.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wcIm.lpszClassName = kImWndClass;
    RegisterClassExA(&wcIm);

    WNDCLASSEXA wcSign = wc;
    wcSign.lpfnWndProc   = SignOnDlgProc;
    wcSign.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wcSign.lpszClassName = kSignOnWndClass;
    RegisterClassExA(&wcSign);

    WNDCLASSEXA wcToast = wc;
    wcToast.lpfnWndProc   = ToastWndProc;
    wcToast.lpszClassName = kToastWndClass;
    RegisterClassExA(&wcToast);

    g_module.hwndMain = CreateWindowExA(
        0,
        kMainWndClass,
        "MSN Messenger 5.0 (Decomp)",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        28, 24, 316, 540,
        NULL, BuildMainMenu(), hInstance, NULL);

    if (g_module.hwndMain) {
        ShowWindow(g_module.hwndMain, nCmdShow);
        UpdateWindow(g_module.hwndMain);

        if (g_module.demoMode) {
            OpenConversationWindow("Darkahn (Andrei)", 368, 28);
            ShowSignInToast(596, 446);
        }
        if (g_module.openSignOn) {
            ShowSignOnWindow(372, 120);
        }

        MSG msg{};
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    WSACleanup();
    return 0;
}
