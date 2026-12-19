#pragma once
#include "messenger_art.h"
#include <algorithm>
#include <windowsx.h>

namespace messenger {

// Index into the 19px cells of PNG 727 (MSN) or type 4000 / 202 (Live).
// The envelope and music note traded places after 5.0.
struct Face {
    UINT frame;
    const char *name, *code;
};
inline constexpr Face palette[]={
    {0,"Smile",":-)"},{1,"Laugh",":-D"},{2,"Wink",";-)"},{3,"Surprised",":-O"},
    {4,"Tongue",":-P"},{5,"Cool","(H)"},{6,"Angry",":-@"},{7,"Blushing",":-$"},
    {8,"Confused",":-S"},{9,"Sad",":-("},{10,"Crying",":'("},{11,"Straight face",":-|"},
    {12,"Devil","(6)"},{13,"Angel","(A)"},{14,"Heart","(L)"},{15,"Broken heart","(U)"},
    {19,"Moon","(S)"},{20,"Star","(*)"},{era==50 ? 23u : 22u,"Music","(8)"},
    {era==50 ? 22u : 23u,"Mail","(E)"},{24,"Rose","(F)"},{26,"Clock","(O)"},
    {28,"Gift","(G)"},{29,"Birthday cake","(^)"},{30,"Camera","(P)"},
    {31,"Light bulb","(I)"},{32,"Coffee","(C)"},{40,"Thumbs up","(Y)"},
    {41,"Thumbs down","(N)"},{45,"Sun","(#)"}
};

// Independent GDI fallbacks, including when a source image fails to draw.
inline void drawFace(HDC dc,int x,int y,UINT f) {
    if (artwork.faces.drawFace(dc,x,y,f)) return;
    int saved=SaveDC(dc);
    SetViewportOrgEx(dc,x,y,nullptr);
    constexpr COLORREF gold=RGB(255,217,47),orange=RGB(193,105,12),
        red=RGB(227,48,59),maroon=RGB(138,32,40),pink=RGB(255,150,128);
    auto box=[&](int x,int y,int w,int h,COLORREF c,COLORREF rim,int r=0) {
        shape(dc,{x,y,x+w,y+h},c,rim,r);
    };
    auto pen=[&](int x,int y,int a,int b,COLORREF c=ink) { line(dc,x,y,a,b,c); };
    if (f<14) {
        if (f==12) for (int i : {2,13}) box(i,0,4,8,red,maroon,3);
        box(1,2,17,17,f==6 || f==12 ? RGB(255,97,54) : gold,orange,-1);
        box(5,3,8,3,RGB(255,241,143),RGB(255,241,143),-1);
        if (f==13) box(2,0,15,4,white,blue,-1);
        if (f==5) pen(2,7,17,7);
        for (int i : {6,12}) {
            if (f==5) box(i-3,6,6,5,ink,ink,3);
            else if (f==2 && i==12) pen(10,8,15,8);
            else box(i-1,6,2,4,ink,ink,2);
            if (f==7) box(i-2,10,4,3,pink,pink,-1);
        }
        if (f==6 || f==12) { pen(3,4,9,7);pen(10,7,16,3); }
        if (f==10) box(4,9,3,6,RGB(116,211,255),blue,-1);
        if (f==1) box(4,10,11,6,white,maroon,5);
        else if (f==3) box(7,10,5,6,maroon,ink,-1);
        else if (f==8) { pen(5,14,8,11);pen(8,11,11,14);pen(11,14,14,11); }
        else if (f==11) pen(5,13,14,13);
        else if (f==9 || f==6 || f==10) { pen(6,15,10,12);pen(10,12,14,15); }
        else {
            pen(5,11,8,14);pen(8,14,11,14);pen(11,14,15,10);
            if (f==4) box(8,12,6,6,pink,maroon,4);
        }
    } else if (f==14 || f==15) {
        box(1,3,10,10,red,red,-1);box(8,3,10,10,red,red,-1);
        for (int j=0;j<8;++j) pen(2+j,9+j,17-j,9+j,red);
        if (f==15) { pen(10,4,7,9,white);pen(7,9,11,10,white);pen(11,10,8,16,white); }
    } else if (f==19) {
        box(1,1,16,16,RGB(145,183,241),ink,-1);box(6,0,13,12,white,white,-1);
    } else if (f==20) {
        for (int j=0;j<5;++j) {
            int p[]={9,0,15,17,0,6,18,6,3,17,9,0};
            pen(p[2*j],p[2*j+1],p[2*j+2],p[2*j+3],orange);
        }
        box(6,6,7,7,gold,gold,-1);
    } else if (f==(era==50 ? 23 : 22)) {
        box(7,3,9,3,blue,ink);pen(7,4,7,15);pen(15,3,15,13);
        box(1,12,7,5,blue,ink,-1);box(9,10,7,5,blue,ink,-1);
    } else if (f==22 || f==23) icon(dc,1,1,Mail);
    else if (f==24) {
        pen(9,5,9,19,RGB(13,147,35));box(9,10,7,4,RGB(10,154,77),ink,-1);
        box(4,1,10,9,red,maroon,6);pen(5,2,11,6,pink);
    } else if (f==26) {
        box(1,1,17,17,white,blue,-1);pen(9,4,9,10);pen(9,10,14,10,red);
    } else if (f==28) {
        box(2,5,15,12,RGB(140,206,255),blue);box(1,5,17,3,red,maroon);
        box(8,4,3,13,red,red);box(4,1,6,5,white,red,-1);box(9,1,6,5,white,red,-1);
    } else if (f==29) {
        box(2,8,15,9,pink,maroon,4);pen(3,12,16,12,white);
        for (int i : {5,9,13}) { pen(i,4,i,9,blue);box(i-1,1,3,4,gold,orange,-1); }
    } else if (f==30) icon(dc,1,1,Camera);
    else if (f==31) {
        box(6,10,7,8,edge,ink,3);box(3,1,13,13,gold,orange,-1);pen(6,7,9,4,white);
    } else if (f==32) {
        box(10,6,8,8,white,ink,-1);box(1,5,13,11,white,blue,5);
        box(2,5,11,4,maroon,maroon,-1);pen(0,16,17,16,blue);
    } else if (f==40 || f==41) {
        box(1,6,5,9,blue,ink);box(7,f==40 ? 0 : 9,5,10,gold,orange,4);
        box(5,f==40 ? 6 : 4,13,10,gold,orange,5);
        for (int i : {7,10}) pen(13,i+1,17,i+1,orange);
    } else {
        for(int i : {2,9,16}) pen(i,1,18-i,18,orange);
        pen(0,9,19,9,orange);box(3,3,13,13,gold,orange,-1);
    }
    RestoreDC(dc,saved);
}

struct EmoticonPicker {
    static constexpr int columns=live ? 11 : era==50 ? 6 : 10;
    static constexpr int cell=era>=75 ? 31 : 25, margin=5, head=22;
    static constexpr int count=sizeof(palette)/sizeof(Face);
    static constexpr int rows=(count+columns-1)/columns;
    inline static std::vector<int> recent;
    HWND input;
    int current=0;
    POINT lastPointer{};
    int recentRows() const { return int(recent.size()+columns-1)/columns; }
    int total() const { return count+int(recent.size()); }
    int item(int index) const { return index<count ? index : recent[index-count]; }
    int width() const { return 2*margin+columns*cell; }
    int height() const { return head+rows*cell+26+(recent.empty() ? 0 : head+recentRows()*cell); }

