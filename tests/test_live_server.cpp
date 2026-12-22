// Drives three MSN Messenger sessions through a private Escargot server. Run it with
// tools/check_live_server.sh, which starts the server and creates the accounts. Never point it at a
// public server.
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <functional>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

#include "live_client.h"

using namespace msn::msnp8;
using namespace msn::net;
using msn::core::fold_address;
using Kind = LiveEvent::Kind;

namespace {
int failures = 0;

#define EXPECT(condition)                                             \
    do {                                                              \
        if (!(condition)) {                                           \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition);  \
            ++failures;                                               \
        }                                                             \
    } while (0)

struct Login {
    Endpoint server{};
    std::string passport, password;
};

// One person at a keyboard: a client and everything it has reported so far.
struct Person {
    std::string address;
    std::mutex mutex;
    std::condition_variable changed;
    std::deque<LiveEvent> events;
    LiveList list;
    LiveClient client; // Last, so that its thread ends before the rest goes away

    explicit Person(std::string signInName) : address(std::move(signInName)) {}

    void sign_on(const Login &login, const std::string &status = "NLN") {
        {
            std::lock_guard<std::mutex> lock(mutex);
            events.clear();
            list = {};
        }
        LiveClient::Options options{login.server, login.passport, address, login.password, status, 8000};
        client.start(options, [this](LiveEvent event) {
            std::lock_guard<std::mutex> lock(mutex);
            if (event.kind == Kind::SignedOn || event.kind == Kind::ListChanged) list = event.list;
            events.push_back(std::move(event));
            changed.notify_all();
        });
    }

    // Wait for an event and take it. Others stay queued for later checks.
    bool take(Kind kind, LiveEvent &out, const std::function<bool(const LiveEvent &)> &accept = {}, int ms = 6000) {
        std::unique_lock<std::mutex> lock(mutex);
        return changed.wait_for(lock, std::chrono::milliseconds(ms), [&] {
            for (auto it = events.begin(); it != events.end(); ++it) {
                if (it->kind != kind || (accept && !accept(*it))) continue;
                out = *it;
                events.erase(it);
                return true;
            }
            return false;
        });
    }
    bool take(Kind kind, int ms = 6000) {
        LiveEvent ignored;
        return take(kind, ignored, {}, ms);
    }
    void forget(Kind kind) {
        std::lock_guard<std::mutex> lock(mutex);
        events.erase(std::remove_if(events.begin(), events.end(), [&](const LiveEvent &e) { return e.kind == kind; }), events.end());
    }
    LiveList current() {
        std::lock_guard<std::mutex> lock(mutex);
        return list;
    }
    bool until(const std::function<bool(const LiveList &)> &ready, int ms = 6000) {
        std::unique_lock<std::mutex> lock(mutex);
        return changed.wait_for(lock, std::chrono::milliseconds(ms), [&] { return ready(list); });
    }
};

const LiveContact *contact(const LiveList &list, const std::string &address) {
    for (const auto &c : list.contacts)
        if (fold_address(c.address) == fold_address(address)) return &c;
    return nullptr;
}

std::function<bool(const LiveList &)> has_status(const std::string &address, const std::string &status) {
    return [=](const LiveList &list) {
        const auto *c = contact(list, address);
        return c && c->status == status;
    };
}

int group(const LiveList &list, const std::string &name) {
    for (const auto &g : list.groups)
        if (g.name == name) return g.id;
    return -1;
}

std::function<bool(const LiveEvent &)> says(const std::string &text) {
    return [=](const LiveEvent &event) { return event.text == text; };
}

void step(const char *what) { std::puts(what); }
} // namespace

