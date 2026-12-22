#pragma once

// A signed-in MSN Messenger 5.0: the session, the contact list and the conversations it feeds.
// The session works on its own thread. Everything here runs on the window thread.
#include "alert_view.h"
#include "connection.h"
#include "live_client.h"
#include "live_dialogs.h"
#include <deque>
#include <memory>
#include <mutex>

namespace messenger {

struct LiveDesktop final : ConversationHost {
    using Event=msn::net::LiveEvent;
    using Kind=Event::Kind;
    static constexpr UINT eventMessage=WM_APP+50;
    // A dialog that is closing can swallow a posted message, so waiting events are also looked for twice a second.
    static constexpr UINT_PTR eventTimer=50;

    // Retail command numbers from menus 200, 208, 223 and 30011
    static constexpr UINT addContact=40282,deleteContact=40289,addGroup=40271,personalSettings=40026,
        sendMessage=40040,blockContact=40203,leaveGroup=40281,deleteThis=40043,renameThis=40055,deleteThisGroup=40056,newGroup=40057;
    // One number per group for the menus that list them
    static constexpr UINT moveTo=45100,copyTo=45200,renameGroup=45300,deleteGroup=45400,mostGroups=100;

    ContactView &contacts;
    const char *chatClass;
    HWND frame=nullptr;
    std::string account,name;
    bool signedOn=false;
    int step=0;                      // 1 connecting, 2 checking the password, 3 loading contacts
    std::function<void()> changed;   // The main window has something else to show
    std::function<void(const std::string &text,bool refused)> failed;

    LiveDesktop(ContactView &list,const char *className) : contacts(list),chatClass(className) {}

    bool active() const { return session!=nullptr; }

    void start(const Connection &where,const std::string &who,std::string password) {
        end();
        account=name=who;
        step=1;
        session=std::make_unique<Session>();
        auto *s=session.get();
        auto w=frame;
        s->client.start({where.endpoint(),where.passportUrl(),who,std::move(password),status},[s,w](Event event) {
            bool first;
            {
                std::lock_guard<std::mutex> hold(s->lock);
                first=s->events.empty();
                s->events.push_back(std::move(event));
            }
            if (first) PostMessageW(w,eventMessage,0,reinterpret_cast<LPARAM>(s));
        });
        SetTimer(w,eventTimer,500,nullptr);
        changed();
    }

    // Sign out. Conversations stay on the screen, but nothing can be sent until the next sign-in.
    void end() {
        reap();
        if (!session) return;
        KillTimer(frame,eventTimer);
        session->client.cancel();
        retired.push_back(std::move(session));
        signedOn=false;
        step=0;
        alerts.dismiss();
        statusMenu.set(msn::com::MISTATUS_OFFLINE);
        for (auto w : windows) enable(w,false);
        changed();
    }

    // At exit. A name lookup can take long, and then the thread ends with the program.
    void finish() {
        end();
        for (auto &old : retired) {
            for (int i=0;i<100 && old->client.running();++i) Sleep(20);
            if (old->client.running()) old.release();
        }
        retired.clear();
    }

    void poll() { drain(reinterpret_cast<LPARAM>(session.get())); }

    void drain(LPARAM from) {
        if (!session || from!=reinterpret_cast<LPARAM>(session.get())) return;
        std::deque<Event> batch;
        {
            std::lock_guard<std::mutex> hold(session->lock);
            batch.swap(session->events);
        }
        for (auto &event : batch) {
            if (!session || from!=reinterpret_cast<LPARAM>(session.get())) return;
            handle(event);
        }
        if (listChanged) showList();
    }

    // --- Windows ---

    void open(const Contact &contact) {
        if (!signedOn) return;
        for (auto w : windows) {
            auto *c=Conversation::of(w);
            if (!c->shared && same(c->recipient.address,contact.address)) { bringUp(w); return; }
        }
        openWindow(contact,session->client.open_chat(contact.address),SW_SHOW);
    }

