#include "live_client.h"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <sstream>

#include "passport_http.h"

namespace msn::net {

using namespace msn::msnp8;
using msn::core::fold_address;
using msn::passport::url_decode;
using msn::passport::url_encode_passport;

namespace {
using Kind = LiveEvent::Kind;
using namespace std::chrono_literals;

constexpr auto kPing = 45s;          // Between keep-alives
constexpr auto kAnswerTime = 30s;    // For somebody to join a new conversation
constexpr size_t kMostBoards = 40;   // Conversations at the same time

bool same(const std::string &a, const std::string &b) { return fold_address(a) == fold_address(b); }

std::string decoded(const std::string &name) { return clean_utf8(url_decode(name)); }

// An address goes into commands as it is, so it must be a single plain word.
bool usable_address(const std::string &address) {
    const size_t at = address.find('@');
    return address.size() <= 129 && at != std::string::npos && at > 0 && at + 1 < address.size() &&
           std::none_of(address.begin(), address.end(), [](char c) { return c <= 32 || c > 126; });
}

int error_code(const MsnpCommand &command) {
    return command.verb.find_first_not_of("0123456789") == std::string::npos ? std::atoi(command.verb.c_str()) : 0;
}

uint32_t number(const std::string &text) { return static_cast<uint32_t>(std::strtoul(text.c_str(), nullptr, 10)); }

// One "Name: value" line from the body of a system message or an invitation.
std::string field(const std::string &body, const std::string &name) {
    std::istringstream lines(body);
    for (std::string line; std::getline(lines, line);) {
        if (line.compare(0, name.size() + 1, name + ":") != 0) continue;
        const size_t from = line.find_first_not_of(' ', name.size() + 1);
        return from == std::string::npos ? "" : line.substr(from, line.find_last_not_of("\r ") + 1 - from);
    }
    return {};
}
} // namespace

// --- Calls from the owner's thread ---

void LiveClient::start(Options options, Sink sink) {
    stop();
    options_ = std::move(options);
    sink_ = std::move(sink);
    list_ = {};
    statuses_.clear();
    boardRequests_.clear();
    moves_.clear();
    removals_.clear();
    chats_.clear();
    listChanged_ = false;
    stop_ = false;
    running_ = true;
    thread_ = std::thread([this] { run(); });
}

void LiveClient::stop() {
    stop_ = true;
    if (thread_.joinable()) thread_.join();
    running_ = false;
    std::lock_guard<std::mutex> lock(mutex_);
    work_.clear();
}

void LiveClient::post(std::function<void()> work) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (running_ && !stop_) work_.push_back(std::move(work));
}

void LiveClient::set_status(const std::string &status) { post([=] { edit("CHG", status + " 0"); }); }

void LiveClient::set_name(const std::string &name) {
    post([=] { edit("REA", server_.email() + " " + url_encode_passport(name)); });
}

void LiveClient::add_contact(const std::string &address, int group) {
    post([=] {
        if (!usable_address(address)) {
            emit({Kind::EditFailed, 0, 0, {address, address}, "Type a complete e-mail address, such as name@example.com."});
            return;
        }
        if (same(address, server_.email())) {
            emit({Kind::EditFailed, 0, 0, {address, address}, "You cannot add yourself."});
            return;
        }
        // The server answers with ADD. on_server() then allows this person, unless they are blocked.
        edit("ADD", "FL " + address + " " + address + " " + std::to_string(group));
    });
}

void LiveClient::remove_contact(const std::string &address) {
    post([=] {
        if (const uint32_t trid = server_.send_request("REM", "FL " + address)) removals_[trid] = address;
    });
}

void LiveClient::copy_contact(const std::string &address, int to) {
    post([=] { edit("ADD", "FL " + address + " " + url_encode_passport(name_of(address)) + " " + std::to_string(to)); });
}

