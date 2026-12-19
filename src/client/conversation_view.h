#pragma once
#include "contact_view.h"
#include "messenger_setup.h"

namespace messenger {
struct Conversation {
    Contact recipient;
    std::string self;
    std::string history;
    static constexpr int logId=201,inputId=202,sendId=203,nudgeId=204,smileId=205,fontId=206;
    static constexpr int top=era==50 ? 32 : scene ? 105 : live ? 48 : 81;
    static constexpr int bottom=scene ? 127 : era==50 ? 122 : 129;
    static constexpr int left=scene ? 141 : era==50 ? 4 : 11;
    static constexpr int inset=era==50 ? 155 : scene ? 16 : 131;

    static LRESULT CALLBACK typing(HWND edit,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR) {
        if (msg==WM_CHAR && wp==VK_RETURN && !(GetKeyState(VK_SHIFT)&0x8000)) {
            SendMessage(GetParent(edit),WM_COMMAND,sendId,0);
            return 0;
        }
        return DefSubclassProc(edit,msg,wp,lp);
    }

    void create(HWND w) {
        auto log=child(w,logId,"EDIT",history.c_str(),ES_MULTILINE|WS_VSCROLL|ES_READONLY|ES_AUTOVSCROLL);
        SendMessage(log,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(5,4));
        auto input=child(w,inputId,"EDIT","",WS_TABSTOP|ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN);
        SendMessage(input,EM_SETLIMITTEXT,4096,0);
        SetWindowSubclass(input,typing,1,0);
        if (!scene) {
            child(w,sendId,"BUTTON","&Send",BS_DEFPUSHBUTTON|WS_TABSTOP|WS_DISABLED);
            if(era==75) child(w,207,"BUTTON","Search",WS_DISABLED);
        }
        child(w,smileId,"BUTTON","Emoticons",BS_OWNERDRAW|WS_TABSTOP);
        child(w,fontId,"BUTTON","Font",BS_OWNERDRAW|WS_TABSTOP);
        if(era>=75) child(w,nudgeId,"BUTTON","Send a nudge",BS_OWNERDRAW|WS_TABSTOP);
    }
    void layout(HWND w,int width,int height) {
        int right=width-inset,bar=height-bottom;
        place(w,logId,left+1,top+1,right-left-2,bar-top-8);
        int tools=scene ? height-45 : bar+1;
        int x=left+(era==50 ? 80 : live ? 77 : 4);
        place(w,fontId,x,tools,live ? 32 : 59,23);
        place(w,smileId,live ? left+2 : x+61,tools,era==50 ? 94 : 30,23);
        if(era>=75) place(w,nudgeId,live ? left+40 : x+184,tools,30,23);
        int y=scene ? bar+15 : bar+29;
        int b=height-(scene ? 48 : 26);
        place(w,inputId,left+5,y+3,right-left-(scene ? 10 : 80),b-y-6);
        if (!scene) {
            int h=b-y-2;
            place(w,sendId,right-68,y+1,64,era==75 ? h/2 : h);
            if(era==75) place(w,207,right-68,y+1+h/2,64,h/2);
        }
        InvalidateRect(w,nullptr,TRUE);
    }
    void paint(HDC dc,int width,int height) {
        int right=width-inset,bar=height-bottom;
        if(era==50) {
            fill(dc,{0,0,width,height},RGB(86,117,192));
            glass(dc,{0,0,right,top});
            label(dc,{8,0,right-2,top},"To:  "+recipient.name+"  <"+recipient.address+">",ink);
            gradient(dc,{right,0,width,height-21},RGB(91,119,194),RGB(66,90,153));
            int y=0;
            for(auto title : {"Start Camera","Start Talking","I want to..."}) {
                gradient(dc,{right,y,width,y+24},RGB(142,166,222),RGB(98,129,201));
                label(dc,{right+6,y,width-12,y+24},title,white,fonts().bold);
                arrow(dc,width-14,y+11,white);
                y+=25;
            }
            int j=0;
            for(auto title : {"Invite Someone","Send a File or Photo","Send E-mail","Browse the Web",
                             "Remote Assistance","Share an Application","Start Whiteboard","Make a Phone Call"}) {
                if (y+24>height-42) break;
                constexpr Icon icons[]={Person,File,Mail,Find,Person,Activities,File,Mic};
                icon(dc,right+6,y+3,icons[j++]);
                label(dc,{right+29,y,width-3,y+24},title,white);
                y+=25;
            }
            label(dc,{right+30,height-46,width-6,height-22},"More",white,fonts().bold);
        } else {
            gradient(dc,{0,0,width,height/2},scene ? white : RGB(198,217,242),white);
            gradient(dc,{0,height/2,width,height},white,live ? RGB(227,241,247) : RGB(218,228,246));
            int x=scene ? 17 : right+11;
            if (scene) {
                sceneHeader(dc,width,100);
                label(dc,{left,42,width-7,71},recipient.name,ink,fonts().title);
                label(dc,{left,70,width-7,96},recipient.address);
                label(dc,{15,0,width-5,30},"Photos     Files     Video     Call     Games     Activities     Invite     Block",ink);
            } else {
                struct Action { Icon icon; const char *name; int span; };
                const Action actions[]={{Person,"Invite",58},{File,"Send Files",77},{Camera,era==62 ? "Webcam" : "Video",63},
                      {Mic,era==62 ? "Audio" : "Voice",52},{Activities,"Activities",69},{Game,"Games",57},{Block,"Block",45}};
                int start=8;
                glass(dc,{0,0,width,live ? 40 : 53});
                for(int i=0;i<(live ? 7 : era==62 ? 5 : 6);++i) {
                    auto a=actions[i];
                    int len=live ? 36 : a.span;
                    if (live || !artwork.toolbar[i].drawNative(dc,start+len/2,16))
                        icon(dc,start+len/2-9,live ? 11 : 8,a.icon);
                    if (!live) label(dc,{start,30,start+len,50},a.name,ink,fonts().body,DT_CENTER);
                    start+=len;
                }
                if(!live) {
                    if (!artwork.logo.drawNative(dc,width-36,12))
                        label(dc,{width-69,0,width-14,28},"msn",ink,fonts().title,DT_RIGHT);
                    shape(dc,{left,58,right,top+6},RGB(236,242,255),edge,8);
                    label(dc,{left+6,58,right-25,top},"To:  "+recipient.name,ink,fonts().bold);
                    icon(dc,right-22,60,Camera);
                }
            }
            photo(dc,x,scene ? 42 : live ? 49 : 58,104,false,recipient.state,recipient.address.empty());
            int mine=era==62 ? 62 : 98;
            photo(dc,x+(104-mine)/2,height-32-mine,mine,true,statusMenu.badge);
            arrow(dc,x+95,height-26);
        }
        shape(dc,{left,top,right,bar-6},white,edge);
        if (scene) {
            shape(dc,{left,bar+11,right,height-47},white,edge,5);
            glass(dc,{left,height-46,right,height-20});
            label(dc,{left,bar-9,right,bar+10},"Press Enter to send",RGB(105,124,140));
        } else {
            glass(dc,{left,bar,right,bar+26});
            if (era==50) {
                icon(dc,left+6,bar+4,Block);
                label(dc,{left+29,bar,right,bar+24},"Block",blue);
            }
            if(era==62 || era==75) {
                icon(dc,left+104,bar+4,era==62 ? File : Mic);
                label(dc,{left+124,bar,right,bar+23},era==62 ? "Backgrounds" : "Voice Clip");
            }
            shape(dc,{left,bar+27,right-72,height-25},white,edge,6);
            if(era==50) fill(dc,{0,height-21,width,height},GetSysColor(COLOR_BTNFACE));
            else glass(dc,{left,height-23,right,height-2});
            label(dc,{left+5,height-22,right,height-2},"Local conversation",RGB(78,96,121));
        }
    }
    static void drawButton(const DRAWITEMSTRUCT &item) {
        HDC dc=item.hDC;
        auto r=item.rcItem;
        glass(dc,r);
        if(item.CtlID==fontId) {
            label(dc,{4,0,24,r.bottom},"A",ink,fonts().title);
            if (!live) label(dc,{24,0,r.right,r.bottom},"Font");
        } else {
            icon(dc,3,3,item.CtlID==smileId ? Smiley : Nudge);
            if (item.CtlID==smileId) {
                if (era==50) label(dc,{23,0,r.right,r.bottom},"Emoticons");
                arrow(dc,r.right-7,10);
            }
        }
        if(item.itemState&(ODS_FOCUS|ODS_SELECTED)) DrawFocusRect(dc,&r);
    }
    void command(HWND w,int cmd,int event) {
        auto input=GetDlgItem(w,inputId),log=GetDlgItem(w,logId);
        if(cmd==inputId && event==EN_CHANGE && !scene)
            EnableWindow(GetDlgItem(w,sendId),GetWindowTextLengthA(input)>0);
        if (cmd==sendId || (cmd==nudgeId && era>=75)) {
            std::string line;
            if(cmd==sendId) {
                int length=GetWindowTextLengthA(input);
                if (!length) return;
                std::vector<char> buffer(length+1);
                GetWindowTextA(input,buffer.data(),length+1);
                line=self+" says:\r\n    "+buffer.data()+"\r\n\r\n";
                SetWindowTextA(input,"");
                if (!scene) EnableWindow(GetDlgItem(w,sendId),FALSE);
            } else line="You have just sent a nudge!\r\n\r\n";
            int last=GetWindowTextLengthA(log);
            SendMessage(log,EM_SETSEL,last,last);
            SendMessageA(log,EM_REPLACESEL,FALSE,reinterpret_cast<LPARAM>(line.c_str()));
            SendMessage(log,EM_SCROLLCARET,0,0);
            SetFocus(input);
        } else if(cmd==smileId || cmd==fontId) {
            RECT anchor{}; GetWindowRect(GetDlgItem(w,cmd),&anchor);
            HMENU menu=CreatePopupMenu();
            if (cmd==smileId) {
                AppendMenuA(menu,MF_STRING,1,"Smile    :-)");
                AppendMenuA(menu,MF_STRING,2,"Wink     ;-)");
                AppendMenuA(menu,MF_STRING,3,"Thumbs up    (Y)");
            } else {
                AppendMenuA(menu,MF_STRING,1,"Regular");
                AppendMenuA(menu,MF_STRING,2,"Bold");
            }
            int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_LEFTALIGN,anchor.left,anchor.bottom,0,w,nullptr);
            DestroyMenu(menu);
            if (choice && cmd==smileId)
                SendMessageA(input,EM_REPLACESEL,TRUE,reinterpret_cast<LPARAM>(choice==1 ? ":-)" : choice==2 ? ";)" : "(Y)"));
            if (choice && cmd==fontId)
                SendMessage(input,WM_SETFONT,reinterpret_cast<WPARAM>(choice==1 ? fonts().body : fonts().bold),TRUE);
            SetFocus(input);
        } else if (cmd==chooseArtId) chooseArtwork(w,true);
        else if (cmd==401) DestroyWindow(w);
        else if (cmd==402) SendMessage(input,WM_PASTE,0,0);
        else if (cmd==403) SendMessage(log,EM_SETSEL,0,-1);
    }
    static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        auto *c=reinterpret_cast<Conversation *>(GetWindowLongPtr(w,GWLP_USERDATA));
        if(msg==WM_CREATE) {
            auto *info=reinterpret_cast<CREATESTRUCT *>(lp);
            c=new Conversation(*static_cast<Conversation *>(info->lpCreateParams));
            SetWindowLongPtr(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c));
            c->create(w);
            return 0;
        }
        if(msg==WM_GETMINMAXINFO) {
            reinterpret_cast<MINMAXINFO *>(lp)->ptMinTrackSize={460,403};
            return 0;
        }
        if(c) switch(msg) {
            case WM_SIZE: if(wp!=SIZE_MINIMIZED) c->layout(w,LOWORD(lp),HIWORD(lp));return 0;
            case WM_SETFOCUS: SetFocus(GetDlgItem(w,inputId));return 0;
            case WM_PAINT: {
                PAINTSTRUCT ps{}; RECT r{}; GetClientRect(w,&r);
                HDC dc=BeginPaint(w,&ps); c->paint(dc,r.right,r.bottom); EndPaint(w,&ps);
                return 0;
            }
            case WM_DRAWITEM: drawButton(*reinterpret_cast<DRAWITEMSTRUCT *>(lp));return TRUE;
            case WM_CTLCOLORSTATIC:
                if (GetDlgCtrlID(reinterpret_cast<HWND>(lp))==logId) {
                    SetBkColor(reinterpret_cast<HDC>(wp),white);
                    return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
                }
                break;
            case WM_COMMAND: c->command(w,LOWORD(wp),HIWORD(wp));return 0;
            case WM_NCDESTROY: SetWindowLongPtr(w,GWLP_USERDATA,0);delete c;break;
        }
        return DefWindowProcA(w,msg,wp,lp);
    }
};

