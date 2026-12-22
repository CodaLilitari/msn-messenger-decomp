#pragma once

// The 5.0 sign-in dialog 201 with the project's Server section. It is a window of its own, so the
// contact list stays usable. Without a server it is the offline sample.
#include "connection.h"
#include "passport_dialog.h"
#include <functional>

namespace messenger {

struct SignOnForm {
    static constexpr int nameId=3001,passwordId=3002,serverId=3003,okId=3004,cancelId=3005,expandId=3012,
                         serverLabel=3013,passportId=3018,passportLabel=3019,noteId=3020,hintId=3021;
    static constexpr int closedHeight=201,openHeight=318;
    static constexpr const wchar_t *className=L"MSNSignOnDlgClass";

    HWND window=nullptr;
    Connection connection;
    bool online=false; // Whether the boxes can be filled in
    std::string sample="vespera@escargot.chat";
    std::function<void(const std::string &name,std::string password)> signIn;

    void registerClass(HINSTANCE instance) {
        WNDCLASSEXW wc{};
        wc.cbSize=sizeof(wc);
        wc.hIconSm=windowIcon();
        wc.lpfnWndProc=proc;
        wc.hInstance=instance;
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
        wc.lpszClassName=className;
        RegisterClassExW(&wc);
    }

    void open(HWND owner,int x,int y) {
        if (window) { SetForegroundWindow(window); return; }
        window=CreateWindowExW(WS_EX_DLGMODALFRAME,className,L"Sign in to .NET Messenger Service",
                               WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_VISIBLE,x,y,431,235,owner,nullptr,
                               GetModuleHandle(nullptr),this);
        if (window) UpdateWindow(window);
    }

    void close() { if (window) DestroyWindow(window); }

    // Keys that belong to this window. A dialog manager handles Tab and the underlined letters.
    bool key(MSG &msg) {
        if (!window || (msg.hwnd!=window && !IsChild(window,msg.hwnd))) return false;
        if (msg.message==WM_KEYDOWN && msg.wParam==VK_ESCAPE) { close(); return true; }
        if (msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN) {
            int button=GetDlgCtrlID(msg.hwnd);
            if (button!=expandId && button!=cancelId) button=okId;
            SendMessage(window,WM_COMMAND,button,0);
            return true;
        }
        return IsDialogMessageW(window,&msg);
    }

private:
    bool expanded() const { return IsWindowVisible(GetDlgItem(window,serverId)); }

    void expand(bool open) {
        RECT frame{},client{};
        GetWindowRect(window,&frame);
        GetClientRect(window,&client);
        SetWindowPos(window,nullptr,0,0,frame.right-frame.left,
                     frame.bottom-frame.top-client.bottom+(open ? openHeight : closedHeight),SWP_NOMOVE|SWP_NOZORDER);
        for (int n : {serverLabel,serverId,passportLabel,passportId,hintId,noteId})
            ShowWindow(GetDlgItem(window,n),open ? SW_SHOW : SW_HIDE);
        SetFocus(GetDlgItem(window,open ? serverId : expandId));
    }

    // Follow the two addresses while they are typed.
    void hint() {
        Connection typed;
        typed.server=trimmed(windowText(GetDlgItem(window,serverId)));
        typed.passport=trimmed(windowText(GetDlgItem(window,passportId)));
        const bool usable=Connection::validServer(typed.server);
        if (usable && !online) { // Never back, or a name that is already typed would be lost
            online=true;
            passportFields(window,connection.account,true);
        }
        std::string text;
        if (!typed.passport.compare(0,7,"http://")) text="This address sends your password without encryption.";
        else if (usable && typed.passport.empty()) text="Empty means "+typed.passportUrl();
        SetDlgItemTextW(window,hintId,wide(text).c_str());
    }

    void complain(int field,const wchar_t *text) {
        if ((field==serverId || field==passportId) && !expanded()) expand(true);
        MessageBoxW(window,text,L"MSN Messenger",MB_OK|MB_ICONINFORMATION);
        SetFocus(GetDlgItem(window,field));
    }