void LiveClient::move_contact(const std::string &address, int from, int to) {
    post([=] {
        if (from == to) return;
        const uint32_t trid = server_.send_request("ADD", "FL " + address + " " + url_encode_passport(name_of(address)) + " " +
                                                              std::to_string(to));
        if (trid) moves_[trid] = {address, from};
    });
}

void LiveClient::leave_group(const std::string &address, int group) {
    post([=] { edit("REM", "FL " + address + " " + std::to_string(group)); });
}

void LiveClient::allow(const std::string &address) {
    post([=] {
        const auto *b = list_.find_buddy(address);
        const uint32_t lists = b ? b->lists : 0;
        if (lists & msn::core::LIST_BL) edit("REM", "BL " + address);
        if (!(lists & msn::core::LIST_AL)) edit("ADD", "AL " + address + " " + address);
    });
}

void LiveClient::block(const std::string &address) {
    post([=] {
        const auto *b = list_.find_buddy(address);
        const uint32_t lists = b ? b->lists : 0;
        if (lists & msn::core::LIST_AL) edit("REM", "AL " + address);
        if (!(lists & msn::core::LIST_BL)) edit("ADD", "BL " + address + " " + address);
    });
}

void LiveClient::add_group(const std::string &name) { post([=] { edit("ADG", url_encode_passport(name) + " 0"); }); }

void LiveClient::rename_group(int group, const std::string &name) {
    post([=] { edit("REG", std::to_string(group) + " " + url_encode_passport(name) + " 0"); });
}

void LiveClient::remove_group(int group) { post([=] { edit("RMG", std::to_string(group)); }); }

int LiveClient::open_chat(const std::string &address) {
    const int id = nextChat_++;
    post([=] {
        Chat chat;
        chat.address = address;
        // They may have called a moment ago, before their first message. Carry on with that connection.
        for (auto it = chats_.begin(); it != chats_.end(); ++it) {
            if (it->second.shared || !same(it->second.address, address)) continue;
            chat = std::move(it->second);
            chat.closing = chat.quiet = false;
            for (auto &b : boards_)
                if (b->chat == it->first) b->chat = id;
            for (auto &r : boardRequests_)
                if (r.second == it->first) r.second = id;
            chats_.erase(it);
            break;
        }
        chats_[id] = std::move(chat);
    });
    return id;
}

void LiveClient::close_chat(int chat) {
    post([=] {
        auto it = chats_.find(chat);
        if (it != chats_.end()) it->second.closing = true; // serve() finishes it once nothing is on the way
    });
}

void LiveClient::send_message(int chat, const std::string &text, const MessageStyle &style) {
    post([=] {
        auto it = chats_.find(chat);
        if (it == chats_.end()) return;
        if (build_text_message(text, style).size() > kMaxMessage) {
            LiveEvent event{Kind::SendFailed, chat};
            event.text = text;
            event.reason = "It is too long.";
            emit(std::move(event));
            return;
        }
        it->second.waiting.push_back({text, style});
        deliver(chat);
        if (!it->second.waiting.empty()) call(chat);
    });
}

void LiveClient::send_typing(int chat) {
    post([=] {
        auto it = chats_.find(chat);
        if (it == chats_.end()) return;
        if (auto *board = board_with_people(chat)) {
            send_payload(*board, 'U', build_typing_message(server_.email()));
            return;
        }
        // Connect early, so that the first message leaves without a wait.
        const auto known = statuses_.find(fold_address(it->second.address));
        if (known != statuses_.end() && known->second != "FLN") call(chat);
    });
}

void LiveClient::invite(int chat, const std::string &address) {
    post([=] {
        auto it = chats_.find(chat);
        if (it == chats_.end()) return;
        if (!usable_address(address)) {
            LiveEvent event{Kind::ChatFailed, chat};
            event.reason = "Type a complete e-mail address, such as name@example.com.";
            emit(std::move(event));
            return;
        }
        if (auto *board = board_with_people(chat)) {
            board->calling[ask(*board, "CAL", address)] = address;
            return;
        }
        it->second.wanted.push_back(address);
        call(chat);
    });
}

