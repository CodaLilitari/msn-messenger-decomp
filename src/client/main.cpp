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

#define MSN_TARGET_ERA 50
#include "conversation_view.h"
#include "messenger_setup.h"

namespace {

messenger::ContactView contacts;
bool preview = false;

constexpr const char *kMainWndClass   = "MSBLWindowClass";
constexpr const char *kImWndClass     = "IMWindowClass";
constexpr const char *kSignOnWndClass = "MSNSignOnDlgClass";
constexpr const char *kToastWndClass  = "MSNPopupMsgClass";

constexpr int kIdcBuddyList  = 1002;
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
    if (msg==WM_LBUTTONUP) { DestroyWindow(hwnd); return 0; }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);

        // Classic MSN 5.0 pale blue-white toast card
        messenger::gradient(hdc, rc, RGB(236, 245, 255), RGB(204, 224, 248));
        RECT bar{0, 0, rc.right, 22};
        messenger::gradient(hdc, bar, RGB(46, 108, 178), RGB(82, 146, 214));

        HFONT hFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HFONT oldF = static_cast<HFONT>(SelectObject(hdc, hFont));
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        RECT barTxt{8, 2, rc.right - 8, 20};
        DrawTextA(hdc, "MSN Messenger", -1, &barTxt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        messenger::label(hdc,{rc.right-18,0,rc.right-2,22},"x",messenger::white);
        messenger::buddy(hdc,6,32,34,messenger::Online);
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
            // Layout from dialog 201. This local settings stub never asks for a real password.
            HWND label=CreateWindowExA(0,"STATIC","Sign-in name:",WS_CHILD|WS_VISIBLE|SS_RIGHT,7,15,118,18,hwnd,nullptr,g_module.hInstance,nullptr);
            HWND passLabel=CreateWindowExA(0,"STATIC","Password:",WS_CHILD|WS_VISIBLE|SS_RIGHT,7,96,118,18,hwnd,nullptr,g_module.hInstance,nullptr);
            mkLbl("Examples:",67,43,62);
            mkLbl("name_123@hotmail.com",131,43,161);
            mkLbl("name@msn.com",131,59,160);
            mkLbl("Local settings only",302,15,116);
            auto input=[&](int control,int y,const char *text,DWORD flags) {
                return CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT",text,WS_CHILD|WS_TABSTOP|WS_VISIBLE|ES_AUTOHSCROLL|flags,
                                       130,y,165,22,hwnd,messenger::id(control),g_module.hInstance,nullptr);
            };
            auto email=input(kIdcSignEmail,12,g_module.myEmail.c_str(),ES_READONLY);
            auto pass=input(kIdcSignPass,92,"",WS_DISABLED);
            auto remember=messenger::child(hwnd,3010,"BUTTON","Remember my name and password on this computer",WS_DISABLED|BS_CHECKBOX);
            MoveWindow(remember,11,124,385,18,TRUE);
            auto line=messenger::child(hwnd,3011,"STATIC","",SS_ETCHEDHORZ);
            MoveWindow(line,10,151,396,2,TRUE);
            auto server=messenger::child(hwnd,3012,"BUTTON","&Server...",WS_TABSTOP);
            MoveWindow(server,10,165,111,24,TRUE);
            auto ok=messenger::child(hwnd,kIdcSignOk,"BUTTON","OK",WS_TABSTOP|BS_DEFPUSHBUTTON);
            MoveWindow(ok,247,165,76,24,TRUE);
            auto cancel=messenger::child(hwnd,kIdcSignCancel,"BUTTON","Cancel",WS_TABSTOP);
            MoveWindow(cancel,329,165,76,24,TRUE);
            auto endpoint=g_module.dispatchEndpoint.host+":"+std::to_string(g_module.dispatchEndpoint.port);
            auto host=input(kIdcSignServer,201,endpoint.c_str(),0);
            auto hostLabel=messenger::child(hwnd,3013,"STATIC","Server:",SS_RIGHT);
            MoveWindow(hostLabel,7,204,118,18,TRUE);
            for (auto h : {label,passLabel,email,pass,host}) SendMessage(h,WM_SETFONT,reinterpret_cast<WPARAM>(hFont),TRUE);
            ShowWindow(host,SW_HIDE); ShowWindow(hostLabel,SW_HIDE);
            SetFocus(ok);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam)==3012) {
                bool expand=!IsWindowVisible(GetDlgItem(hwnd,kIdcSignServer));
                RECT frame{},client{}; GetWindowRect(hwnd,&frame); GetClientRect(hwnd,&client);
                SetWindowPos(hwnd,nullptr,0,0,frame.right-frame.left,
                             frame.bottom-frame.top-client.bottom+(expand ? 235 : 201),SWP_NOMOVE|SWP_NOZORDER);
                for (int n : {3013,kIdcSignServer}) ShowWindow(GetDlgItem(hwnd,n),expand ? SW_SHOW : SW_HIDE);
                SetFocus(GetDlgItem(hwnd,expand ? kIdcSignServer : 3012));
                return 0;
            }
            if (LOWORD(wParam) == kIdcSignOk) {
                char srvBuf[256] = {0};
                GetDlgItemTextA(hwnd, kIdcSignServer, srvBuf, sizeof(srvBuf));
                msn::msnp8::parse_endpoint(srvBuf, g_module.dispatchEndpoint);
                DestroyWindow(hwnd);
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
    if (IsWindow(g_module.hwndSignOn)) {
        SetForegroundWindow(g_module.hwndSignOn);
        return;
    }
    g_module.hwndSignOn = CreateWindowExA(
        WS_EX_DLGMODALFRAME, kSignOnWndClass, "Sign in to .NET Messenger Service",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        x, y, 431, 235,
        g_module.hwndMain, NULL, g_module.hInstance, NULL);
    if (g_module.hwndSignOn) UpdateWindow(g_module.hwndSignOn);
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
    AppendMenuA(hAct, MF_GRAYED, kIdmActionAdd,    "&Add a Contact...");

    HMENU hHelp = CreatePopupMenu();
    AppendMenuA(hHelp, MF_STRING, messenger::chooseArtId, "Art&work...");
    AppendMenuA(hHelp, MF_STRING, kIdmHelpAbout, "&About MSN Messenger...");

    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile),   "&File");
    AppendMenuA(hFile, MF_POPUP, reinterpret_cast<UINT_PTR>(hStatus), "&My Status");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hAct),    "&Actions");
    messenger::menuItem(hRoot, "&Tools", kIdmFileSignIn, "&Options...");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelp),   "&Help");
    return hRoot;
}

