// Modernized Win32 client for MSN Messenger 5.0 (5.0.0540) decompilation
// Mirrors RTTI-verified CMessengerModule, CMSBLWindow, CBLObject, CMainTaskList,
// CSignOnDlg, CIMesg, CEmoticons, and CPopupMsg. Signs in to an MSNP8 server chosen under
// File > Sign In > Server. Without one it is an offline sample. --preview and --demo never
// contact a server.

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
#include "sign_on_form.h"
#include "alert_view.h"
#include "live_desktop.h"

namespace {

constexpr const char *kMainWndClass   = "MSBLWindowClass";
constexpr const char *kImWndClass     = "IMWindowClass";

messenger::ContactView contacts;
messenger::LiveDesktop live(contacts, kImWndClass);
messenger::SignOnForm signOn;
bool preview = false;

constexpr int kIdcBuddyList  = 1002;
constexpr int kIdcPanelText  = 1003; // Where the contact list is while nobody is signed in
constexpr int kIdcPanelButton = 1004;

constexpr UINT kIdmFileSignIn    = 40001;
constexpr UINT kIdmFileSignOut   = 40002;
constexpr UINT kIdmFileExit      = 40003;
constexpr UINT kIdmActionSendIm  = 40201;
constexpr UINT kIdmHelpAbout     = 40301;

struct CMessengerModule {
    HINSTANCE hInstance = NULL;
    HWND hwndMain = NULL;
    HWND hwndIm = NULL;
    msn::com::MISTATUS localStatus = msn::com::MISTATUS_OFFLINE;
    std::string myEmail = "vespera@escargot.chat";
    std::string myFriendly = "Vespera";
    msn::core::CBLObject bl;
    msn::net::CMNSNet mnsNet;
    bool demoMode = false;
    bool openSignOn = false;
    std::vector<std::string> imTranscript;
    HMENU groupMenu = NULL;
};

CMessengerModule g_module;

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

// The sample view keeps its fixed name. Otherwise the header shows who is signed in, or signing in.
std::string HeaderName() {
    if (preview || g_module.demoMode) return g_module.myFriendly;
    if (live.active()) return live.name;
    return {};
}

// Without a contact list to show, offer to sign in, or to stop signing in.
void ShowPanel() {
    const HWND frame = g_module.hwndMain;
    const bool panel = !preview && !g_module.demoMode && !live.signedOn;
    std::wstring text = L"Click below to sign in:";
    if (live.step) {
        constexpr const wchar_t *steps[] = {L"Connecting...", L"Checking your password...", L"Loading your contacts..."};
        text = std::wstring(L"Signing in as\n") + messenger::wide(live.account) + L"\n\n" + steps[live.step - 1];
    }
    SetDlgItemTextW(frame, kIdcPanelText, text.c_str());
    SetDlgItemTextW(frame, kIdcPanelButton, live.step ? L"Cancel" : L"&Sign In...");
    ShowWindow(contacts.tree, panel ? SW_HIDE : SW_SHOW);
    for (int id : {kIdcPanelText, kIdcPanelButton}) ShowWindow(GetDlgItem(frame, id), panel ? SW_SHOW : SW_HIDE);
    InvalidateRect(frame, nullptr, TRUE);
}

void LayoutPanel(int width, int height) {
    using View = messenger::ContactView;
    const int left = View::left + 4, across = width - 2 * left - 2, middle = (View::top + height - View::bottom) / 2;
    messenger::place(g_module.hwndMain, kIdcPanelText, left, middle - 74, across, 66);
    messenger::place(g_module.hwndMain, kIdcPanelButton, (width - 88) / 2, middle, 88, 25);
}

HMENU BuildMainMenu() {
    HMENU hRoot = CreateMenu();
    HMENU hFile = CreatePopupMenu();
    AppendMenuA(hFile, MF_STRING, kIdmFileSignIn, "S&ign In...");
    AppendMenuA(hFile, MF_STRING, kIdmFileSignOut, "Sign &Out");
    AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
    messenger::statusMenu.appendTo(hFile);
    AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
    AppendMenuA(hFile, MF_STRING, kIdmFileExit, "E&xit");

    // Resource 200 of the retail client. Lists of groups are filled in when their menu opens.
    using L = messenger::LiveDesktop;
    HMENU hTools = CreatePopupMenu();
    AppendMenuA(hTools, MF_STRING, L::addContact, "&Add a Contact...");
    HMENU hManage = CreatePopupMenu();
    AppendMenuA(hManage, MF_STRING, L::deleteContact, "&Delete a Contact...");
    AppendMenuA(hTools, MF_POPUP, reinterpret_cast<UINT_PTR>(hManage), "&Manage Contacts");
    g_module.groupMenu = CreatePopupMenu();
    AppendMenuA(g_module.groupMenu, MF_STRING, L::addGroup, "&Add a Group");
    AppendMenuA(hTools, MF_POPUP, reinterpret_cast<UINT_PTR>(g_module.groupMenu), "Manage &Groups");
    AppendMenuA(hTools, MF_SEPARATOR, 0, nullptr);
    contacts.appendSortMenu(hTools);
    messenger::alerts.appendTo(hTools,preview);

    HMENU hAct = CreatePopupMenu();
    AppendMenuA(hAct, MF_STRING, kIdmActionSendIm, "&Send an Instant Message...");

    HMENU hHelp = CreatePopupMenu();
    AppendMenuA(hHelp, MF_STRING, messenger::chooseArtId, "Art&work...");
    AppendMenuA(hHelp, MF_STRING, kIdmHelpAbout, "&About MSN Messenger...");

    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile),   "&File");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hAct),    "&Actions");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hTools), "&Tools");
    AppendMenuA(hRoot, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelp),   "&Help");
    return hRoot;
}

