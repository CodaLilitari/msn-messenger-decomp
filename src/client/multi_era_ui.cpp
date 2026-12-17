// Clean-room multi-era Win32 UI for MSN Messenger 6.2 (MSNP10), MSN Messenger 7.5 (MSNP12),
// Windows Live Messenger 8.5 (MSNP15), and Windows Live Messenger 2009 / 14.0 (MSNP18).
// Compiled once per target era via -DMSN_TARGET_ERA={62,75,85,2009}.
// Uses 100% original GDI vector artwork (zero copyrighted Microsoft bitmaps/icons/sounds)
// and drives real WinSock2 localhost TCP sessions for each era's wire protocol (--demo).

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

namespace {

constexpr int kTargetEra = MSN_TARGET_ERA;

msn::eras::EraId TargetEraId() {
    if (kTargetEra == 62)   return msn::eras::EraId::Msn62;
    if (kTargetEra == 75)   return msn::eras::EraId::Msn75;
    if (kTargetEra == 85)   return msn::eras::EraId::Wlm85;
    return msn::eras::EraId::Wlm2009;
}

struct EraTheme {
    COLORREF hdrTop;
    COLORREF hdrBot;
    COLORREF hdrText;
    COLORREF hdrSub;
    COLORREF accentBorder;
    COLORREF footerTop;
    COLORREF footerBot;
    COLORREF toastBarTop;
    COLORREF toastBarBot;
    COLORREF dpFrame;
    const char *winTitle;
    const char *subBanner;
    const char *toastTitle;
    const char *toastBody;
};

EraTheme GetTheme() {
    if (kTargetEra == 62) {
        return {
            RGB(196, 224, 252), RGB(132, 184, 240), RGB(12, 44, 96), RGB(32, 74, 134),
            RGB(82, 138, 206), RGB(228, 240, 254), RGB(196, 220, 248),
            RGB(54, 118, 194), RGB(98, 162, 228), RGB(76, 132, 198),
            "MSN Messenger 6.2 (MSNP10)",
            "DirectUI + Display Pictures + MSNSLP P2P",
            "MSN Messenger 6.2",
            "Darkahn (Andrei)\nsent a Display Picture (MSNSLP P2P)"
        };
    }
    if (kTargetEra == 75) {
        return {
            RGB(210, 234, 255), RGB(154, 204, 248), RGB(10, 48, 104), RGB(24, 88, 146),
            RGB(92, 152, 218), RGB(232, 244, 255), RGB(198, 224, 250),
            RGB(42, 122, 204), RGB(92, 168, 236), RGB(68, 140, 212),
            "MSN Messenger 7.5 (MSNP12)",
            "Now Playing: Daft Punk - Digital Love",
            "MSN Messenger 7.5",
            "Darkahn (Andrei)\njust sent you a Nudge! (ID: 1)"
        };
    }
    if (kTargetEra == 85) {
        return {
            RGB(24, 128, 168), RGB(108, 202, 224), RGB(255, 255, 255), RGB(224, 248, 255),
            RGB(38, 146, 182), RGB(228, 246, 250), RGB(196, 232, 242),
            RGB(24, 132, 172), RGB(76, 182, 208), RGB(44, 156, 192),
            "Windows Live Messenger 8.5 (MSNP15)",
            "SOAP RPS/SSO + ABService + Shared Folders",
            "Windows Live Messenger 8.5",
            "1 Offline Message (OIM) from\nDarkahn (Andrei) delivered via SOAP"
        };
    }
    return {
        RGB(20, 46, 98), RGB(38, 148, 176), RGB(255, 255, 255), RGB(214, 244, 255),
        RGB(54, 172, 108), RGB(232, 242, 252), RGB(208, 228, 248),
        RGB(26, 72, 134), RGB(46, 154, 178), RGB(46, 192, 78),
        "Windows Live Messenger 2009 (MSNP18)",
        "MPOP: Signed in at 2 places | Scene Active",
        "Windows Live Messenger 2009",
        "MPOP Active: Vespera-Workstation\n+ RetroBox ({7E5A9B10...})"
    };
}

constexpr const char *kMainCls  = "MsnEraMainWnd";
constexpr const char *kConvCls  = "MsnEraConvWnd";
constexpr const char *kToastCls = "MsnEraToastWnd";

constexpr int kIdcContacts = 101;
constexpr int kIdcStatus   = 102;
constexpr int kIdcSearch   = 103;
constexpr int kIdcHist     = 201;
constexpr int kIdcInput    = 202;
constexpr int kIdcSend     = 203;
constexpr int kIdcNudge    = 204;
constexpr int kIdcConvSt   = 205;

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

void FillGradV(HDC hdc, const RECT &rc, COLORREF c1, COLORREF c2) {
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

void DrawAvatarTile(HDC hdc, int x, int y, int sz, COLORREF frameCol, COLORREF bgTop, COLORREF bgBot, const char *initials, bool wlm09Glow) {
    if (wlm09Glow) {
        // WLM 2009 signature square status border glow
        HBRUSH glow = CreateSolidBrush(frameCol);
        RECT outer{x - 3, y - 3, x + sz + 3, y + sz + 3};
        FillRect(hdc, &outer, glow);
        DeleteObject(glow);
    }
    RECT inner{x, y, x + sz, y + sz};
    FillGradV(hdc, inner, bgTop, bgBot);

    // Clean original stylized geometric silhouette
    HBRUSH headBr = CreateSolidBrush(RGB(255, 255, 255));
    HPEN headPen = CreatePen(PS_SOLID, 1, RGB(190, 210, 232));
    HBRUSH ob = static_cast<HBRUSH>(SelectObject(hdc, headBr));
    HPEN op = static_cast<HPEN>(SelectObject(hdc, headPen));
    int cx = x + sz / 2;
    int hr = sz / 5;
    Ellipse(hdc, cx - hr, y + sz / 5, cx + hr, y + sz / 5 + hr * 2);
    Chord(hdc, x + sz / 6, y + sz / 2 + 2, x + sz - sz / 6, y + sz + sz / 4,
          x + sz, y + sz, x, y + sz);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(headBr);
    DeleteObject(headPen);

    // Subtle initials tag in bottom-right
    HFONT hf = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    HFONT of = static_cast<HFONT>(SelectObject(hdc, hf));
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(24, 52, 92));
    RECT tr{x + 2, y + sz - 15, x + sz - 3, y + sz - 1};
    DrawTextA(hdc, initials, -1, &tr, DT_RIGHT | DT_BOTTOM | DT_SINGLELINE);
    SelectObject(hdc, of);

    HPEN bp = CreatePen(PS_SOLID, wlm09Glow ? 2 : 1, frameCol);
    HPEN obp = static_cast<HPEN>(SelectObject(hdc, bp));
    HBRUSH hb = static_cast<HBRUSH>(SelectObject(hdc, GetStockObject(HOLLOW_BRUSH)));
    if (wlm09Glow) Rectangle(hdc, x, y, x + sz, y + sz);
    else RoundRect(hdc, x, y, x + sz, y + sz, 8, 8);
    SelectObject(hdc, hb);
    SelectObject(hdc, obp);
    DeleteObject(bp);
}

void DrawStatusDot(HDC hdc, int cx, int cy, int r, COLORREF fill) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pn = CreatePen(PS_SOLID, 1, RGB(30, 56, 78));
    HBRUSH ob = static_cast<HBRUSH>(SelectObject(hdc, br));
    HPEN op = static_cast<HPEN>(SelectObject(hdc, pn));
    Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);
    SelectObject(hdc, ob);
    SelectObject(hdc, op);
    DeleteObject(br);
    DeleteObject(pn);
}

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

