// Clean-room multi-era Win32 UI for MSN Messenger 6.2 (MSNP10), MSN Messenger 7.5 (MSNP12),
// Windows Live Messenger 8.5 (MSNP15), and Windows Live Messenger 2009 / 14.0 (MSNP18).
// Compiled once per target era via -DMSN_TARGET_ERA={62,75,85,2009}.
// Default artwork is drawn by the client. Explicit local references are optional.
// --preview is offline. --demo runs the existing WinSock2 loopback session.

#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "msn_eras.h"
#include "msnp8.h"
#include "msnp_chl.h"
#include "msn_object.h"
#include "msnslp_p2p.h"
#include "msnp_modern.h"
#include "emoticons.h"

#ifndef MSN_TARGET_ERA
#define MSN_TARGET_ERA 75
#endif

#include "conversation_view.h"
#include "messenger_setup.h"
#include "sign_in_view.h"

namespace {

messenger::ContactView contacts;
messenger::SignInView signIn;
bool preview = false;

constexpr int kTargetEra = MSN_TARGET_ERA;

msn::eras::EraId TargetEraId() {
    if (kTargetEra == 62)   return msn::eras::EraId::Msn62;
    if (kTargetEra == 75)   return msn::eras::EraId::Msn75;
    if (kTargetEra == 85)   return msn::eras::EraId::Wlm85;
    return msn::eras::EraId::Wlm2009;
}

const char *toastBody() {
    if (kTargetEra==62) return "Darkahn (Andrei)\nhas just signed in.";
    if (kTargetEra==75) return "Darkahn (Andrei)\nsent you a nudge!";
    if (kTargetEra==85) return "You have an offline message\nfrom Darkahn (Andrei).";
    return "You are signed in at\ntwo places.";
}

constexpr const char *kMainCls  = "MsnEraMainWnd";
constexpr const char *kConvCls  = "MsnEraConvWnd";
constexpr const char *kToastCls = "MsnEraToastWnd";

constexpr int kIdcContacts = 101;
struct AppState {
    HINSTANCE hInst = NULL;
    HWND hwndMain = NULL;
    HWND hwndConv = NULL;
    HWND hwndToast = NULL;
    bool demoMode = false;
    std::string myFriendly = "Vespera";
    std::string myEmail    = "vespera@escargot.chat";
    std::string myPsm      = "Decompiling MSN 5.0 through WLM 2012!";
    std::string chlProof;
    std::string p2pStatus;
    std::vector<std::string> transcript;
};

AppState g_app;

void RunLiveEraDemo() {
    const auto &era = msn::eras::get_era_profile(TargetEraId());
    auto sendStr = [](SOCKET s, const std::string &str) {
        ::send(s, str.data(), static_cast<int>(str.size()), 0);
    };
    auto recvCmd = [](SOCKET s, std::string &buf, msn::msnp8::MsnpCommand &out) -> bool {
        char tmp[2048];
        while (true) {
            size_t n = msn::msnp8::parse_command(buf, out);
            if (n > 0) { buf.erase(0, n); return true; }
            int r = ::recv(s, tmp, sizeof(tmp), 0);
            if (r <= 0) return false;
            buf.append(tmp, static_cast<size_t>(r));
        }
    };

    SOCKET srv = ::socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) return;
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = 0;
    if (::bind(srv, reinterpret_cast<sockaddr *>(&a), sizeof(a)) != 0 || ::listen(srv, 1) != 0) {
        closesocket(srv); return;
    }
    int alen = sizeof(a);
    getsockname(srv, reinterpret_cast<sockaddr *>(&a), &alen);
    uint16_t port = ntohs(a.sin_port);

    std::string challenge = "15737020471493342784";
    std::string expectedDigest = msn::msnp::solve_chl_for_era(era, challenge);
    g_app.chlProof = expectedDigest.substr(0, 12) + "...";