// --- Background thread ---

void LiveClient::emit(LiveEvent event) {
    if (!stop_ && sink_) sink_(std::move(event));
}

std::string LiveClient::name_of(const std::string &address) const {
    const auto *b = list_.find_buddy(address);
    return b && !b->friendlyName.empty() ? clean_utf8(b->friendlyName) : address;
}

LiveList LiveClient::snapshot() const {
    LiveList out;
    for (const auto &g : list_.groups()) out.groups.push_back({g.first, clean_utf8(g.second.name)});
    for (const auto &item : list_.buddies()) {
        const auto &b = item.second;
        const bool blocked = (b.lists & msn::core::LIST_BL) != 0;
        if (blocked) out.blocked.push_back(b.passport);
        if (b.lists & msn::core::LIST_FL)
            out.contacts.push_back({b.passport, name_of(b.passport), b.status, b.groupIds, blocked});
    }
    return out;
}

void LiveClient::emit_list(Kind kind) {
    LiveEvent event{kind};
    event.list = snapshot();
    emit(std::move(event));
    listChanged_ = false;
}

void LiveClient::edit(const std::string &verb, const std::string &rest) { server_.send_request(verb, rest); }

void LiveClient::run() {
    server_.set_cancel(&stop_);
    server_.set_timeout(options_.timeoutMs);
    if (sign_on()) serve();
    for (auto &board : boards_) leave(*board);
    boards_.clear();
    server_.sign_out();
    running_ = false;
}

bool LiveClient::sign_on() {
    LiveEvent event{Kind::Progress, 0, 1};
    emit(event);
    msn::passport::TwnAuthResult answer;
    std::string problem;
    const bool ok = server_.login(options_.server, options_.email, [&](const std::string &challenge) {
        event.level = 2;
        emit(event);
        answer = msn::passport::request_ticket(
            {options_.passportUrl, options_.email, options_.password, challenge, options_.timeoutMs, &stop_});
        return answer.ticket;
    }, problem);
    std::fill(options_.password.begin(), options_.password.end(), '\0');
    options_.password.clear();
    if (ok) {
        event.level = 3;
        emit(event);
    }
    if (!ok || !server_.sync_and_go_online(list_, options_.status, &problem)) {
        emit({Kind::SignOnFailed, 0, answer.refused ? 1 : 0, {}, answer.errorDetail.empty() ? problem : answer.errorDetail});
        return false;
    }
    LiveEvent signedOn{Kind::SignedOn, 0, 0, {server_.email(), clean_utf8(server_.friendly_name())}, options_.status};
    signedOn.list = snapshot();
    emit(std::move(signedOn));
    // People who added you while you were away
    for (const auto &item : list_.buddies()) {
        const auto lists = item.second.lists;
        if ((lists & msn::core::LIST_RL) && !(lists & (msn::core::LIST_AL | msn::core::LIST_BL)))
            emit({Kind::AddedYou, 0, 0, {item.second.passport, name_of(item.second.passport)}});
    }
    return true;
}