inline void menuItem(HMENU bar,const char *title,int command,const char *text) {
    HMENU popup=CreatePopupMenu();
    AppendMenuA(popup,command ? MF_STRING : MF_GRAYED,command,text);
    AppendMenuA(bar,MF_POPUP,reinterpret_cast<UINT_PTR>(popup),title);
}

inline HWND openChat(const char *className,const Contact &c,const std::string &self,
                     const std::vector<std::string> &transcript) {
    Conversation data{c,self,{}};
    if (!live) data.history="Never give out your password or credit card number in an instant message conversation.\r\n\r\n";
    if (c.address=="andrei@escargot.chat")
        for (auto &line : transcript) data.history+=line+"\r\n\r\n";
    HMENU menu=nullptr;
    if (!live) {
        menu=CreateMenu();
        menuItem(menu,"&File",401,"&Close");
        menuItem(menu,"&Edit",402,"&Paste");
        if(era==50) menuItem(menu,"&View",403,"Select &All");
        menuItem(menu,"&Actions",Conversation::smileId,"Insert an &Emoticon");
        if(era!=50) menuItem(menu,"&Tools",Conversation::fontId,"&Font");
        menuItem(menu,"&Help",chooseArtId,"Art&work...");
    }
    auto title=c.name+(era==85 ? "" : " - Conversation");
    auto w=CreateWindowExA(0,className,title.c_str(),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
                365,18,era==50 ? 466 : 546,era==50 ? 431 : 476,nullptr,menu,GetModuleHandleA(nullptr),&data);
    if (w) { ShowWindow(w,SW_SHOW); UpdateWindow(w); SetFocus(GetDlgItem(w,Conversation::inputId)); }
    return w;
}
inline std::vector<std::string> previewTranscript() {
    return {"Darkahn (Andrei) says:\r\n    Hey! Are you there?", "Vespera says:\r\n    Hi! Just signed in. :-)"};
}
} // namespace messenger
