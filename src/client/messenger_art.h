#pragma once

// Original GDI drawings. The desktop supplies the non-client area and controls.
#include <windows.h>
#include <commctrl.h>
#include <cmath>
#include <string>
#include <vector>
#include "local_artwork.h"
#include "unicode_text.h"

namespace messenger {
constexpr int era = MSN_TARGET_ERA;
constexpr bool live = era >= 85;
constexpr bool scene = era == 2009;
constexpr COLORREF ink = RGB(22,44,90), blue = RGB(19,66,155), white = RGB(255,255,255);
constexpr COLORREF edge = live ? RGB(172,203,219) : RGB(143,163,203);

inline HMENU id(int value) { return reinterpret_cast<HMENU>(static_cast<INT_PTR>(value)); }
inline HFONT font(int size = 12, int weight = FW_NORMAL, bool underline = false) {
    return CreateFontA(-size,0,0,0,weight,FALSE,underline,FALSE,DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
                       DEFAULT_PITCH,live ? "Segoe UI" : "Tahoma");
}

struct Fonts {
    HFONT body = font(live ? 13 : 12);
    HFONT bold = font(live ? 13 : 12,FW_BOLD);
    HFONT link = font(12,FW_NORMAL,true);
    HFONT title = font(scene ? 19 : 15,scene ? FW_NORMAL : FW_BOLD);
    ~Fonts() {
        for (auto f : {body,bold,link,title}) DeleteObject(f);
    }
};
inline Fonts &fonts() { static Fonts value; return value; }

inline HWND child(HWND parent, int number, const char *kind, const char *text, DWORD flags) {
    HWND w = CreateWindowExA(0,kind,text,WS_CHILD | WS_VISIBLE | flags,
        0,0,0,0,parent,id(number),GetModuleHandleA(nullptr),nullptr);
    SendMessage(w,WM_SETFONT,reinterpret_cast<WPARAM>(fonts().body),FALSE);
    return w;
}
inline void place(HWND hwnd, int number, int x, int y, int width, int height) {
    MoveWindow(GetDlgItem(hwnd,number),x,y,width,height,TRUE);
}
inline void label(HDC dc, RECT r, const std::string &s, COLORREF color = ink,
                  HFONT f = fonts().body, UINT align = DT_LEFT) {
    HGDIOBJ old = SelectObject(dc,f);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    DrawTextW(dc,wide(s).c_str(),-1,&r,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX|align);
    SelectObject(dc,old);
}
inline COLORREF mix(COLORREF a, COLORREF b, int pct) {
    auto ch = [pct](int x,int y) { return x + (y-x)*pct/100; };
    return RGB(ch(GetRValue(a),GetRValue(b)),ch(GetGValue(a),GetGValue(b)),ch(GetBValue(a),GetBValue(b)));
}
inline void fill(HDC dc, RECT r, COLORREF color) {
    SetDCBrushColor(dc,color);
    FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}
inline void gradient(HDC dc, RECT r, COLORREF top, COLORREF bottom) {
    for (int y=r.top;y<r.bottom;++y)
        fill(dc,{r.left,y,r.right,y+1},mix(top,bottom,100*(y-r.top)/(r.bottom-r.top)));
}
// The 2009 scene fades into the contact list. Draw the shallow crossing highlights
// at the available width so maximizing the window doesn't stretch a bitmap.
inline void sceneHeader(HDC dc,int width,int height) {
    for (int y=0;y<height;++y) {
        int progress=100*y/height;
        auto base=mix(RGB(29,151,210),RGB(244,251,255),int(std::sqrt(progress*100.0)));
        fill(dc,{0,y,width,y+1},base);
        int a=width*(15+progress/2)/100;
        int b=width*(95-progress/2)/100;
        int c=width*(67+progress/3)/100;
        fill(dc,{a,y,b,y+1},mix(base,white,13));
        fill(dc,{b,y,c,y+1},mix(base,white,20));
        int x=width*(99-progress/3)/100;
        fill(dc,{x,y,width,y+1},mix(base,white,17));
    }
}
inline void glass(HDC dc, RECT r) {
    int m=(r.top+r.bottom)/2;
    gradient(dc,{r.left,r.top,r.right,m},white,live ? RGB(229,244,248) : RGB(230,236,250));
    gradient(dc,{r.left,m,r.right,r.bottom},live ? RGB(210,231,237) : RGB(200,214,239),white);
}
inline void line(HDC dc,int x,int y,int a,int b,COLORREF c) {
    HGDIOBJ old = SelectObject(dc,GetStockObject(DC_PEN));
    SetDCPenColor(dc,c);
    MoveToEx(dc,x,y,nullptr); LineTo(dc,a,b);
    SelectObject(dc,old);
}
inline void shape(HDC dc,RECT r,COLORREF color,COLORREF border,int radius=0) {
    HGDIOBJ pen=SelectObject(dc,GetStockObject(DC_PEN));
    HGDIOBJ brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,border); SetDCBrushColor(dc,color);
    if (radius < 0) Ellipse(dc,r.left,r.top,r.right,r.bottom);
    else RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
    SelectObject(dc,pen); SelectObject(dc,brush);
}
inline void arrow(HDC dc,int x,int y,COLORREF c = ink) {
    for (int i=0;i<3;++i) fill(dc,{x+i,y+i,x+5-i,y+i+1},c);
}

