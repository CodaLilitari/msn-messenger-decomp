#pragma once
#include "contact_view.h"
#include "messenger_setup.h"
#include "emoticon_picker.h"
#include "transcript.h"
#include <commdlg.h>
#include <cstdlib>

namespace messenger {
struct Conversation;

// What a signed-in desktop does for its conversations. Without one, text stays in the window.
struct ConversationHost {
    virtual void send(HWND w,const std::string &text)=0;
    virtual void typing(HWND w)=0;
    virtual void command(HWND w,int id)=0;
    virtual void styleChanged(const MessageStyle &style)=0;
    virtual void closed(HWND w,int chat)=0;
protected:
    ~ConversationHost()=default;
};

struct Conversation {
    Contact recipient;
    std::string self;
    std::string history;
    ConversationHost *host=nullptr;
    int chat=0;                                               // The session's number for this conversation
    std::vector<std::pair<std::string,std::string>> people{}; // Address and name of everybody else present
    bool shared=false;                                        // Has had more than one other person
    std::string status="Local conversation", resting{};     // The bottom line, and what it goes back to
    MessageStyle style{"Tahoma"};
    DWORD typedAt=0;
    static constexpr int logId=201,inputId=202,sendId=203,nudgeId=204,smileId=205,fontId=206,blockId=208,inviteId=209,noteId=210;
    static constexpr int typingTimer=1;
    // Commands of the retail conversation menu, resource 109
    static constexpr int addCommand=40263,blockCommand=40276,inviteCommand=40269,undoCommand=40223,cutCommand=40218,
                         copyCommand=40219,deleteCommand=40221,smallestText=40212;
    static constexpr int top=era==50 ? 32 : scene ? 105 : live ? 48 : 81;
    static constexpr int bottom=scene ? 127 : era==50 ? 122 : 129;
    static constexpr int left=scene ? 141 : era==50 ? 4 : 11;
    static constexpr int inset=era==50 ? 155 : scene ? 16 : 131;

    static LRESULT CALLBACK typing(HWND edit,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR) {
        if (msg==WM_SYSKEYDOWN && wp==VK_DOWN) {
            SendMessage(GetParent(edit),WM_COMMAND,smileId,0);
            return 0;
        }
        if (era==50 && wp==VK_RETURN && (msg==WM_KEYDOWN || msg==WM_CHAR)) {
            // This editor may act on either message. Handle the first and drop the second.
            if (msg==WM_CHAR) return 0;
            if (GetKeyState(VK_SHIFT)&0x8000) SendMessageW(edit,EM_REPLACESEL,TRUE,reinterpret_cast<LPARAM>(L"\r"));
            else SendMessage(GetParent(edit),WM_COMMAND,sendId,0);
            return 0;
        }
        if (msg==WM_CHAR && wp==VK_RETURN && !(GetKeyState(VK_SHIFT)&0x8000)) {
            SendMessage(GetParent(edit),WM_COMMAND,sendId,0);
            return 0;
        }
        return DefSubclassProc(edit,msg,wp,lp);
    }