void LiveClient::serve() {
    auto heard = Clock::now(), pinged = heard;
    std::string ended;
    while (!stop_ && ended.empty()) {
        std::deque<std::function<void()>> work;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            work.swap(work_);
        }
        for (auto &job : work)
            if (!stop_) job();

        MsnpCommand command{};
        PollResult result = PollResult::Idle;
        for (int i = 0; i < 500 && ended.empty(); ++i) { // Let the conversations have their turn too
            result = server_.poll_server_command(list_, command, 0);
            if (result != PollResult::Command) break;
            heard = Clock::now();
            if (command.fourcc == cmd::kOUT) ended = sign_off_text(command);
            else on_server(command);
        }
        if (result == PollResult::Closed && ended.empty()) ended = "The connection to the server was lost.";

        for (size_t i = 0; i < boards_.size(); ++i) advance(*boards_[i]);
        for (auto it = chats_.begin(); it != chats_.end();) {
            const int id = it->first;
            bool connected = false, busy = !it->second.waiting.empty();
            for (const auto &b : boards_) {
                if (b->chat != id || b->done) continue;
                connected = true;
                busy = busy || !b->sent.empty();
            }
            if (!(it->second.closing && !busy) && !(it->second.quiet && !connected)) {
                ++it;
                continue;
            }
            for (auto &b : boards_)
                if (b->chat == id) leave(*b);
            it = chats_.erase(it);
        }
        boards_.erase(std::remove_if(boards_.begin(), boards_.end(), [](const auto &b) { return b->done; }), boards_.end());
        if (listChanged_) emit_list();

        const auto now = Clock::now();
        if (now - heard > kPing && now - pinged > kPing) {
            if (pinged > heard) ended = "The server stopped responding."; // Not even the last ping was answered
            server_.send_ping();
            pinged = now;
        }
        std::vector<const TcpStream *> streams{&server_.stream()};
        for (const auto &b : boards_) streams.push_back(&b->stream);
        if (ended.empty()) TcpStream::wait_any(streams, 30);
    }
    if (ended.empty()) return;
    std::vector<int> open;
    for (const auto &c : chats_) open.push_back(c.first);
    for (auto &b : boards_)
        if (!b->done) drop(*b, "You are no longer signed in.");
    for (int id : open) fail_chat(id, "You are no longer signed in.");
    emit({Kind::SignedOff, 0, 0, {}, ended});
}

// --- The notification server ---

void LiveClient::on_presence(const std::string &address, const std::string &status, bool announce) {
    auto &last = statuses_[fold_address(address)];
    const bool arrived = (last.empty() || last == "FLN") && status != "FLN";
    last = status;
    listChanged_ = true;
    const auto *b = list_.find_buddy(address);
    if (announce && arrived && b && (b->lists & msn::core::LIST_FL)) emit({Kind::CameOnline, 0, 0, {b->passport, name_of(address)}});
}