void OpenChat(const messenger::Contact &contact) {
    g_module.hwndIm=messenger::openChat(kImWndClass,contact,g_module.myFriendly,g_module.imTranscript);
}

LRESULT CALLBACK CMSBLWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    using namespace messenger;
    switch (msg) {
        case WM_CREATE: {
            contacts.create(hwnd,kIdcBuddyList);
            if (preview) {
                contacts.people=sampleContacts();
                g_module.imTranscript=previewTranscript();
                g_module.localStatus=msn::com::MISTATUS_ONLINE;
            } else if (g_module.demoMode) {
                RunLiveLoopbackDemo();
                for (const auto &b : g_module.bl.forward_list_online())
                    contacts.people.push_back({b.friendlyName,b.passport,b.status=="BSY" ? Busy : b.status=="AWY" ? Away : Online});
                for (const auto &b : g_module.bl.forward_list_offline())
                    contacts.people.push_back({b.friendlyName,b.passport,Offline});
            }
            contacts.populate();
            return 0;
        }
        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO *>(lParam)->ptMinTrackSize={230,268};
            return 0;
        case WM_SIZE:
            if (wParam!=SIZE_MINIMIZED) contacts.layout(LOWORD(lParam),HIWORD(lParam));
            InvalidateRect(hwnd,nullptr,TRUE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{}; RECT r{}; GetClientRect(hwnd,&r);
            HDC dc=BeginPaint(hwnd,&ps);
            using namespace msn::com;
            auto state=g_module.localStatus;
            Presence p=state==MISTATUS_ONLINE ? Online : state==MISTATUS_BUSY ? Busy :
                state==MISTATUS_AWAY ? Away : Offline;
            std::string title=state==MISTATUS_INVISIBLE ? "Appear Offline" :
                p==Online ? "Online" : p==Busy ? "Busy" : p==Away ? "Away" : "Not Signed In";
            contacts.paint(dc,r.right,r.bottom,g_module.myFriendly,title,p);
            EndPaint(hwnd,&ps);
            return 0;
        }
        case WM_LBUTTONUP:
            if (HIWORD(lParam)<42) {
                RECT r{}; GetWindowRect(hwnd,&r);
                auto status=GetSubMenu(GetSubMenu(GetMenu(hwnd),0),4);
                TrackPopupMenu(status,TPM_LEFTALIGN,r.left+40,r.top+81,0,hwnd,nullptr);
            }
            return 0;
        case WM_NOTIFY:
            return contacts.notify(reinterpret_cast<NMHDR *>(lParam),OpenChat);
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
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmStatusOnline:
                    g_module.localStatus = msn::com::MISTATUS_ONLINE;
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmStatusBusy:
                    g_module.localStatus = msn::com::MISTATUS_BUSY;
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmStatusAway:
                    g_module.localStatus = msn::com::MISTATUS_AWAY;
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmStatusHidden:
                    g_module.localStatus = msn::com::MISTATUS_INVISIBLE;
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmActionSendIm:
                    if (auto c=contacts.selected(TreeView_GetSelection(contacts.tree))) OpenChat(*c);
                    else if (!contacts.people.empty()) OpenChat(contacts.people.front());
                    else ShowSignOnWindow(340, 80);
                    return 0;
                case chooseArtId:
                    chooseArtwork(hwnd,true);
                    return 0;
                case kIdmHelpAbout:
                    MessageBoxA(hwnd, "MSN Messenger 5.0 (5.0.0540) Clean-Room Decomp\nEscargot MSNP8 + WinHTTP TLS 1.2/1.3", "About MSN Messenger", MB_OK | MB_ICONINFORMATION);
                    return 0;
            }
            break;
        case WM_DESTROY:
            contacts.destroy();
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
                   LPSTR,
                   int nCmdShow) {
    g_module.hInstance = hInstance;
    const messenger::Options options;
    const messenger::ArtworkSession art(messenger::initialArtwork(options));
    if (options.check) return art.loaded ? 0 : 1;
    preview=options.preview;
    g_module.demoMode=options.demo;
    g_module.openSignOn=options.signon;
    LoadDispatchEndpoint(g_module.dispatchEndpoint);

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_TREEVIEW_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&icc);

    WSADATA wsa{};
    WSAStartup(MAKEWORD(2, 2), &wsa);

    WNDCLASSEXA wc{};
    wc.cbSize        = sizeof(wc);
    wc.hIconSm       = messenger::windowIcon();
    wc.lpfnWndProc   = CMSBLWindowProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.lpszClassName = kMainWndClass;
    RegisterClassExA(&wc);

    WNDCLASSEXA wcIm = wc;
    wcIm.lpfnWndProc   = messenger::Conversation::proc;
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
        "MSN Messenger",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        25, 18, 248, 536,
        NULL, BuildMainMenu(), hInstance, NULL);

    if (g_module.hwndMain) {
        ShowWindow(g_module.hwndMain, nCmdShow);
        UpdateWindow(g_module.hwndMain);

        if (g_module.demoMode || preview) {
            if (!contacts.people.empty()) OpenChat(contacts.people.front());
            ShowSignInToast(600, 466);
        }
        if (g_module.openSignOn) {
            ShowSignOnWindow(372, 120);
        }

        MSG msg{};
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            if (IsWindow(g_module.hwndSignOn) && IsChild(g_module.hwndSignOn,msg.hwnd) && msg.message==WM_KEYDOWN) {
                if (msg.wParam==VK_ESCAPE) { DestroyWindow(g_module.hwndSignOn); continue; }
                if (msg.wParam==VK_RETURN) {
                    int button=GetDlgCtrlID(msg.hwnd);
                    if (button!=3012 && button!=kIdcSignCancel) button=kIdcSignOk;
                    SendMessage(g_module.hwndSignOn,WM_COMMAND,button,0);
                    continue;
                }
                if (IsDialogMessage(g_module.hwndSignOn,&msg)) continue;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    WSACleanup();
    return 0;
}