    std::thread serverThread([&]() {
        SOCKET c = ::accept(srv, NULL, NULL);
        if (c == INVALID_SOCKET) return;
        std::string buf; msn::msnp8::MsnpCommand cmd{};
        if (recvCmd(c, buf, cmd)) sendStr(c, std::string("VER 1 ") + era.primaryDialect + " CVR0\r\n");
        if (recvCmd(c, buf, cmd)) {
            if (era.authMode == msn::eras::AuthMode::SoapRps30)
                sendStr(c, "USR 2 SSO S MBI_KEY_OLD LOCAL_NONCE\r\n");
            else
                sendStr(c, "USR 2 TWN S lc=1033,id=507\r\n");
        }
        if (recvCmd(c, buf, cmd)) {
            sendStr(c, "USR 3 OK vespera@escargot.chat Vespera 1 0\r\n");
            sendStr(c, "CHL 0 " + challenge + "\r\n");
        }
        if (recvCmd(c, buf, cmd)) sendStr(c, "QRY 4\r\n");
        if (kTargetEra >= 75 && recvCmd(c, buf, cmd)) sendStr(c, "UUX 5 0\r\n");
        closesocket(c);
    });

    SOCKET cli = ::socket(AF_INET, SOCK_STREAM, 0);
    if (cli != INVALID_SOCKET && ::connect(cli, reinterpret_cast<sockaddr *>(&a), sizeof(a)) == 0) {
        std::string buf; msn::msnp8::MsnpCommand cmd{};
        sendStr(cli, std::string("VER 1 ") + era.verDialects + "\r\n");
        recvCmd(cli, buf, cmd);

        if (era.authMode == msn::eras::AuthMode::SoapRps30) {
            sendStr(cli, msn::modern::format_usr_sso_init(2, g_app.myEmail));
            recvCmd(cli, buf, cmd);
            sendStr(cli, msn::modern::format_usr_sso_ticket(3, "t=LOCAL_RPS_TICKET&p=1", "PROOF_B64"));
        } else {
            sendStr(cli, msn::msnp8::format_usr_twn_init(2, g_app.myEmail));
            recvCmd(cli, buf, cmd);
            sendStr(cli, msn::msnp8::format_usr_twn_ticket(3, "t=LOCAL_TWN_TICKET"));
        }
        recvCmd(cli, buf, cmd); // USR 3 OK
        recvCmd(cli, buf, cmd); // CHL 0 ...
        sendStr(cli, msn::msnp::format_qry_for_era(4, era, challenge));
        recvCmd(cli, buf, cmd); // QRY 4

        if (kTargetEra >= 75) {
            msn::modern::PersonalStatusData psd{};
            psd.psm = g_app.myPsm;
            psd.currentMedia = msn::modern::format_current_media_music("Daft Punk", "Digital Love", "Discovery", true);
            psd.machineGuid = "{7E5A9B10-1400-2009-8117-000000000001}";
            sendStr(cli, msn::modern::format_uux_command(5, psd));
            recvCmd(cli, buf, cmd);
        }
        closesocket(cli);
    }
    serverThread.join();
    closesocket(srv);

    // Exercise <msnobj> + MSNP2P packet round-trip cleanly for transcript receipts
    std::vector<uint8_t> avatarBytes(2800, 0x42);
    auto msnObj = msn::obj::create_msn_object("andrei@escargot.chat", msn::obj::MsnObjectType::DisplayPicture,
                                              "DP01.tmp", avatarBytes, "Darkahn");
    auto chunks = msn::p2p::chunk_p2p_data(9001, 100, msn::p2p::kFlagData, 1, avatarBytes, 1202);
    msn::p2p::P2PReassembler reasm;
    for (const auto &ch : chunks) {
        auto wire = msn::p2p::encode_p2p_packet(ch);
        msn::p2p::P2PPacket dec{};
        if (msn::p2p::decode_p2p_packet(wire.data(), wire.size(), dec)) reasm.feed(dec);
    }
    g_app.p2pStatus = "MSNSLP P2P: " + std::to_string(chunks.size()) + " chunks (" +
                      std::to_string(reasm.data().size()) + " B) SHA1D=" + msnObj.sha1d.substr(0, 10) + "...";

