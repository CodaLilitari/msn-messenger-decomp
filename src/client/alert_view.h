#pragma once
#include "alert_options.h"
#include "conversation_view.h"
#include <windowsx.h>

namespace messenger {

// One notification at a time for the explicitly requested preview or demo.
// English resource 921 defines the order, title controls, gradients and tile
// sizing. Overall sizes and the five-second dwell are reconstruction choices.
struct AlertView {
    enum Event { contact=42130, message, places };
    enum Part { none, body, settings, close };
    static constexpr int options=40268, activate=42133;
    static constexpr int width=era<=62 ? 226 : era==75 ? 252 : scene ? 270 : 262;
    static constexpr int height=era==50 ? 86 : era==62 ? 94 : era==75 ? 108 : 106;
    static constexpr UINT duration=5000;
    static constexpr const char *className=era==50 ? "MSNPopupMsgClass" : "MsnEraToastWnd";
    static constexpr Event initial=scene ? places : era>=75 ? message : contact;

    AlertOptions prefs;
    HWND popup=nullptr, main=nullptr;
    HMENU tools=nullptr;
    int samplesIndex=-1;
    bool canPreview=false, keyboard=false, tracking=false;
    Event event=initial;
    Part hot=none,pressed=none,focus=body;
    std::string sender,words,address; // The words replace the usual second line

    void appendTo(HMENU menu,bool preview) {
        tools=menu;
        if (preview) {
            auto samples=CreatePopupMenu();
            AppendMenuA(samples,MF_STRING,contact,"&Contact signs in");
            AppendMenuA(samples,MF_STRING,message,era==75 ? "&Nudge" :
                        era==85 ? "Offline &message" : "Incoming &message");
            if (scene) AppendMenuA(samples,MF_STRING,places,"Multiple &places");
            samplesIndex=GetMenuItemCount(menu);
            AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(samples),"&Preview alert");
            canPreview=true;
        }
        AppendMenuA(menu,MF_STRING,options,"&Options...");
    }

    void dismiss() {
        if (popup) DestroyWindow(popup);
    }

    void signedIn(bool value) {
        if (!value) dismiss();
        if (samplesIndex>=0) {
            canPreview=value;
            EnableMenuItem(tools,samplesIndex,MF_BYPOSITION|(value ? MF_ENABLED : MF_GRAYED));
        }
    }

    RECT bounds(Part p) const {
        int title=live ? 25 : era==50 ? 21 : 19;
        if (p==close) return {width-23,1,width-1,title};
        if (p==settings) return live ? RECT{width-78,height-24,width-5,height-3}
                                     : RECT{width-65,title,width-3,title+17};
        return {3,live ? title : title+17,width-3,height-(live ? 24 : 3)};
    }

    Part hit(POINT pt) const {
        for (auto p : {close,settings,body}) {
            RECT r=bounds(p);
            if (PtInRect(&r,pt)) return p;
        }
        return none;
    }

    void paint(HDC dc) const {
        RECT r{0,0,width,height},area=bounds(body),cross=bounds(close),link=bounds(settings);
        constexpr COLORREF pale=RGB(207,221,244), navy=RGB(31,51,107);
        if (live) {
            shape(dc,r,white,RGB(96,149,174),7);
            if (scene) {
                int saved=SaveDC(dc);
                IntersectClipRect(dc,1,1,width-1,41);
                sceneHeader(dc,width,41);
                RestoreDC(dc,saved);
            } else gradient(dc,{1,1,width-1,40},RGB(133,201,221),white);
            gradient(dc,{2,height-24,width-2,height-2},white,RGB(228,242,247));
        } else {
            shape(dc,r,pale,RGB(75,110,167));
            gradient(dc,{1,1,width-1,cross.bottom},
                     era==50 ? RGB(46,108,178) : RGB(223,234,250),
                     era==50 ? RGB(82,146,214) : RGB(168,194,233));
            gradient(dc,{1,link.top,width-1,link.bottom},pale,white);
            gradient(dc,{1,area.top,width-1,height-12},white,pale);
            gradient(dc,{1,height-12,width-1,height-1},pale,RGB(237,242,251));
        }
        int mid=cross.bottom/2+1;
        if (!artwork.alertBrand.drawNative(dc,13,mid))
            DrawIconEx(dc,5,mid-8,windowIcon(),16,16,0,nullptr,DI_NORMAL);
        label(dc,{24,1,width-24,cross.bottom},live ? "Windows Live Messenger" : "MSN Messenger",
              era==50 ? white : navy, live ? fonts().bold : fonts().body);

        int frame=pressed==close && hot==close ? 2 : hot==close ? 1 : 0;
        int x=width-12;
        if (!artwork.alertClose[frame].drawNative(dc,x,mid)) {
            if (frame) shape(dc,{x-8,mid-8,x+8,mid+8},
                             frame==2 ? RGB(164,51,37) : RGB(216,88,66),RGB(150,57,39),4);
            auto c=frame || era==50 ? white : ink;
            for (int i : {-1,0}) {
                line(dc,x-3+i,mid-4,x+6+i,mid+5,c);
                line(dc,x-3+i,mid+4,x+6+i,mid-5,c);
            }
        }
        label(dc,link,live ? "Settings" : "Options",hot==settings ? RGB(0,67,204) : navy,
              hot==settings || live ? fonts().link : fonts().body,DT_RIGHT);

        const bool over=hot==body;
        auto color=over ? RGB(0,63,188) : navy;
        auto face=over ? fonts().link : fonts().body;
        const char *detail=event==contact ? "has just signed in." :
                           era==75 ? "sent you a nudge!" :
                           era==85 ? "sent an offline message." : "sent an instant message.";
        const std::string shownDetail=words.empty() ? detail : words;
        if (era<=62) {
            int y=(area.top+area.bottom)/2;
            label(dc,{8,y-19,width-8,y},sender,color,face,DT_CENTER);
            label(dc,{8,y,width-8,y+18},shownDetail,color,face,DT_CENTER);
        } else if (event==places) {
            label(dc,{12,area.top+7,width-8,area.top+26},"You are signed in at two places.",color,face);
            label(dc,{12,area.top+27,width-8,area.bottom-2},"View these places",blue,fonts().link);
        } else {
            constexpr int tile=era==75 ? 50 : 48;
            int top=area.top+(live ? 5 : 2);
            photo(dc,9,top,tile,false,Online);
            label(dc,{15+tile,top+4,width-7,top+24},sender,color,over ? face : fonts().bold);
            label(dc,{15+tile,top+24,width-7,top+44},shownDetail,color,face);
        }
        if (keyboard) {
            auto target=bounds(focus);
            DrawFocusRect(dc,&target);
        }
    }

