#pragma once
#include "messenger_art.h"

namespace messenger {

// The name and password boxes. The offline sample shows a fixed name and a static password placeholder
// without an editable buffer or input handler. With a server they are real.
inline void passportFields(HWND w,const std::string &account,bool online) {
    for (int n : {3001,3002}) if (auto old=GetDlgItem(w,n)) DestroyWindow(old);
    auto add=[&](int n,const wchar_t *kind,const std::string &text,DWORD flags,int label,int y) {
        auto h=CreateWindowExW(0,kind,wide(text).c_str(),WS_CHILD|WS_VISIBLE|WS_BORDER|flags,130,y,163,21,w,id(n),
                               GetModuleHandle(nullptr),nullptr);
        SendMessage(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
        SetWindowPos(h,GetDlgItem(w,label),0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); // Tab order
        SendMessage(h,EM_SETLIMITTEXT,129,0);
    };
    add(3001,L"EDIT",account,WS_TABSTOP|ES_AUTOHSCROLL|(online ? 0 : ES_READONLY),3015,12);
    if (online) add(3002,L"EDIT","",WS_TABSTOP|ES_AUTOHSCROLL|ES_PASSWORD,3016,93);
    else add(3002,L"STATIC","",WS_DISABLED,3016,93);
    ShowWindow(GetDlgItem(w,3017),online ? SW_HIDE : SW_SHOW);
}

// The English 5.0 and 6.2 dialog 201 templates both measure 275 x 119
// dialog units. Use fixed 96-DPI control positions like the contact view.
inline void passportControls(HWND w,const char *account,bool serverOption) {
    auto add=[&](int n,const char *kind,const char *text,DWORD flags,int x,int y,int width,int height=18) {
        auto h=child(w,n,kind,text,flags);
        SendMessage(h,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
        MoveWindow(h,x,y,width,height,TRUE);
    };
    auto text=[&](const char *s,int x,int y,int width,DWORD flags=0) {
        add(-1,"STATIC",s,flags,x,y,width);
    };
    add(3015,"STATIC","Sign-in &name:",SS_RIGHT,5,15,120);
    add(3017,"STATIC","Offline sample",0,300,15,110);
    text("Examples:",56,40,69,SS_RIGHT);
    text("name_123@hotmail.com",130,40,160);
    text("myname@msn.com",130,56,160);
    text("example@passport.com",130,72,160);
    text("Need a Passport?",296,54,119,SS_CENTER|WS_DISABLED);
    text("Get one here",296,71,119,SS_CENTER|WS_DISABLED);
    add(3016,"STATIC","&Password:",SS_RIGHT,7,96,118);
    add(3010,"BUTTON","Remember my name and password on this computer",
        WS_DISABLED|BS_CHECKBOX,11,124,389);
    add(3011,"STATIC","",SS_ETCHEDHORZ,10,151,396,2);
    add(3,"BUTTON","Forgot your password?",WS_DISABLED,10,165,141,24);
    if (serverOption) add(3012,"BUTTON","&Server...",WS_TABSTOP,157,165,80,24);
    add(serverOption ? 3004 : IDOK,"BUTTON","OK",WS_TABSTOP|BS_DEFPUSHBUTTON,247,165,76,24);
    add(serverOption ? 3005 : IDCANCEL,"BUTTON","Cancel",WS_TABSTOP,329,165,76,24);
    passportFields(w,account,false);
}

inline INT_PTR CALLBACK passportProc(HWND w,UINT msg,WPARAM wp,LPARAM) {
    if (msg==WM_INITDIALOG) {
        SetWindowTextA(w,"Sign in to .NET Messenger Service");
        RECT r{0,0,420,201},owner{};
        AdjustWindowRectEx(&r,GetWindowLong(w,GWL_STYLE),FALSE,GetWindowLong(w,GWL_EXSTYLE));
        GetWindowRect(GetWindow(w,GW_OWNER),&owner);
        int x=owner.right+18,y=owner.top+85;
        MONITORINFO mi{}; mi.cbSize=sizeof(mi);
        GetMonitorInfo(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&mi);
        int width=r.right-r.left,height=r.bottom-r.top;
        if (x+width>mi.rcWork.right) x=mi.rcWork.right-width;
        if (y+height>mi.rcWork.bottom) y=mi.rcWork.bottom-height;
        SetWindowPos(w,nullptr,x,y,width,height,SWP_NOZORDER);
        passportControls(w,"vespera@example.invalid",false);
        SetFocus(GetDlgItem(w,IDOK));
        return FALSE;
    }
    if (msg==WM_COMMAND && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL)) {
        EndDialog(w,LOWORD(wp));
        return TRUE;
    }
    if (msg==WM_CLOSE) { EndDialog(w,IDCANCEL);return TRUE; }
    return FALSE;
}

inline bool passportDialog(HWND owner) {
    // An empty standard template with zero menu, class and title fields.
    alignas(DWORD) WORD storage[32]{};
    auto *dialog=reinterpret_cast<DLGTEMPLATE *>(storage);
    dialog->style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME;
    dialog->cx=275;dialog->cy=119;
    return DialogBoxIndirectParamA(GetModuleHandle(nullptr),dialog,owner,passportProc,0)==IDOK;
}
} // namespace messenger
