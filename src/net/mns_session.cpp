#include "mns_session.h"

#include <chrono>
#include <cstdlib>

#include "md5.h"
#include "passport_twn.h"

namespace msn::net {

using namespace msn::msnp8;

namespace {

// 0 for a command that is not a numeric error.
int error_code(const MsnpCommand &command) {
    if (command.verb.find_first_not_of("0123456789") != std::string::npos) return 0;
    return std::atoi(command.verb.c_str());
}

bool fail(std::string *out, const std::string &text) {
    if (out) *out = text;
    return false;
}

} // namespace

std::string sign_off_text(const MsnpCommand &command) {
    const std::string why = command.params.empty() ? "" : command.params[0];
    if (why == "OTH") return "You signed in somewhere else, so this session ended.";
    if (why == "SSD") return "The server is shutting down.";
    return "The server ended the session.";
}

std::string server_error_text(int code) {
    switch (code) {
        case 201: return "The server did not understand a value in the request.";
        case 205: return "No account has that address.";
        case 208: return "That address is not a valid sign-in name.";
        case 209: return "That display name is not allowed.";
        case 210: return "The contact list is full.";
        case 215: return "That person is already on the list.";
        case 216: return "That person is not on the list.";
        case 217: return "That person is not online.";
        case 218: return "That is already the current setting.";
        case 219: return "Remove that person from the opposite list first.";
        case 223: return "There are too many groups.";
        case 224: return "That group no longer exists.";
        case 225: return "That person is not in the group.";
        case 228: return "There is already a group with that name.";
        case 229: return "That group name is too long.";
        case 230: return "That group cannot be removed.";
        case 280: return "The conversation server could not be reached.";
        case 710: return "The server does not accept this version of the client.";
        case 713: return "Too many requests in a short time. Wait a moment and try again.";
        case 800: return "The status or name was changed too often. Wait a moment and try again.";
        case 911: return "The sign-in name or password was not accepted.";
        case 913: return "You cannot start a conversation while you appear offline.";
        case 917: return "The conversation server did not accept this session.";
        case 920: return "The server is not accepting new accounts at the moment.";
        case 924: return "This account's e-mail address has not been verified yet.";
        case 928: return "The sign-in ticket was not valid.";
        default: break;
    }
    if (code == 500 || code == 510 || (code >= 600 && code <= 605) || (code >= 910 && code <= 922))
        return "The server is too busy or temporarily unavailable. Try again later.";
    return "The server refused the request (error " + std::to_string(code) + ").";
}

// --- RequestLink ---

bool RequestLink::await_reply(uint32_t trid, std::initializer_list<uint32_t> wanted, MsnpCommand &reply,
                              std::string &problem, int *code) {
    if (code) *code = 0;
    const std::string number = std::to_string(trid);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (true) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        MsnpCommand command{};
        const auto result = stream.poll_command(command, left.count() > 0 ? static_cast<int>(left.count()) : 0);
        if (result == PollResult::Closed) return fail(&problem, "The server closed the connection.");
        if (result == PollResult::Idle) return fail(&problem, "The server stopped responding.");
        if (command.fourcc == cmd::kOUT) {
            stream.close();
            return fail(&problem, sign_off_text(command));
        }
        if (!command.params.empty() && command.params[0] == number) {
            if (const int refused = error_code(command)) {
                if (code) *code = refused;
                return fail(&problem, server_error_text(refused));
            }
            for (uint32_t verb : wanted) {
                if (command.fourcc != verb) continue;
                reply = std::move(command);
                return true;
            }
        }
        kept_.push_back(std::move(command));
    }
}

PollResult RequestLink::next(MsnpCommand &out, int milliseconds) {
    if (kept_.empty()) return stream.poll_command(out, milliseconds);
    out = std::move(kept_.front());
    kept_.pop_front();
    return PollResult::Command;
}

// --- Notification server ---

void CMNSNet::set_timeout(int milliseconds) {
    link_.timeoutMs = milliseconds;
    link_.stream.set_timeout(milliseconds);
}

