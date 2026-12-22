#pragma once

// Small dialogs for a signed-in MSN Messenger 5.0. The templates are in msnmsgr.rc.
#define IDD_ADDED_YOU   221
#define IDD_ADD_CONTACT 225
#define IDD_ASK_TEXT    2901
#define IDD_INVITE      2902
#define IDD_NOTICE      2903

#ifndef RC_INVOKED
#include "unicode_text.h"
#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

namespace messenger {

// Windows that stay open beside the others. The message loop gives them their keys.
inline std::vector<HWND> openDialogs;

inline bool dialogKey(MSG &msg) {
    for (auto w : openDialogs) if (IsDialogMessageW(w,&msg)) return true;
    return false;
}

inline void centerOver(HWND w,HWND owner) {
    RECT box{},around{};
    GetWindowRect(w,&box);
    MONITORINFO mi{};
    mi.cbSize=sizeof(mi);
    GetMonitorInfo(MonitorFromWindow(owner ? owner : w,MONITOR_DEFAULTTONEAREST),&mi);
    if (!owner || IsIconic(owner) || !GetWindowRect(owner,&around)) around=mi.rcWork;
    const int cx=box.right-box.left,cy=box.bottom-box.top;
    // Several can be open. Step aside for the ones that are.
    const int step=18*int(openDialogs.size()%6);
    int x=(around.left+around.right-cx)/2+step,y=(around.top+around.bottom-cy)/2+step;
    x=std::max(int(mi.rcWork.left),std::min(int(mi.rcWork.right)-cx,x));
    y=std::max(int(mi.rcWork.top),std::min(int(mi.rcWork.bottom)-cy,y));
    SetWindowPos(w,nullptr,x,y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
}

inline void forgetDialog(HWND w) { openDialogs.erase(std::remove(openDialogs.begin(),openDialogs.end(),w),openDialogs.end()); }

// Say something without stopping the rest of the client. It stays above its owner.
struct Notice {
    static INT_PTR CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        if (msg==WM_INITDIALOG) {
            SendDlgItemMessage(w,1056,STM_SETICON,reinterpret_cast<WPARAM>(LoadIcon(nullptr,IDI_INFORMATION)),0);
            SetDlgItemTextW(w,1055,wide(*reinterpret_cast<const std::string *>(lp)).c_str());
            return TRUE;
        }
        if (msg==WM_CLOSE || (msg==WM_COMMAND && (LOWORD(wp)==IDOK || LOWORD(wp)==IDCANCEL))) { DestroyWindow(w); return TRUE; }
        if (msg==WM_NCDESTROY) forgetDialog(w);
        return FALSE;
    }
};
inline void showNotice(HWND owner,const std::string &text) {
    auto w=CreateDialogParamW(GetModuleHandle(nullptr),MAKEINTRESOURCEW(IDD_NOTICE),owner,Notice::proc,
                              reinterpret_cast<LPARAM>(&text));
    if (!w) return;
    centerOver(w,owner);
    openDialogs.push_back(w);
    ShowWindow(w,SW_SHOW);
}

// Somebody put you on their list. Closing the question leaves it for the next sign-in.
struct AddedYouAnswer { bool allow,add; };
struct AddedYouQuestion {
    std::string text;
    bool known;
    std::function<void(AddedYouAnswer)> answer;

    static INT_PTR CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        auto *question=reinterpret_cast<AddedYouQuestion *>(GetWindowLongPtr(w,DWLP_USER));
        if (msg==WM_INITDIALOG) {
            question=reinterpret_cast<AddedYouQuestion *>(lp);
            SetWindowLongPtr(w,DWLP_USER,lp);
            SendDlgItemMessage(w,1056,STM_SETICON,reinterpret_cast<WPARAM>(LoadIcon(nullptr,IDI_QUESTION)),0);
            SetDlgItemTextW(w,1032,wide(question->text).c_str());
            CheckRadioButton(w,1078,1079,1078);
            CheckDlgButton(w,1080,question->known ? BST_UNCHECKED : BST_CHECKED);
            EnableWindow(GetDlgItem(w,1080),!question->known);
            return TRUE;
        }
        if (msg==WM_COMMAND && LOWORD(wp)==IDOK) {
            const AddedYouAnswer given{IsDlgButtonChecked(w,1078)==BST_CHECKED,IsDlgButtonChecked(w,1080)==BST_CHECKED};
            const auto tell=std::move(question->answer);
            DestroyWindow(w);
            tell(given);
            return TRUE;
        }
        if (msg==WM_CLOSE || (msg==WM_COMMAND && LOWORD(wp)==IDCANCEL)) { DestroyWindow(w); return TRUE; }
        if (msg==WM_NCDESTROY) {
            forgetDialog(w);
            delete question;
        }
        return FALSE;
    }
};
inline void askAddedYou(HWND owner,const std::string &name,const std::string &address,bool known,
                        std::function<void(AddedYouAnswer)> answer) {
    const auto who=name.empty() || name==address ? address : name+" ("+address+")";
    auto w=CreateDialogParamW(GetModuleHandle(nullptr),MAKEINTRESOURCEW(IDD_ADDED_YOU),nullptr,AddedYouQuestion::proc,
        reinterpret_cast<LPARAM>(new AddedYouQuestion{who+" has added you to his/her contact list.",known,std::move(answer)}));
    if (!w) return;
    centerOver(w,owner);
    openDialogs.push_back(w);
    ShowWindow(w,SW_SHOWNOACTIVATE);
}