    // From an alert: the conversation with this person, or a new one.
    void openAddress(const std::string &address) {
        for (auto w : windows) {
            auto *c=Conversation::of(w);
            bool there=same(c->recipient.address,address);
            for (auto &p : c->people) there=there || same(p.first,address);
            if (there) { bringUp(w); return; }
        }
        for (auto &c : contacts.people) if (same(c.address,address)) { open(c); return; }
    }

    // --- Commands of the main window ---

    bool command(UINT id) {
        if (!signedOn) return false;
        auto &client=session->client;
        const auto row=TreeView_GetSelection(contacts.tree);
        const auto *chosen=contacts.selected(row);
        const auto heading=groupNumber(contacts.groups ? contacts.headingOf(row) : "");
        const Contact contact=chosen ? *chosen : Contact{};
        for (auto &item : statusMenu.choices) {
            if (item.id!=id) continue;
            client.set_status(statusCode(item.state));
            return true;
        }
        auto inRange=[&](UINT base) { return id>=base && id-base<mostGroups && id-base<list.groups.size(); };
        if (inRange(moveTo) || inRange(copyTo)) {
            if (!chosen) return true;
            const auto *c=known(contact.address);
            const int from=heading>=0 ? heading : c && !c->groups.empty() ? c->groups.front() : 0;
            if (inRange(moveTo)) client.move_contact(contact.address,from,list.groups[id-moveTo].id);
            else client.copy_contact(contact.address,list.groups[id-copyTo].id);
            return true;
        }
        if (inRange(renameGroup)) return rename(list.groups[id-renameGroup]);
        if (inRange(deleteGroup)) return remove(list.groups[id-deleteGroup]);
        switch (id) {
            case sendMessage:
                if (chosen) open(contact);
                return true;
            case addContact: {
                TextQuestion question;
                if (question.ask(frame,IDD_ADD_CONTACT) && signedOn) session->client.add_contact(question.value);
                return true;
            }
            case deleteContact: case deleteThis:
                if (chosen && confirm("Delete "+contact.name+" ("+contact.address+") from your contact list?") && signedOn)
                    session->client.remove_contact(contact.address);
                return true;
            case blockContact:
                if (chosen) toggleBlock(frame,contact.address,contact.name);
                return true;
            case leaveGroup:
                if (const auto *c=chosen ? known(contact.address) : nullptr; c && heading>=0) {
                    // Someone in no group at all belongs to Other Contacts, group 0.
                    if (c->groups.size()>1) client.leave_group(contact.address,heading);
                    else if (heading) client.move_contact(contact.address,heading,0);
                }
                return true;
            case addGroup: case newGroup: {
                TextQuestion question{"Add a Group","Type a name for the new &group:","",61};
                if (question.ask(frame) && signedOn) session->client.add_group(question.value);
                return true;
            }
            case renameThis: case deleteThisGroup:
                for (const auto &group : list.groups)
                    if (group.id==heading && !chosen) return id==renameThis ? rename(group) : remove(group);
                return true;
            case personalSettings: {
                TextQuestion question{"Personal Settings","&Type your name as you want others to see it:",name,129};
                if (question.ask(frame) && signedOn) session->client.set_name(question.value);
                return true;
            }
        }
        return false;
    }

