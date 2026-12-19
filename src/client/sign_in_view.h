#pragma once
#include "status_menu.h"
#include "passport_dialog.h"

namespace messenger {

// Signed-out contact window. Only fixed synthetic choices reach the roster.
// The password rectangle and unavailable service links are drawings.
struct SignInView {
    static constexpr int submit=733, accountId=734, statusId=45002, leave=735;
    static constexpr int top=era==75 ? 135 : scene ? 125 : 149;
    static constexpr int statusY=top+(scene ? 65 : 90);
    static constexpr int buttonY=era==62 ? 208 : statusY+(scene ? 126 : 107);
    static constexpr int minHeight=era==62 ? 440 : 550;
    bool active=false;
    HWND action=nullptr, account=nullptr, status=nullptr;

    void create(HWND w) {
        constexpr DWORD drop=WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL;
        if (era!=62) {
            account=child(w,accountId,"COMBOBOX","",drop);
            SendMessageA(account,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("vespera@example.invalid"));
            SendMessage(account,CB_SETCURSEL,0,0);
            status=child(w,statusId,"COMBOBOX","",drop);
            for (auto &choice : statusMenu.choices) {
                std::string text=choice.label;
                text.erase(text.find('&'),1);
                SendMessageA(status,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));
            }
            SendMessage(status,CB_SETCURSEL,0,0);
        }
        action=child(w,submit,"BUTTON",live ? "&Sign in" : "&Sign In",WS_TABSTOP|BS_DEFPUSHBUTTON);
    }

    void layout(int w,int h) {
        const int shift=std::max(0,std::min(40,(h-510)/4));
        if (account) {
            int width=era==75 ? 175 : 226,x=(w-width)/2;
            MoveWindow(account,x,top+(scene ? 0 : 17)+shift,width,96,TRUE);
            int offset=live ? 68 : 44;
            MoveWindow(status,x+offset,statusY+shift,width-offset,194,TRUE);
        }
        MoveWindow(action,(w-96)/2,buttonY+shift,96,28,TRUE);
    }