int main() {
    auto setting = [](const char *name) {
        const char *value = std::getenv(name);
        return std::string(value ? value : "");
    };
    Login login{{}, setting("MSN_PASSPORT"), setting("MSN_PASSWORD")};
    std::istringstream list(setting("MSN_NAMES"));
    std::string names[3];
    for (auto &name : names) std::getline(list, name, ',');
    if (!parse_endpoint(setting("MSN_SERVER"), login.server) || login.password.empty() || names[2].empty()) {
        std::puts("Run this through tools/check_live_server.sh.");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Person ann(names[0]), ben(names[1]), cat(names[2]);
    LiveEvent event;

    // A refused password explains itself and leaves nothing running.
    Login wrong = login;
    wrong.password = "not the password";
    ann.sign_on(wrong);
    EXPECT(ann.take(Kind::SignOnFailed, event) && event.level == 1 && event.text.find("password") != std::string::npos);
    ann.client.stop();
    EXPECT(!ann.client.running());
    wrong = login;
    wrong.passport = "https://127.0.0.1:1/rdr/pprdr.asp";
    ann.sign_on(wrong);
    EXPECT(ann.take(Kind::SignOnFailed, event) && event.level == 0 && !event.text.empty());
    step("a wrong password and an unreachable Passport server are told apart");

    ann.sign_on(login);
    EXPECT(ann.take(Kind::Progress, event) && event.level == 1);
    EXPECT(ann.take(Kind::SignedOn, event) && event.person.address == names[0] && event.list.contacts.empty() &&
           event.list.groups.size() == 1);
    ben.sign_on(login);
    EXPECT(ben.take(Kind::SignedOn));
    step("sign-in and an empty contact list");

    // Ann adds Ben. Ben is asked, says yes and adds her too.
    ann.client.add_contact(names[1]);
    EXPECT(ann.until([&](const LiveList &l) { return contact(l, names[1]) != nullptr; }));
    EXPECT(ben.take(Kind::AddedYou, event) && event.person.address == names[0]);
    ben.client.allow(names[0]);
    ben.client.add_contact(names[0]);
    EXPECT(ann.until(has_status(names[1], "NLN")));
    EXPECT(ben.until(has_status(names[0], "NLN")));
    ann.client.add_contact("nobody@example.com");
    EXPECT(ann.take(Kind::EditFailed, event) && event.text.find("No account") != std::string::npos);
    ann.client.add_contact("not an address");
    EXPECT(ann.take(Kind::EditFailed));
    step("adding contacts on both sides");

    ben.client.set_status("BSY");
    EXPECT(ben.take(Kind::StatusChanged, event) && event.text == "BSY");
    EXPECT(ann.until(has_status(names[1], "BSY")));
    const std::string fancy = "Ben \xC3\xA9 \xD0\xB6 100%";
    ben.client.set_name(fancy);
    EXPECT(ben.take(Kind::NameChanged, event) && event.person.name == fancy);
    EXPECT(ann.until([&](const LiveList &l) { auto *c = contact(l, names[1]); return c && c->name == fancy; }));
    ben.client.set_status("NLN");
    EXPECT(ann.until(has_status(names[1], "NLN")));
    step("status and display name reach the other side");

    // The first message opens the connection. The reply uses the same one.
    MessageStyle style;
    style.font = "Comic Sans MS";
    style.bold = style.underline = true;
    style.color = 0x0000FF;
    const int annChat = ann.client.open_chat(names[1]);
    const std::string first = "Hello, Ben!\nCaf\xC3\xA9 \xD0\xBC\xD0\xB8\xD1\x80 100% <b>";
    ann.client.send_message(annChat, first, style);
    EXPECT(ben.take(Kind::Message, event));
    const int benChat = event.chat;
    EXPECT(event.person.address == names[0] && event.text == "Hello, Ben!\r\nCaf\xC3\xA9 \xD0\xBC\xD0\xB8\xD1\x80 100% <b>");
    EXPECT(event.style.font == "Comic Sans MS" && event.style.bold && event.style.underline && !event.style.italic &&
           event.style.color == 0x0000FF);
    ben.client.send_typing(benChat);
    EXPECT(ann.take(Kind::Typing, event) && event.chat == annChat && event.person.address == names[1]);
    ben.client.send_message(benChat, "Hi");
    EXPECT(ann.take(Kind::Message, event, says("Hi")) && event.chat == annChat && event.person.name == fancy);
    for (int i = 0; i < 30; ++i) ann.client.send_message(annChat, "line " + std::to_string(i));
    bool inOrder = true;
    for (int i = 0; i < 30; ++i) inOrder = ben.take(Kind::Message, event) && event.text == "line " + std::to_string(i) && inOrder;
    EXPECT(inOrder);
    step("messages, fonts, typing notices and order");

    // Ben closes his window. Ann's next message starts a new connection by itself.
    ben.client.close_chat(benChat);
    EXPECT(ann.take(Kind::Left, event) && event.chat == annChat && event.people.empty());
    ann.client.send_message(annChat, "Still there?");
    EXPECT(ben.take(Kind::Message, event, says("Still there?")) && event.chat != benChat);
    const int again = event.chat;
    ben.client.send_message(again, "Last words");
    ben.client.close_chat(again); // Closing at once must not lose the message
    EXPECT(ann.take(Kind::Message, event, says("Last words")));
    EXPECT(ann.take(Kind::Left));
    step("closing and resuming a conversation");

    // Both write first at the same moment.
    ann.client.close_chat(annChat);
    const int crossA = ann.client.open_chat(names[1]), crossB = ben.client.open_chat(names[0]);
    ann.client.send_message(crossA, "from Ann");
    ben.client.send_message(crossB, "from Ben");
    EXPECT(ann.take(Kind::Message, event, says("from Ben")) && event.chat == crossA);
    EXPECT(ben.take(Kind::Message, event, says("from Ann")) && event.chat == crossB);
    ann.client.send_message(crossA, "second");
    EXPECT(ben.take(Kind::Message, event, says("second")) && event.chat == crossB);
    step("two people calling each other at once");

    // Somebody who is typing already has a connection. A window opened now must use it.
    ben.client.close_chat(crossB);
    ann.client.close_chat(crossA);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    ann.forget(Kind::Joined); // of the conversations before
    const int typed = ben.client.open_chat(names[0]);
    ben.client.send_typing(typed);
    EXPECT(ann.take(Kind::Joined, event));
    const int early = ann.client.open_chat(names[1]);
    ben.client.send_message(typed, "typed for a while");
    EXPECT(ann.take(Kind::Message, event, says("typed for a while")) && event.chat == early);
    step("a window opened while the other side is typing");

    // Nobody home
    ann.forget(Kind::ChatFailed);
    const int nobody = ann.client.open_chat(names[2]);
    ann.client.send_message(nobody, "Are you there?");
    EXPECT(ann.take(Kind::SendFailed, event) && event.chat == nobody && event.text == "Are you there?" &&
           event.reason.find("offline") != std::string::npos);
    ann.client.send_message(early, std::string(3000, 'x'));
    EXPECT(ann.take(Kind::SendFailed, event) && event.reason.find("long") != std::string::npos);
    step("messages that cannot be delivered come back with a reason");

    // A third person joins.
    cat.sign_on(login);
    EXPECT(cat.take(Kind::SignedOn));
    ann.forget(Kind::Joined);
    ben.forget(Kind::Joined);
    ann.client.invite(early, names[2]);
    EXPECT(ann.take(Kind::Joined, event) && event.person.address == names[2] && event.people.size() == 2);
    EXPECT(ben.take(Kind::Joined, event) && event.chat == typed && event.people.size() == 2);
    ann.client.send_message(early, "Hello, both");
    EXPECT(ben.take(Kind::Message, event, says("Hello, both")) && event.chat == typed);
    // Cat was brought in, so the message has to say who else is there.
    EXPECT(cat.take(Kind::Message, event, says("Hello, both")) && event.people.size() == 2);
    cat.client.send_message(event.chat, "Hello from Cat");
    EXPECT(ann.take(Kind::Message, event, says("Hello from Cat")) && event.chat == early);
    EXPECT(ben.take(Kind::Message, event, says("Hello from Cat")) && event.chat == typed);
    cat.client.stop();
    // Ben may have left an earlier conversation just before Ann did, so his event can still be waiting.
    EXPECT(ann.take(Kind::Left, event, [&](const LiveEvent &e) { return e.person.address == names[2]; }) &&
           event.people.size() == 1);
    ben.client.invite(typed, "nobody@example.com");
    EXPECT(ben.take(Kind::ChatFailed));
    step("three people in one conversation");

    // Groups
    ann.client.add_group("Work & Play");
    EXPECT(ann.until([](const LiveList &l) { return group(l, "Work & Play") > 0; }));
    const int work = group(ann.current(), "Work & Play");
    ann.client.move_contact(names[1], 0, work);
    auto in = [&](std::vector<int> groups) {
        return [=](const LiveList &l) { auto *c = contact(l, names[1]); return c && c->groups == groups; };
    };
    EXPECT(ann.until(in({work})));
    ann.client.rename_group(work, "\xD0\xA0\xD0\xB0\xD0\xB1\xD0\xBE\xD1\x82\xD0\xB0");
    EXPECT(ann.until([&](const LiveList &l) { return group(l, "\xD0\xA0\xD0\xB0\xD0\xB1\xD0\xBE\xD1\x82\xD0\xB0") == work; }));
    ann.client.add_group("\xD0\xA0\xD0\xB0\xD0\xB1\xD0\xBE\xD1\x82\xD0\xB0");
    EXPECT(ann.take(Kind::EditFailed, event) && event.text.find("already") != std::string::npos);
    ann.client.move_contact(names[1], work, 0);
    EXPECT(ann.until(in({0})));
    ann.client.move_contact(names[1], 0, work);
    EXPECT(ann.until(in({work})));
    ann.client.remove_group(work);
    EXPECT(ann.until([&](const LiveList &l) { return group(l, "Other Contacts") == 0 && l.groups.size() == 1 && in({0})(l); }));
    step("groups: add, rename, move and remove");

    // Blocking hides you and stops messages. Lifting the block brings you back.
    ann.client.block(names[1]);
    EXPECT(ann.until([&](const LiveList &l) { auto *c = contact(l, names[1]); return c && c->blocked; }));
    EXPECT(ben.until(has_status(names[0], "FLN")));
    ben.client.close_chat(typed);
    ann.client.close_chat(early);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    const int blocked = ben.client.open_chat(names[0]);
    ben.client.send_message(blocked, "Can you hear me?");
    EXPECT(ben.take(Kind::SendFailed, event, says("Can you hear me?")));
    ben.forget(Kind::CameOnline);
    ann.client.allow(names[1]);
    EXPECT(ann.until([&](const LiveList &l) { auto *c = contact(l, names[1]); return c && !c->blocked; }));
    EXPECT(ben.until(has_status(names[0], "NLN")));
    EXPECT(ben.take(Kind::CameOnline, event) && event.person.address == names[0]);
    step("blocking and allowing");

    // Appearing offline
    ann.client.set_status("HDN");
    EXPECT(ben.until(has_status(names[0], "FLN")));
    const int hidden = ann.client.open_chat(names[1]);
    ann.client.send_message(hidden, "Psst");
    EXPECT(ann.take(Kind::SendFailed, event, says("Psst")) && event.reason.find("appear offline") != std::string::npos);
    ann.client.set_status("AWY");
    EXPECT(ben.until(has_status(names[0], "AWY")));
    step("appearing offline");

    // The list is the server's. It is there again next time, with people who added you meanwhile.
    // Escargot can drop notices about somebody who signs out within a moment of another change.
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ann.client.stop();
    EXPECT(ben.until(has_status(names[0], "FLN")));
    cat.sign_on(login);
    EXPECT(cat.take(Kind::SignedOn));
    cat.client.add_contact(names[0]);
    EXPECT(cat.until([&](const LiveList &l) { return contact(l, names[0]) != nullptr; }));
    std::this_thread::sleep_for(std::chrono::milliseconds(2500)); // Escargot saves this for absent people with a delay
    ann.sign_on(login, "HDN");
    EXPECT(ann.take(Kind::SignedOn, event) && contact(event.list, names[1]) && event.text == "HDN");
    EXPECT(ann.take(Kind::AddedYou, event) && event.person.address == names[2]);
    EXPECT(ann.until(has_status(names[1], "NLN")));
    ann.client.remove_contact(names[1]);
    EXPECT(ann.until([&](const LiveList &l) { return l.contacts.empty(); }));
    step("the list survives signing out, and contacts can be removed");

    // A second sign-in with the same name ends the first.
    Person twin(names[1]);
    twin.sign_on(login);
    EXPECT(twin.take(Kind::SignedOn));
    EXPECT(ben.take(Kind::SignedOff, event) && event.text.find("somewhere else") != std::string::npos);
    for (int i = 0; i < 50 && ben.client.running(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT(!ben.client.running());
    step("signing in elsewhere ends the older session");

    std::printf(failures ? "%d checks failed\n" : "PASS The MSNP8 client works against this server\n", failures);
    return failures != 0;
}