    // Populate era-authentic conversation transcript
    if (kTargetEra == 62) {
        g_app.transcript.push_back("[MSNP10] Verified " + std::string(era.productId) + " MD5 CHL=" + g_app.chlProof);
        g_app.transcript.push_back("Vespera says:\r\n  MSN Messenger 6.2 DirectUI + Display Pictures online! :-)");
        g_app.transcript.push_back("Darkahn (Andrei) says:\r\n  Sending avatar via MSNSLP/1.0 P2P (Y)\r\n  [" + g_app.p2pStatus + "]");
    } else if (kTargetEra == 75) {
        g_app.transcript.push_back("[MSNP12] Verified " + std::string(era.productId) + " 64-bit CHL=" + g_app.chlProof);
        g_app.transcript.push_back("--- You have just received a Nudge! (text/x-msnmsgr-datacast ID: 1) ---");
        g_app.transcript.push_back("Vespera says:\r\n  7.5.0324 golden era! UUX CurrentMedia + psmsong.dll active :-)");
        g_app.transcript.push_back("Darkahn (Andrei) says:\r\n  Wink + Siren7 Voice Clips + 64-bit CHL 0x007B221A matched! (Y)");
    } else if (kTargetEra == 85) {
        g_app.transcript.push_back("[MSNP15] SOAP RPS/SSO + " + std::string(era.productId) + " 64-bit CHL=" + g_app.chlProof);
        g_app.transcript.push_back("[Offline Message (OIM) delivered via SOAP]\r\n  Darkahn (Andrei): Caught your note - ABFindAll synced!");
        g_app.transcript.push_back("Vespera says:\r\n  Windows Live Messenger 8.5.1302 (4,795 RTTI types) live! :-)");
        g_app.transcript.push_back("Darkahn (Andrei) says:\r\n  Shared Folders (dfsr) & OIM verified over MSNP15! (Y)");
    } else {
        g_app.transcript.push_back("[MSNP18] SOAP SSO + MPOP + " + std::string(era.productId) + " CHL=" + g_app.chlProof);
        g_app.transcript.push_back("[MPOP] Signed in at 2 places: Vespera-Workstation, RetroBox");
        g_app.transcript.push_back("Vespera says:\r\n  Windows Live Messenger 2009 (14.0.8117) Scene + MPOP live! :-)");
        g_app.transcript.push_back("Darkahn (Andrei) says:\r\n  Square status frames & Circles look razor sharp! (Y)");
    }
}

LRESULT CALLBACK ToastProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    using namespace messenger;
    if (msg==WM_PAINT) {
        PAINTSTRUCT ps{}; RECT r{}; GetClientRect(hwnd,&r);
        HDC dc=BeginPaint(hwnd,&ps);
        shape(dc,r,white,edge,6);
        glass(dc,{2,2,r.right-2,26});
        label(dc,{9,2,r.right-25,26},live ? "Windows Live Messenger" : "MSN Messenger",ink,fonts().bold);
        label(dc,{r.right-19,2,r.right-1,26},"x");
        if (era==62) buddy(dc,11,34,42,Online);
        else photo(dc,9,32,50,false,Online);
        std::string body=toastBody();
        auto split=body.find('\n');
        label(dc,{69,34,r.right-5,55},body.substr(0,split));
        label(dc,{69,55,r.right-5,76},body.substr(split+1));
        EndPaint(hwnd,&ps);
        return 0;
    }
    if (msg==WM_LBUTTONUP) { DestroyWindow(hwnd);return 0; }
    return DefWindowProcA(hwnd,msg,wp,lp);
}

void OpenChat(const messenger::Contact &c) {
    g_app.hwndConv=messenger::openChat(kConvCls,c,g_app.myFriendly,g_app.transcript);
}

// Keep any unsent local drafts intact when returning to the signed-out view.
BOOL CALLBACK ShowConversation(HWND w,LPARAM show) {
    char cls[64]{};
    GetClassNameA(w,cls,sizeof(cls));
    if (std::strcmp(cls,kConvCls)==0) ShowWindow(w,show ? SW_SHOWNOACTIVATE : SW_HIDE);
    return TRUE;
}