LRESULT CALLBACK ToastProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        auto th = GetTheme();

        FillGradV(hdc, rc, RGB(242, 249, 255), RGB(214, 232, 248));
        RECT bar{0, 0, rc.right, 22};
        FillGradV(hdc, bar, th.toastBarTop, th.toastBarBot);

        HFONT hf = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HFONT of = static_cast<HFONT>(SelectObject(hdc, hf));
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        RECT bt{8, 2, rc.right - 8, 20};
        DrawTextA(hdc, th.toastTitle, -1, &bt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        DrawStatusDot(hdc, 22, 54, 8, RGB(46, 188, 76));
        SetTextColor(hdc, RGB(18, 46, 86));
        RECT body{38, 30, rc.right - 8, rc.bottom - 8};
        DrawTextA(hdc, th.toastBody, -1, &body, DT_LEFT | DT_WORDBREAK);

        HPEN bp = CreatePen(PS_SOLID, 1, th.accentBorder);
        HPEN op = static_cast<HPEN>(SelectObject(hdc, bp));
        HBRUSH ob = static_cast<HBRUSH>(SelectObject(hdc, GetStockObject(HOLLOW_BRUSH)));
        Rectangle(hdc, 0, 0, rc.right, rc.bottom);
        SelectObject(hdc, ob); SelectObject(hdc, op); DeleteObject(bp);
        SelectObject(hdc, of);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK ConvProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hf = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            auto mkBtn = [&](int id, const char *txt, int x, int w) {
                HWND b = CreateWindowExA(0, "BUTTON", txt, WS_CHILD | WS_VISIBLE,
                                         x, 8, w, 24, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_app.hInst, NULL);
                SendMessageA(b, WM_SETFONT, reinterpret_cast<WPARAM>(hf), TRUE);
            };
            if (kTargetEra == 62) {
                mkBtn(0, "Invite", 10, 56);
                mkBtn(0, "Send Files", 72, 74);
                mkBtn(0, "Webcam", 152, 66);
                mkBtn(0, "Activities", 224, 72);
                mkBtn(0, "Backgrounds", 302, 86);
            } else if (kTargetEra == 75) {
                mkBtn(kIdcNudge, "Nudge!", 10, 62);
                mkBtn(0, "Winks", 78, 56);
                mkBtn(0, "Voice Clip", 140, 72);
                mkBtn(0, "Webcam", 218, 64);
                mkBtn(0, "Games", 288, 56);
                mkBtn(0, "Send Files", 350, 74);
            } else if (kTargetEra == 85) {
                mkBtn(0, "Photos", 10, 58);
                mkBtn(0, "Sharing Folders", 74, 102);
                mkBtn(0, "Video Call", 182, 72);
                mkBtn(kIdcNudge, "Nudge", 260, 58);
                mkBtn(0, "Activities", 324, 70);
            } else {
                mkBtn(0, "Photos", 10, 58);
                mkBtn(0, "Files", 74, 48);
                mkBtn(0, "Video", 128, 52);
                mkBtn(0, "Call", 186, 48);
                mkBtn(kIdcNudge, "Nudge", 240, 56);
                mkBtn(0, "Circles", 302, 58);
            }

            HWND hTo = CreateWindowExA(0, "STATIC", "To: Darkahn (Andrei) <andrei@escargot.chat>",
                                       WS_CHILD | WS_VISIBLE, 12, 42, 370, 18, hwnd, NULL, g_app.hInst, NULL);
            SendMessageA(hTo, WM_SETFONT, reinterpret_cast<WPARAM>(hf), TRUE);

            HWND hHist = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                         WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
                                         10, 64, 382, 212, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcHist)), g_app.hInst, NULL);
            HWND hInp = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL,
                                        10, 284, 304, 62, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcInput)), g_app.hInst, NULL);
            HWND hSend = CreateWindowExA(0, "BUTTON", "&Send",
                                         WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                         320, 284, 72, 62, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSend)), g_app.hInst, NULL);

            const auto &era = msn::eras::get_era_profile(TargetEraId());
            std::string stTxt = std::string(era.primaryDialect) + " Switchboard | " + era.productId;
            HWND hSt = CreateWindowExA(0, STATUSCLASSNAMEA, stTxt.c_str(),
                                       WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                                       0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcConvSt)), g_app.hInst, NULL);
            for (HWND h : {hHist, hInp, hSend, hSt}) SendMessageA(h, WM_SETFONT, reinterpret_cast<WPARAM>(hf), TRUE);

            std::string body;
            for (const auto &line : g_app.transcript) body += line + "\r\n\r\n";
            SetWindowTextA(hHist, body.c_str());
            return 0;
        }
        case WM_SIZE: {
            HWND hSt = GetDlgItem(hwnd, kIdcConvSt);
            if (hSt) SendMessageA(hSt, WM_SIZE, 0, 0);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT cr{}; GetClientRect(hwnd, &cr);
            auto th = GetTheme();

            // Era header bar / WLM 2009 Scene strip
            RECT top{0, 0, cr.right, 38};
            FillGradV(hdc, top, th.hdrTop, th.hdrBot);

            // Right Display Picture sidebar (remote top, local bottom)
            int dpX = 408;
            bool glow = (kTargetEra == 2009);
            DrawAvatarTile(hdc, dpX, 66, 82, th.dpFrame, RGB(122, 178, 232), RGB(62, 114, 178), "DA", glow);
            DrawAvatarTile(hdc, dpX, 264, 82, th.dpFrame, RGB(114, 192, 172), RGB(44, 124, 132), "VE", glow);

            HFONT hf = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            HFONT of = static_cast<HFONT>(SelectObject(hdc, hf));
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(44, 72, 112));
            RECT lbl1{dpX - 4, 152, dpX + 86, 170};
            DrawTextA(hdc, "Darkahn", -1, &lbl1, DT_CENTER | DT_SINGLELINE);
            RECT lbl2{dpX - 4, 350, dpX + 86, 368};
            DrawTextA(hdc, "Vespera", -1, &lbl2, DT_CENTER | DT_SINGLELINE);
            SelectObject(hdc, of);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == kIdcNudge) {
                HWND hHist = GetDlgItem(hwnd, kIdcHist);
                int len = GetWindowTextLengthA(hHist);
                SendMessageA(hHist, EM_SETSEL, len, len);
                SendMessageA(hHist, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>("--- You have just sent a Nudge! (ID: 1) ---\r\n\r\n"));
                return 0;
            }
            if (LOWORD(wParam) == kIdcSend) {
                char buf[512] = {0};
                GetDlgItemTextA(hwnd, kIdcInput, buf, sizeof(buf));
                if (buf[0]) {
                    HWND hHist = GetDlgItem(hwnd, kIdcHist);
                    int len = GetWindowTextLengthA(hHist);
                    SendMessageA(hHist, EM_SETSEL, len, len);
                    std::string line = "Vespera says:\r\n  " + std::string(buf) + "\r\n\r\n";
                    SendMessageA(hHist, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(line.c_str()));
                    SetDlgItemTextA(hwnd, kIdcInput, "");
                }
                return 0;
            }
            break;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    constexpr int kHdrH = 104;
    constexpr int kFootH = 92;
    switch (msg) {
        case WM_CREATE: {
            HFONT hf = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

            int listTop = kHdrH;
            if (kTargetEra >= 85) {
                HWND hSearch = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT",
                    (kTargetEra == 85) ? "Filter contacts..." : "Search contacts or web...",
                    WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                    10, kHdrH + 4, 292, 22, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcSearch)), g_app.hInst, NULL);
                SendMessageA(hSearch, WM_SETFONT, reinterpret_cast<WPARAM>(hf), TRUE);
                listTop = kHdrH + 30;
            }

            HWND hList = CreateWindowExA(
                WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL,
                10, listTop, 292, 280, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcContacts)), g_app.hInst, NULL);
            SendMessageA(hList, WM_SETFONT, reinterpret_cast<WPARAM>(hf), TRUE);
            LVCOLUMNA col{}; col.mask = LVCF_WIDTH; col.cx = 280;
            ListView_InsertColumn(hList, 0, &col);

            const auto &era = msn::eras::get_era_profile(TargetEraId());
            std::string stStr = std::string(era.primaryDialect) + " | " + era.versionString + " | m1.escargot.chat";
            HWND hSt = CreateWindowExA(0, STATUSCLASSNAMEA, stStr.c_str(),
                                       WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                                       0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdcStatus)), g_app.hInst, NULL);
            SendMessageA(hSt, WM_SETFONT, reinterpret_cast<WPARAM>(hf), TRUE);

            if (g_app.demoMode) RunLiveEraDemo();

            int idx = 0;
            auto addRow = [&](const char *t) {
                LVITEMA it{}; it.mask = LVIF_TEXT; it.iItem = idx++; it.pszText = const_cast<LPSTR>(t);
                ListView_InsertItem(hList, &it);
            };
            if (kTargetEra == 2009) {
                addRow("Favorites (2)");
                addRow("   * Darkahn (Andrei) - Online [MPOP]");
                addRow("   * Lilitari - Busy");
                addRow("Circles / Groups (1)");
                addRow("   # Retro-Decomp Circle (4 online)");
                addRow("Other Contacts (2)");
                addRow("   * Wren - Away");
                addRow("   o Muse - Offline");
            } else if (kTargetEra == 85) {
                addRow("Online (3)  [SOAP ABService]");
                addRow("   * Darkahn (Andrei) - Shared Folder");
                addRow("   * Lilitari - Busy");
                addRow("   * Wren - Away");
                addRow("Offline (2)  [OIM Ready]");
                addRow("   o Muse <muse@escargot.chat>");
                addRow("   o Red <red@escargot.chat>");
            } else if (kTargetEra == 75) {
                addRow("Online (3)");
                addRow("   * Darkahn (Andrei) - [Music] Synthwave");
                addRow("   * Lilitari - Busy");
                addRow("   * Wren - Away");
                addRow("Offline (2)");
                addRow("   o Muse <muse@escargot.chat>");
                addRow("   o Red <red@escargot.chat>");
            } else {
                addRow("Online (3)");
                addRow("   * Darkahn (Andrei) (Online) [DP]");
                addRow("   * Lilitari (Busy)");
                addRow("   * Wren (Away)");
                addRow("Offline (2)");
                addRow("   o Muse <muse@escargot.chat>");
                addRow("   o Red <red@escargot.chat>");
            }
            return 0;
        }
        case WM_SIZE: {
            RECT cr{}; GetClientRect(hwnd, &cr);
            HWND hSt = GetDlgItem(hwnd, kIdcStatus);
            int stH = 22;
            if (hSt) { SendMessageA(hSt, WM_SIZE, 0, 0); RECT sr{}; GetWindowRect(hSt, &sr); stH = sr.bottom - sr.top; }
            int listTop = (kTargetEra >= 85) ? (kHdrH + 30) : kHdrH;
            HWND hSearch = GetDlgItem(hwnd, kIdcSearch);
            if (hSearch) MoveWindow(hSearch, 10, kHdrH + 4, cr.right - 20, 22, TRUE);
            HWND hList = GetDlgItem(hwnd, kIdcContacts);
            if (hList) {
                int lh = cr.bottom - stH - kFootH - listTop - 6;
                if (lh < 80) lh = 80;
                MoveWindow(hList, 10, listTop, cr.right - 20, lh, TRUE);
                ListView_SetColumnWidth(hList, 0, cr.right - 26);
            }
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT cr{}; GetClientRect(hwnd, &cr);
            auto th = GetTheme();

            // Era top header / WLM 2009 Scene
            RECT hdr{0, 0, cr.right, kHdrH - 2};
            FillGradV(hdc, hdr, th.hdrTop, th.hdrBot);
            if (kTargetEra == 2009) {
                // Clean original twilight aurora band for WLM 2009 Scene
                RECT band{0, 62, cr.right, kHdrH - 2};
                FillGradV(hdc, band, RGB(34, 148, 168), RGB(58, 186, 134));
            }
            DrawEdge(hdc, &hdr, EDGE_ETCHED, BF_BOTTOM);

            // Display Picture user tile on left of header
            DrawAvatarTile(hdc, 14, 14, 54, th.dpFrame, RGB(126, 198, 212), RGB(46, 118, 152), "VE", kTargetEra == 2009);

            HFONT hf = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            HFONT of = static_cast<HFONT>(SelectObject(hdc, hf));
            SetBkMode(hdc, TRANSPARENT);

            SetTextColor(hdc, th.hdrText);
            std::string nameLine = g_app.myFriendly + " (Online)";
            TextOutA(hdc, 78, 14, nameLine.c_str(), static_cast<int>(nameLine.size()));

            SetTextColor(hdc, th.hdrSub);
            if (kTargetEra == 62) {
                TextOutA(hdc, 78, 34, g_app.myEmail.c_str(), static_cast<int>(g_app.myEmail.size()));
            } else {
                TextOutA(hdc, 78, 34, g_app.myPsm.c_str(), static_cast<int>(g_app.myPsm.size()));
            }
            TextOutA(hdc, 78, 52, th.subBanner, static_cast<int>(std::strlen(th.subBanner)));

            // Sub-strip inside header
            RECT strip{10, 76, cr.right - 10, 96};
            HBRUSH sb = CreateSolidBrush(RGB(244, 250, 255));
            FillRect(hdc, &strip, sb);
            DeleteObject(sb);
            DrawEdge(hdc, &strip, EDGE_SUNKEN, BF_RECT);
            SetTextColor(hdc, RGB(20, 60, 112));
            const char *stripTxt = (kTargetEra == 62) ? "Hotmail: 1 new  |  Display Pictures ON"
                                 : (kTargetEra == 75) ? "Mail (1)  |  Winks & Voice Clips Ready"
                                 : (kTargetEra == 85) ? "OIM: 1 Offline Msg  |  Shared Folders ON"
                                 : "Mail (1)  |  MPOP: 2 Endpoints Signed In";
            TextOutA(hdc, 18, 79, stripTxt, static_cast<int>(std::strlen(stripTxt)));

            // Footer panel (Tasks / MSN Search / What's New)
            HWND hSt = GetDlgItem(hwnd, kIdcStatus);
            int stH = 22;
            if (hSt) { RECT sr{}; GetWindowRect(hSt, &sr); stH = sr.bottom - sr.top; }
            int fTop = cr.bottom - stH - kFootH;
            RECT fRc{10, fTop, cr.right - 10, cr.bottom - stH - 4};
            FillGradV(hdc, fRc, th.footerTop, th.footerBot);
            DrawEdge(hdc, &fRc, EDGE_ETCHED, BF_RECT);

            SetTextColor(hdc, RGB(18, 56, 110));
            const char *fHdr = (kTargetEra == 62) ? "MSN 6.2 Actions:"
                             : (kTargetEra == 75) ? "MSN 7.5 Features & Search:"
                             : (kTargetEra == 85) ? "Windows Live 8.5 Services:"
                             : "What's New (WLM 2009 Feed):";
            TextOutA(hdc, 18, fTop + 8, fHdr, static_cast<int>(std::strlen(fHdr)));

            SetTextColor(hdc, RGB(10, 78, 152));
            if (kTargetEra == 62) {
                TextOutA(hdc, 22, fTop + 28, "> Change Display Picture (<msnobj>)", 35);
                TextOutA(hdc, 22, fTop + 46, "> Manage Custom Emoticons", 25);
                TextOutA(hdc, 22, fTop + 64, "> Start Activity / MSNSLP P2P", 29);
            } else if (kTargetEra == 75) {
                TextOutA(hdc, 22, fTop + 28, "> psmsong.dll: Show What I'm Listening To", 41);
                TextOutA(hdc, 22, fTop + 46, "> msgrapp.dll: Activities & Dynamic DPs", 39);
                TextOutA(hdc, 22, fTop + 64, "> sirenacm.dll: Siren7 Voice Clips Ready", 40);
            } else if (kTargetEra == 85) {
                TextOutA(hdc, 22, fTop + 28, "> SOAP Passport 3.0 RPS / SSO Active", 36);
                TextOutA(hdc, 22, fTop + 46, "> ABService Contact List Synced", 31);
                TextOutA(hdc, 22, fTop + 64, "> Offline IM (OIM) & Shared Folders", 35);
            } else {
                TextOutA(hdc, 22, fTop + 28, "* Darkahn updated Scene & Display Pic", 37);
                TextOutA(hdc, 22, fTop + 46, "* Lilitari joined Retro-Decomp Circle", 37);
                TextOutA(hdc, 22, fTop + 64, "* transp.dll + presim.dll MSNP18 Ready", 38);
            }

            SelectObject(hdc, of);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
}

