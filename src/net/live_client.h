#pragma once
// A signed-on MSNP8 session for the desktop client or a script.
//
// All network work happens on one background thread. Results arrive through a callback on that
// thread, so a window should post them to itself. Calls return at once and may be made from any
// thread. Text is UTF-8.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "message_text.h"
#include "mns_session.h"

namespace msn::net {

struct LiveContact {
    std::string address, name;
    std::string status = "FLN"; // NLN, BSY, IDL, BRB, AWY, PHN, LUN or FLN
    std::vector<int> groups;
    bool blocked = false;
    bool online() const { return status != "FLN"; }
};

struct LiveList {
    std::vector<msn::core::CGroup> groups; // Group 0 holds people who are in no other group
    std::vector<LiveContact> contacts;
    std::vector<std::string> blocked;      // Addresses, whether or not they are contacts
};

struct LivePerson {
    std::string address, name;
};

struct LiveEvent {
    enum class Kind {
        Progress,      // level: 1 connecting, 2 checking the password, 3 loading contacts
        SignedOn,      // person is you, list
        SignOnFailed,  // text, level 1 when the name or password was refused
        SignedOff,     // text. Not sent after stop().
        StatusChanged, // text is your status as the server has it
        NameChanged,   // person is you
        ListChanged,   // list
        CameOnline,    // person
        AddedYou,      // person. They have you on their list and you have neither allowed nor blocked them.
        EditFailed,    // text
        Notice,        // text from the server, such as planned maintenance
        Message,       // chat, person, text, style, people
        Typing,        // chat, person
        Joined,        // chat, person, people
        Left,          // chat, person, people, level 1 when they were idle too long
        Declined,      // chat, person, text names a feature they offered that this client does not have
        SendFailed,    // chat, text is the message, reason
        ChatFailed,    // chat, reason
    };
    Kind kind = Kind::Progress;
    int chat = 0, level = 0;
    LivePerson person{};
    std::string text{}, reason{};
    msn::msnp8::MessageStyle style{};
    LiveList list{};
    std::vector<LivePerson> people{};
};

class LiveClient {
public:
    using Sink = std::function<void(LiveEvent)>;
    struct Options {
        msn::msnp8::Endpoint server{};
        std::string passportUrl{}; // Where to have the password checked
        std::string email{}, password{};
        std::string status = "NLN";
        int timeoutMs = 20000;
    };

    LiveClient() = default;
    ~LiveClient() { stop(); }
    LiveClient(const LiveClient &) = delete;
    LiveClient &operator=(const LiveClient &) = delete;

    void start(Options options, Sink sink);
    // Signs out and waits for the thread. No event is delivered once this returns.
    void stop();
    // Abandons the session without waiting. A slow name lookup can keep the thread alive for a
    // while, so keep the object until running() is false.
    void cancel() { stop_ = true; }
    bool running() const { return running_.load(); }

    void set_status(const std::string &status); // HDN appears offline
    void set_name(const std::string &name);

    // Edits to the list the server keeps
    void add_contact(const std::string &address, int group = 0);
    void remove_contact(const std::string &address);
    void move_contact(const std::string &address, int from, int to);
    void copy_contact(const std::string &address, int to);
    void leave_group(const std::string &address, int group); // While they are in another one too
    void allow(const std::string &address); // Also lifts a block
    void block(const std::string &address);
    void add_group(const std::string &name);
    void rename_group(int group, const std::string &name);
    void remove_group(int group);

    // A conversation keeps its number until close_chat(), through any number of connections. Nothing is
    // sent until the first message or typing notice. When somebody else starts one, its events carry
    // the number of the open conversation with that person, or a new one.
    int open_chat(const std::string &address);
    void close_chat(int chat);
    void send_message(int chat, const std::string &text, const msn::msnp8::MessageStyle &style = {});
    void send_typing(int chat);
    void invite(int chat, const std::string &address);

private:
    using Clock = std::chrono::steady_clock;
    struct Outgoing {
        std::string text;
        msn::msnp8::MessageStyle style;
    };
    // One connection to a conversation server
    struct Board {
        TcpStream stream;
        int chat = 0;
        SwitchboardInviteInfo where{};
        std::string session{};             // Set when somebody else started it
        std::vector<std::string> invite{}; // Still to be called
        bool greeted = false, ready = false;
        uint32_t trid = 1, greeting = 0;
        Clock::time_point giveUp{};        // Until somebody is there
        std::map<std::string, LivePerson> people{};
        std::map<uint32_t, std::string> sent{};    // Messages without a reply yet
        std::map<uint32_t, std::string> calling{}; // Addresses without a reply yet
        std::string leaving{}; // The last person to go, while replies are still expected
        bool done = false;     // To be forgotten
    };
    struct Chat {
        std::string address{};             // The person it was opened for
        std::deque<Outgoing> waiting{};    // Not sent yet
        std::vector<std::string> wanted{}; // To be invited once connected
        bool asking = false;               // Waiting for the address of a conversation server
        bool shared = false;               // Has had more than one other person
        bool closing = false;              // Closed by the user, but its last messages are on the way
        bool quiet = false;                // Somebody called and has not written yet. Ends with the call.
    };

    void post(std::function<void()> work);
    void run();
    bool sign_on();
    void serve();
    void emit(LiveEvent event);
    void emit_list(LiveEvent::Kind kind = LiveEvent::Kind::ListChanged);
    LiveList snapshot() const;
    std::string name_of(const std::string &address) const;

    void edit(const std::string &verb, const std::string &rest);
    void on_server(const msn::msnp8::MsnpCommand &command);
    void on_presence(const std::string &address, const std::string &status, bool announce);
    void on_refusal(uint32_t trid, int code);

    Board *board_with_people(int chat);
    bool connecting(int chat) const;
    void call(int chat);
    void answer(const msn::msnp8::MsnpCommand &ring);
    void advance(Board &board);
    void on_board(Board &board, const msn::msnp8::MsnpCommand &command);
    void on_message(Board &board, const msn::msnp8::MsnpCommand &command);
    void arrived(Board &board, const LivePerson &person);
    uint32_t ask(Board &board, const std::string &verb, const std::string &rest);
    void send_payload(Board &board, char acknowledge, const std::string &payload, const std::string &text = {});
    void deliver(int chat);
    void leave(Board &board);
    void settle(Board &board);
    void drop(Board &board, const std::string &reason);
    void fail_chat(int chat, const std::string &reason);
    std::vector<LivePerson> people_in(int chat) const;

    Options options_;
    Sink sink_;
    std::thread thread_;
    std::atomic<bool> stop_{false}, running_{false};
    std::mutex mutex_;
    std::deque<std::function<void()>> work_;
    std::atomic<int> nextChat_{1};

    // Everything below belongs to the background thread.
    CMNSNet server_;
    msn::core::CBLObject list_;
    bool listChanged_ = false;
    std::map<std::string, std::string> statuses_; // Last known status by folded address
    std::map<uint32_t, int> boardRequests_;       // Request number to conversation
    std::map<uint32_t, std::pair<std::string, int>> moves_; // Leave this group once the other has the contact
    std::map<uint32_t, std::string> removals_;              // Contacts being removed
    std::map<int, Chat> chats_;
    std::vector<std::unique_ptr<Board>> boards_;
};

} // namespace msn::net
