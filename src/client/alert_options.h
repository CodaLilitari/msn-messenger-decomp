#pragma once
#include "messenger_art.h"

namespace messenger {

// English General page 205 (5.0 / 6.2), Alerts and Sounds or Alerts page
// 215 (7.5 onward). Preferences are scoped to this process and sample data.
struct AlertOptions {
    bool online=true, message=true, places=true;
    static constexpr int contactId=1006,messageId=1222,placesId=1505;
    static constexpr int applyId=0x3021,quietId=769;

    static void position(HWND w,int width,int height) {
        RECT r{0,0,width,height},owner{};
        AdjustWindowRectEx(&r,GetWindowLong(w,GWL_STYLE),FALSE,GetWindowLong(w,GWL_EXSTYLE));
        HWND parent=GetWindow(w,GW_OWNER);
        GetWindowRect(parent,&owner);
        MONITORINFO mi{};mi.cbSize=sizeof(mi);
        GetMonitorInfo(MonitorFromWindow(parent,MONITOR_DEFAULTTONEAREST),&mi);
        auto area=mi.rcWork;
        int cx=r.right-r.left,cy=r.bottom-r.top;
        int x=std::max(area.left,std::min(area.right-cx,(owner.left+owner.right-cx)/2));
        if (x==area.left && owner.right+cx+18<=area.right) x=owner.right+18;
        int y=std::max(area.top,std::min(area.bottom-cy,(owner.top+owner.bottom-cy)/2));
        SetWindowPos(w,nullptr,x,y,cx,cy,SWP_NOZORDER);
    }

    static HWND add(HWND w,int control,const char *type,const char *caption,
                    DWORD flags,int x,int y,int width,int height) {
        auto h=child(w,control,type,caption,flags);
        MoveWindow(h,x,y,width,height,TRUE);
        return h;
    }

    static void text(HWND w,const char *s,int x,int y,int width,bool bold=false) {
        auto h=add(w,-1,"STATIC",s,SS_LEFT,x,y,width,18);
        if (bold) SendMessage(h,WM_SETFONT,reinterpret_cast<WPARAM>(fonts().bold),TRUE);
    }

    static void checkbox(HWND w,int i,const char *title,int x,int y,bool value,bool enabled) {
        add(w,i,"BUTTON",title,BS_AUTOCHECKBOX|(enabled ? WS_TABSTOP : WS_DISABLED),x,y,355,20);
        if (value) CheckDlgButton(w,i,BST_CHECKED);
    }

    void optionsControls(HWND w) const {
        constexpr int height=scene ? 330 : live ? 302 : 252;
        constexpr int left=era<=62 ? 59 : 33;
        position(w,432,height);
        SetWindowTextA(w,"Options");
        text(w,era<=62 ? "General" : scene ? "Alerts" : "Alerts and Sounds",13,12,300,true);
        add(w,-1,"STATIC","",SS_ETCHEDHORZ,13,36,406,1);
        text(w,"Alerts",13,46,130);
        if (era<=62)
            SendMessage(add(w,1013,"STATIC","",SS_ICON,18,71,20,20),STM_SETICON,
                        reinterpret_cast<WPARAM>(windowIcon()),0);
        checkbox(w,contactId,"&Display alerts when contacts come online",left,66,online,true);
        checkbox(w,messageId,"Show an alert when a &message arrives",left,90,message,true);
        checkbox(w,1223,"Show an alert for incoming e-mail",left,114,false,false);
        if (live) {
            checkbox(w,1502,"Show an alert for new videos",left,138,false,false);
            if (scene) {
                checkbox(w,placesId,"Alert me when signed in at multiple &places",left,162,places,true);
                checkbox(w,1075,"Show an alert for group messages",left,186,false,false);
            } else checkbox(w,1503,"Show an alert for a Sharing Folder update",left,162,false,false);
        }
        if (!scene) {
            text(w,"Sounds",13,height-106,100);
            checkbox(w,1012,"Play a sound for sign-ins and incoming messages",left,height-86,false,false);
        }
        text(w,"Offline samples only. Choices last for this run.",13,height-64,406);
        add(w,IDOK,"BUTTON","OK",BS_DEFPUSHBUTTON|WS_TABSTOP,165,height-38,80,25);
        add(w,IDCANCEL,"BUTTON","Cancel",WS_TABSTOP,252,height-38,80,25);
        add(w,applyId,"BUTTON","&Apply",WS_TABSTOP|WS_DISABLED,339,height-38,80,25);
    }

