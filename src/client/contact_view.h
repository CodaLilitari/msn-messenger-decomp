#pragma once
#include "status_menu.h"
#include <algorithm>
#include <cctype>

namespace messenger {

struct Contact {
    std::string name, address;
    Presence state;
    std::vector<std::string> groups = {"Other Contacts"};
    std::string note{};   // Shown after the name in place of the plain Busy or Away
    bool blocked = false;
};

inline std::vector<Contact> sampleContacts() {
    return {{"Darkahn (Andrei)","andrei@escargot.chat",Online,{"Friends"}},
            {"Lilitari","lily@escargot.chat",Busy,{"Friends"}},{"Wren","wren@escargot.chat",Away,{"Work"}},
            {"Muse","muse@escargot.chat",Offline,{"Friends"}},{"Red","red@escargot.chat",Offline,{"Work"}}};
}

inline std::string fold(std::string s) {
    for (char &ch : s) ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

struct ContactView {
    HWND tree = nullptr, search = nullptr;
    HIMAGELIST images = nullptr;
    std::vector<Contact> people;
    std::vector<std::string> groupNames;               // A server's groups, including empty ones
    std::vector<std::pair<HTREEITEM,std::string>> headings; // As shown
    static constexpr int searchId = 903;
    static constexpr int top = era==50 ? 64 : era==62 ? 86 : era==75 ? 114 : scene ? 104 : 116;
    static constexpr int bottom = era==50 ? 58 : era==62 ? 66 : era==75 ? 96 : scene ? 142 : 116;
    static constexpr int left = live || era==50 ? 6 : 36;

    HMENU sortMenu = nullptr;
    bool groups = false, groupOffline = false;
    static constexpr UINT byGroups = live ? 46492 : 40285;
    static constexpr UINT byStatus = live ? 46491 : 40286;
    static constexpr UINT allOffline = live ? 40292 : 40291;

    void appendSortMenu(HMENU parent) {
        if (scene) return;
        sortMenu=CreatePopupMenu();
        if (live) AppendMenuA(sortMenu,MF_STRING,byStatus,"&Status");
        AppendMenuA(sortMenu,MF_STRING,byGroups,"&Groups");
        if (!live) AppendMenuA(sortMenu,MF_STRING,byStatus,
            era==75 ? "&Online / Offline Status" : "&Online / Offline");
        AppendMenuA(sortMenu,MF_SEPARATOR,0,nullptr);
        AppendMenuA(sortMenu,MF_STRING,allOffline,
            live ? "Group o&ffline contacts together" : "Group O&ffline Contacts Together");
        AppendMenuA(parent,MF_POPUP,reinterpret_cast<UINT_PTR>(sortMenu),
            live ? "Sort &contacts by" : "Sort &Contacts By");
        checkSort();
    }

    void checkSort() {
        CheckMenuRadioItem(sortMenu,0,1,groups==live ? 1 : 0,MF_BYPOSITION);
        EnableMenuItem(sortMenu,allOffline,MF_BYCOMMAND|(groups ? MF_ENABLED : MF_GRAYED));
        CheckMenuItem(sortMenu,allOffline,MF_BYCOMMAND|(groupOffline ? MF_CHECKED : MF_UNCHECKED));
    }

    bool sort(UINT command) {
        if (!sortMenu) return false;
        if (command==byGroups || command==byStatus) groups=command==byGroups;
        else if (command==allOffline && groups) groupOffline=!groupOffline;
        else return false;
        checkSort();
        populate();
        return true;
    }

    void create(HWND parent,int number) {
        if(live) {
            search=child(parent,searchId,"EDIT","",WS_TABSTOP|ES_AUTOHSCROLL);
            SendMessage(search,EM_SETLIMITTEXT,180,0);
        }
        tree=child(parent,number,WC_TREEVIEWA,"",WS_TABSTOP|TVS_HASBUTTONS|TVS_LINESATROOT|
                   TVS_FULLROWSELECT|TVS_NOHSCROLL|TVS_SHOWSELALWAYS);
        TreeView_SetIndent(tree,16);
        TreeView_SetItemHeight(tree,live ? 21 : 18);
        const int width=scene ? 12 : 18;
        images=ImageList_Create(width,16,ILC_COLOR24|ILC_MASK,4,0);
        HDC screen=GetDC(parent),dc=CreateCompatibleDC(screen);
        HBITMAP bmp=CreateCompatibleBitmap(screen,width,16);
        HGDIOBJ old=SelectObject(dc,bmp);
        for (auto state : {Online,Busy,Away,Offline}) {
            fill(dc,{0,0,width,16},white);
            if (scene) {
                shape(dc,{1,4,10,13},color(state),mix(color(state),ink,40),4);
                gradient(dc,{2,5,9,9},mix(color(state),white,75),color(state));
            } else buddy(dc,0,0,16,state);
            // AddMasked reads the source through its own memory DC.
            SelectObject(dc,old);
            ImageList_AddMasked(images,bmp,white);
            SelectObject(dc,bmp);
        }
        SelectObject(dc,old); DeleteObject(bmp); DeleteDC(dc); ReleaseDC(parent,screen);
        TreeView_SetImageList(tree,images,TVSIL_NORMAL);
    }

    void destroy() {
        if (images) {
            TreeView_SetImageList(tree,nullptr,TVSIL_NORMAL);
            ImageList_Destroy(images);
            images=nullptr;
        }
    }

    // The heading a row belongs to, or the heading itself.
    std::string headingOf(HTREEITEM row) const {
        auto parent=row ? TreeView_GetParent(tree,row) : nullptr;
        for (auto &h : headings) if (h.first==(parent ? parent : row)) return h.second;
        return {};
    }

    void populate() {
        // The list is rebuilt for every change. Keep what the user selected, collapsed and scrolled to.
        struct Place { std::string heading,address; };
        auto placeOf=[&](HTREEITEM row) {
            auto c=selected(row);
            return Place{headingOf(row),c ? c->address : ""};
        };
        const Place chosen=placeOf(TreeView_GetSelection(tree)),first=placeOf(TreeView_GetFirstVisible(tree));
        std::vector<std::string> collapsed;
        for (auto &h : headings)
            if (TreeView_GetChild(tree,h.first) && !(TreeView_GetItemState(tree,h.first,TVIS_EXPANDED)&TVIS_EXPANDED))
                collapsed.push_back(h.second);
        rebuild();
        for (auto &h : headings)
            if (std::find(collapsed.begin(),collapsed.end(),h.second)!=collapsed.end()) TreeView_Expand(tree,h.first,TVE_COLLAPSE);
        auto find=[&](const Place &wanted) -> HTREEITEM {
            HTREEITEM other=nullptr;
            for (auto &h : headings) {
                if (wanted.address.empty() && h.second==wanted.heading) return h.first;
                for (auto row=TreeView_GetChild(tree,h.first);row;row=TreeView_GetNextSibling(tree,row)) {
                    auto c=selected(row);
                    if (!c || wanted.address.empty() || c->address!=wanted.address) continue;
                    if (h.second==wanted.heading) return row;
                    other=row; // Moved to another heading
                }
            }
            return other;
        };
        if (auto row=find(chosen)) TreeView_SelectItem(tree,row);
        if (auto row=find(first)) TreeView_SelectSetFirstVisible(tree,row);
        SendMessage(tree,WM_SETREDRAW,TRUE,0);
        InvalidateRect(tree,nullptr,TRUE);
    }

private:
    void rebuild() {
        auto needle=fold(search ? windowText(search) : "");
        SendMessage(tree,WM_SETREDRAW,FALSE,0);
        TreeView_DeleteAllItems(tree);
        headings.clear();
        auto insert=[&](HTREEITEM root,const std::string &label,int index) {
            auto text=wide(label);
            TVINSERTSTRUCTW row{};
            row.hParent=root; row.hInsertAfter=TVI_LAST;
            auto &item=row.item;
            item.mask=TVIF_TEXT|TVIF_PARAM|TVIF_STATE|TVIF_IMAGE|TVIF_SELECTEDIMAGE;
            item.pszText=&text[0];
            item.lParam=index+1;
            item.stateMask=TVIS_BOLD;
            item.state=index<0 ? TVIS_BOLD : 0;
            item.iImage=item.iSelectedImage=index<0 ? I_IMAGENONE : int(people[index].state);
            return reinterpret_cast<HTREEITEM>(SendMessageW(tree,TVM_INSERTITEMW,0,reinterpret_cast<LPARAM>(&row)));
        };
        const std::string offline=era==50 ? "Not Online" : "Offline";
        std::vector<std::string> names;
        if (scene) names={"Favorites","Groups","Other Contacts"};
        else if (!groups) names={"Online",offline};
        else {
            names=groupNames;
            for (auto &c : people) {
                if (groupOffline && c.state==Offline) continue;
                for (auto &group : c.groups)
                    if (std::find(names.begin(),names.end(),group)==names.end()) names.push_back(group);
            }
            if (groupOffline) names.push_back(offline);
        }
        for (size_t g=0;g<names.size();++g) {
            const auto &group=names[g];
            std::vector<int> rows;
            for (int i=0;i<int(people.size());++i) {
                const Contact &c=people[i];
                bool match;
                if (scene) match=g==(i<2 ? 0u : c.address.empty() ? 1u : 2u);
                else if (!groups) match=g==size_t(c.state==Offline);
                else if (groupOffline && c.state==Offline) match=g+1==names.size();
                else match=(!groupOffline || g+1<names.size()) && std::find(c.groups.begin(),c.groups.end(),group)!=c.groups.end();
                if (match && fold(c.name+" "+c.address).find(needle)!=std::string::npos) rows.push_back(i);
            }
            if (!needle.empty() && rows.empty()) continue;
            auto root=insert(TVI_ROOT,group+" ("+std::to_string(rows.size())+")",-1);
            headings.push_back({root,group});
            for (int i : rows) {
                auto &c=people[i];
                std::string s=c.name;
                if (!c.note.empty()) s+=" ("+c.note+")";
                else if (c.state==Busy) s+=" (Busy)";
                else if (c.state==Away) s+=" (Away)";
                if ((scene || (groups && !groupOffline)) && c.state==Offline) s+=" (Offline)";
                if (c.blocked) s+=" (Blocked)";
                if (era==75 && i==0) s+=" - Synthwave";
                insert(root,s,i);
            }
            TreeView_Expand(tree,root,TVE_EXPAND);
        }
        if (!TreeView_GetCount(tree)) insert(TVI_ROOT,"No contacts found",-1);
    }

public:
    const Contact *selected(HTREEITEM row) const {
        if (!row) return nullptr;
        TVITEMA item{}; item.mask=TVIF_PARAM; item.hItem=row;
        if (!TreeView_GetItem(tree,&item) || item.lParam<1 || size_t(item.lParam)>people.size()) return nullptr;
        return &people[item.lParam-1];
    }

    template<class Open>
    LRESULT notify(NMHDR *header,Open open) {
        if (header->hwndFrom!=tree) return 0;
        if (header->code==NM_CUSTOMDRAW) {
            auto *draw=reinterpret_cast<NMTVCUSTOMDRAW *>(header);
            if (draw->nmcd.dwDrawStage==CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (draw->nmcd.dwDrawStage==CDDS_ITEMPREPAINT && !(draw->nmcd.uItemState & CDIS_SELECTED))
                draw->clrText=draw->nmcd.lItemlParam ? RGB(36,36,42) : live ? ink : blue;
            return CDRF_DODEFAULT;
        }
        HTREEITEM row=TreeView_GetSelection(tree);
        if (header->code==NM_DBLCLK) {
            TVHITTESTINFO hit{};
            GetCursorPos(&hit.pt);
            ScreenToClient(tree,&hit.pt);
            row=TreeView_HitTest(tree,&hit);
            if (!(hit.flags & (TVHT_ONITEMLABEL|TVHT_ONITEMICON|TVHT_ONITEMRIGHT))) return 0;
        } else if (header->code!=NM_RETURN) return 0;
        if (auto c=selected(row)) { open(*c); return TRUE; }
        if (row && header->code==NM_RETURN) TreeView_Expand(tree,row,TVE_TOGGLE);
        return 0;
    }

    void layout(int w,int h) {
        if (search) MoveWindow(search,14,top-24,w-89,18,TRUE);
        MoveWindow(tree,left,top,w-left-6,h-top-bottom,TRUE);
    }

    void paint(HDC dc,int w,int h,const std::string &name) {
        const auto &status=statusMenu.text;
        Presence state=statusMenu.badge;
        fill(dc,{0,0,w,h},live ? RGB(235,245,249) : RGB(237,241,249));
        if (era==50) {
            gradient(dc,{0,0,w,42},white,RGB(213,229,250));
            buddy(dc,5,3,38,state);
            label(dc,{59,2,w-4,19},"My Status",RGB(131,129,123));
            arrow(dc,47,28);
            label(dc,{59,18,w-4,39},name.empty() ? status : name+" ("+status+")",ink,fonts().bold);
            fill(dc,{0,42,w,top},white);
            icon(dc,12,45,Mail);
            label(dc,{35,42,w-4,top},"Go to my e-mail inbox",blue,fonts().link);
        } else if (live) {
            if (scene) sceneHeader(dc,w,top-30);
            else {
                gradient(dc,{0,0,w,18},RGB(58,142,171),RGB(194,221,211));
                gradient(dc,{0,18,w,top-30},RGB(194,221,211),white);
            }
            photo(dc,9,9,52,true,state);
            arrow(dc,w-13,18);
            label(dc,{70,6,w-21,30},name+" ("+status+")",ink,scene ? fonts().title : fonts().bold);
            label(dc,{70,30,w-7,48},"<Enter a personal message>",ink);
            if (!scene) {
                int x=69;
                for (Icon i : {Mail,File,Person,Game,Mic}) { icon(dc,x,55,i);x+=30; }
            } else icon(dc,w-28,51,Mail);
            shape(dc,{8,top-28,w-51,top-4},white,edge);
            icon(dc,w-71,top-25,Find);
            icon(dc,w-45,top-25,Person); icon(dc,w-22,top-25,Activities);
        } else {
            gradient(dc,{0,0,w,14},RGB(201,215,245),white);
            gradient(dc,{0,14,w,top-22},white,RGB(207,220,243));
            if (artwork.logo.drawNative(dc,36,10)) label(dc,{64,1,w-5,20},"Messenger",ink,fonts().bold);
            else label(dc,{13,1,w-5,20},"msn  Messenger",ink,fonts().bold);
            if (era==75) {
                photo(dc,8,23,51,true,state);
                arrow(dc,w-13,30);
                label(dc,{68,19,w-21,41},name+" ("+status+")",ink,fonts().bold);
                if (!artwork.song.drawNative(dc,75,49)) icon(dc,67,41,Mic);
                label(dc,{89,40,w-6,60},"Daft Punk - Digital Love",blue,fonts().link);
            } else {
                buddy(dc,9,20,36,state);
                arrow(dc,w-13,30);
                label(dc,{52,20,w-21,41},name+" ("+status+")",ink,fonts().bold);
            }
            int y=top-49;
            if (era==75) {
                if (!artwork.mail.drawNative(dc,76,y+9)) icon(dc,68,y,Mail);
                label(dc,{88,y,108,y+19},"(1)",blue);
                if (!artwork.space.drawNative(dc,119,y+9)) icon(dc,110,y,Person);
                label(dc,{130,y,185,y+19},"My Space",blue);
                if (!artwork.today.drawNative(dc,196,y+9)) icon(dc,187,y,Activities);
                label(dc,{207,y,w-3,y+19},"MSN Today",blue);
            } else {
                icon(dc,52,y,Mail);
                label(dc,{75,y,w-4,y+19},"1 new e-mail message",blue);
            }
            // MSN service tabs and the contact command strip.
            int i=0;
            for (Icon tool : {Person,Mail,Game,Smiley,File,Camera,Activities}) {
                int y0=top-22+35*i;
                if (y0+35>h-5) break;
                shape(dc,{2,y0,42,y0+35},i ? RGB(222,232,250) : white,edge,12);
                if (!i) buddy(dc,4,y0+2,29,Online);
                else icon(dc,10,y0+8,tool);
                ++i;
            }
            glass(dc,{left,top-22,w-5,top});
            if (!artwork.add.drawNative(dc,left+12,top-11)) icon(dc,left+4,top-20,Person);
            label(dc,{left+25,top-22,w-8,top},"Add a Contact",blue);
        }
        shape(dc,{left-1,top-1,w-5,h-bottom+1},white,edge);
        int y=h-bottom;
        if (scene) {
            gradient(dc,{0,y,w,h},white,RGB(201,231,246));
            label(dc,{10,y+4,w-8,y+28},"What's new",ink,fonts().bold);
            label(dc,{10,y+28,w-8,y+48},"Darkahn updated a display picture.",blue);
            label(dc,{10,y+48,w-8,y+67},"Lilitari joined Retro-Decomp Circle.",ink);
            if (!artwork.banner.drawNative(dc,w/2,h-38)) {
                glass(dc,{8,h-68,w-8,h-8});
                buddy(dc,w/2-105,h-60,42,Online);
                label(dc,{w/2-50,h-68,w-10,h-8},"Windows Live",ink,fonts().title);
            }
        } else {
            int x=left+(w-6-left-216)/2;
            if (era==50) x=5;
            int width=era==50 ? w-10 : 216;
            int bh=era==50 ? 46 : 52;
            if (live) {
                label(dc,{9,y+1,w-6,y+20},"Advertisement",RGB(98,127,152));
                y+=14;
            }
            int center=era==50 ? w/2 : (left+w-5)/2;
            int available=w-left-8;
            bool banner=era==50 || available<237
                      ? artwork.banner.draw(dc,x,y+6,width,bh)
                      : artwork.banner.drawNative(dc,center,y+33);
            if (!banner) {
                shape(dc,{x,y+6,x+width,y+6+bh},white,edge);
                buddy(dc,x+6,y+7,bh-4,Online);
                label(dc,{x+bh+9,y+7,x+width-5,y+bh+3},live ? "Windows Live" : "msn   Messenger",ink,fonts().title);
                fill(dc,{x+1,y+bh+2,x+width-1,y+bh+5},RGB(250,189,54));
            }
            if (era>=75) {
                shape(dc,{left+3,h-30,w-61,h-6},RGB(248,249,250),edge);
                label(dc,{left+9,h-30,w-65,h-6},"Search the Web...",RGB(117,128,145));
                icon(dc,w-50,h-26,Find);
                arrow(dc,w-20,h-18);
            }
        }
    }
};
} // namespace messenger
