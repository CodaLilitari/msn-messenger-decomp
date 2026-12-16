#include <cassert>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

#ifndef _WIN32
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "msn_com.h"
#include "msn_res_ids.h"
#include "msnp8.h"
#include "md5.h"
#include "passport_twn.h"
#include "msnftp.h"
#include "mns_session.h"
#include "bl_object.h"
#include "emoticons.h"

using namespace msn::msnp8;

static void test_fourcc_parity() {
    assert(cmd::kQRY == 0x20595251u);
    assert(cmd::kCHL == 0x204C4843u);
    assert(cmd::kOUT == 0x2054554Fu);
    assert(cmd::kPAG == 0x20474150u);
    assert(cmd::kVER == 0x20524556u);
}

static void test_md5_and_chl_solver() {
    using namespace msn::crypto;
    // RFC 1321 standard test vectors
    assert(md5_hex("") == "d41d8cd98f00b204e9800998ecf8427e");
    assert(md5_hex("abc") == "900150983cd24fb0d6963f7d28e17f72");
    assert(md5_hex("message digest") == "f96b697d7cb7938d525a2f31aaf161d0");

    // Binary-verified MSN 5.0.0540 CHL secret (0x00465080 ^ 0xB7, 0x004079A8 ^ 0xB7)
    assert(std::string(kMsnp8ProductId)  == "PROD0038W!61ZTF9");
    assert(std::string(kMsnp8ProductKey) == "VT6PX?UQTM4WM%YR");
    std::string digest = solve_msnp8_chl("29409134351025259292");
    assert(digest.size() == 32);
    assert(digest == md5_hex("29409134351025259292VT6PX?UQTM4WM%YR"));
}

static void test_passport_tweener() {
    using namespace msn::passport;
    auto dalogin = parse_nexus_dalogin("DARealm=Passport.Net,DALogin=loginnet.passport.com/login2.srf,DAReg=https://register.passport.net");
    assert(dalogin.has_value() && *dalogin == "https://loginnet.passport.com/login2.srf");

    std::string auth = build_passport14_auth_header("vespera@hotmail.com", "p@ss word!", "lc=1033,id=507");
    assert(auth == "Passport1.4 OrgVerb=GET,OrgURL=http%3A%2F%2Fmessenger%2Emsn%2Ecom,"
                   "sign-in=vespera%40hotmail.com,pwd=p%40ss%20word%21,lc=1033,id=507");

    auto ok = parse_authentication_info("Passport1.4 da-status=success,from-PP='t=4AAABBBCCC&p=2XYZ'");
    assert(ok.success && ok.ticket == "t=4AAABBBCCC&p=2XYZ");
    assert(url_decode("Darkahn%20%28Andrei%29") == "Darkahn (Andrei)");
}

static void test_bl_object_and_msnftp() {
    msn::core::CBLObject bl;
    MsnpCommand c{};
    assert(parse_command("SYN 4 42 2 1\r\n", c) > 0 && bl.apply_command(c));
    assert(parse_command("GTC A\r\n", c) > 0 && bl.apply_command(c));
    assert(parse_command("BLP AL\r\n", c) > 0 && bl.apply_command(c));
    assert(parse_command("LSG 0 Friends%20List\r\n", c) > 0 && bl.apply_command(c));
    assert(parse_command("LST alice@hotmail.com Alice%20L 11 0\r\n", c) > 0 && bl.apply_command(c));
    assert(parse_command("LST bob@hotmail.com Bob 3 0\r\n", c) > 0 && bl.apply_command(c));
    assert(parse_command("ILN 5 NLN alice@hotmail.com Alice%20L 0\r\n", c) > 0 && bl.apply_command(c));
    assert(bl.listVersion == 42);
    assert(bl.groups().at(0).name == "Friends List");
    assert(bl.forward_list_online().size() == 1);
    assert(bl.forward_list_offline().size() == 1);
    assert(bl.find_buddy("alice@hotmail.com")->friendlyName == "Alice L");

    // MSNFTP invite MIME + 3-byte chunk codec
    using namespace msn::msnftp;
    FileTransferInvite inv{"INVITE", 987654, "comic.png", 4096, "", 6891, 0};
    std::string mime = build_invite_mime(inv);
    FileTransferInvite parsedInv{};
    assert(parse_invite_mime(mime, parsedInv));
    assert(parsedInv.command == "INVITE" && parsedInv.cookie == 987654);
    assert(parsedInv.filename == "comic.png" && parsedInv.fileSize == 4096);

    const uint8_t payload[] = {'M','S','N','5','!'};
    auto chunkWire = encode_ftp_chunk(payload, sizeof(payload));
    FtpChunk decoded{};
    size_t consumed = 0;
    assert(decode_ftp_chunk(chunkWire.data(), chunkWire.size(), decoded, &consumed));
    assert(consumed == chunkWire.size() && !decoded.cancelled && decoded.data.size() == 5);
    assert(decoded.data[0] == 'M' && decoded.data[4] == '!');
}