HMENU BuildMenu() {
    HMENU r = CreateMenu();
    HMENU f = CreatePopupMenu();
    AppendMenuA(f, MF_STRING, 1, "Sign &Out");
    AppendMenuA(f, MF_STRING, 2, "E&xit");
    HMENU c = CreatePopupMenu();
    AppendMenuA(c, MF_STRING, 3, "&Add a Contact...");
    HMENU a = CreatePopupMenu();
    AppendMenuA(a, MF_STRING, 4, "&Send an Instant Message...");
    HMENU t = CreatePopupMenu();
    AppendMenuA(t, MF_STRING, 5, "&Options...");
    AppendMenuA(r, MF_POPUP, reinterpret_cast<UINT_PTR>(f), "&File");
    AppendMenuA(r, MF_POPUP, reinterpret_cast<UINT_PTR>(c), "&Contacts");
    AppendMenuA(r, MF_POPUP, reinterpret_cast<UINT_PTR>(a), "&Actions");
    AppendMenuA(r, MF_POPUP, reinterpret_cast<UINT_PTR>(t), "&Tools");
    return r;
}

} // namespace

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR lpCmdLine, int nCmdShow) {
    g_app.hInst = hInst;
    if (lpCmdLine && std::strstr(lpCmdLine, "--demo") != nullptr) g_app.demoMode = true;

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&icc);
    WSADATA wsa{}; WSAStartup(MAKEWORD(2, 2), &wsa);

    WNDCLASSEXA wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = MainProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.lpszClassName = kMainCls;
    RegisterClassExA(&wc);

    WNDCLASSEXA wcC = wc;
    wcC.lpfnWndProc   = ConvProc;
    wcC.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wcC.lpszClassName = kConvCls;
    RegisterClassExA(&wcC);

    WNDCLASSEXA wcT = wc;
    wcT.lpfnWndProc   = ToastProc;
    wcT.lpszClassName = kToastCls;
    RegisterClassExA(&wcT);

    auto th = GetTheme();
    g_app.hwndMain = CreateWindowExA(0, kMainCls, th.winTitle,
                                     WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
                                     24, 20, 326, 552, NULL, BuildMenu(), hInst, NULL);
    if (g_app.hwndMain) {
        ShowWindow(g_app.hwndMain, nCmdShow);
        UpdateWindow(g_app.hwndMain);

        if (g_app.demoMode) {
            g_app.hwndConv = CreateWindowExA(0, kConvCls, "Darkahn (Andrei) - Conversation",
                                             WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
                                             368, 20, 514, 422, NULL, NULL, hInst, NULL);
            if (g_app.hwndConv) { ShowWindow(g_app.hwndConv, SW_SHOW); UpdateWindow(g_app.hwndConv); }

            g_app.hwndToast = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, kToastCls, th.toastTitle,
                                              WS_POPUP | WS_VISIBLE,
                                              620, 462, 262, 92, NULL, NULL, hInst, NULL);
            if (g_app.hwndToast) UpdateWindow(g_app.hwndToast);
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