void LiveClient::on_server(const MsnpCommand &command) {
    const auto &p = command.params;
    const uint32_t trid = p.empty() ? 0 : number(p[0]);
    if (const int code = error_code(command)) {
        on_refusal(trid, code);
        return;
    }
    switch (command.fourcc) {
        case cmd::kNLN:
            if (p.size() >= 3) on_presence(p[1], p[0], true);
            break;
        case cmd::kILN:
            if (p.size() >= 4) on_presence(p[2], p[1], false);
            break;
        case cmd::kFLN:
            if (!p.empty()) on_presence(p[0], "FLN", false);
            break;
        case cmd::kCHG:
            if (p.size() >= 2) emit({Kind::StatusChanged, 0, 0, {}, p[1]});
            break;
        case cmd::kREA:
            listChanged_ = true;
            if (p.size() >= 4 && same(p[2], server_.email())) emit({Kind::NameChanged, 0, 0, {p[2], decoded(p[3])}});
            break;
        case cmd::kADD: {
            if (p.size() < 5) break;
            listChanged_ = true;
            const auto *b = list_.find_buddy(p[3]);
            const bool decided = b && (b->lists & (msn::core::LIST_AL | msn::core::LIST_BL));
            if (p[1] == "RL" && !decided) emit({Kind::AddedYou, 0, 0, {p[3], decoded(p[4])}});
            // Being on your list and seeing you go together, as in the retail client.
            if (p[1] == "FL" && !decided) edit("ADD", "AL " + p[3] + " " + p[3]);
            const auto move = moves_.find(trid);
            if (move != moves_.end()) {
                edit("REM", "FL " + move->second.first + " " + std::to_string(move->second.second));
                moves_.erase(move);
            }
            break;
        }
        case cmd::kREM:
            listChanged_ = true;
            removals_.erase(trid);
            if (p.size() >= 4 && p[1] == "FL" && !list_.find_buddy(p[3])) statuses_.erase(fold_address(p[3]));
            break;
        case cmd::kADG:
        case cmd::kREG:
        case cmd::kRMG:
        case cmd::kLSG:
        case cmd::kLST:
            listChanged_ = true;
            break;
        case cmd::kXFR: {
            const auto request = boardRequests_.find(trid);
            if (request == boardRequests_.end()) break;
            const int id = request->second;
            boardRequests_.erase(request);
            const auto chat = chats_.find(id);
            if (chat == chats_.end()) break;
            chat->second.asking = false;
            auto board = std::make_unique<Board>();
            if (!parse_switchboard_reply(command, board->where)) {
                fail_chat(id, "The server named a conversation server that cannot be used.");
                break;
            }
            board->invite.push_back(chat->second.address);
            for (const auto &address : chat->second.wanted)
                if (!same(address, chat->second.address)) board->invite.push_back(address);
            chat->second.wanted.clear();
            board->chat = id;
            board->giveUp = Clock::now() + kAnswerTime;
            board->stream.set_timeout(options_.timeoutMs);
            board->stream.set_cancel(&stop_);
            board->stream.start(board->where.endpoint.host, board->where.endpoint.port);
            boards_.push_back(std::move(board));
            break;
        }
        case cmd::kRNG:
            answer(command);
            break;
        case cmd::kMSG: {
            MimeMessage mime;
            if (!parse_mime_payload(command.payload, mime) || content_type(mime) != "application/x-msmsgssystemmessage") break;
            const std::string minutes = field(mime.body, "Arg1");
            if (field(mime.body, "Type") == "1" && !minutes.empty() && minutes.find_first_not_of("0123456789") == std::string::npos)
                emit({Kind::Notice, 0, 0, {}, "The server will close for maintenance in " + minutes +
                                                  (minutes == "1" ? " minute" : " minutes") + ". You will then be signed out."});
            break;
        }
        default:
            break;
    }
}

void LiveClient::on_refusal(uint32_t trid, int code) {
    const auto request = boardRequests_.find(trid);
    if (request != boardRequests_.end()) {
        const int id = request->second;
        boardRequests_.erase(request);
        const auto chat = chats_.find(id);
        if (chat != chats_.end()) chat->second.asking = false;
        fail_chat(id, server_error_text(code));
        return;
    }
    const auto move = moves_.find(trid);
    if (move != moves_.end()) {
        const auto [address, from] = move->second;
        moves_.erase(move);
        if (code == 215) { // Already in the new group. Only the old one is left to do.
            edit("REM", "FL " + address + " " + std::to_string(from));
            return;
        }
    }
    listChanged_ = true; // Show what the server has
    const auto removal = removals_.find(trid);
    if (removal != removals_.end()) {
        const std::string address = removal->second;
        removals_.erase(removal);
        if (code == 216 || code == 205) { // The server does not have this person, so the list here is out of date
            list_.apply_command({"REM", cmd::kREM, {"0", "FL", std::to_string(list_.listVersion), address}, {}});
            return;
        }
    }
    emit({Kind::EditFailed, 0, 0, {}, server_error_text(code)});
}

// --- Conversations ---

LiveClient::Board *LiveClient::board_with_people(int chat) {
    for (auto &b : boards_)
        if (b->chat == chat && !b->done && b->ready && !b->people.empty()) return b.get();
    return nullptr;
}

bool LiveClient::connecting(int chat) const {
    return std::any_of(boards_.begin(), boards_.end(), [&](const auto &b) {
        return b->chat == chat && !b->done && b->people.empty() && b->leaving.empty();
    });
}