    // The menu for a row of the contact list
    void contextMenu(POINT at,HTREEITEM row) {
        if (!signedOn || !row) return;
        TreeView_SelectItem(contacts.tree,row);
        auto menu=CreatePopupMenu();
        const auto *contact=contacts.selected(row);
        const int heading=contacts.groups ? groupNumber(contacts.headingOf(row)) : -1;
        auto item=[&](UINT id,const char *text,bool on=true) { AppendMenuA(menu,on ? MF_STRING : MF_GRAYED,id,text); };
        auto rule=[&] { AppendMenuA(menu,MF_SEPARATOR,0,nullptr); };
        if (contact) {
            item(sendMessage,"&Send an Instant Message");
            SetMenuDefaultItem(menu,sendMessage,FALSE);
            rule();
            item(blockContact,contact->blocked ? "Un&block" : "&Block");
            groupList(menu,copyTo,"&Copy Contact to",[&](int id) { return !in(contact->address,id); });
            groupList(menu,moveTo,"M&ove Contact to",[&](int id) { return !in(contact->address,id); });
            const auto *c=known(contact->address);
            item(leaveGroup,"&Remove Contact from Group",heading>0 || (heading==0 && c && c->groups.size()>1));
            item(deleteThis,"&Delete Contact");
        } else if (contacts.groups && heading>=0) {
            item(renameThis,"&Rename Group",heading>0);
            item(deleteThisGroup,"&Delete Group",heading>0);
            rule();
            item(newGroup,"Create &New Group");
        } else {
            item(addContact,"&Add a Contact...");
        }
        const auto id=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,at.x,at.y,0,frame,nullptr);
        DestroyMenu(menu);
        if (id) command(UINT(id));
    }

    // A submenu with one entry per group. `usable` picks the ones that can be chosen.
    template<class Usable>
    void groupList(HMENU menu,UINT base,const char *title,Usable usable) const {
        auto popup=CreatePopupMenu();
        for (size_t i=0;i<list.groups.size() && i<mostGroups;++i) {
            std::wstring text;
            for (wchar_t c : wide(list.groups[i].name)) text+=c==L'&' ? L"&&" : std::wstring(1,c);
            AppendMenuW(popup,usable(list.groups[i].id) ? MF_STRING : MF_GRAYED,base+UINT(i),text.c_str());
        }
        AppendMenuA(menu,MF_POPUP|(signedOn ? 0 : MF_GRAYED),reinterpret_cast<UINT_PTR>(popup),title);
    }

    // --- ConversationHost ---

    void send(HWND w,const std::string &text) override {
        auto *c=Conversation::of(w);
        if (!signedOn) return;
        session->client.send_message(c->chat,text,c->style);
        Transcript{GetDlgItem(w,Conversation::logId)}.message(name,text,c->style);
    }

    void typing(HWND w) override {
        if (signedOn) session->client.send_typing(Conversation::of(w)->chat);
    }

    void command(HWND w,int id) override {
        if (!signedOn) return;
        auto *c=Conversation::of(w);
        const auto person=c->recipient;
        if (id==Conversation::addCommand) {
            if (known(person.address)) showNotice(w,person.name+" is already on your contact list.");
            else session->client.add_contact(person.address);
        } else if (id==Conversation::blockCommand) {
            toggleBlock(w,person.address,person.name);
        } else if (id==Conversation::inviteCommand) {
            InviteQuestion question;
            for (auto &one : contacts.people) {
                bool there=one.state==Offline;
                for (auto &p : c->people) there=there || same(p.first,one.address);
                if (!there) question.choices.push_back({one.address,one.name});
            }
            const int chat=c->chat;
            // The window can be gone by the time the question is answered.
            if (question.ask(w) && signedOn) session->client.invite(chat,question.address);
        }
    }

    void styleChanged(const MessageStyle &value) override { style=value; }

    void closed(HWND w,int chat) override {
        windows.erase(std::remove(windows.begin(),windows.end(),w),windows.end());
        if (signedOn) session->client.close_chat(chat);
    }

private:
    struct Session {
        std::mutex lock;
        std::deque<Event> events;
        msn::net::LiveClient client; // Last, so that its thread ends before the queue goes away
    };

    std::unique_ptr<Session> session;
    std::vector<std::unique_ptr<Session>> retired; // Signed out, still closing their connections
    std::vector<HWND> windows;
    msn::net::LiveList list;
    bool listChanged=false;
    std::string status="NLN";
    MessageStyle style{"Tahoma"};

    static bool same(const std::string &a,const std::string &b) { return fold(a)==fold(b); }

    void reap() {
        retired.erase(std::remove_if(retired.begin(),retired.end(),[](auto &old) { return !old->client.running(); }),retired.end());
    }

    // --- Status words ---