    void toggle(HWND w,bool show) {
        if (show && !action) create(w);
        active=show;
        for (auto h : {account,status,action}) if (h) ShowWindow(h,show ? SW_SHOW : SW_HIDE);
        auto bar=GetMenu(w),file=GetSubMenu(bar,0);
        EnableMenuItem(file,submit,MF_BYCOMMAND|(show ? MF_ENABLED : MF_GRAYED));
        EnableMenuItem(file,leave,MF_BYCOMMAND|(show ? MF_GRAYED : MF_ENABLED));
        EnableMenuItem(file,3,MF_BYPOSITION|(show ? MF_GRAYED : MF_ENABLED));
        for (int i : {1,2}) EnableMenuItem(bar,i,MF_BYPOSITION|(show ? MF_GRAYED : MF_ENABLED));
        DrawMenuBar(w);
        if (show) {
            RECT r{};GetWindowRect(w,&r);
            if (r.bottom-r.top<minHeight && !IsZoomed(w))
                SetWindowPos(w,nullptr,0,0,r.right-r.left,minHeight,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
            GetClientRect(w,&r);
            layout(r.right,r.bottom);
            if (status) SendMessage(status,CB_SETCURSEL,0,0);
            SetFocus(action);
        }
        InvalidateRect(w,nullptr,TRUE);
    }

    bool confirm(HWND w) const {
        if (era==62 && !passportDialog(w)) return false;
        auto i=status ? SendMessage(status,CB_GETCURSEL,0,0) : 0;
        if (i<0 || size_t(i)>=statusMenu.choices.size()) return false;
        statusMenu.set(statusMenu.choices[i].state);
        return true;
    }

    bool key(HWND w,const MSG &msg) const {
        if (!active || (msg.hwnd!=w && !IsChild(w,msg.hwnd))) return false;
        if (msg.message==WM_SYSKEYDOWN && msg.wParam=='S') {
            SendMessage(w,WM_COMMAND,submit,0);
            return true;
        }
        if (msg.message!=WM_KEYDOWN) return false;
        if (msg.wParam==VK_TAB) {
            SetFocus(GetNextDlgTabItem(w,msg.hwnd,GetKeyState(VK_SHIFT)<0));
            return true;
        }
        if (msg.wParam==VK_RETURN) {
            if ((msg.hwnd==status || msg.hwnd==account) && SendMessage(msg.hwnd,CB_GETDROPPEDSTATE,0,0))
                return false;
            SendMessage(w,WM_COMMAND,submit,0);
            return true;
        }
        return false;
    }

    void paint(HDC dc,int w,int h) const {
        const int shift=std::max(0,std::min(40,(h-510)/4));
        const auto muted=RGB(84,103,127);
        auto centered=[&](int y,const char *s,COLORREF c,HFONT f) {
            label(dc,{3,y,w-3,y+19},s,c,f,DT_CENTER);
        };
        fill(dc,{0,0,w,h},white);
        if (!live) {
            // 7.5 UIFILE 947 specifies a 200-pixel top gradient and PNG 735.
            auto end=RGB(203,216,239);
            gradient(dc,{0,0,w,200},white,end);
            gradient(dc,{0,200,w,h},end,white);
            artwork.watermark.draw(dc,w-149,h-153,141,132);
        }
        if (era==62) {
            if (!artwork.logo.drawNative(dc,w/2-36,26))
                label(dc,{w/2-60,12,w/2-5,40},"msn",ink,fonts().title);
            label(dc,{w/2-7,12,w-5,40},"Messenger",ink,fonts().bold);
            buddy(dc,w/2-45,63+shift,70,Online);
            buddy(dc,w/2-2,79+shift,57,Away);
            centered(167+shift,"Click below to sign in:",ink,fonts().body);
            centered(242+shift,"vespera@example.invalid",ink,fonts().body);
            centered(267+shift,"Offline sample only",muted,fonts().body);
            centered(h-46,"Sign in with a different account",muted,fonts().link);
            return;
        }
        const int width=era==75 ? 175 : 226,x=(w-width)/2;
        const int y=top+shift,sy=statusY+shift;
        if (scene) {
            sceneHeader(dc,w,84+shift);
            photo(dc,x-4,30+shift,84,true,Offline);
            label(dc,{x+91,41+shift,w-5,69+shift},"Sign in",ink,fonts().title);
            label(dc,{x+91,70+shift,w-5,90+shift},"Windows Live ID",ink);
        } else {
            if (live) {
                gradient(dc,{0,0,w,48},RGB(45,135,176),RGB(179,219,223));
                gradient(dc,{0,48,w,182},RGB(179,219,223),white);
                label(dc,{9,3,w-5,24},"Windows Live Messenger",white,fonts().bold);
            }
            photo(dc,(w-104)/2,(live ? 32 : 20)+shift,104,true,Offline);
            label(dc,{x,y,x+width,y+16},"E-mail address:",ink);
            label(dc,{x,y+44,x+width,y+60},"Password:",ink);
        }

        int passY=y+(scene ? 31 : 60);
        shape(dc,{x,passY,x+width,passY+22},RGB(245,247,250),edge);
        if (scene) label(dc,{x+5,passY,x+width,passY+22},"Password",muted);
        label(dc,{x,sy,x+width,sy+22},live ? "Sign in as:" : "Status:",ink);
        int row=sy+32;
        for (auto name : {live ? "Remember me" : "Remember Me",
                         live ? "Remember my password" : "Remember My Password",
                         "Sign me in automatically"}) {
            RECT check{x,row+3,x+13,row+16};
            DrawFrameControl(dc,&check,DFC_BUTTON,DFCS_BUTTONCHECK|DFCS_INACTIVE);
            label(dc,{x+18,row,w-4,row+19},name,muted);
            row+=20;
        }
        if (scene) label(dc,{x,row+2,w-4,row+21},"Forgot your password?",muted,fonts().link);
        centered(buttonY+shift+34,"Offline sample only",muted,fonts().body);
        if (era==75) {
            label(dc,{13,h-64,w-10,h-46},"Microsoft Passport Network",ink,fonts().bold);
            label(dc,{13,h-45,w-10,h-26},"Forgot your password?",muted,fonts().link);
            label(dc,{13,h-27,w-10,h-8},"Service status",muted,fonts().link);
            label(dc,{128,h-27,w-13,h-8},"Get a new account",muted,fonts().link,DT_RIGHT);
        } else if (scene) {
            centered(h-53,"Windows Live ID     Sign up",muted,fonts().link);
            centered(h-30,"Privacy statement     Server status",muted,fonts().link);
        } else {
            centered(h-84,"Forgot your password?",muted,fonts().link);
            centered(h-64,"Service status",muted,fonts().link);
            centered(h-44,"Sign up for a Windows Live ID",muted,fonts().link);
            centered(h-24,"Privacy statement",muted,fonts().link);
        }
    }
};
} // namespace messenger