// One line of text. True when the user gave one.
struct TextQuestion {
    std::string title,prompt,value;
    int limit=129;

    bool ask(HWND owner,int dialog=IDD_ASK_TEXT) {
        return DialogBoxParamW(GetModuleHandle(nullptr),MAKEINTRESOURCEW(dialog),owner,proc,reinterpret_cast<LPARAM>(this))==IDOK;
    }

private:
    static INT_PTR CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        auto *question=reinterpret_cast<TextQuestion *>(GetWindowLongPtr(w,DWLP_USER));
        const int box=GetDlgItem(w,1138) ? 1138 : 1024;
        if (msg==WM_INITDIALOG) {
            question=reinterpret_cast<TextQuestion *>(lp);
            SetWindowLongPtr(w,DWLP_USER,lp);
            if (!question->title.empty()) SetWindowTextW(w,wide(question->title).c_str());
            if (!question->prompt.empty()) SetDlgItemTextW(w,1137,wide(question->prompt).c_str());
            SendDlgItemMessage(w,box,EM_SETLIMITTEXT,WPARAM(question->limit),0);
            SetDlgItemTextW(w,box,wide(question->value).c_str());
            SendDlgItemMessage(w,box,EM_SETSEL,0,-1);
            centerOver(w,GetWindow(w,GW_OWNER));
            return TRUE;
        }
        if (msg==WM_COMMAND && LOWORD(wp)==IDOK) {
            const auto text=trimmed(windowText(GetDlgItem(w,box)));
            if (text.empty()) { MessageBeep(MB_OK); SetFocus(GetDlgItem(w,box)); return TRUE; }
            question->value=text;
            EndDialog(w,IDOK);
            return TRUE;
        }
        if (msg==WM_CLOSE || (msg==WM_COMMAND && LOWORD(wp)==IDCANCEL)) { EndDialog(w,IDCANCEL); return TRUE; }
        return FALSE;
    }
};

// Pick an online contact or type another address.
struct InviteQuestion {
    std::vector<std::pair<std::string,std::string>> choices; // Address and name
    std::string address;

    bool ask(HWND owner) {
        return DialogBoxParamW(GetModuleHandle(nullptr),MAKEINTRESOURCEW(IDD_INVITE),owner,proc,reinterpret_cast<LPARAM>(this))==IDOK;
    }

private:
    static INT_PTR CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        auto *question=reinterpret_cast<InviteQuestion *>(GetWindowLongPtr(w,DWLP_USER));
        if (msg==WM_INITDIALOG) {
            question=reinterpret_cast<InviteQuestion *>(lp);
            SetWindowLongPtr(w,DWLP_USER,lp);
            for (auto &c : question->choices)
                SendDlgItemMessageW(w,1021,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(wide(c.second).c_str()));
            if (!question->choices.empty()) SendDlgItemMessage(w,1021,LB_SETCURSEL,0,0);
            SendDlgItemMessage(w,1024,EM_SETLIMITTEXT,129,0);
            centerOver(w,GetWindow(w,GW_OWNER));
            return TRUE;
        }
        const int id=LOWORD(wp),event=HIWORD(wp);
        if (msg==WM_COMMAND && (id==IDOK || (id==1021 && event==LBN_DBLCLK))) {
            const auto typed=trimmed(windowText(GetDlgItem(w,1024)));
            const auto row=SendDlgItemMessage(w,1021,LB_GETCURSEL,0,0);
            if (!typed.empty()) question->address=typed;
            else if (row>=0 && size_t(row)<question->choices.size()) question->address=question->choices[size_t(row)].first;
            else { MessageBeep(MB_OK); return TRUE; }
            EndDialog(w,IDOK);
            return TRUE;
        }
        if (msg==WM_CLOSE || (msg==WM_COMMAND && id==IDCANCEL)) { EndDialog(w,IDCANCEL); return TRUE; }
        return FALSE;
    }
};
} // namespace messenger
#endif