enum Presence { Online, Busy, Away, Offline };
inline COLORREF color(Presence p) {
    switch (p) {
        case Busy: return RGB(225,51,45);
        case Away: return RGB(248,173,20);
        case Offline: return live ? RGB(172,177,184) : RGB(210,62,32);
        default: return RGB(103,200,33);
    }
}

// A soft upper-left light and a blue rim give both sizes of pawn the same silhouette.
inline void buddy(HDC dc,int x,int y,int n,Presence state) {
    const COLORREF base=color(state==Offline ? Offline : Online);
    const COLORREF shadow=mix(base,live ? RGB(12,74,42) : RGB(4,31,98),77);
    auto bulb=[&](int cx,int cy,int rx,int ry,int cutoff) {
        for (int j=-ry;j<=cutoff;++j) {
            for (int i=-rx;i<=rx;++i) {
                double u=double(i)/rx,v=double(j)/ry;
                if (u*u+v*v>1.01) continue;
                double d=(u+.36)*(u+.36)+(v+.4)*(v+.4);
                auto c=mix(base,shadow,static_cast<int>((d*45>99 ? 99. : d*45)));
                if(d<.47) c=mix(c,white,static_cast<int>((.47-d)*187));
                if(u*u+v*v>.87) c=shadow;
                SetPixelV(dc,cx+i,cy+j,c);
            }
        }
    };
    bulb(x+n/2,y+n*87/100,n*43/100,n*41/100,n/12);
    bulb(x+n/2,y+n*29/100,n*27/100,n*27/100,n*27/100);
    if(state==Away || state==Busy) {
        int l=x+n-9,t=y+n-9;
        shape(dc,{l,t,l+9,t+9},state==Busy ? color(Busy) : white,
              state==Busy ? RGB(140,0,0) : RGB(156,90,18),-1);
        if(state==Busy) fill(dc,{l+2,t+4,l+7,t+5},white);
        else { line(dc,l+4,t+1,l+4,t+5,ink); line(dc,l+4,t+4,l+7,t+4,ink); }
    }
}

enum Icon { Mail, Person, Smiley, File, Camera, Mic, Game, Activities, Block, Nudge, Find };

inline HICON windowIcon() {
    if (artwork.icon) return artwork.icon;
    HDC screen=GetDC(nullptr),dc=CreateCompatibleDC(screen);
    HBITMAP colorMap=CreateCompatibleBitmap(screen,16,16);
    HBITMAP mask=CreateBitmap(16,16,1,1,nullptr);
    HGDIOBJ prev=SelectObject(dc,colorMap);
    fill(dc,{0,0,16,16},RGB(0,0,0));
    buddy(dc,0,0,16,Online);
    HDC maskDC=CreateCompatibleDC(screen);
    HGDIOBJ maskPrev=SelectObject(maskDC,mask);
    SetBkColor(dc,RGB(0,0,0));
    BitBlt(maskDC,0,0,16,16,dc,0,0,SRCCOPY);
    SelectObject(maskDC,maskPrev);
    SelectObject(dc,prev);
    ICONINFO iconInfo{TRUE,0,0,mask,colorMap};
    artwork.icon=CreateIconIndirect(&iconInfo);
    DeleteObject(mask); DeleteObject(colorMap);
    DeleteDC(maskDC); DeleteDC(dc); ReleaseDC(nullptr,screen);
    return artwork.icon;
}