    void create(HWND w) {
        const char *editor=era==50 ? "RichEdit20W" : "EDIT";
        auto log=child(w,logId,editor,era==50 ? "" : history.c_str(),ES_MULTILINE|WS_VSCROLL|ES_READONLY|ES_AUTOVSCROLL);
        SendMessage(log,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(5,4));
        auto input=child(w,inputId,editor,"",WS_TABSTOP|ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN);
        // The retail client stops at 400 characters. That always fits in one message.
        SendMessage(input,EM_SETLIMITTEXT,era==50 ? msn::msnp8::kMaxTyped : 4096,0);
        if (era==50) {
            SendMessage(input,EM_SETTEXTMODE,TM_PLAINTEXT,0);
            SendMessage(input,EM_SETEVENTMASK,0,ENM_CHANGE);
            setEditorStyle(input,style);
            setEditorStyle(log,style);
            if (!history.empty()) Transcript{log}.notice(trimmed(history)+"\n");
        }
        SetWindowSubclass(input,typing,1,0);
        if (!scene) {
            child(w,sendId,"BUTTON","&Send",BS_DEFPUSHBUTTON|WS_TABSTOP|WS_DISABLED);
            if(era==75) child(w,207,"BUTTON","Search",WS_DISABLED);
        }
        child(w,smileId,"BUTTON","Emoticons",BS_OWNERDRAW|WS_TABSTOP);
        child(w,fontId,"BUTTON","Font",BS_OWNERDRAW|WS_TABSTOP);
        if(era>=75) child(w,nudgeId,"BUTTON","Send a nudge",BS_OWNERDRAW|WS_TABSTOP);
        if (host) { // Last, so that Tab goes from the editor to Send
            child(w,blockId,"BUTTON","&Block",BS_OWNERDRAW|WS_TABSTOP);
            child(w,inviteId,"BUTTON","&Invite Someone",BS_OWNERDRAW|WS_TABSTOP);
            child(w,noteId,"STATIC",status.c_str(),SS_LEFTNOWORDWRAP|SS_NOPREFIX|SS_ENDELLIPSIS);
        }
    }
    void layout(HWND w,int width,int height) {
        int right=width-inset,bar=height-bottom;
        place(w,logId,left+1,top+1,right-left-2,bar-top-8);
        int tools=scene ? height-45 : bar+1;
        int x=left+(era==50 ? 80 : live ? 77 : 4);
        if (host) {
            place(w,blockId,left+1,tools,76,23);
            place(w,inviteId,right+1,76,inset-2,24);
            place(w,noteId,left+5,height-18,width-left-12,16);
        }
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
            std::string to=recipient.name+"  <"+recipient.address+">";
            if (people.size()>1) {
                to.clear();
                for (auto &p : people) to+=(to.empty() ? "" : ", ")+p.second;
            }
            label(dc,{8,0,right-2,top},"To:  "+to,ink);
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
                // In a live conversation only the first of these does anything.
                label(dc,{right+29,y,width-3,y+24},title,host ? RGB(150,170,220) : white);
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
            if (era==50 && !host) {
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
            if (!host) label(dc,{left+5,height-22,right,height-2},status,RGB(78,96,121));
        }
    }
    static void drawButton(const DRAWITEMSTRUCT &item) {
        HDC dc=item.hDC;
        auto r=item.rcItem;
        if (item.CtlID==inviteId) { // Part of the blue task pane
            gradient(dc,r,RGB(86,113,188),RGB(82,109,183));
            icon(dc,5,3,Person);
            label(dc,{28,0,r.right,r.bottom},"Invite Someone",item.itemState&ODS_DISABLED ? RGB(150,170,220) : white);
            if (item.itemState&(ODS_FOCUS|ODS_SELECTED)) DrawFocusRect(dc,&r);
            return;
        }
        glass(dc,r);
        if (item.CtlID==blockId) {
            icon(dc,5,3,Block);
            label(dc,{28,0,r.right,r.bottom},windowText(item.hwndItem),item.itemState&ODS_DISABLED ? RGB(140,150,170) : blue);
        } else if(item.CtlID==fontId) {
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
        if(cmd==inputId && event==EN_CHANGE) {
            const bool any=GetWindowTextLengthW(input)>0;
            if (!scene) EnableWindow(GetDlgItem(w,sendId),any);
            // One notice every few seconds is enough. The other side shows it for a while.
            if (host && any && (!typedAt || GetTickCount()-typedAt>4000)) {
                typedAt=GetTickCount();
                host->typing(w);
            }
        }
        if (cmd==sendId || (cmd==nudgeId && era>=75)) {
            std::string text;
            if(cmd==sendId) {
                text=windowText(input);
                if (host && trimmed(text).empty()) return;
                if (text.empty()) return;
                SetWindowTextW(input,L"");
                if (!scene) EnableWindow(GetDlgItem(w,sendId),FALSE);
            }
            typedAt=0;
            if (host) {
                host->send(w,text);
            } else if (era==50) {
                Transcript{log}.message(self,text,style);
            } else {
                auto line=wide(cmd==sendId ? self+" says:\r\n    "+text+"\r\n\r\n" : "You have just sent a nudge!\r\n\r\n");
                int last=GetWindowTextLengthW(log);
                SendMessage(log,EM_SETSEL,last,last);
                SendMessageW(log,EM_REPLACESEL,FALSE,reinterpret_cast<LPARAM>(line.c_str()));
                SendMessage(log,EM_SCROLLCARET,0,0);
            }
            SetFocus(input);
        } else if(cmd==smileId) {
            EmoticonPicker::show(w,GetDlgItem(w,smileId),input);
        } else if (cmd==fontId && era==50) {
            chooseFont(w,input);
        } else if(cmd==fontId) {
            RECT anchor{}; GetWindowRect(GetDlgItem(w,cmd),&anchor);
            HMENU menu=CreatePopupMenu();
            AppendMenuA(menu,MF_STRING,1,"Regular");
            AppendMenuA(menu,MF_STRING,2,"Bold");
            int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_LEFTALIGN,anchor.left,anchor.bottom,0,w,nullptr);
            DestroyMenu(menu);
            if (choice)
                SendMessage(input,WM_SETFONT,reinterpret_cast<WPARAM>(choice==1 ? fonts().body : fonts().bold),TRUE);
            SetFocus(input);
        } else if (cmd==chooseArtId) chooseArtwork(w,true);
        else if (cmd==401) DestroyWindow(w);
        else if (cmd==402) SendMessage(input,WM_PASTE,0,0);
        else if (cmd==403) SendMessage(era==50 && GetFocus()==input ? input : log,EM_SETSEL,0,-1);
        else if (cmd==undoCommand) SendMessage(input,EM_UNDO,0,0);
        else if (cmd==cutCommand || cmd==deleteCommand) SendMessage(input,cmd==cutCommand ? WM_CUT : WM_CLEAR,0,0);
        else if (cmd==copyCommand) SendMessage(GetFocus()==log ? log : input,WM_COPY,0,0);
        else if (cmd>=smallestText && cmd<smallestText+5) {
            constexpr int percent[]={70,85,100,125,160};
            for (auto edit : {log,input}) SendMessage(edit,EM_SETZOOM,percent[cmd-smallestText],100);
            CheckMenuRadioItem(GetMenu(w),smallestText,smallestText+4,cmd,MF_BYCOMMAND);
        } else if (host && (cmd==blockId || cmd==inviteId || cmd==addCommand || cmd==blockCommand || cmd==inviteCommand))
            host->command(w,cmd==blockId ? blockCommand : cmd==inviteId ? inviteCommand : cmd);
    }

