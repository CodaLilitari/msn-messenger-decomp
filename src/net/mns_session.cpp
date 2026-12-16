#include "mns_session.h"

#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using NativeSocket = SOCKET;
static constexpr NativeSocket kInvalidSock = INVALID_SOCKET;
static void close_native_socket(NativeSocket s) { closesocket(s); }
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using NativeSocket = int;
static constexpr NativeSocket kInvalidSock = -1;
static void close_native_socket(NativeSocket s) { ::close(s); }
#endif

#include "md5.h"
#include "passport_twn.h"

namespace msn::net {

TcpStream::~TcpStream() { close(); }

bool TcpStream::is_open() const {
    return sock_ != static_cast<intptr_t>(kInvalidSock);
}

void TcpStream::close() {
    if (is_open()) {
        close_native_socket(static_cast<NativeSocket>(sock_));
        sock_ = static_cast<intptr_t>(kInvalidSock);
    }
    rxBuf_.clear();
}

bool TcpStream::connect(const std::string &host, uint16_t port) {
    close();
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo *res = nullptr;
    const std::string portStr = std::to_string(port);
    if (::getaddrinfo(host.c_str(), portStr.c_str(), &hints, &res) != 0 || !res) {
        return false;
    }

    NativeSocket s = kInvalidSock;
    for (addrinfo *p = res; p != nullptr; p = p->ai_next) {
        s = ::socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (s == kInvalidSock) continue;
        if (::connect(s, p->ai_addr, static_cast<int>(p->ai_addrlen)) == 0) {
            break;
        }
        close_native_socket(s);
        s = kInvalidSock;
    }
    ::freeaddrinfo(res);
    if (s == kInvalidSock) {
        return false;
    }
    sock_ = static_cast<intptr_t>(s);
    return true;
}

bool TcpStream::send_all(const std::string &bytes) {
    if (!is_open()) return false;
    size_t sent = 0;
    while (sent < bytes.size()) {
        auto n = ::send(static_cast<NativeSocket>(sock_),
                        bytes.data() + sent,
                        static_cast<int>(bytes.size() - sent), 0);
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

bool TcpStream::recv_command(msn::msnp8::MsnpCommand &outCmd) {
    if (!is_open()) return false;
    char tmp[2048];
    while (true) {
        size_t consumed = msn::msnp8::parse_command(rxBuf_, outCmd);
        if (consumed > 0) {
            rxBuf_.erase(0, consumed);
            return true;
        }
        auto n = ::recv(static_cast<NativeSocket>(sock_), tmp, sizeof(tmp), 0);
        if (n <= 0) {
            return false;
        }
        rxBuf_.append(tmp, static_cast<size_t>(n));
    }
}

bool CMNSNet::login(const msn::msnp8::Endpoint &dispatch,
                    const std::string &email,
                    const TicketProvider &ticketProvider,
                    std::string &outError) {
    using namespace msn::msnp8;
    email_ = email;
    Endpoint target = dispatch;

    for (int hop = 0; hop < 4; ++hop) {
        if (!conn_.connect(target.host, target.port)) {
            outError = "TCP connect failed to " + target.host + ":" + std::to_string(target.port);
            return false;
        }
        m_dwTrID = 1;

        // 1. VER
        if (!conn_.send_all(format_ver(next_trid()))) { outError = "VER send failed"; return false; }
        MsnpCommand rsp{};
        if (!conn_.recv_command(rsp) || rsp.fourcc != cmd::kVER) {
            outError = "Unexpected VER response";
            return false;
        }

        // 2. CVR
        if (!conn_.send_all(format_cvr(next_trid()))) { outError = "CVR send failed"; return false; }
        if (!conn_.recv_command(rsp) || rsp.fourcc != cmd::kCVR) {
            outError = "Unexpected CVR response";
            return false;
        }

        // 3. USR TWN I <email>
        if (!conn_.send_all(format_usr_twn_init(next_trid(), email))) {
            outError = "USR I send failed";
            return false;
        }
        if (!conn_.recv_command(rsp)) {
            outError = "No response to USR I";
            return false;
        }

        // Handle XFR <trid> NS <ip:port> ... redirect from Dispatch Server
        if (rsp.fourcc == cmd::kXFR && rsp.params.size() >= 3 && rsp.params[1] == "NS") {
            Endpoint nextEp{};
            if (!parse_endpoint(rsp.params[2], nextEp)) {
                outError = "Invalid XFR NS endpoint: " + rsp.params[2];
                return false;
            }
            target = nextEp;
            continue;
        }

        // Handle USR <trid> TWN S <challenge>
        if (rsp.fourcc == cmd::kUSR && rsp.params.size() >= 4 && rsp.params[1] == "TWN" && rsp.params[2] == "S") {
            std::string ticket = ticketProvider(rsp.params[3]);
            if (ticket.empty()) {
                outError = "Passport Tweener authentication failed";
                return false;
            }
            if (!conn_.send_all(format_usr_twn_ticket(next_trid(), ticket))) {
                outError = "USR S send failed";
                return false;
            }
            if (!conn_.recv_command(rsp)) {
                outError = "No response to USR S";
                return false;
            }
            if (rsp.fourcc == cmd::kUSR && rsp.params.size() >= 4 && rsp.params[1] == "OK") {
                email_ = rsp.params[2];
                friendlyName_ = msn::passport::url_decode(rsp.params[3]);
                return true;
            }
            outError = "USR S rejected: " + rsp.verb;
            return false;
        }

        outError = "Unexpected login response: " + rsp.verb;
        return false;
    }

    outError = "Too many XFR NS redirects";
    return false;
}

bool CMNSNet::sync_and_go_online(msn::core::CBLObject &bl, const std::string &initialStatus) {
    using namespace msn::msnp8;
    const uint32_t synTrid = next_trid();
    if (!conn_.send_all("SYN " + std::to_string(synTrid) + " 0\r\n")) {
        return false;
    }

    MsnpCommand rsp{};
    if (!conn_.recv_command(rsp) || rsp.fourcc != cmd::kSYN) {
        return false;
    }
    bl.apply_command(rsp);

    // Expect contactCount + groupCount entries (GTC, BLP, PRP, LSG, LST)
    size_t expectedContacts = 0;
    size_t expectedGroups   = 0;
    if (rsp.params.size() >= 4) {
        expectedContacts = static_cast<size_t>(std::strtoul(rsp.params[2].c_str(), nullptr, 10));
        expectedGroups   = static_cast<size_t>(std::strtoul(rsp.params[3].c_str(), nullptr, 10));
    }

    size_t seenContacts = 0;
    size_t seenGroups   = 0;
    while (seenContacts < expectedContacts || seenGroups < expectedGroups) {
        if (!conn_.recv_command(rsp)) return false;
        bl.apply_command(rsp);
        if (rsp.fourcc == cmd::kLST) ++seenContacts;
        else if (rsp.verb == "LSG")  ++seenGroups;
    }

    // Set initial presence (CHG <trid> NLN)
    if (!conn_.send_all(format_chg(next_trid(), initialStatus))) {
        return false;
    }
    if (!conn_.recv_command(rsp) || rsp.fourcc != cmd::kCHG) {
        return false;
    }
    return true;
}

bool CMNSNet::process_one_server_command(msn::core::CBLObject &bl, msn::msnp8::MsnpCommand *outCmd) {
    using namespace msn::msnp8;
    MsnpCommand cmdObj{};
    if (!conn_.recv_command(cmdObj)) {
        return false;
    }
    if (cmdObj.fourcc == cmd::kCHL && cmdObj.params.size() >= 2) {
        // Automatic MSNP8 CHL -> QRY reply using binary-verified PROD0038W!61ZTF9 / VT6PX?UQTM4WM%YR
        std::string digest = msn::crypto::solve_msnp8_chl(cmdObj.params[1]);
        auto qry = format_qry(next_trid(), msn::crypto::kMsnp8ProductId, digest);
        if (!qry || !conn_.send_all(*qry)) {
            return false;
        }
    } else {
        bl.apply_command(cmdObj);
    }
    if (outCmd) {
        *outCmd = std::move(cmdObj);
    }
    return true;
}

bool CMNSNet::request_switchboard(SwitchboardInviteInfo &outSb) {
    using namespace msn::msnp8;
    if (!conn_.send_all("XFR " + std::to_string(next_trid()) + " SB\r\n")) {
        return false;
    }
    MsnpCommand rsp{};
    if (!conn_.recv_command(rsp) || rsp.fourcc != cmd::kXFR || rsp.params.size() < 5 || rsp.params[1] != "SB") {
        return false;
    }
    if (!parse_endpoint(rsp.params[2], outSb.endpoint)) {
        return false;
    }
    outSb.authKey = rsp.params[4];
    return true;
}

void CMNSNet::sign_out() {
    if (conn_.is_open()) {
        conn_.send_all("OUT\r\n");
        conn_.close();
    }
}

bool CSWBNet::connect_and_invite(const SwitchboardInviteInfo &sb,
                                 const std::string &myEmail,
                                 const std::string &calleePassport) {
    using namespace msn::msnp8;
    if (!conn_.connect(sb.endpoint.host, sb.endpoint.port)) {
        return false;
    }
    m_dwTrID = 1;

    if (!conn_.send_all("USR " + std::to_string(m_dwTrID++) + " " + myEmail + " " + sb.authKey + "\r\n")) {
        return false;
    }
    MsnpCommand rsp{};
    if (!conn_.recv_command(rsp) || rsp.fourcc != cmd::kUSR || rsp.params.size() < 2 || rsp.params[1] != "OK") {
        return false;
    }

    if (!conn_.send_all("CAL " + std::to_string(m_dwTrID++) + " " + calleePassport + "\r\n")) {
        return false;
    }
    // Wait for CAL RINGING and JOI
    bool joined = false;
    for (int i = 0; i < 4 && !joined; ++i) {
        if (!conn_.recv_command(rsp)) return false;
        if (rsp.fourcc == cmd::kJOI) joined = true;
    }
    return joined;
}

bool CSWBNet::send_im(const std::string &text) {
    using namespace msn::msnp8;
    if (!conn_.send_all(format_sb_im_msg(m_dwTrID++, 'A', text))) {
        return false;
    }
    MsnpCommand rsp{};
    return conn_.recv_command(rsp) && rsp.fourcc == cmd::kACK;
}

bool CSWBNet::recv_im(std::string &outFrom, std::string &outText) {
    using namespace msn::msnp8;
    MsnpCommand rsp{};
    if (!conn_.recv_command(rsp) || rsp.fourcc != cmd::kMSG || rsp.params.empty()) {
        return false;
    }
    MimeMessage mime{};
    if (!parse_mime_payload(rsp.payload, mime)) {
        return false;
    }
    outFrom = rsp.params[0];
    outText = mime.body;
    return true;
}

void CSWBNet::close() {
    if (conn_.is_open()) {
        conn_.send_all("BYE\r\n");
        conn_.close();
    }
}

} // namespace msn::net
