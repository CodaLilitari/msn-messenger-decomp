#pragma once

#include "messenger_art.h"
#include "msn_com.h"

namespace messenger {

// English RT_MENU 200 and 223. In 2009, 40169 became Away.
// This changes the local UI only. No presence update is sent.
struct StatusMenu {
    struct Choice {
        UINT id;
        const char *label;
        msn::com::MISTATUS state;
        Presence badge;
    };

    HMENU menu = nullptr;
    std::vector<Choice> choices;
    msn::com::MISTATUS state = msn::com::MISTATUS_OFFLINE;
    std::string text = "Not Signed In";
    Presence badge = Offline;

    void appendTo(HMENU file) {
        using namespace msn::com;
        choices={{40166,scene ? "A&vailable" : "&Online",MISTATUS_ONLINE,Online},
                 {40168,"&Busy",MISTATUS_BUSY,Busy}};
        if (scene) choices.push_back({40169,"&Away",MISTATUS_AWAY,Away});
        else {
            choices.push_back({40169,live ? "B&e right back" : "B&e Right Back",MISTATUS_BE_RIGHT_BACK,Away});
            choices.push_back({40170,"&Away",MISTATUS_AWAY,Away});
            choices.push_back({40171,live ? "I&n a call" : "On The &Phone",MISTATUS_ON_THE_PHONE,Busy});
            choices.push_back({40172,live ? "Out to &lunch" : "Out To &Lunch",MISTATUS_OUT_TO_LUNCH,Away});
        }
        choices.push_back({40167,live ? "Appear o&ffline" : "Appear O&ffline",MISTATUS_INVISIBLE,Offline});
        menu=CreatePopupMenu();
        for (auto &item : choices) AppendMenuA(menu,MF_STRING,item.id,item.label);
        AppendMenuA(file,MF_POPUP,reinterpret_cast<UINT_PTR>(menu),live ? "S&tatus" : "&My Status");
        set(MISTATUS_ONLINE);
    }

    void set(msn::com::MISTATUS value) {
        state=value;
        text="Not Signed In";
        badge=Offline;
        for (auto &item : choices) {
            if (item.state==state) {
                text=item.label;
                text.erase(text.find('&'),1);
                badge=item.badge;
            }
            CheckMenuItem(menu,item.id,MF_BYCOMMAND|(item.state==state ? MF_CHECKED : MF_UNCHECKED));
        }
    }

    static BOOL CALLBACK repaint(HWND hwnd,LPARAM) {
        InvalidateRect(hwnd,nullptr,FALSE);
        return TRUE;
    }

    bool handle(UINT id) {
        for (auto &item : choices) {
            if (item.id!=id) continue;
            set(item.state);
            // The 2009 profile frame appears in each open conversation too.
            EnumThreadWindows(GetCurrentThreadId(),repaint,0);
            return true;
        }
        return false;
    }

    void click(HWND hwnd,int y) const {
        constexpr int bottom=live ? 30 : 42;
        if (y<(live || era==50 ? 0 : 19) || y>=bottom) return;
        POINT p{live || era==75 ? 68 : 45,bottom};
        ClientToScreen(hwnd,&p);
        TrackPopupMenu(menu,TPM_LEFTALIGN,p.x,p.y,0,hwnd,nullptr);
    }
};

inline StatusMenu statusMenu;
} // namespace messenger