    // The message font travels with each message: name, effects and color, but no size.
    void chooseFont(HWND w,HWND input) {
        auto f=charFormat(style);
        LOGFONTW font{};
        font.lfHeight=-12;
        font.lfCharSet=DEFAULT_CHARSET;
        font.lfWeight=style.bold ? FW_BOLD : FW_NORMAL;
        font.lfItalic=style.italic;
        font.lfUnderline=style.underline;
        font.lfStrikeOut=style.strikeout;
        lstrcpynW(font.lfFaceName,f.szFaceName,LF_FACESIZE);
        CHOOSEFONTW ask{};
        ask.lStructSize=sizeof(ask);
        ask.hwndOwner=w;
        ask.lpLogFont=&font;
        ask.rgbColors=style.color;
        ask.Flags=CF_SCREENFONTS|CF_EFFECTS|CF_INITTOLOGFONTSTRUCT|CF_NOSIZESEL|CF_NOVERTFONTS;
        if (ChooseFontW(&ask)) {
            style.font=narrow(font.lfFaceName);
            style.bold=font.lfWeight>=FW_SEMIBOLD;
            style.italic=font.lfItalic;
            style.underline=font.lfUnderline;
            style.strikeout=font.lfStrikeOut;
            style.color=ask.rgbColors&0xFFFFFF;
            style.charset=font.lfCharSet;
            style.pitch=font.lfPitchAndFamily;
            setEditorStyle(input,style);
            if (host) host->styleChanged(style);
        }
        SetFocus(input);
    }