// Show what can be done right now.
void PrepareMenu(HWND hwnd, HMENU popup) {
    using L = messenger::LiveDesktop;
    const HMENU bar = GetMenu(hwnd), file = GetSubMenu(bar, 0), tools = GetSubMenu(bar, 2);
    auto allow = [](HMENU menu, UINT item, bool on, UINT by = MF_BYCOMMAND) { EnableMenuItem(menu, item, by | (on ? MF_ENABLED : MF_GRAYED)); };
    const bool sample = preview || g_module.demoMode;
    if (popup == file) {
        allow(file, kIdmFileSignIn, !live.active());
        allow(file, kIdmFileSignOut, live.active() || sample);
        allow(file, 3, live.signedOn || sample, MF_BYPOSITION);
    }
    if (popup == tools) {
        allow(tools, L::addContact, live.signedOn);
        allow(tools, 1, live.signedOn, MF_BYPOSITION);
        allow(tools, 2, live.signedOn, MF_BYPOSITION);
    }
    if (popup == GetSubMenu(tools, 1)) allow(popup, L::deleteContact, contacts.selected(TreeView_GetSelection(contacts.tree)) != nullptr);
    if (popup == g_module.groupMenu) {
        while (GetMenuItemCount(popup) > 1) DeleteMenu(popup, 1, MF_BYPOSITION);
        live.groupList(popup, L::deleteGroup, "&Delete a Group", [](int id) { return id != 0; });
        live.groupList(popup, L::renameGroup, "&Rename a Group", [](int id) { return id != 0; });
    }
}

void OpenChat(const messenger::Contact &contact) {
    if (live.active()) { live.open(contact); return; }
    g_module.hwndIm=messenger::openChat(kImWndClass,contact,g_module.myFriendly,g_module.imTranscript);
}

