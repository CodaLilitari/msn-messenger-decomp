#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include "msnp8.h"
#include "../core/bl_object.h"

namespace msn::net {

struct SwitchboardInviteInfo {
    msn::msnp8::Endpoint endpoint{};
    std::string authKey;
};

// Minimal cross-platform TCP stream connection (WinSock2 on Windows, POSIX sockets on Linux/macOS)
class TcpStream {
public:
    TcpStream() = default;
    ~TcpStream();
    TcpStream(const TcpStream &) = delete;
    TcpStream &operator=(const TcpStream &) = delete;

    bool connect(const std::string &host, uint16_t port);
    void close();
    bool is_open() const;

    bool send_all(const std::string &bytes);
    bool recv_command(msn::msnp8::MsnpCommand &outCmd);

private:
    intptr_t sock_ = -1;
    std::string rxBuf_;
};

// Reconstructed CMNSNet Notification Server session (follows XFR NS redirects,
// performs MSNP8 VER/CVR/USR TWN login, SYN/LST/LSG sync, CHG NLN, CHL->QRY auto-reply,
// and XFR SB switchboard allocation).
class CMNSNet {
public:
    using TicketProvider = std::function<std::string(const std::string &twnChallenge)>;

    bool login(const msn::msnp8::Endpoint &dispatch,
               const std::string &email,
               const TicketProvider &ticketProvider,
               std::string &outError);

    bool sync_and_go_online(msn::core::CBLObject &bl, const std::string &initialStatus = "NLN");
    bool process_one_server_command(msn::core::CBLObject &bl, msn::msnp8::MsnpCommand *outCmd = nullptr);
    bool request_switchboard(SwitchboardInviteInfo &outSb);
    void sign_out();

    const std::string &email() const { return email_; }
    const std::string &friendly_name() const { return friendlyName_; }

private:
    uint32_t next_trid() { return m_dwTrID++; }

    TcpStream conn_;
    uint32_t m_dwTrID = 1; // mirrors CMNSNet + 0x6CFC
    std::string email_;
    std::string friendlyName_;
};

// Reconstructed CSWBNet Switchboard session (USR/CAL/JOI/MSG/BYE)
class CSWBNet {
public:
    bool connect_and_invite(const SwitchboardInviteInfo &sb,
                            const std::string &myEmail,
                            const std::string &calleePassport);
    bool send_im(const std::string &text);
    bool recv_im(std::string &outFrom, std::string &outText);
    void close();

private:
    TcpStream conn_;
    uint32_t m_dwTrID = 1;
};

} // namespace msn::net