    // 2009 resource 4010/982 describes a two-column local/other endpoint
    // list. These are the same two fictional machine labels as the demo.
    void placesControls(HWND w) const {
        position(w,625,350);
        SetWindowTextA(w,"Signed in at Multiple Places");
        text(w,"You are signed in to Messenger in two places",23,21,576,true);
        text(w,"These sample computers are part of the offline preview.",23,51,570);
        add(w,-1,"STATIC","",SS_ETCHEDHORZ,23,83,579,1);
        text(w,"This place",33,99,232,true);
        text(w,"Other places",321,99,232,true);
        add(w,-1,"STATIC","",SS_ETCHEDVERT,301,97,2,87);
        for (int x : {33,321})
            SendMessage(add(w,-1,"STATIC","",SS_ICON,x,135,24,24),STM_SETICON,
                        reinterpret_cast<WPARAM>(LoadIcon(nullptr,IDI_APPLICATION)),0);
        text(w,"Vespera-Workstation",75,142,210);
        text(w,"RetroBox",363,142,121);
        add(w,-1,"BUTTON","Sign out",WS_DISABLED,500,136,84,25);
        add(w,-1,"STATIC","",SS_ETCHEDHORZ,23,202,579,1);
        checkbox(w,768,"Sign me out of other places when I sign in",24,225,false,false);
        checkbox(w,quietId,"&Don't show this message again",24,300,!places,true);
        add(w,IDOK,"BUTTON","OK",BS_DEFPUSHBUTTON|WS_TABSTOP,519,298,82,25);
    }

    struct Request { AlertOptions *prefs; bool locations; };

    static INT_PTR CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        if (msg==WM_INITDIALOG) {
            auto *request=reinterpret_cast<Request *>(lp);
            auto *prefs=request->prefs;
            SetWindowLongPtr(w,DWLP_USER,reinterpret_cast<LONG_PTR>(prefs));
            if (request->locations) prefs->placesControls(w);
            else prefs->optionsControls(w);
            return TRUE;
        }
        auto *prefs=reinterpret_cast<AlertOptions *>(GetWindowLongPtr(w,DWLP_USER));
        if (!prefs) return FALSE;
        if (msg==WM_CLOSE) { EndDialog(w,IDCANCEL);return TRUE; }
        if (msg!=WM_COMMAND) return FALSE;
        int cmd=LOWORD(wp);
        if (cmd==IDCANCEL) { EndDialog(w,IDCANCEL);return TRUE; }
        if (cmd==IDOK || cmd==applyId) {
            auto checked=[&](int n) {return IsDlgButtonChecked(w,n)==BST_CHECKED;};
            if (GetDlgItem(w,quietId)) prefs->places=!checked(quietId);
            else {
                prefs->online=checked(contactId);
                prefs->message=checked(messageId);
                if (scene) prefs->places=checked(placesId);
            }
            if (cmd==IDOK) EndDialog(w,IDOK);
            else EnableWindow(GetDlgItem(w,applyId),FALSE);
            return TRUE;
        }
        if (cmd==contactId || cmd==messageId || cmd==placesId)
            EnableWindow(GetDlgItem(w,applyId),TRUE);
        return FALSE;
    }

    void show(HWND owner,bool locations=false) {
        alignas(DWORD) WORD storage[32]{};
        auto *dialog=reinterpret_cast<DLGTEMPLATE *>(storage);
        dialog->style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME;
        dialog->cx=256;
        dialog->cy=164;
        Request request{this,locations};
        DialogBoxIndirectParamA(GetModuleHandle(nullptr),dialog,owner,proc,reinterpret_cast<LPARAM>(&request));
    }
};
} // namespace messenger
