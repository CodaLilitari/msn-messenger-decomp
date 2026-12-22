#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <initializer_list>
#include <string>

#include "msnp8.h"
#include "tcp_stream.h"
#include "../core/bl_object.h"

namespace msn::net {

struct SwitchboardInviteInfo {
    msn::msnp8::Endpoint endpoint{};
    std::string authKey;
};

// What a numeric error reply means, as a sentence.
std::string server_error_text(int code);
// Why the server ended the session, from "OUT [OTH | SSD]".
std::string sign_off_text(const msn::msnp8::MsnpCommand &command);

// A connection that sends numbered requests. A server may slip in anything between a request and its
// reply: a welcome message, a challenge, somebody signing on. Those are kept, in order, for next().
class RequestLink {
public:
    // Wait for the reply to request `trid` with one of these commands. False with a sentence in
    // `problem` when the server refused it or the connection ended. `code` then holds the server's
    // error number, or 0.
    bool await_reply(uint32_t trid, std::initializer_list<uint32_t> wanted, msn::msnp8::MsnpCommand &reply,
                     std::string &problem, int *code = nullptr);
    // The oldest command that was kept, or the next one to arrive within the given time.
    PollResult next(msn::msnp8::MsnpCommand &out, int milliseconds);
    void keep(msn::msnp8::MsnpCommand command) { kept_.push_back(std::move(command)); }

    TcpStream stream;
    int timeoutMs = 20000;

private:
    std::deque<msn::msnp8::MsnpCommand> kept_;
};

// Reconstructed CMNSNet Notification Server session (follows XFR NS redirects,
// performs MSNP8 VER/CVR/USR TWN login, SYN/LST/LSG sync, CHG NLN, CHL->QRY auto-reply,
// and XFR SB switchboard allocation). Every call blocks. LiveClient builds a whole session on it.
class CMNSNet {
public:
    using TicketProvider = std::function<std::string(const std::string &twnChallenge)>;

    void set_timeout(int milliseconds);
    void set_cancel(const std::atomic<bool> *flag) { link_.stream.set_cancel(flag); }

    bool login(const msn::msnp8::Endpoint &dispatch,
               const std::string &email,
               const TicketProvider &ticketProvider,
               std::string &outError);

    bool sync_and_go_online(msn::core::CBLObject &bl, const std::string &initialStatus = "NLN",
                            std::string *outError = nullptr);
    // Wait for one command, answer it if it is a challenge, and apply it to the contact list.
    bool process_one_server_command(msn::core::CBLObject &bl, msn::msnp8::MsnpCommand *outCmd = nullptr);
    // The same with a time limit.
    PollResult poll_server_command(msn::core::CBLObject &bl, msn::msnp8::MsnpCommand &outCmd, int milliseconds);
    bool request_switchboard(SwitchboardInviteInfo &outSb, std::string *outError = nullptr);
    // Send "<verb> <number> <rest>" and return the number, or 0 when the connection is gone.
    uint32_t send_request(const std::string &verb, const std::string &rest);
    bool send_ping() { return link_.stream.send_all("PNG\r\n"); }
    void sign_out();

    const std::string &email() const { return email_; }
    const std::string &friendly_name() const { return friendlyName_; }
    bool is_open() const { return link_.stream.is_open(); }
    const TcpStream &stream() const { return link_.stream; }

private:
    uint32_t next_trid() { return m_dwTrID++; }

    RequestLink link_;
    uint32_t m_dwTrID = 1; // mirrors CMNSNet + 0x6CFC
    std::string email_;
    std::string friendlyName_;
};

// Reads the reply to XFR SB: "<trid> SB <host:port> CKI <key>".
bool parse_switchboard_reply(const msn::msnp8::MsnpCommand &reply, SwitchboardInviteInfo &out);

// Reconstructed CSWBNet Switchboard session (USR/CAL/JOI/MSG/OUT). Every call blocks.
class CSWBNet {
public:
    void set_timeout(int milliseconds);

    bool connect_and_invite(const SwitchboardInviteInfo &sb,
                            const std::string &myEmail,
                            const std::string &calleePassport,
                            std::string *outError = nullptr);
    // Join a conversation somebody else started, from "RNG <session> <host:port> CKI <key> ...".
    bool answer(const SwitchboardInviteInfo &sb, const std::string &myEmail, const std::string &session,
                std::string *outError = nullptr);
    bool send_im(const std::string &text);
    // Wait for the next text message. Typing notices, arrivals and departures are skipped.
    bool recv_im(std::string &outFrom, std::string &outText);
    void close();

private:
    RequestLink link_;
    uint32_t m_dwTrID = 1;
};

} // namespace msn::net