#ifndef _WIN32
static int bind_loopback(uint16_t &outPort) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    assert(::bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);
    socklen_t len = sizeof(addr);
    assert(::getsockname(fd, reinterpret_cast<sockaddr *>(&addr), &len) == 0);
    outPort = ntohs(addr.sin_port);
    assert(::listen(fd, 2) == 0);
    return fd;
}

static bool send_str(int fd, const std::string &s) {
    size_t off = 0;
    while (off < s.size()) {
        ssize_t n = ::send(fd, s.data() + off, s.size() - off, 0);
        if (n <= 0) return false;
        off += static_cast<size_t>(n);
    }
    return true;
}

static bool recv_cmd(int fd, std::string &buf, MsnpCommand &out) {
    char tmp[1024];
    while (true) {
        size_t n = parse_command(buf, out);
        if (n > 0) { buf.erase(0, n); return true; }
        ssize_t r = ::recv(fd, tmp, sizeof(tmp), 0);
        if (r <= 0) return false;
        buf.append(tmp, static_cast<size_t>(r));
    }
}

static void test_end_to_end_msnp8_loopback() {
    uint16_t dsPort = 0, nsPort = 0, sbPort = 0;
    int dsSrv = bind_loopback(dsPort);
    int nsSrv = bind_loopback(nsPort);
    int sbSrv = bind_loopback(sbPort);

    bool qryMatched = false;
    std::string sbReceivedIm;

    // 1. Mock Dispatch Server (redirects via XFR NS)
    std::thread dsThread([&]() {
        int c = ::accept(dsSrv, nullptr, nullptr);
        std::string buf; MsnpCommand cmd{};
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kVER);
        assert(send_str(c, "VER 1 MSNP8 CVR0\r\n"));
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kCVR);
        assert(send_str(c, "CVR 2 5.0.0540 5.0.0540 5.0.0540 http://escargot.chat http://escargot.chat\r\n"));
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kUSR);
        assert(send_str(c, "XFR 3 NS 127.0.0.1:" + std::to_string(nsPort) + " 0 127.0.0.1:" + std::to_string(dsPort) + "\r\n"));
        ::close(c);
    });

    // 2. Mock Notification Server (TWN auth, SYN/LSG/LST, CHG, CHL/QRY, XFR SB)
    std::thread nsThread([&]() {
        int c = ::accept(nsSrv, nullptr, nullptr);
        std::string buf; MsnpCommand cmd{};
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kVER);
        assert(send_str(c, "VER 1 MSNP8 CVR0\r\n"));
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kCVR);
        assert(send_str(c, "CVR 2 5.0.0540 5.0.0540 5.0.0540 http://escargot.chat http://escargot.chat\r\n"));
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kUSR);
        assert(send_str(c, "USR 3 TWN S lc=1033,id=507,tw=40\r\n"));
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kUSR && cmd.params[3] == "t=MOCKTICKET");
        assert(send_str(c, "USR 4 OK vespera@escargot.chat Vespera 1 0\r\n"));

        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kSYN);
        assert(send_str(c,
            "SYN 5 100 1 1\r\n"
            "GTC A\r\n"
            "BLP AL\r\n"
            "LSG 0 Engineering\r\n"
            "LST andrei@escargot.chat Darkahn 11 0\r\n"));

        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kCHG);
        assert(send_str(c, "CHG 6 NLN 0\r\n"));

        // Send ILN + CHL challenge and verify exact QRY MD5 answer!
        assert(send_str(c, "ILN 6 NLN andrei@escargot.chat Darkahn 0\r\n"));
        const std::string chl = "15570131571988941333";
        assert(send_str(c, "CHL 0 " + chl + "\r\n"));
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kQRY);
        qryMatched = (cmd.params[1] == msn::crypto::kMsnp8ProductId &&
                      cmd.payload == msn::crypto::solve_msnp8_chl(chl));
        assert(send_str(c, "QRY 7\r\n"));

        // Handle XFR SB
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kXFR);
        assert(send_str(c, "XFR 8 SB 127.0.0.1:" + std::to_string(sbPort) + " CKI 998877.6655\r\n"));

        // Expect OUT on sign_out
        recv_cmd(c, buf, cmd);
        ::close(c);
    });

    // 3. Mock Switchboard Server (USR, CAL -> JOI, MSG -> ACK + reply)
    std::thread sbThread([&]() {
        int c = ::accept(sbSrv, nullptr, nullptr);
        std::string buf; MsnpCommand cmd{};
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kUSR);
        assert(send_str(c, "USR 1 OK vespera@escargot.chat Vespera\r\n"));
        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kCAL);
        assert(send_str(c, "CAL 2 RINGING 555\r\n"));
        assert(send_str(c, "JOI andrei@escargot.chat Darkahn\r\n"));

        assert(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kMSG);
        MimeMessage mime{};
        assert(parse_mime_payload(cmd.payload, mime));
        sbReceivedIm = mime.body;
        assert(send_str(c, "ACK 3\r\n"));

        std::string replyBody =
            "MIME-Version: 1.0\r\nContent-Type: text/plain; charset=UTF-8\r\n\r\nCopy that, Vespera!";
        assert(send_str(c, "MSG andrei@escargot.chat Darkahn " + std::to_string(replyBody.size()) + "\r\n" + replyBody));
        recv_cmd(c, buf, cmd); // BYE
        ::close(c);
    });

    // Drive real CMNSNet + CSWBNet client!
    msn::net::CMNSNet mns;
    std::string err;
    assert(mns.login({"127.0.0.1", dsPort}, "vespera@escargot.chat",
                     [](const std::string &chl) {
                         assert(chl.find("lc=1033") != std::string::npos);
                         return "t=MOCKTICKET";
                     }, err));
    assert(mns.friendly_name() == "Vespera");

    msn::core::CBLObject bl;
    assert(mns.sync_and_go_online(bl, "NLN"));
    assert(bl.listVersion == 100 && bl.buddy_count() == 1);

    // Process ILN, CHL (auto-sends QRY!), and QRY ack
    assert(mns.process_one_server_command(bl)); // ILN
    assert(bl.forward_list_online().size() == 1);
    assert(mns.process_one_server_command(bl)); // CHL -> QRY
    assert(mns.process_one_server_command(bl)); // QRY ack

    // Request Switchboard and exchange live IMs
    msn::net::SwitchboardInviteInfo sbInfo{};
    assert(mns.request_switchboard(sbInfo));

    msn::net::CSWBNet sb;
    assert(sb.connect_and_invite(sbInfo, "vespera@escargot.chat", "andrei@escargot.chat"));
    assert(sb.send_im("MSN Messenger 5.0 is alive!"));
    std::string from, reply;
    assert(sb.recv_im(from, reply));
    assert(from == "andrei@escargot.chat" && reply == "Copy that, Vespera!");

    sb.close();
    mns.sign_out();

    dsThread.join();
    nsThread.join();
    sbThread.join();
    ::close(dsSrv);
    ::close(nsSrv);
    ::close(sbSrv);

    assert(qryMatched);
    assert(sbReceivedIm == "MSN Messenger 5.0 is alive!");
}
#endif