bool CMNSNet::login(const Endpoint &dispatch, const std::string &email, const TicketProvider &ticketProvider,
                    std::string &outError) {
    email_ = email;
    Endpoint target = dispatch;
    for (int hop = 0; hop < 4; ++hop) {
        if (!link_.stream.connect(target.host, target.port)) {
            outError = "Could not connect to " + target.host + " on port " + std::to_string(target.port) + ".";
            return false;
        }
        m_dwTrID = 1;
        MsnpCommand reply{};
        auto ask = [&](uint32_t trid, const std::string &request, std::initializer_list<uint32_t> wanted) {
            if (link_.stream.send_all(request)) return link_.await_reply(trid, wanted, reply, outError);
            return fail(&outError, "The connection was lost.");
        };

        uint32_t trid = next_trid();
        if (!ask(trid, format_ver(trid), {cmd::kVER})) return false;
        if (reply.params.size() < 2 || reply.params[1] != kProtocolVersion) {
            outError = "The server does not speak MSNP8, the protocol of MSN Messenger 5.0.";
            link_.stream.close();
            return false;
        }
        trid = next_trid();
        if (!ask(trid, format_cvr(trid, kDefaultLocaleHex, "winnt", "5.1", "i386", email), {cmd::kCVR})) return false;
        trid = next_trid();
        if (!ask(trid, format_usr_twn_init(trid, email), {cmd::kUSR, cmd::kXFR})) return false;

        // XFR <trid> NS <host:port>: a dispatch server sends the client on to its own server.
        if (reply.fourcc == cmd::kXFR) {
            if (reply.params.size() < 3 || reply.params[1] != "NS" || !parse_endpoint(reply.params[2], target)) {
                outError = "The server sent the client to an address it cannot use.";
                return false;
            }
            continue;
        }

        // USR <trid> TWN S <challenge>
        if (reply.params.size() < 4 || reply.params[1] != "TWN" || reply.params[2] != "S") {
            outError = "The server asked for a kind of sign-in this client does not have.";
            return false;
        }
        const std::string ticket = ticketProvider(reply.params[3]);
        if (ticket.empty()) {
            outError = "There is no sign-in ticket.";
            link_.stream.close();
            return false;
        }
        trid = next_trid();
        if (!ask(trid, format_usr_twn_ticket(trid, ticket), {cmd::kUSR})) return false;
        if (reply.params.size() < 4 || reply.params[1] != "OK") {
            outError = "The server did not complete the sign-in.";
            return false;
        }
        email_ = reply.params[2];
        friendlyName_ = msn::passport::url_decode(reply.params[3]);
        return true;
    }
    outError = "The server sent the client from address to address without an end.";
    return false;
}

bool CMNSNet::sync_and_go_online(msn::core::CBLObject &bl, const std::string &initialStatus, std::string *outError) {
    std::string problem;
    MsnpCommand reply{};
    // SYN <trid> <version> <contacts> <groups>, then that many LST and LSG lines.
    const uint32_t trid = send_request("SYN", "0");
    if (!trid || !link_.await_reply(trid, {cmd::kSYN}, reply, problem))
        return fail(outError, trid ? problem : "The connection was lost.");
    bl.apply_command(reply);
    unsigned long contacts = 0, groups = 0;
    if (reply.params.size() >= 4) {
        contacts = std::strtoul(reply.params[2].c_str(), nullptr, 10);
        groups = std::strtoul(reply.params[3].c_str(), nullptr, 10);
    }
    while (contacts || groups) {
        const auto result = link_.stream.poll_command(reply, link_.timeoutMs);
        if (result != PollResult::Command)
            return fail(outError, "The connection ended before the whole contact list arrived.");
        if (reply.fourcc == cmd::kOUT) return fail(outError, sign_off_text(reply));
        if (reply.fourcc == cmd::kLST && contacts) --contacts;
        if (reply.fourcc == cmd::kLSG && groups) --groups;
        if (!bl.apply_command(reply)) link_.keep(reply); // Not part of the list
    }

    const uint32_t change = next_trid();
    if (!link_.stream.send_all(format_chg(change, initialStatus))) return fail(outError, "The connection was lost.");
    return link_.await_reply(change, {cmd::kCHG}, reply, problem) || fail(outError, problem);
}

PollResult CMNSNet::poll_server_command(msn::core::CBLObject &bl, MsnpCommand &outCmd, int milliseconds) {
    const auto result = link_.next(outCmd, milliseconds);
    if (result != PollResult::Command) return result;
    if (outCmd.fourcc == cmd::kCHL && outCmd.params.size() >= 2) {
        // Automatic MSNP8 CHL -> QRY reply using binary-verified PROD0038W!61ZTF9 / VT6PX?UQTM4WM%YR
        const auto answer = format_qry(next_trid(), msn::crypto::kMsnp8ProductId,
                                       msn::crypto::solve_msnp8_chl(outCmd.params[1]));
        if (answer) link_.stream.send_all(*answer);
    } else {
        bl.apply_command(outCmd);
    }
    return PollResult::Command;
}

bool CMNSNet::process_one_server_command(msn::core::CBLObject &bl, MsnpCommand *outCmd) {
    MsnpCommand command{};
    PollResult result;
    do result = poll_server_command(bl, command, link_.timeoutMs);
    while (result == PollResult::Idle && is_open());
    if (result != PollResult::Command) return false;
    if (outCmd) *outCmd = std::move(command);
    return true;
}