std::vector<LivePerson> LiveClient::people_in(int chat) const {
    std::map<std::string, LivePerson> all;
    for (const auto &b : boards_)
        if (b->chat == chat && !b->done) all.insert(b->people.begin(), b->people.end());
    std::vector<LivePerson> out;
    for (auto &item : all) out.push_back(item.second);
    return out;
}

// Ask for a conversation server. The rest follows in on_server(), advance() and on_board().
void LiveClient::call(int chat) {
    auto it = chats_.find(chat);
    if (it == chats_.end() || it->second.asking || connecting(chat)) return;
    if (boards_.size() >= kMostBoards) {
        fail_chat(chat, "Too many conversations are open.");
        return;
    }
    const uint32_t trid = server_.send_request("XFR", "SB");
    if (!trid) return; // serve() notices the lost connection
    boardRequests_[trid] = chat;
    it->second.asking = true;
}

// RNG <session> <host:port> CKI <key> <address> <name>: somebody wants to talk.
void LiveClient::answer(const MsnpCommand &ring) {
    const auto &p = ring.params;
    auto board = std::make_unique<Board>();
    if (p.size() < 6 || boards_.size() >= kMostBoards || !parse_endpoint(p[1], board->where.endpoint)) return;
    board->session = p[0];
    board->where.authKey = p[3];
    int id = 0;
    for (const auto &c : chats_)
        if (!c.second.shared && same(c.second.address, p[4])) id = c.first;
    if (!id) {
        id = nextChat_++;
        chats_[id].address = p[4];
        chats_[id].quiet = true;
    }
    board->chat = id;
    board->giveUp = Clock::now() + kAnswerTime;
    board->stream.set_timeout(options_.timeoutMs);
    board->stream.set_cancel(&stop_);
    board->stream.start(board->where.endpoint.host, board->where.endpoint.port);
    boards_.push_back(std::move(board));
}

uint32_t LiveClient::ask(Board &board, const std::string &verb, const std::string &rest) {
    const uint32_t trid = board.trid++;
    board.stream.send_all(verb + " " + std::to_string(trid) + " " + rest + "\r\n");
    return trid;
}

void LiveClient::advance(Board &board) {
    if (board.done) return;
    if (!board.greeted) {
        const auto state = board.stream.advance();
        if (state == TcpStream::State::Closed) {
            drop(board, "The conversation server could not be reached.");
            return;
        }
        if (state == TcpStream::State::Open) {
            board.greeted = true;
            const std::string who = server_.email() + " " + board.where.authKey;
            board.greeting = board.session.empty() ? ask(board, "USR", who) : ask(board, "ANS", who + " " + board.session);
        }
    }
    MsnpCommand command{};
    while (board.greeted && !board.done) {
        const auto result = board.stream.poll_command(command, 0);
        if (result == PollResult::Command) on_board(board, command);
        else if (result == PollResult::Closed) drop(board, "The conversation server closed the connection.");
        if (result != PollResult::Command) break;
    }
    if (!board.done && board.people.empty() && Clock::now() > board.giveUp) {
        const auto chat = chats_.find(board.chat);
        const std::string who = chat == chats_.end() ? "The other person" : name_of(chat->second.address);
        drop(board, board.leaving.empty() ? who + " did not answer." : board.leaving + " has left the conversation.");
    }
}