    RECT bounds(int i) const {
        int top=head;
        if (i>=count) { top+=rows*cell+head; i-=count; }
        int x=margin+(i%columns)*cell,y=top+(i/columns)*cell;
        return {x,y,x+cell,y+cell};
    }

    void paint(HDC dc) const {
        int w=width(),h=height();
        shape(dc,{0,0,w,h},white,ink);
        auto heading=[&](int y,const char *title) {
            glass(dc,{1,y,w-1,y+head-1});
            label(dc,{7,y,w-4,y+head-1},title,ink,fonts().bold);
        };
        heading(1,"Emoticons");
        if (!recent.empty()) heading(head+rows*cell,"Recently used");
        for(int i=0;i<total();++i) {
            auto r=bounds(i);
            if (i==current) shape(dc,r,RGB(218,235,254),blue,3);
            drawFace(dc,r.left+(cell-19)/2,r.top+(cell-19)/2,palette[item(i)].frame);
        }
        auto &face=palette[item(current)];
        fill(dc,{1,h-24,w-1,h-1},RGB(238,243,250));
        label(dc,{6,h-24,w-6,h-1},std::string(face.name)+"   "+face.code,ink,fonts().body,DT_CENTER);
    }

    void finish(HWND w,bool pick) {
        HWND edit=input;
        int selected=item(current);
        if (pick) {
            if (era>=75) {
                recent.erase(std::remove(recent.begin(),recent.end(),selected),recent.end());
                recent.insert(recent.begin(),selected);
                if (recent.size()>columns*2) recent.pop_back();
            }
            SendMessageA(edit,EM_REPLACESEL,TRUE,reinterpret_cast<LPARAM>(palette[selected].code));
        }
        DestroyWindow(w);
        SetFocus(edit);
    }