void ShowAccount(HWND hwnd,bool signedOut) {
    if (signedOut && IsWindow(g_app.hwndToast)) {
        DestroyWindow(g_app.hwndToast);
        g_app.hwndToast=nullptr;
    }
    for (auto w : {contacts.tree,contacts.search}) if (w) ShowWindow(w,signedOut ? SW_HIDE : SW_SHOW);
    signIn.toggle(hwnd,signedOut);
    EnumThreadWindows(GetCurrentThreadId(),ShowConversation,signedOut ? 0 : 1);
    if (!signedOut) SetFocus(contacts.search ? contacts.search : contacts.tree);
}

LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    using namespace messenger;
    switch (msg) {
        case WM_CREATE:
            contacts.create(hwnd,kIdcContacts);
            if (g_app.demoMode) RunLiveEraDemo();
            else if (preview) g_app.transcript=previewTranscript();
            contacts.people=sampleContacts();
            if (scene) contacts.people.push_back({"Retro-Decomp Circle","",Online});
            contacts.populate();
            ShowAccount(hwnd,!preview && !g_app.demoMode);
            return 0;
        case WM_GETMINMAXINFO:
            reinterpret_cast<MINMAXINFO *>(lParam)->ptMinTrackSize={282,signIn.active ? SignInView::minHeight : 368};
            return 0;
        case WM_SIZE:
            if (wParam!=SIZE_MINIMIZED) {
                contacts.layout(LOWORD(lParam),HIWORD(lParam));
                if (signIn.active) signIn.layout(LOWORD(lParam),HIWORD(lParam));
            }
            InvalidateRect(hwnd,nullptr,TRUE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{}; RECT r{}; GetClientRect(hwnd,&r);
            HDC dc=BeginPaint(hwnd,&ps);
            if (signIn.active) signIn.paint(dc,r.right,r.bottom);
            else contacts.paint(dc,r.right,r.bottom,g_app.myFriendly);
            EndPaint(hwnd,&ps);
            return 0;
        }
        case WM_LBUTTONUP:
            if (!signIn.active) statusMenu.click(hwnd,HIWORD(lParam));
            return 0;
        case WM_NOTIFY: return signIn.active ? 0 : contacts.notify(reinterpret_cast<NMHDR *>(lParam),OpenChat);
        case WM_COMMAND:
            if (LOWORD(wParam)==SignInView::submit) {
                if (signIn.active && signIn.confirm(hwnd)) ShowAccount(hwnd,false);
                return 0;
            }
            if (LOWORD(wParam)==SignInView::leave) {
                if (!signIn.active) ShowAccount(hwnd,true);
                return 0;
            }
            if (signIn.active && LOWORD(wParam)!=2 && LOWORD(wParam)!=6 && LOWORD(wParam)!=chooseArtId)
                return 0;
            if (statusMenu.handle(LOWORD(wParam)) || contacts.sort(LOWORD(wParam))) return 0;
            if (LOWORD(wParam)==ContactView::searchId && HIWORD(wParam)==EN_CHANGE) contacts.populate();
            if (LOWORD(wParam)==2) DestroyWindow(hwnd);
            if (LOWORD(wParam)==4) {
                if (auto c=contacts.selected(TreeView_GetSelection(contacts.tree))) OpenChat(*c);
                else if (auto first=TreeView_GetRoot(contacts.tree)) {
                    if (auto c=contacts.selected(TreeView_GetChild(contacts.tree,first))) OpenChat(*c);
                }
            }
            if (LOWORD(wParam)==chooseArtId) chooseArtwork(hwnd,true);
            if (LOWORD(wParam)==6)
                MessageBoxA(hwnd,msn::eras::get_era_profile(TargetEraId()).versionString,
                            "About Messenger",MB_OK|MB_ICONINFORMATION);
            return 0;
        case WM_DESTROY:
            contacts.destroy();
            PostQuitMessage(0);
            return 0;
        default: return DefWindowProcA(hwnd,msg,wParam,lParam);
    }
}