    static Conversation *of(HWND w) { return reinterpret_cast<Conversation *>(GetWindowLongPtr(w,GWLP_USERDATA)); }

    // Show something in the bottom line. A typing notice goes away again by itself.
    void show(HWND w,const std::string &text,bool passing=false) {
        status=text;
        if (!passing) resting=text;
        KillTimer(w,typingTimer);
        if (passing) SetTimer(w,typingTimer,8000,nullptr);
        SetDlgItemTextW(w,noteId,wide(text).c_str());
    }

    // Tab and Alt+S from the 5.0 client's message loop. Its editors would keep them otherwise.
    static bool key(const MSG &msg) {
        HWND w=GetAncestor(msg.hwnd,GA_ROOT);
        wchar_t cls[32]{};
        if (era!=50 || !GetClassNameW(w,cls,32) || lstrcmpW(cls,L"IMWindowClass")) return false;
        if (msg.message==WM_SYSKEYDOWN && msg.wParam=='S') {
            if (IsWindowEnabled(GetDlgItem(w,sendId))) SendMessage(w,WM_COMMAND,sendId,0);
            return true;
        }
        if (msg.message!=WM_KEYDOWN || msg.wParam!=VK_TAB || GetKeyState(VK_CONTROL)<0) return false;
        if (auto next=GetNextDlgTabItem(w,msg.hwnd,GetKeyState(VK_SHIFT)<0)) SetFocus(next);
        return true;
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
                if (GetDlgCtrlID(reinterpret_cast<HWND>(lp))==noteId) {
                    SetTextColor(reinterpret_cast<HDC>(wp),RGB(78,96,121));
                    SetBkColor(reinterpret_cast<HDC>(wp),GetSysColor(COLOR_BTNFACE));
                    return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
                }
                if (GetDlgCtrlID(reinterpret_cast<HWND>(lp))==logId) {
                    SetBkColor(reinterpret_cast<HDC>(wp),white);
                    return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
                }
                break;
            case WM_COMMAND: c->command(w,LOWORD(wp),HIWORD(wp));return 0;
            case WM_TIMER:
                if (wp==typingTimer) c->show(w,c->resting);
                return 0;
            case WM_NCDESTROY:
                SetWindowLongPtr(w,GWLP_USERDATA,0);
                if (c->host) c->host->closed(w,c->chat);
                delete c;
                break;
        }
        return DefWindowProcW(w,msg,wp,lp);
    }
};

inline void menuItem(HMENU bar,const char *title,int command,const char *text) {
    HMENU popup=CreatePopupMenu();
    AppendMenuA(popup,command ? MF_STRING : MF_GRAYED,command,text);
    AppendMenuA(bar,MF_POPUP,reinterpret_cast<UINT_PTR>(popup),title);
}