static void test_emoticons() {
    assert(msn::core::CEmoticons::table_size() >= 50);
    auto toks = msn::core::CEmoticons::scan("Hey :-) check this out (Y) :'( (M)!");
    assert(toks.size() == 4);
    assert(toks[0].shortcut == ":-)" && toks[0].canonicalName == "smile");
    assert(toks[1].shortcut == "(Y)" && toks[1].canonicalName == "thumbs_up");
    assert(toks[2].shortcut == ":'(" && toks[2].canonicalName == "crying");
    assert(toks[3].shortcut == "(M)" && toks[3].canonicalName == "msn_butterfly");
}

#ifndef _WIN32
static void test_live_msnftp_loopback_transfer() {
    using namespace msn::msnftp;
    uint16_t ftpPort = 0;
    int srv = bind_loopback(ftpPort);

    // 5000-byte binary file split across 3 MSNFTP chunks (2045 + 2045 + 910)
    std::vector<uint8_t> originalFile(5000);
    for (size_t i = 0; i < originalFile.size(); ++i) {
        originalFile[i] = static_cast<uint8_t>((i * 37 + 13) & 0xFF);
    }

    std::string recvBye;
    std::thread senderThread([&]() {
        int c = ::accept(srv, nullptr, nullptr);
        std::string buf;
        auto recvLine = [&]() -> std::string {
            char tmp[256];
            while (true) {
                auto pos = buf.find("\r\n");
                if (pos != std::string::npos) {
                    std::string line = buf.substr(0, pos);
                    buf.erase(0, pos + 2);
                    return line;
                }
                ssize_t r = ::recv(c, tmp, sizeof(tmp), 0);
                assert(r > 0);
                buf.append(tmp, static_cast<size_t>(r));
            }
        };

        assert(recvLine() == "VER MSNFTP");
        assert(send_str(c, format_ver()));
        assert(recvLine() == "USR andrei@escargot.chat 424242");
        assert(send_str(c, format_fil(originalFile.size())));
        assert(recvLine() == "TFR");

        // Stream chunks using exact 3-byte MSNFTP header framing
        size_t off = 0;
        while (off < originalFile.size()) {
            size_t n = std::min(kMaxChunkSize, originalFile.size() - off);
            auto frame = encode_ftp_chunk(originalFile.data() + off, n, false);
            assert(send_str(c, std::string(reinterpret_cast<const char *>(frame.data()), frame.size())));
            off += n;
        }
        recvBye = recvLine();
        ::close(c);
    });

    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(ftpPort);
    assert(::connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);

    std::string rx;
    auto readLine = [&]() -> std::string {
        char tmp[512];
        while (true) {
            auto pos = rx.find("\r\n");
            if (pos != std::string::npos) {
                std::string line = rx.substr(0, pos);
                rx.erase(0, pos + 2);
                return line;
            }
            ssize_t r = ::recv(fd, tmp, sizeof(tmp), 0);
            assert(r > 0);
            rx.append(tmp, static_cast<size_t>(r));
        }
    };

    assert(send_str(fd, format_ver()));
    assert(readLine() == "VER MSNFTP");
    assert(send_str(fd, format_usr("andrei@escargot.chat", 424242)));
    assert(readLine() == "FIL 5000");
    assert(send_str(fd, format_tfr()));

    std::vector<uint8_t> received;
    received.reserve(5000);
    std::vector<uint8_t> binBuf(rx.begin(), rx.end());
    rx.clear();
    while (received.size() < 5000) {
        FtpChunk chunk{};
        size_t consumed = 0;
        if (decode_ftp_chunk(binBuf.data(), binBuf.size(), chunk, &consumed)) {
            assert(!chunk.cancelled);
            received.insert(received.end(), chunk.data.begin(), chunk.data.end());
            binBuf.erase(binBuf.begin(), binBuf.begin() + static_cast<ptrdiff_t>(consumed));
            continue;
        }
        uint8_t tmp[1024];
        ssize_t r = ::recv(fd, tmp, sizeof(tmp), 0);
        assert(r > 0);
        binBuf.insert(binBuf.end(), tmp, tmp + r);
    }

    assert(send_str(fd, format_bye(kByeSuccessCode)));
    ::close(fd);
    senderThread.join();
    ::close(srv);

    assert(received == originalFile);
    assert(recvBye == "BYE 16777989");
}
#endif

int main() {
    test_fourcc_parity();
    test_md5_and_chl_solver();
    test_passport_tweener();
    test_bl_object_and_msnftp();
    test_emoticons();
#ifndef _WIN32
    test_end_to_end_msnp8_loopback();
    test_live_msnftp_loopback_transfer();
#endif
    std::cout << "All MSN Messenger 5.0 unit + live MSNP8/MSNFTP loopback TCP tests passed.\n";
    return 0;
}