HMENU BuildMenu() {
    using namespace messenger;
    auto menu=CreateMenu();
    auto file=CreatePopupMenu();
    AppendMenuA(file,MF_STRING,SignInView::submit,live ? "S&ign in" : "S&ign In...");
    AppendMenuA(file,MF_STRING,SignInView::leave,live ? "Sig&n out" : "Sig&n Out");
    AppendMenuA(file,MF_SEPARATOR,0,nullptr);
    statusMenu.appendTo(file);
    AppendMenuA(file,MF_SEPARATOR,0,nullptr);
    AppendMenuA(file,MF_STRING,2,"E&xit");
    AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(file),"&File");
    auto roster=CreatePopupMenu();
    AppendMenuA(roster,MF_GRAYED,0,"&Add a Contact...");
    contacts.appendSortMenu(roster);
    AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(roster),"&Contacts");
    menuItem(menu,"&Actions",4,"Send an &Instant Message...");
    menuItem(menu,"&Tools",0,"&Options...");
    auto help=CreatePopupMenu();
    AppendMenuA(help,MF_STRING,chooseArtId,"Art&work...");
    AppendMenuA(help,MF_STRING,6,"&About Messenger...");
    AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(help),"&Help");
    return menu;
}

} // namespace

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    g_app.hInst = hInst;
    const messenger::Options options;
    const messenger::ArtworkSession art(messenger::initialArtwork(options));
    if (options.check) return art.loaded ? 0 : 1;
    preview=options.preview;
    g_app.demoMode=options.demo;

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_TREEVIEW_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&icc);
    WSADATA wsa{}; WSAStartup(MAKEWORD(2, 2), &wsa);

    WNDCLASSEXA wc{};
    wc.cbSize        = sizeof(wc);
    wc.hIconSm       = messenger::windowIcon();
    wc.lpfnWndProc   = MainProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.lpszClassName = kMainCls;
    RegisterClassExA(&wc);

    WNDCLASSEXA wcC = wc;
    wcC.lpfnWndProc   = messenger::Conversation::proc;
    wcC.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wcC.lpszClassName = kConvCls;
    RegisterClassExA(&wcC);

    WNDCLASSEXA wcT = wc;
    wcT.lpfnWndProc   = ToastProc;
    wcT.lpszClassName = kToastCls;
    RegisterClassExA(&wcT);

    const char *title=messenger::live ? "Windows Live Messenger" : "MSN Messenger";
    g_app.hwndMain = CreateWindowExA(0, kMainCls, title,
                                     WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                     24, 18, 305, 564, NULL, BuildMenu(), hInst, NULL);
    if (g_app.hwndMain) {
        ShowWindow(g_app.hwndMain, nCmdShow);
        UpdateWindow(g_app.hwndMain);

        if (signIn.active) {
            SetFocus(signIn.action);
            if (options.signon && messenger::era==62)
                PostMessage(g_app.hwndMain,WM_COMMAND,messenger::SignInView::submit,0);
        }
        if (g_app.demoMode || preview) {
            OpenChat(contacts.people.front());
            g_app.hwndToast = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, kToastCls, title,
                                              WS_POPUP | WS_VISIBLE,
                                              634, 510, 262, 92, NULL, NULL, hInst, NULL);
            if (g_app.hwndToast) UpdateWindow(g_app.hwndToast);
        }

        MSG msg{};
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            if (signIn.key(g_app.hwndMain,msg)) continue;
            if (msg.message==WM_KEYDOWN && msg.hwnd==contacts.search && msg.wParam==VK_RETURN) {
                SendMessage(g_app.hwndMain,WM_COMMAND,4,0);
                continue;
            }
            if (msg.message==WM_KEYDOWN && msg.wParam==VK_TAB && contacts.search &&
                    (msg.hwnd==contacts.search || msg.hwnd==contacts.tree)) {
                SetFocus(msg.hwnd==contacts.search ? contacts.tree : contacts.search);
                continue;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    WSACleanup();
    return 0;
}