inline void icon(HDC dc,int x,int y,Icon type) {
    if (type==Smiley && artwork.faces.drawFace(dc,x-1,y-1)) return;
    const COLORREF gold=RGB(247,169,22),dark=RGB(84,108,153);
    switch(type) {
    case Person: buddy(dc,x,y,18,Online); break;
    case Mail:
        shape(dc,{x,y+3,x+17,y+15},white,dark);
        gradient(dc,{x+1,y+4,x+16,y+14},white,RGB(171,202,238));
        line(dc,x,y+3,x+8,y+10,dark); line(dc,x+8,y+10,x+17,y+2,dark); break;
    case Smiley: case Nudge: {
        int i=type==Nudge ? 2 : 0;
        shape(dc,{x+i,y+i,x+17-i,y+17-i},RGB(255,214,45),RGB(183,102,7),-1);
        for (int dx : {6,10}) line(dc,x+dx,y+5,x+dx,y+8,ink);
        line(dc,x+5,y+9,x+8,y+12,ink); line(dc,x+8,y+12,x+12,y+8,ink);
        if (i) {
            for (int dx : {0,16}) line(dc,x+dx,y+4,x+dx,y+13,blue);
        }
        break;
    }
    case File:
        shape(dc,{x,y+2,x+10,y+9},gold,RGB(183,105,8),2);
        shape(dc,{x,y+5,x+17,y+16},RGB(255,231,133),RGB(193,116,15),3);
        gradient(dc,{x+1,y+6,x+16,y+15},RGB(255,246,171),gold);break;
    case Camera:
        shape(dc,{x,y+13,x+18,y+17},gold,dark,3);
        shape(dc,{x+1,y,x+17,y+15},RGB(200,212,236),dark,-1);
        shape(dc,{x+3,y+3,x+12,y+12},RGB(20,120,172),ink,-1);
        fill(dc,{x+5,y+5,x+7,y+7},white);break;
    case Mic:
        shape(dc,{x+5,y,x+13,y+12},RGB(115,160,191),dark,6);
        for(int i=2;i<=6;i+=2) line(dc,x+6,y+i,x+12,y+i,white);
        line(dc,x+3,y+8,x+6,y+14,ink); line(dc,x+6,y+14,x+12,y+14,ink);
        line(dc,x+12,y+14,x+15,y+7,ink); fill(dc,{x+8,y+14,x+10,y+17},ink);break;
    case Game: case Activities:
        shape(dc,{x,y,x+11,y+14},white,dark,3);
        shape(dc,{x+6,y+4,x+17,y+18},white,dark,3);
        label(dc,{x+6,y+3,x+17,y+18},type==Game ? "A" : "+",RGB(203,33,42),fonts().bold,DT_CENTER);break;
    case Block:
        shape(dc,{x,y,x+17,y+17},white,RGB(197,9,16),-1);
        line(dc,x+2,y+3,x+15,y+16,RGB(197,9,16));
        line(dc,x+2,y+2,x+15,y+15,RGB(197,9,16));break;
    case Find: {
        const auto grip=era==50 ? gold : dark; // The blue task pane of 5.0 would swallow a blue one.
        shape(dc,{x+5,y+1,x+16,y+12},white,dark,-1);
        line(dc,x+6,y+10,x,y+16,grip);line(dc,x+7,y+10,x+1,y+16,grip);break;
    }
    }
}

// Two offline, procedurally drawn landscape pictures stand in for user-supplied photos.
inline void photo(HDC dc,int x,int y,int n,bool self,Presence state,bool group=false) {
    if (group && artwork.group.draw(dc,x-6,y-6,n+12,n+12)) return;
    auto rim=scene ? color(state) : edge;
    shape(dc,{x+1,y+2,x+n+1,y+n+2},edge,edge,10);
    shape(dc,{x,y,x+n,y+n},white,rim,10);
    if (scene) shape(dc,{x+1,y+1,x+n-1,y+n-1},mix(rim,white,23),rim,9);
    int pad=scene ? 5 : 4;
    x+=pad; y+=pad; n-=2*pad;
    if ((self && !scene ? artwork.self : artwork.remote).draw(dc,x,y,n,n)) return;
    RECT r{x,y,x+n,y+n};
    gradient(dc,r,self ? RGB(37,115,196) : RGB(100,75,161),self ? white : RGB(255,209,135));
    int saved=SaveDC(dc);
    IntersectClipRect(dc,x,y,x+n,y+n);
    int s=x+(self ? n/6 : 3*n/5),t=y+n/5;
    shape(dc,{s,t,s+n/4,t+n/4},RGB(255,248,192),white,-1);
    for(int i=0;i<n;++i) {
        double u=double(i)/n;
        int h=y+int(n*(.55+.12*std::sin(u*5+(self ? 1 : 4))));
        int g=y+int(n*(.73+.09*std::cos(u*4+(self ? 0 : 2))));
        line(dc,x+i,h,x+i,y+n,self ? RGB(131,184,74) : RGB(118,89,134));
        line(dc,x+i,g,x+i,y+n,self ? RGB(56,129,51) : RGB(66,52,105));
    }
    RestoreDC(dc,saved);
}
} // namespace messenger