    static std::string statusCode(msn::com::MISTATUS value) {
        using namespace msn::com;
        switch (value) {
            case MISTATUS_BUSY: return "BSY";
            case MISTATUS_BE_RIGHT_BACK: return "BRB";
            case MISTATUS_AWAY: return "AWY";
            case MISTATUS_ON_THE_PHONE: return "PHN";
            case MISTATUS_OUT_TO_LUNCH: return "LUN";
            case MISTATUS_INVISIBLE: return "HDN";
            default: return "NLN";
        }
    }
    static msn::com::MISTATUS statusValue(const std::string &code) {
        for (auto &item : statusMenu.choices) if (statusCode(item.state)==code) return item.state;
        return msn::com::MISTATUS_ONLINE;
    }
    static Presence presence(const std::string &code) {
        if (code=="NLN") return Online;
        if (code=="FLN" || code=="HDN") return Offline;
        return code=="BSY" || code=="PHN" ? Busy : Away;
    }
    static std::string note(const std::string &code) {
        if (code=="BRB") return "Be Right Back";
        if (code=="PHN") return "On The Phone";
        if (code=="LUN") return "Out To Lunch";
        return {};
    }

    // --- The list ---

    const msn::net::LiveContact *known(const std::string &address) const {
        for (auto &c : list.contacts) if (same(c.address,address)) return &c;
        return nullptr;
    }
    bool blocked(const std::string &address) const {
        for (auto &b : list.blocked) if (same(b,address)) return true;
        return false;
    }
    bool in(const std::string &address,int group) const {
        const auto *c=known(address);
        return c && std::find(c->groups.begin(),c->groups.end(),group)!=c->groups.end();
    }
    int groupNumber(const std::string &title) const {
        for (auto &g : list.groups) if (!title.empty() && g.name==title) return g.id;
        return -1;
    }
    std::string groupTitle(int id) const {
        for (auto &g : list.groups) if (g.id==id) return g.name;
        return "Other Contacts";
    }

    void showList() {
        listChanged=false;
        contacts.people.clear();
        contacts.groupNames.clear();
        for (auto &g : list.groups) contacts.groupNames.push_back(g.name);
        for (auto &c : list.contacts) {
            Contact row{c.name,c.address,presence(c.status),{},note(c.status),c.blocked};
            for (int id : c.groups) row.groups.push_back(groupTitle(id));
            if (row.groups.empty()) row.groups.push_back(groupTitle(0));
            contacts.people.push_back(std::move(row));
        }
        std::sort(contacts.people.begin(),contacts.people.end(),[](const Contact &a,const Contact &b) {
            const int order=CompareStringW(LOCALE_USER_DEFAULT,NORM_IGNORECASE,wide(a.name).c_str(),-1,wide(b.name).c_str(),-1);
            return order ? order==CSTR_LESS_THAN : a.address<b.address;
        });
        contacts.populate();
        for (auto w : windows) refresh(w);
    }

    // --- Conversation windows ---

    HWND openWindow(const Contact &who,int chat,int show) {
        Conversation data{who,name,conversationAdvice()};
        data.host=this;
        data.chat=chat;
        data.people={{who.address,who.name}};
        data.status.clear();
        data.style=style;
        auto w=createChat(chatClass,data,show);
        if (w) { windows.push_back(w); refresh(w); }
        return w;
    }

    // Bring the names, the title and the Block button up to date.
    void refresh(HWND w) {
        auto *c=Conversation::of(w);
        if (const auto *contact=known(c->recipient.address)) c->recipient.name=contact->name;
        for (auto &p : c->people) if (const auto *contact=known(p.first)) p.second=contact->name;
        std::string title=c->recipient.name;
        if (c->people.size()>1) {
            title.clear();
            for (auto &p : c->people) title+=(title.empty() ? "" : ", ")+p.second;
        }
        SetWindowTextW(w,wide(title+" - Conversation").c_str());
        const char *word=blocked(c->recipient.address) ? "Un&block" : "&Block";
        SetDlgItemTextA(w,Conversation::blockId,blocked(c->recipient.address) ? "Unblock" : "Block");
        ModifyMenuA(GetMenu(w),Conversation::blockCommand,MF_BYCOMMAND|MF_STRING,Conversation::blockCommand,word);
        InvalidateRect(w,nullptr,FALSE);
    }