LRESULT CALLBACK CMSBLWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    using namespace messenger;
    switch (msg) {
        case WM_CREATE: {
            g_module.hwndMain=live.frame=hwnd;
            contacts.create(hwnd,kIdcBuddyList);
            child(hwnd,kIdcPanelText,"STATIC","",SS_CENTER|SS_NOPREFIX);
            child(hwnd,kIdcPanelButton,"BUTTON","&Sign In...",WS_TABSTOP);
            if (preview) {
                contacts.people=sampleContacts();
                g_module.imTranscript=previewTranscript();
                g_module.localStatus=msn::com::MISTATUS_ONLINE;
            } else if (g_module.demoMode) {
                RunLiveLoopbackDemo();
                auto addBuddy=[](const msn::core::CBuddy &b,Presence p) {
                    Contact c{b.friendlyName,b.passport,p};
                    const auto &groups=g_module.bl.groups();
                    c.groups.clear();
                    for (auto id : b.groupIds) {
                        auto it=groups.find(id);
                        if (it!=groups.end()) c.groups.push_back(it->second.name);
                    }
                    contacts.people.push_back(c);
                };
                for (const auto &b : g_module.bl.forward_list_online())
                    addBuddy(b,b.status=="BSY" ? Busy : b.status=="AWY" ? Away : Online);
                for (const auto &b : g_module.bl.forward_list_offline()) addBuddy(b,Offline);
            }
            statusMenu.set(g_module.localStatus);
            contacts.populate();
            ShowPanel();
            return 0;
        }
        case LiveDesktop::eventMessage:
            live.drain(lParam);
            return 0;
        case WM_TIMER:
            if (wParam!=LiveDesktop::eventTimer) break;
            live.poll();
            return 0;
        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO *>(lParam)->ptMinTrackSize={230,268};
            return 0;
        case WM_SIZE:
            if (wParam!=SIZE_MINIMIZED) {
                contacts.layout(LOWORD(lParam),HIWORD(lParam));
                LayoutPanel(LOWORD(lParam),HIWORD(lParam));
            }
            InvalidateRect(hwnd,nullptr,TRUE);
            return 0;
        case WM_CTLCOLORSTATIC:
            if (GetDlgCtrlID(reinterpret_cast<HWND>(lParam))!=kIdcPanelText) break;
            SetBkColor(reinterpret_cast<HDC>(wParam),white);
            SetTextColor(reinterpret_cast<HDC>(wParam),ink);
            return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
        case WM_INITMENUPOPUP:
            if (!HIWORD(lParam)) PrepareMenu(hwnd,reinterpret_cast<HMENU>(wParam));
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{}; RECT r{}; GetClientRect(hwnd,&r);
            HDC dc=BeginPaint(hwnd,&ps);
            contacts.paint(dc,r.right,r.bottom,HeaderName());
            EndPaint(hwnd,&ps);
            return 0;
        }
        case WM_LBUTTONUP:
            if (live.signedOn) {
                // Resource 223 has one more entry than the menu under File.
                AppendMenuA(statusMenu.menu,MF_SEPARATOR,0,nullptr);
                AppendMenuA(statusMenu.menu,MF_STRING,LiveDesktop::personalSettings,"Personal &Settings...");
                statusMenu.click(hwnd,HIWORD(lParam));
                for (int i=0;i<2;++i) DeleteMenu(statusMenu.menu,UINT(GetMenuItemCount(statusMenu.menu)-1),MF_BYPOSITION);
            } else if (preview || g_module.demoMode) statusMenu.click(hwnd,HIWORD(lParam));
            return 0;
        case WM_CONTEXTMENU: {
            if (reinterpret_cast<HWND>(wParam)!=contacts.tree) break;
            POINT at{short(LOWORD(lParam)),short(HIWORD(lParam))};
            auto row=TreeView_GetSelection(contacts.tree);
            if (at.x==-1 && at.y==-1) { // From the keyboard
                RECT r{};
                if (row) TreeView_GetItemRect(contacts.tree,row,&r,TRUE);
                at={r.left+8,r.bottom};
                ClientToScreen(contacts.tree,&at);
            } else {
                TVHITTESTINFO hit{};
                hit.pt=at;
                ScreenToClient(contacts.tree,&hit.pt);
                row=TreeView_HitTest(contacts.tree,&hit);
            }
            live.contextMenu(at,row);
            return 0;
        }
        case WM_NOTIFY: {
            const auto *header=reinterpret_cast<NMHDR *>(lParam);
            if (header->hwndFrom==contacts.tree && header->code==TVN_KEYDOWN &&
                    reinterpret_cast<const NMTVKEYDOWN *>(lParam)->wVKey==VK_DELETE)
                return live.command(LiveDesktop::deleteThis);
            return contacts.notify(reinterpret_cast<NMHDR *>(lParam),OpenChat);
        }
        case WM_COMMAND:
            if (live.active() && LOWORD(wParam)==AlertView::activate) {
                if (IsWindowEnabled(hwnd)) live.openAddress(alerts.address);
                return 0;
            }
            if (alerts.command(hwnd,LOWORD(wParam),contacts.people,kImWndClass,OpenChat)) return 0;
            if (contacts.sort(LOWORD(wParam))) return 0;
            if (live.command(LOWORD(wParam))) return 0;
            if (!live.active() && statusMenu.handle(LOWORD(wParam))) {
                g_module.localStatus=statusMenu.state;
                return 0;
            }
            switch (LOWORD(wParam)) {
                case kIdcPanelButton:
                    if (live.step) live.end();
                    else signOn.open(hwnd, 340, 80);
                    return 0;
                case kIdmFileSignIn:
                    if (!live.active()) signOn.open(hwnd, 340, 80);
                    return 0;
                case kIdmFileExit:
                    DestroyWindow(hwnd);
                    return 0;
                case kIdmFileSignOut:
                    if (live.active()) { live.end(); return 0; }
                    alerts.signedIn(false);
                    g_module.mnsNet.sign_out();
                    g_module.localStatus = msn::com::MISTATUS_OFFLINE;
                    statusMenu.set(g_module.localStatus);
                    InvalidateRect(hwnd, NULL, TRUE);
                    return 0;
                case kIdmActionSendIm:
                    if (auto c=contacts.selected(TreeView_GetSelection(contacts.tree))) OpenChat(Contact(*c));
                    else if (live.signedOn) showNotice(hwnd,"Select a contact first.");
                    else if (!contacts.people.empty()) OpenChat(contacts.people.front());
                    else signOn.open(hwnd, 340, 80);
                    return 0;
                case chooseArtId:
                    chooseArtwork(hwnd,true);
                    return 0;
                case kIdmHelpAbout:
                    MessageBoxA(hwnd, "MSN Messenger 5.0 (5.0.0540)\nA clean-room reconstruction for servers that speak MSNP8", "About MSN Messenger", MB_OK | MB_ICONINFORMATION);
                    return 0;
            }
            break;
        case WM_DESTROY:
            alerts.dismiss();
            live.changed=[] {};
            live.end();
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
    messenger::loadEditors();
    signOn.connection=messenger::Connection::load();
    if (!options.server.empty() || options.offline) {
        const auto server=messenger::narrow(options.server), passport=messenger::narrow(options.passport);
        if (!server.empty() && !messenger::Connection::validServer(server)) return 2;
        if (!passport.empty() && !messenger::Connection::validPassport(passport)) return 2;
        signOn.connection.server=options.offline ? "" : server;
        signOn.connection.passport=passport;
    }
    if (!options.account.empty()) signOn.connection.account=messenger::narrow(options.account);
    signOn.signIn=[](const std::string &name, std::string password) {
        signOn.connection.account=name;
        live.start(signOn.connection,name,std::move(password));
    };
    live.changed=ShowPanel;
    live.failed=[](const std::string &text, bool refused) {
        if (refused) signOn.open(g_module.hwndMain,340,80); // Try again. The name is filled in.
        messenger::showNotice(signOn.window ? signOn.window : g_module.hwndMain,text);
    };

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

    messenger::registerChat(kImWndClass, hInstance);
    signOn.registerClass(hInstance);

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
            if (!contacts.people.empty())
                messenger::alerts.show(g_module.hwndMain,messenger::AlertView::initial,contacts.people.front().name);
        }
        if (g_module.openSignOn) {
            signOn.open(g_module.hwndMain, 372, 120);
        }

        // Unicode messages, so that every keyboard layout works in the editors.
        MSG msg{};
        while (GetMessageW(&msg, NULL, 0, 0) > 0) {
            if (messenger::alerts.key(msg) || signOn.key(msg) || messenger::dialogKey(msg) || messenger::Conversation::key(msg)) continue;
            if (msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN && msg.hwnd==GetDlgItem(g_module.hwndMain,kIdcPanelButton)) {
                SendMessage(g_module.hwndMain,WM_COMMAND,kIdcPanelButton,0);
                continue;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        live.finish();
    }

    WSACleanup();
    return 0;
}