void LiveClient::on_board(Board &board, const MsnpCommand &command) {
    const auto &p = command.params;
    const uint32_t trid = p.empty() ? 0 : number(p[0]);
    if (const int code = error_code(command)) {
        const auto called = board.calling.find(trid);
        const auto sent = board.sent.find(trid);
        if (called != board.calling.end()) {
            const std::string who = name_of(called->second);
            const std::string reason = code == 217 ? who + " appears to be offline." : server_error_text(code);
            board.calling.erase(called);
            if (board.people.empty() && board.calling.empty()) {
                drop(board, reason);
            } else {
                LiveEvent event{Kind::ChatFailed, board.chat};
                event.reason = reason;
                emit(std::move(event));
            }
        } else if (sent != board.sent.end()) {
            LiveEvent event{Kind::SendFailed, board.chat};
            event.text = sent->second;
            event.reason = server_error_text(code);
            board.sent.erase(sent);
            emit(std::move(event));
        } else if (trid == board.greeting) {
            drop(board, server_error_text(code));
        }
        return;
    }
    switch (command.fourcc) {
        case cmd::kUSR:
            board.ready = true;
            for (const auto &address : board.invite) board.calling[ask(board, "CAL", address)] = address;
            break;
        case cmd::kCAL:
            board.calling.erase(trid);
            break;
        case cmd::kIRO: // <trid> <index> <count> <address> <name>, for each person already there
            if (p.size() >= 5) arrived(board, {p[3], decoded(p[4])});
            break;
        case cmd::kANS:
            board.ready = true;
            if (board.people.empty()) leave(board); // They have gone again
            else deliver(board.chat);
            break;
        case cmd::kJOI:
            if (p.size() >= 2) arrived(board, {p[0], decoded(p[1])});
            break;
        case cmd::kBYE: { // <address> [1 when removed for being idle]
            const auto who = p.empty() ? board.people.end() : board.people.find(fold_address(p[0]));
            if (who == board.people.end()) break;
            LiveEvent event{Kind::Left, board.chat, p.size() >= 2 && p[1] == "1" ? 1 : 0, who->second};
            if (board.people.size() == 1) board.leaving = who->second.name;
            board.giveUp = Clock::now() + 5s; // Replies to the last messages may still come
            board.people.erase(who);
            event.people = people_in(board.chat);
            // Back to the two people it began with
            const auto chat = chats_.find(board.chat);
            if (chat != chats_.end() && event.people.size() == 1 && same(event.people[0].address, chat->second.address))
                chat->second.shared = false;
            emit(std::move(event));
            settle(board);
            break;
        }
        case cmd::kACK:
            board.sent.erase(trid);
            settle(board);
            break;
        case cmd::kNAK: {
            const auto sent = board.sent.find(trid);
            if (sent == board.sent.end()) break;
            LiveEvent event{Kind::SendFailed, board.chat};
            event.text = sent->second;
            event.reason = "The server could not deliver it.";
            board.sent.erase(sent);
            emit(std::move(event));
            settle(board);
            break;
        }
        case cmd::kMSG:
            on_message(board, command);
            break;
        case cmd::kOUT:
            drop(board, "The conversation server closed the connection.");
            break;
        default:
            break;
    }
}

void LiveClient::arrived(Board &board, const LivePerson &person) {
    if (same(person.address, server_.email())) return;
    const bool fresh = board.people.emplace(fold_address(person.address), person).second;
    board.leaving.clear();
    auto chat = chats_.find(board.chat);
    if (!fresh || chat == chats_.end()) return;
    LiveEvent event{Kind::Joined, board.chat, 0, person};
    event.people = people_in(board.chat);
    if (event.people.size() > 1) chat->second.shared = true;
    emit(std::move(event));
    deliver(board.chat);
}