    void enable(HWND w,bool on) {
        auto *c=Conversation::of(w);
        for (int id : {Conversation::inputId,Conversation::blockId,Conversation::inviteId}) EnableWindow(GetDlgItem(w,id),on);
        const bool text=GetWindowTextLengthW(GetDlgItem(w,Conversation::inputId))>0;
        EnableWindow(GetDlgItem(w,Conversation::sendId),on && text);
        c->show(w,on ? "" : "You are not signed in.");
    }

    static void bringUp(HWND w) {
        if (IsIconic(w)) ShowWindow(w,SW_RESTORE);
        SetForegroundWindow(w);
        SetFocus(GetDlgItem(w,Conversation::inputId));
    }

    HWND windowFor(const Event &event) const {
        for (auto w : windows) if (Conversation::of(w)->chat==event.chat) return w;
        // The session may have numbered the conversation just before this window told it about itself.
        for (auto w : windows) {
            const auto *c=Conversation::of(w);
            if (!c->shared && event.people.size()<2 && same(c->recipient.address,event.person.address)) return w;
        }
        return nullptr;
    }

    static std::string clock() {
        wchar_t date[80]{},time[80]{};
        GetDateFormatW(LOCALE_USER_DEFAULT,DATE_SHORTDATE,nullptr,nullptr,date,80);
        GetTimeFormatW(LOCALE_USER_DEFAULT,TIME_NOSECONDS,nullptr,nullptr,time,80);
        return "Last message received on "+narrow(date)+" at "+narrow(time)+".";
    }

    void receive(const Event &event) {
        auto w=windowFor(event);
        const bool fresh=!w;
        if (fresh) {
            Contact who{event.person.name,event.person.address,Online};
            for (auto &c : contacts.people) if (same(c.address,who.address)) who=c;
            // A conversation somebody else starts opens minimized, so that it takes nobody's keyboard.
            w=openWindow(who,event.chat,SW_SHOWMINNOACTIVE);
            if (!w) return;
            present(w,event);
            refresh(w);
        }
        auto *c=Conversation::of(w);
        Transcript{GetDlgItem(w,Conversation::logId)}.message(event.person.name,event.text,event.style);
        c->show(w,clock());
        if (GetForegroundWindow()!=w) {
            FLASHWINFO flash{};
            flash.cbSize=sizeof(flash);
            flash.hwnd=w;
            flash.dwFlags=FLASHW_ALL|FLASHW_TIMERNOFG;
            FlashWindowEx(&flash);
        }
        if (fresh || IsIconic(w)) {
            auto line=event.text;
            std::replace_if(line.begin(),line.end(),[](char ch) { return ch=='\r' || ch=='\n'; },' ');
            alerts.show(frame,AlertView::message,event.person.name+" says:",event.person.address,line);
        }
    }

    // Who is in the conversation now
    static void present(HWND w,const Event &event) {
        auto *c=Conversation::of(w);
        c->people.clear();
        for (auto &p : event.people) c->people.push_back({p.address,p.name});
        if (c->people.size()>1) c->shared=true;
    }

    void people(const Event &event) {
        auto w=windowFor(event);
        if (!w) return;
        present(w,event);
        auto *c=Conversation::of(w);
        // Between two people the connection comes and goes by itself, so there is nothing to say.
        if (c->shared)
            Transcript{GetDlgItem(w,Conversation::logId)}.notice(event.person.name+(event.kind==Kind::Joined ?
                " has been added to the conversation." : " has left the conversation."));
        // Back to the two people it began with
        if (c->people.size()==1 && same(c->people[0].first,c->recipient.address)) c->shared=false;
        refresh(w);
    }