    void accept() {
        const auto server=trimmed(windowText(GetDlgItem(window,serverId)));
        const auto passport=trimmed(windowText(GetDlgItem(window,passportId)));
        if (!server.empty() && !Connection::validServer(server)) {
            complain(serverId,L"Type a server name such as messenger.example.com, with a port if it needs one.");
            return;
        }
        if (!passport.empty() && !Connection::validPassport(passport)) {
            complain(passportId,L"Type a web address that starts with https:// or http://, or leave this empty.");
            return;
        }
        if (server!=connection.server || passport!=connection.passport) {
            connection.server=server;
            connection.passport=passport;
            if (!connection.save())
                MessageBoxW(window,L"The server will be used until you exit. Windows did not let the client save it.",
                            L"MSN Messenger",MB_OK|MB_ICONWARNING);
        }
        if (!connection.online()) { close(); return; } // The offline sample has nothing to sign in to
        const auto name=trimmed(windowText(GetDlgItem(window,nameId)));
        const auto at=name.find('@');
        if (at==std::string::npos || !at || at+1==name.size() ||
            std::any_of(name.begin(),name.end(),[](char c) { return c<=32 || c>126; })) {
            complain(nameId,L"Type your sign-in name as a complete e-mail address, such as name@example.com.");
            return;
        }
        auto password=windowText(GetDlgItem(window,passwordId));
        if (password.empty()) {
            complain(passwordId,L"Type your password.");
            return;
        }
        SetDlgItemTextW(window,passwordId,L"");
        close();
        signIn(name,std::move(password));
    }

    void create() {
        online=connection.online();
        passportControls(window,sample.c_str(),true);
        auto add=[&](int n,const char *kind,const std::string &text,DWORD flags,int x,int y,int width,int height) {
            auto h=child(window,n,kind,text.c_str(),flags);
            SendMessage(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
            MoveWindow(h,x,y,width,height,TRUE);
            ShowWindow(h,SW_HIDE);
        };
        add(serverLabel,"STATIC","S&erver:",SS_RIGHT,7,204,118,18);
        add(serverId,"EDIT",connection.server,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,130,201,275,21);
        add(passportLabel,"STATIC","Pass&port address:",SS_RIGHT,7,230,118,18);
        add(passportId,"EDIT",connection.passport,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,130,227,275,21);
        add(hintId,"STATIC","",SS_RIGHT|SS_NOPREFIX,10,251,395,16);
        add(noteId,"STATIC","Messages travel unencrypted on servers of this kind. Use a password you use nowhere else. "
                            "Leave Server empty for the offline sample.",0,130,271,275,42);
        SendDlgItemMessageW(window,serverId,EM_SETLIMITTEXT,259,0);
        SendDlgItemMessageW(window,passportId,EM_SETLIMITTEXT,500,0);
        if (online) passportFields(window,connection.account,true);
        hint();
        SetFocus(GetDlgItem(window,!online ? okId : connection.account.empty() ? nameId : passwordId));
    }

    static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        auto *form=reinterpret_cast<SignOnForm *>(GetWindowLongPtr(w,GWLP_USERDATA));
        if (msg==WM_NCCREATE) {
            form=static_cast<SignOnForm *>(reinterpret_cast<CREATESTRUCT *>(lp)->lpCreateParams);
            form->window=w;
            SetWindowLongPtr(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(form));
        }
        if (form && msg==WM_CREATE) { form->create(); return 0; }
        if (form && msg==WM_COMMAND) switch (LOWORD(wp)) {
            case expandId: form->expand(!form->expanded()); return 0;
            case okId: form->accept(); return 0;
            case cancelId: form->close(); return 0;
            case serverId: case passportId:
                if (HIWORD(wp)==EN_CHANGE) form->hint();
                return 0;
        }
        if (form && msg==WM_NCDESTROY) form->window=nullptr;
        return DefWindowProcW(w,msg,wp,lp);
    }
};
} // namespace messenger