    static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        auto *p=reinterpret_cast<EmoticonPicker *>(GetWindowLongPtr(w,GWLP_USERDATA));
        if (msg==WM_NCCREATE) {
            auto *info=reinterpret_cast<CREATESTRUCT *>(lp);
            p=new EmoticonPicker{static_cast<HWND>(info->lpCreateParams)};
            GetCursorPos(&p->lastPointer);
            ScreenToClient(w,&p->lastPointer);
            SetWindowLongPtr(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(p));
        }
        if (p) switch (msg) {
            case WM_ACTIVATE:
                if (LOWORD(wp)==WA_INACTIVE) PostMessage(w,WM_CLOSE,0,0);
                return 0;
            case WM_PAINT: {
                PAINTSTRUCT ps{}; auto dc=BeginPaint(w,&ps);
                p->paint(dc); EndPaint(w,&ps);
                return 0;
            }
            case WM_MOUSEMOVE:
            case WM_LBUTTONUP: {
                POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
                // Opening above the button can put the stationary pointer
                // over a cell. Keyboard selection still starts at Smile.
                if (msg==WM_MOUSEMOVE && pt.x==p->lastPointer.x && pt.y==p->lastPointer.y) return 0;
                p->lastPointer=pt;
                for (int i=0;i<p->total();++i) {
                    auto r=p->bounds(i);
                    if (!PtInRect(&r,pt)) continue;
                    if (i!=p->current) { p->current=i;InvalidateRect(w,nullptr,FALSE); }
                    if (msg==WM_LBUTTONUP) p->finish(w,true);
                    break;
                }
                return 0;
            }
            case WM_KEYDOWN: {
                int i=p->current;
                switch (wp) {
                    case VK_ESCAPE: p->finish(w,false); return 0;
                    case VK_RETURN: case VK_SPACE: p->finish(w,true);return 0;
                    case VK_LEFT: --i;break;
                    case VK_RIGHT: ++i;break;
                    case VK_UP:
                        if (i>=count && i<count+columns) i=std::min(count-1,(rows-1)*columns+i-count);
                        else if (i>=columns) i-=columns;
                        break;
                    case VK_DOWN:
                        if (i<count && i>=(rows-1)*columns) {
                            if (!recent.empty()) i=count+i%columns;
                        } else if (i<count) i=std::min(count-1,i+columns);
                        else if (i-count<columns && p->recentRows()>1) i+=columns;
                        break;
                    case VK_HOME: i=0;break;
                    case VK_END: i=p->total()-1;break;
                    default: return DefWindowProc(w,msg,wp,lp);
                }
                p->current=std::clamp(i,0,p->total()-1);
                InvalidateRect(w,nullptr,FALSE);
                return 0;
            }
            case WM_NCDESTROY: SetWindowLongPtr(w,GWLP_USERDATA,0);delete p;break;
        }
        return DefWindowProc(w,msg,wp,lp);
    }

    static void show(HWND owner,HWND button,HWND edit) {
        WNDCLASSA wc{};
        wc.lpfnWndProc=proc;
        wc.hInstance=GetModuleHandle(nullptr);
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.lpszClassName="MessengerEmoticonPicker";
        if (!RegisterClassA(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return;
        RECT anchor{}; GetWindowRect(button,&anchor);
        MONITORINFO mi{}; mi.cbSize=sizeof(mi);
        GetMonitorInfo(MonitorFromRect(&anchor,MONITOR_DEFAULTTONEAREST),&mi);
        auto r=mi.rcWork;
        EmoticonPicker sample{edit};
        int w=sample.width(),h=sample.height();
        int x=std::max(r.left,std::min(anchor.left,r.right-w));
        int y=anchor.top-h>=r.top ? anchor.top-h : std::min(anchor.bottom,r.bottom-h);
        auto popup=CreateWindowExA(WS_EX_TOOLWINDOW,wc.lpszClassName,"Emoticons",
            WS_POPUP,x,y,w,h,owner,nullptr,wc.hInstance,edit);
        if (popup) { ShowWindow(popup,SW_SHOW); SetFocus(popup); }
    }
};
} // namespace messenger