    void place(HWND w) const {
        MONITORINFO mi{};mi.cbSize=sizeof(mi);
        if (!GetMonitorInfo(MonitorFromWindow(main,MONITOR_DEFAULTTONEAREST),&mi)) return;
        auto r=mi.rcWork;
        SetWindowPos(w,HWND_TOPMOST,r.right-width-4,r.bottom-height-4,width,height,SWP_NOACTIVATE);
    }

    void arm(HWND w) const {
        KillTimer(w,1);
        if (!keyboard && !tracking) SetTimer(w,1,duration,nullptr);
    }

    void invoke(HWND w,Part p) {
        DestroyWindow(w);
        if (p==close || !IsWindowEnabled(main)) return;
        PostMessage(main,WM_COMMAND,p==settings ? options : activate,0);
    }

    void track(HWND w,POINT pt) {
        if (!tracking) {
            TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,w,0};
            tracking=TrackMouseEvent(&t)!=FALSE;
            arm(w);
        }
        auto p=hit(pt);
        if (hot!=p) { hot=p;InvalidateRect(w,nullptr,FALSE); }
        SetCursor(LoadCursor(nullptr,p==body || p==settings ? IDC_HAND : IDC_ARROW));
    }

    static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        auto *view=reinterpret_cast<AlertView *>(GetWindowLongPtr(w,GWLP_USERDATA));
        if (msg==WM_NCCREATE) {
            auto *info=reinterpret_cast<CREATESTRUCT *>(lp);
            view=static_cast<AlertView *>(info->lpCreateParams);
            SetWindowLongPtr(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(view));
        }
        if (view) switch (msg) {
            case WM_PAINT: {
                PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);
                view->paint(dc);
                EndPaint(w,&ps);
                return 0;
            }
            case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
            case WM_SETTINGCHANGE: case WM_DISPLAYCHANGE: view->place(w);return 0;
            case WM_TIMER:
                if (wp==1 && !view->keyboard && !view->tracking) DestroyWindow(w);
                return 0;
            case WM_MOUSEMOVE:
                view->track(w,{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
                return 0;
            case WM_MOUSELEAVE:
                view->tracking=false;
                view->hot=none;
                view->arm(w);
                InvalidateRect(w,nullptr,FALSE);
                return 0;
            case WM_LBUTTONDOWN:
                view->pressed=view->hit({GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
                if (view->pressed!=none) {
                    SetCapture(w);
                    InvalidateRect(w,nullptr,FALSE);
                }
                return 0;
            case WM_LBUTTONUP: {
                auto p=view->hit({GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
                bool select=p!=none && p==view->pressed;
                if (GetCapture()==w) ReleaseCapture();
                if (select) view->invoke(w,p);
                return 0;
            }
            case WM_CAPTURECHANGED:
                view->pressed=none;
                InvalidateRect(w,nullptr,FALSE);
                return 0;
            case WM_ACTIVATEAPP:
                if (!wp && view->keyboard) {
                    view->keyboard=false;
                    view->arm(w);
                    InvalidateRect(w,nullptr,FALSE);
                }
                break;
            case WM_KEYDOWN:
                if (wp==VK_ESCAPE) view->invoke(w,close);
                else if (wp==VK_TAB) {
                    view->focus=Part(1+(int(view->focus)+(GetKeyState(VK_SHIFT)<0 ? 1 : 0))%3);
                    InvalidateRect(w,nullptr,FALSE);
                } else if (wp==VK_RETURN || wp==VK_SPACE) view->invoke(w,view->focus);
                return 0;
            case WM_NCDESTROY:
                KillTimer(w,1);
                view->popup=nullptr;
                SetWindowLongPtr(w,GWLP_USERDATA,0);
                break;
        }
        return DefWindowProcA(w,msg,wp,lp);
    }

    // Route only navigation keys from this client's own loop. These tool
    // windows stay non-activating, so F6 need not steal the draft caret.
    bool key(const MSG &msg) {
        if (!popup) return false;
        if (msg.message==WM_KEYDOWN && msg.wParam==VK_F6) {
            keyboard=!keyboard;
            focus=body;
            arm(popup);
            InvalidateRect(popup,nullptr,FALSE);
            return true;
        }
        if (!keyboard) return false;
        if (msg.message==WM_KEYDOWN && (msg.wParam==VK_TAB || msg.wParam==VK_RETURN ||
            msg.wParam==VK_SPACE || msg.wParam==VK_ESCAPE)) {
            SendMessage(popup,WM_KEYDOWN,msg.wParam,msg.lParam);
            return true;
        }
        if ((msg.message==WM_KEYDOWN && msg.wParam!=VK_SHIFT) || msg.message==WM_SYSKEYDOWN ||
            msg.message==WM_LBUTTONDOWN || msg.message==WM_NCLBUTTONDOWN) {
            keyboard=false;
            arm(popup);
            InvalidateRect(popup,nullptr,FALSE);
        }
        return false;
    }

    void show(HWND owner,Event which,const std::string &name,const std::string &from={},const std::string &text={}) {
        if ((which==contact && !prefs.online) || (which==message && !prefs.message) ||
            (which==places && (!scene || !prefs.places))) return;
        dismiss();
        event=which;
        sender=name;
        address=from;
        words=text;
        main=owner;
        hot=pressed=none;
        focus=body;
        tracking=keyboard=false;
        WNDCLASSA wc{};
        wc.lpfnWndProc=proc;
        wc.hInstance=GetModuleHandle(nullptr);
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.lpszClassName=className;
        if (!RegisterClassA(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return;
        popup=CreateWindowExA(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,className,
                live ? "Windows Live Messenger" : "MSN Messenger Alert",WS_POPUP,
                0,0,width,height,nullptr,nullptr,wc.hInstance,this);
        if (!popup) return;
        place(popup);
        if (!AnimateWindow(popup,150,AW_SLIDE|AW_VER_NEGATIVE))
            ShowWindow(popup,SW_SHOWNOACTIVATE);
        UpdateWindow(popup);
        arm(popup);
    }

    struct Lookup {
        const char *className;
        const Contact *target;
        HWND match;
    };

    static BOOL CALLBACK findChat(HWND w,LPARAM lp) {
        auto &lookup=*reinterpret_cast<Lookup *>(lp);
        char cls[64]{};
        GetClassNameA(w,cls,sizeof(cls));
        if (lstrcmpA(cls,lookup.className)) return TRUE;
        auto *chat=reinterpret_cast<Conversation *>(GetWindowLongPtr(w,GWLP_USERDATA));
        if (!chat || chat->recipient.address!=lookup.target->address) return TRUE;
        lookup.match=w;
        return FALSE;
    }

    template<class Open>
    bool command(HWND owner,UINT cmd,const std::vector<Contact> &people,const char *chatClass,Open open) {
        if (cmd==options) {
            dismiss();
            prefs.show(owner);
            return true;
        }
        if (cmd>=contact && cmd<=places) {
            if (canPreview && !people.empty()) show(owner,Event(cmd),people.front().name);
            return true;
        }
        if (cmd!=activate) return false;
        if (owner!=main) return true;
        if (event==places) {
            prefs.show(owner,true);
        } else if (!people.empty()) {
            const Contact *target=&people.front();
            if (!address.empty()) {
                target=nullptr;
                for (auto &c : people) if (fold(c.address)==fold(address)) target=&c;
                if (!target) return true;
            }
            Lookup lookup{chatClass,target,nullptr};
            EnumThreadWindows(GetCurrentThreadId(),findChat,reinterpret_cast<LPARAM>(&lookup));
            if (lookup.match) {
                if (IsIconic(lookup.match)) ShowWindow(lookup.match,SW_RESTORE);
                SetForegroundWindow(lookup.match);
                SetFocus(GetDlgItem(lookup.match,Conversation::inputId));
            } else open(*target);
        }
        return true;
    }
};

inline AlertView alerts;
} // namespace messenger