    void say(const Event &event,const std::string &text) {
        if (auto w=windowFor(event)) Transcript{GetDlgItem(w,Conversation::logId)}.notice(text);
        else showNotice(frame,text);
    }

    // --- Events ---

    void handle(const Event &event) {
        switch (event.kind) {
            case Kind::Progress:
                step=event.level;
                changed();
                break;
            case Kind::SignedOn:
                signedOn=true;
                step=0;
                account=event.person.address;
                name=event.person.name;
                list=event.list;
                Connection::write(L"SignInName",account);
                statusMenu.set(statusValue(event.text));
                changed();
                showList();
                for (auto w : windows) {
                    auto *c=Conversation::of(w);
                    c->chat=session->client.open_chat(c->recipient.address);
                    c->self=name;
                    c->people={{c->recipient.address,c->recipient.name}};
                    c->shared=false;
                    enable(w,true);
                    refresh(w);
                }
                break;
            case Kind::SignOnFailed: {
                const bool refused=event.level==1;
                const auto text=event.text;
                end();
                failed(text,refused);
                break;
            }
            case Kind::SignedOff: {
                const auto text=event.text;
                end();
                showNotice(frame,text);
                break;
            }
            case Kind::StatusChanged:
                status=event.text;
                statusMenu.set(statusValue(status));
                changed();
                break;
            case Kind::NameChanged:
                name=event.person.name;
                for (auto w : windows) Conversation::of(w)->self=name;
                changed();
                break;
            case Kind::ListChanged:
                list=event.list;
                listChanged=true;
                break;
            case Kind::CameOnline:
                alerts.show(frame,AlertView::contact,event.person.name,event.person.address);
                break;
            case Kind::AddedYou: {
                const auto address=event.person.address;
                askAddedYou(frame,event.person.name,address,known(address)!=nullptr,[this,address](AddedYouAnswer answer) {
                    if (!signedOn) return;
                    if (answer.allow) session->client.allow(address);
                    else session->client.block(address);
                    if (answer.add) session->client.add_contact(address);
                });
                break;
            }
            case Kind::EditFailed:
            case Kind::Notice:
                showNotice(frame,event.text);
                break;
            case Kind::Message:
                receive(event);
                break;
            case Kind::Typing:
                if (auto w=windowFor(event)) Conversation::of(w)->show(w,event.person.name+" is typing a message.",true);
                break;
            case Kind::Joined:
            case Kind::Left:
                people(event);
                break;
            case Kind::Declined:
                say(event,event.person.name+" wants to use "+(event.text.empty() ? "a feature" : event.text)+
                          ". This client does not have it, so the invitation was declined.");
                break;
            case Kind::SendFailed:
                say(event,"This message was not sent. "+event.reason+"\n      "+event.text);
                break;
            case Kind::ChatFailed:
                say(event,event.reason);
                break;
        }
    }

    // --- Questions ---

    bool confirm(const std::string &text,HWND owner=nullptr) const {
        return MessageBoxW(owner ? owner : frame,wide(text).c_str(),L"MSN Messenger",MB_OKCANCEL|MB_ICONQUESTION)==IDOK;
    }

    void toggleBlock(HWND owner,const std::string &address,const std::string &person) {
        if (blocked(address)) {
            session->client.allow(address);
        } else if (confirm("If you block "+person+", he or she cannot contact you or see when you are online.",owner) && signedOn) {
            session->client.block(address);
        }
    }

    bool rename(const msn::core::CGroup group) {
        TextQuestion question{"Rename Group","Type a new name for the &group:",group.name,61};
        if (question.ask(frame) && signedOn && question.value!=group.name) session->client.rename_group(group.id,question.value);
        return true;
    }

    bool remove(const msn::core::CGroup group) {
        for (auto &c : list.contacts) {
            if (!in(c.address,group.id)) continue;
            showNotice(frame,"Only an empty group can be deleted. Move the people in "+group.name+" to another group first.");
            return true;
        }
        if (confirm("Delete the group "+group.name+"?") && signedOn) session->client.remove_group(group.id);
        return true;
    }
};
} // namespace messenger