uint32_t CMNSNet::send_request(const std::string &verb, const std::string &rest) {
    const uint32_t trid = next_trid();
    return link_.stream.send_all(verb + " " + std::to_string(trid) + (rest.empty() ? "" : " " + rest) + "\r\n") ? trid : 0;
}

bool parse_switchboard_reply(const MsnpCommand &reply, SwitchboardInviteInfo &out) {
    if (reply.params.size() < 5 || reply.params[1] != "SB" || !parse_endpoint(reply.params[2], out.endpoint)) return false;
    out.authKey = reply.params[4];
    return true;
}

bool CMNSNet::request_switchboard(SwitchboardInviteInfo &outSb, std::string *outError) {
    std::string problem;
    MsnpCommand reply{};
    const uint32_t trid = send_request("XFR", "SB");
    if (!trid || !link_.await_reply(trid, {cmd::kXFR}, reply, problem))
        return fail(outError, trid ? problem : "The connection was lost.");
    return parse_switchboard_reply(reply, outSb) || fail(outError, "The server named a conversation server that cannot be used.");
}

void CMNSNet::sign_out() {
    if (is_open()) link_.stream.send_all("OUT\r\n");
    link_.stream.close();
}

// --- Switchboard ---

void CSWBNet::set_timeout(int milliseconds) {
    link_.timeoutMs = milliseconds;
    link_.stream.set_timeout(milliseconds);
}

bool CSWBNet::connect_and_invite(const SwitchboardInviteInfo &sb, const std::string &myEmail,
                                 const std::string &calleePassport, std::string *outError) {
    std::string problem;
    MsnpCommand reply{};
    if (!link_.stream.connect(sb.endpoint.host, sb.endpoint.port))
        return fail(outError, "Could not connect to the conversation server.");
    m_dwTrID = 1;
    auto ask = [&](const std::string &verb, const std::string &rest, uint32_t wanted) {
        const uint32_t trid = m_dwTrID++;
        return link_.stream.send_all(verb + " " + std::to_string(trid) + " " + rest + "\r\n") &&
               link_.await_reply(trid, {wanted}, reply, problem);
    };
    // CAL is answered at once with RINGING. JOI follows when the other person's client has joined.
    if (!ask("USR", myEmail + " " + sb.authKey, cmd::kUSR) || !ask("CAL", calleePassport, cmd::kCAL)) {
        close();
        return fail(outError, problem.empty() ? "The connection was lost." : problem);
    }
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(link_.timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        const auto result = link_.next(reply, 200);
        if (result == PollResult::Closed) break;
        if (result == PollResult::Command && reply.fourcc == cmd::kJOI) return true;
    }
    close();
    return fail(outError, "The other person's client did not answer.");
}

bool CSWBNet::answer(const SwitchboardInviteInfo &sb, const std::string &myEmail, const std::string &session,
                     std::string *outError) {
    std::string problem;
    MsnpCommand reply{};
    if (!link_.stream.connect(sb.endpoint.host, sb.endpoint.port))
        return fail(outError, "Could not connect to the conversation server.");
    m_dwTrID = 2;
    // The people already there arrive as IRO lines, which are kept for later, before ANS <trid> OK.
    if (link_.stream.send_all("ANS 1 " + myEmail + " " + sb.authKey + " " + session + "\r\n") &&
        link_.await_reply(1, {cmd::kANS}, reply, problem))
        return true;
    close();
    return fail(outError, problem.empty() ? "The connection was lost." : problem);
}

bool CSWBNet::send_im(const std::string &text) {
    std::string problem;
    MsnpCommand reply{};
    const uint32_t trid = m_dwTrID++;
    return link_.stream.send_all(format_sb_im_msg(trid, 'A', text)) &&
           link_.await_reply(trid, {cmd::kACK, cmd::kNAK}, reply, problem) && reply.fourcc == cmd::kACK;
}

bool CSWBNet::recv_im(std::string &outFrom, std::string &outText) {
    while (true) {
        MsnpCommand command{};
        const auto result = link_.next(command, 1000);
        if (result == PollResult::Closed) return false;
        if (result == PollResult::Idle || command.fourcc != cmd::kMSG || command.params.empty()) continue;
        MimeMessage mime{};
        if (!parse_mime_payload(command.payload, mime)) continue;
        const auto type = mime.headers.find("Content-Type");
        if (type == mime.headers.end() || type->second.compare(0, 10, "text/plain") != 0) continue;
        outFrom = command.params[0];
        outText = mime.body;
        return true;
    }
}

void CSWBNet::close() {
    if (link_.stream.is_open()) link_.stream.send_all("OUT\r\n");
    link_.stream.close();
}

} // namespace msn::net