void LiveClient::on_message(Board &board, const MsnpCommand &command) {
    MimeMessage mime;
    if (command.params.size() < 2 || !parse_mime_payload(command.payload, mime)) return;
    const std::string type = content_type(mime);
    LiveEvent event{Kind::Message, board.chat, 0, {command.params[0], decoded(command.params[1])}};
    if (type == "text/plain") {
        // A window for it opens again if the user had just closed it.
        const auto chat = chats_.find(board.chat);
        if (chat != chats_.end()) chat->second.closing = chat->second.quiet = false;
        event.text = clean_utf8(mime.body);
        event.people = people_in(board.chat);
        if (const auto *format = find_header(mime, "X-MMS-IM-Format")) event.style = read_style(*format);
        emit(std::move(event));
    } else if (type == "text/x-msmsgscontrol" && find_header(mime, "TypingUser")) {
        event.kind = Kind::Typing;
        emit(std::move(event));
    } else if (type == "text/x-msmsgsinvite" && field(mime.body, "Invitation-Command") == "INVITE") {
        // Files, voice and the rest are not built. Say so, rather than leave the other side waiting.
        const std::string cookie = field(mime.body, "Invitation-Cookie");
        if (cookie.empty() || cookie.find_first_not_of("0123456789") != std::string::npos) return;
        send_payload(board, 'N', "MIME-Version: 1.0\r\nContent-Type: text/x-msmsgsinvite; charset=UTF-8\r\n\r\n"
                                 "Invitation-Command: CANCEL\r\nInvitation-Cookie: " + cookie +
                                 "\r\nCancel-Code: REJECT_NOT_INSTALLED\r\n\r\n");
        event.kind = Kind::Declined;
        event.text = clean_utf8(field(mime.body, "Application-Name"));
        emit(std::move(event));
    }
}

void LiveClient::send_payload(Board &board, char acknowledge, const std::string &payload, const std::string &text) {
    const uint32_t trid = board.trid++;
    if (acknowledge == 'A') board.sent[trid] = text;
    board.stream.send_all("MSG " + std::to_string(trid) + " " + acknowledge + " " + std::to_string(payload.size()) + "\r\n" + payload);
}

// Send what is waiting, if somebody is there to read it.
void LiveClient::deliver(int chat) {
    auto it = chats_.find(chat);
    auto *board = board_with_people(chat);
    if (it == chats_.end() || !board) return;
    auto waiting = std::move(it->second.waiting);
    it->second.waiting.clear();
    for (const auto &message : waiting) send_payload(*board, 'A', build_text_message(message.text, message.style), message.text);
    for (const auto &address : it->second.wanted) board->calling[ask(*board, "CAL", address)] = address;
    it->second.wanted.clear();
}

void LiveClient::leave(Board &board) {
    if (board.stream.is_open()) board.stream.send_all("OUT\r\n");
    board.stream.close();
    board.done = true;
}

// Once the last person has gone and every message has its reply, the connection has no more use.
void LiveClient::settle(Board &board) {
    if (board.leaving.empty() || !board.people.empty() || !board.sent.empty()) return;
    const int id = board.chat;
    leave(board);
    const auto chat = chats_.find(id);
    if (chat != chats_.end() && !chat->second.waiting.empty()) call(id);
}

// End a connection that failed, and say which messages did not arrive.
void LiveClient::drop(Board &board, const std::string &reason) {
    const auto sent = std::move(board.sent);
    const auto people = std::move(board.people);
    board.sent.clear();
    board.people.clear();
    leave(board);
    for (const auto &message : sent) {
        LiveEvent event{Kind::SendFailed, board.chat};
        event.text = message.second;
        event.reason = reason;
        emit(std::move(event));
    }
    for (const auto &person : people) {
        LiveEvent event{Kind::Left, board.chat, 0, person.second};
        event.people = people_in(board.chat);
        emit(std::move(event));
    }
    // Another connection may still carry what is waiting.
    if (!board_with_people(board.chat) && !connecting(board.chat)) fail_chat(board.chat, reason);
}

void LiveClient::fail_chat(int chat, const std::string &reason) {
    auto it = chats_.find(chat);
    if (it == chats_.end()) return;
    const auto waiting = std::move(it->second.waiting);
    const bool invited = !it->second.wanted.empty();
    it->second.waiting.clear();
    it->second.wanted.clear();
    for (const auto &message : waiting) {
        LiveEvent event{Kind::SendFailed, chat};
        event.text = message.text;
        event.reason = reason;
        emit(std::move(event));
    }
    if (invited) {
        LiveEvent event{Kind::ChatFailed, chat};
        event.reason = reason;
        emit(std::move(event));
    }
}

} // namespace msn::net