// The 5.0 menu, resource 109. Commands without a service or window behind them are gray.
inline HMENU conversationMenu(bool online) {
    auto bar=CreateMenu();
    auto popup=[&](const char *title,std::initializer_list<std::pair<int,const char *>> items) {
        auto menu=CreatePopupMenu();
        for (auto &item : items) {
            if (!item.second) AppendMenuA(menu,MF_SEPARATOR,0,nullptr);
            else AppendMenuA(menu,item.first>0 ? MF_STRING : MF_GRAYED,UINT(std::abs(item.first)),item.second);
        }
        AppendMenuA(bar,MF_POPUP,reinterpret_cast<UINT_PTR>(menu),title);
        return menu;
    };
    using C=Conversation;
    const int sign=online ? 1 : -1;
    popup("&File",{{-40014,"&Save"},{-40015,"Save &as..."},{0,nullptr},{-40275,"Send a &File or Photo..."},{0,nullptr},{401,"&Close"}});
    popup("&Edit",{{C::undoCommand,"&Undo\tCtrl+Z"},{0,nullptr},{C::cutCommand,"Cu&t\tCtrl+X"},{C::copyCommand,"&Copy\tCtrl+C"},
                   {402,"&Paste\tCtrl+V"},{C::deleteCommand,"&Delete\tDel"},{0,nullptr},{403,"&Select All\tCtrl+A"},
                   {0,nullptr},{C::fontId,"Change &Font..."}});
    auto view=popup("&View",{});
    auto sizes=CreatePopupMenu();
    int id=C::smallestText+5;
    for (auto name : {"Lar&gest","&Larger","&Medium","&Smaller","Sm&allest"}) AppendMenuA(sizes,MF_STRING,UINT(--id),name);
    CheckMenuRadioItem(sizes,C::smallestText,C::smallestText+4,C::smallestText+2,MF_BYCOMMAND);
    AppendMenuA(view,MF_POPUP,reinterpret_cast<UINT_PTR>(sizes),"&Text Size");
    popup("&Actions",{{sign*C::addCommand,"&Add to Contacts"},{sign*C::blockCommand,"&Block"},{0,nullptr},
                      {sign*C::inviteCommand,"&Invite Someone to this Conversation..."},{0,nullptr},{C::smileId,"Insert an &Emoticon"}});
    popup("&Help",{{int(chooseArtId),"Art&work..."}});
    return bar;
}

inline HWND createChat(const char *className,Conversation &data,int show) {
    HMENU menu=nullptr;
    if (era==50) {
        menu=conversationMenu(data.host!=nullptr);
    } else if (!live) {
        menu=CreateMenu();
        menuItem(menu,"&File",401,"&Close");
        menuItem(menu,"&Edit",402,"&Paste");
        menuItem(menu,"&Actions",Conversation::smileId,"Insert an &Emoticon");
        menuItem(menu,"&Tools",Conversation::fontId,"&Font");
        menuItem(menu,"&Help",chooseArtId,"Art&work...");
    }
    auto title=wide(data.recipient.name+(era==85 ? "" : " - Conversation"));
    // Later live windows step down and right so that none hides another.
    static int count=0;
    const int step=data.host ? 22*(count++%8) : 0;
    auto w=CreateWindowExW(0,wide(className).c_str(),title.c_str(),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
                365+step,18+step,era==50 ? 466 : 546,era==50 ? 431 : 476,nullptr,menu,GetModuleHandleA(nullptr),&data);
    if (!w) return nullptr;
    ShowWindow(w,show);
    if (show==SW_SHOW) { UpdateWindow(w); SetFocus(GetDlgItem(w,Conversation::inputId)); }
    return w;
}

inline std::string conversationAdvice() {
    return "Never give out your password or credit card number in an instant message conversation.\r\n\r\n";
}

inline HWND openChat(const char *className,const Contact &c,const std::string &self,
                     const std::vector<std::string> &transcript) {
    Conversation data{c,self,{}};
    if (!live) data.history=conversationAdvice();
    const bool sample=c.address=="andrei@escargot.chat";
    if (sample && era!=50)
        for (auto &line : transcript) data.history+=line+"\r\n\r\n";
    auto w=createChat(className,data,SW_SHOW);
    if (w && sample && era==50) for (auto &line : transcript) {
        const Transcript log{GetDlgItem(w,Conversation::logId)};
        const auto at=line.find(" says:\r\n");
        if (at==std::string::npos) log.notice(line);
        else log.message(line.substr(0,at),trimmed(line.substr(at+8)),data.style);
    }
    return w;
}

// The window procedure is a Unicode one, so that titles can hold any letters.
inline void registerChat(const char *className,HINSTANCE instance) {
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof(wc);
    wc.hIconSm=windowIcon();
    wc.lpfnWndProc=Conversation::proc;
    wc.hInstance=instance;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
    const auto name=wide(className);
    wc.lpszClassName=name.c_str();
    RegisterClassExW(&wc);
}

inline std::vector<std::string> previewTranscript() {
    return {"Darkahn (Andrei) says:\r\n    Hey! Are you there?", "Vespera says:\r\n    Hi! Just signed in. :-)"};
}
} // namespace messenger
