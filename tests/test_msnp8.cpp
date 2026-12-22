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

#include "check.h"
#include "msn_com.h"
#include "msn_res_ids.h"
#include "msnp8.h"
#include "md5.h"
#include "passport_twn.h"
#include "msnftp.h"
#include "mns_session.h"
#include "bl_object.h"
#include "emoticons.h"
#include "message_text.h"
#include "passport_http.h"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

using namespace msn::msnp8;

static void test_fourcc_parity() {
    CHECK(cmd::kQRY == 0x20595251u);
    CHECK(cmd::kCHL == 0x204C4843u);
    CHECK(cmd::kOUT == 0x2054554Fu);
    CHECK(cmd::kPAG == 0x20474150u);
    CHECK(cmd::kVER == 0x20524556u);
}

static void test_command_reader() {
    MsnpCommand c{};
    size_t used = 0;
    // More to come
    CHECK(read_command("", c, used) == ReadResult::Incomplete && used == 0);
    CHECK(read_command("VER 1 MSN", c, used) == ReadResult::Incomplete);
    CHECK(read_command("MSG a@b.c A 10\r\n12345", c, used) == ReadResult::Incomplete && used == 0);
    // Whole commands, one at a time
    const std::string two = "MSG a@b.c A 5\r\n12\r\n3QNG\r\n";
    CHECK(read_command(two, c, used) == ReadResult::Command && c.payload == "12\r\n3" && used == two.size() - 5);
    CHECK(read_command(two.substr(used), c, used) == ReadResult::Command && c.verb == "QNG" && c.params.empty() && c.payload.empty());
    CHECK(read_command("\r\nQNG\r\n", c, used) == ReadResult::Command && used == 7);
    CHECK(read_command("ADL 5 OK\r\n", c, used) == ReadResult::Command && c.payload.empty());
    CHECK(read_command("GCF 0 4\r\n<a/>", c, used) == ReadResult::Command && c.payload == "<a/>");
    CHECK(read_command("911 4\r\n", c, used) == ReadResult::Command && c.verb == "911" && c.params[0] == "4");
    // Never valid, so waiting for more would be waiting forever
    CHECK(read_command("HELLO\r\n", c, used) == ReadResult::Invalid);
    CHECK(read_command("MSG a b 99999999999999999999\r\n", c, used) == ReadResult::Invalid);
    CHECK(read_command("MSG a b 2000000\r\n", c, used) == ReadResult::Invalid);
    CHECK(read_command(std::string(kMaxLine + 2, 'A'), c, used) == ReadResult::Invalid);
    CHECK(parse_command("MSG a b 18446744073709551615\r\nabc", c) == 0);

    Endpoint e{};
    CHECK(parse_endpoint("example.com", e) && e.host == "example.com" && e.port == 1863);
    CHECK(parse_endpoint("example.com:80", e) && e.port == 80);
    CHECK(parse_endpoint("[::1]:99", e) && e.host == "::1" && e.port == 99);
    CHECK(parse_endpoint("::1", e) && e.host == "::1" && e.port == 1863);
    for (const char *bad : {"", ":80", "host:", "host:0", "host:65536", "host:-1", "host: 80", "host:80x", "[::1", "[]:80"})
        CHECK(!parse_endpoint(bad, e));

    // The retail formats at 0x0045A56C and 0x0045B73C
    CHECK(format_cvr(2, "0x0409", "winnt", "5.1", "i386", "a@b.c") == "CVR 2 0x0409 winnt 5.1 i386 MSNMSGR 5.0.0540 MSMSGS a@b.c\r\n");
    CHECK(format_chg(6, "NLN") == "CHG 6 NLN 0\r\n");
}

static void test_messages() {
    // What the retail client writes, and what it means
    auto style = read_style("FN=MS%20Shell%20Dlg; EF=BU; CO=ff8000; CS=cc; PF=22");
    CHECK(style.font == "MS Shell Dlg" && style.bold && style.underline && !style.italic && !style.strikeout);
    CHECK(style.color == 0xFF8000 && style.charset == 0xCC && style.pitch == 0x22);
    CHECK(write_style(style) == "FN=MS%20Shell%20Dlg; EF=BU; CO=ff8000; CS=cc; PF=22");
    CHECK(read_style("").font == "Microsoft Sans Serif" && read_style("CO=fffffffff").color <= 0xFFFFFF);

    MimeMessage mime;
    CHECK(parse_mime_payload(build_text_message("a\nb\rc\r\nd", style), mime));
    CHECK(mime.body == "a\r\nb\r\nc\r\nd" && content_type(mime) == "text/plain");
    CHECK(find_header(mime, "x-mms-im-format") && !find_header(mime, "TypingUser"));
    CHECK(parse_mime_payload(build_typing_message("a@b.c"), mime) && *find_header(mime, "TypingUser") == "a@b.c");

    // The longest message the client lets anybody type fits, whatever the letters and the font.
    MessageStyle widest;
    widest.font.clear();
    for (int i = 0; i < 31; ++i) widest.font += "\xE3\x81\x82";
    widest.bold = widest.italic = widest.underline = widest.strikeout = true;
    std::string longest;
    for (size_t i = 0; i < kMaxTyped; ++i) longest += "\xE3\x81\x82";
    CHECK(build_text_message(longest, widest).size() <= kMaxMessage);

    CHECK(clean_utf8("caf\xC3\xA9 \xF0\x9F\x99\x82") == "caf\xC3\xA9 \xF0\x9F\x99\x82");
    const std::string mark = "\xEF\xBF\xBD";
    CHECK(clean_utf8("a\xFF" "b\xC3") == "a" + mark + "b" + mark);
    CHECK(clean_utf8("\xED\xA0\x80") == mark + mark + mark && clean_utf8("\xC0\x80") == mark + mark);
}

static void test_list_changes() {
    msn::core::CBLObject bl;
    MsnpCommand c{};
    auto apply = [&](const std::string &line) { return parse_command(line + "\r\n", c) > 0 && bl.apply_command(c); };
    CHECK(apply("LSG 0 Other%20Contacts 0") && apply("LSG 3 Work 0") && apply("LST Ann@example.com Ann 11 3"));
    // Addresses are the same in any case.
    CHECK(apply("NLN BSY ann@EXAMPLE.com Ann%20B 0") && bl.buddy_count() == 1 && bl.find_buddy("ANN@example.com")->status == "BSY");
    CHECK(bl.find_buddy("ann@example.com")->friendlyName == "Ann B");
    // A copy in a second group, then only the first one removed
    CHECK(apply("ADD 9 FL 7 ann@example.com Ann%20B 0") && bl.find_buddy("ann@example.com")->groupIds == std::vector<int>({3, 0}));
    CHECK(apply("REM 10 FL 8 ann@example.com 3") && bl.find_buddy("ann@example.com")->groupIds == std::vector<int>({0}));
    CHECK(bl.listVersion == 8 && (bl.find_buddy("ann@example.com")->lists & msn::core::LIST_FL));
    // Block, then remove entirely. The entry stays while any list holds it.
    CHECK(apply("REM 11 AL 9 ann@example.com") && apply("ADD 12 BL 10 ann@example.com ann@example.com"));
    CHECK(bl.find_buddy("ann@example.com")->friendlyName == "Ann B"); // The placeholder name does not replace hers
    CHECK(apply("REM 13 FL 11 ann@example.com") && bl.find_buddy("ann@example.com")->lists == (msn::core::LIST_BL | msn::core::LIST_RL));
    CHECK(apply("REM 14 BL 12 ann@example.com") && apply("REM 0 RL 13 ann@example.com") && !bl.find_buddy("ann@example.com"));
    CHECK(apply("ADG 15 14 New%20one 4 0") && bl.groups().at(4).name == "New one");
    CHECK(apply("REG 16 15 4 Better 0") && bl.groups().at(4).name == "Better");
    CHECK(apply("ADD 17 FL 16 cat@example.com Cat 4") && apply("RMG 18 17 4") && !bl.groups().count(4));
    CHECK(bl.find_buddy("cat@example.com")->groupIds == std::vector<int>({0}));
    CHECK(apply("REA 19 18 cat@example.com Kitty") && bl.find_buddy("cat@example.com")->friendlyName == "Kitty");
    for (const char *line : {"ADD 1 XX 2 a@b.c A", "ADD 1 FL", "REM 1", "LST a@b.c", "NLN NLN", "ILN 1 NLN a@b.c", "REG 1", "QNG"}) CHECK(!apply(line));
}

static void test_md5_and_chl_solver() {
    using namespace msn::crypto;
    // RFC 1321 standard test vectors
    CHECK(md5_hex("") == "d41d8cd98f00b204e9800998ecf8427e");
    CHECK(md5_hex("abc") == "900150983cd24fb0d6963f7d28e17f72");
    CHECK(md5_hex("message digest") == "f96b697d7cb7938d525a2f31aaf161d0");

    // Binary-verified MSN 5.0.0540 CHL secret (0x00465080 ^ 0xB7, 0x004079A8 ^ 0xB7)
    CHECK(std::string(kMsnp8ProductId)  == "PROD0038W!61ZTF9");
    CHECK(std::string(kMsnp8ProductKey) == "VT6PX?UQTM4WM%YR");
    std::string digest = solve_msnp8_chl("29409134351025259292");
    CHECK(digest.size() == 32);
    CHECK(digest == md5_hex("29409134351025259292VT6PX?UQTM4WM%YR"));
}

static void test_passport_tweener() {
    using namespace msn::passport;
    auto dalogin = parse_nexus_dalogin("DARealm=Passport.Net,DALogin=loginnet.passport.com/login2.srf,DAReg=https://register.passport.net");
    CHECK(dalogin.has_value() && *dalogin == "https://loginnet.passport.com/login2.srf");

    std::string auth = build_passport14_auth_header("vespera@hotmail.com", "p@ss word!", "lc=1033,id=507");
    CHECK(auth == "Passport1.4 OrgVerb=GET,OrgURL=http%3A%2F%2Fmessenger%2Emsn%2Ecom,"
                   "sign-in=vespera%40hotmail.com,pwd=p%40ss%20word%21,lc=1033,id=507");

    auto ok = parse_authentication_info("Passport1.4 da-status=success,from-PP='t=4AAABBBCCC&p=2XYZ'");
    CHECK(ok.success && ok.ticket == "t=4AAABBBCCC&p=2XYZ");
    CHECK(url_decode("Darkahn%20%28Andrei%29") == "Darkahn (Andrei)");

    WebAddress a;
    CHECK(parse_web_address("https://nexus.passport.com/rdr/pprdr.asp", a) && a.secure && a.host == "nexus.passport.com" &&
          a.port == 443 && a.path == "/rdr/pprdr.asp");
    CHECK(parse_web_address("HTTP://127.0.0.1:8081?a=b#c", a) && !a.secure && a.port == 8081 && a.path == "/?a=b");
    CHECK(parse_web_address("https://[::1]:444/x", a) && a.host == "::1" && a.port == 444);
    for (const char *bad : {"", "nexus.passport.com", "ftp://a/b", "https://", "https:///x", "https://good.example@evil.example/", "https://a b/", "https://a:0/"})
        CHECK(!parse_web_address(bad, a));
}

#ifndef _WIN32
static int bind_loopback(uint16_t &outPort);
static bool send_str(int fd, const std::string &s);

// A web server that gives each request the next of these answers and keeps what it was asked.
struct WebServer {
    explicit WebServer(std::vector<std::string> given) : answers(std::move(given)) {
        fd = bind_loopback(port);
        thread = std::thread([this] {
            for (const auto &answer : answers) {
                const int c = ::accept(fd, nullptr, nullptr);
                std::string request;
                char tmp[1024];
                ssize_t n;
                while (c >= 0 && request.find("\r\n\r\n") == std::string::npos && (n = ::recv(c, tmp, sizeof(tmp), 0)) > 0)
                    request.append(tmp, static_cast<size_t>(n));
                requests.push_back(request);
                send_str(c, answer + "\r\n\r\n");
                ::close(c);
            }
        });
    }
    void finish() { thread.join(); ::close(fd); }
    std::string url(const std::string &path) const { return "http://127.0.0.1:" + std::to_string(port) + path; }

    std::vector<std::string> answers, requests;
    uint16_t port = 0;
    int fd = -1;
    std::thread thread;
};

static void test_passport_requests() {
    using namespace msn::passport;
    TicketRequest request;
    request.email = "a+b@example.com";
    request.password = "p w&,";
    request.challenge = "lc=1033";
    request.timeoutMs = 3000;
    {
        WebServer login({"HTTP/1.1 302 Found\r\nLocation: /second", "HTTP/1.1 200 OK\r\nauthentication-info: Passport1.4 da-status=success,from-PP='t=1&p=2'"});
        WebServer nexus({"HTTP/1.1 200 OK\r\nPassportURLs: DALogin=" + login.url("/first")});
        request.nexusUrl = nexus.url("/nexus");
        const auto result = request_ticket(request);
        nexus.finish();
        login.finish();
        CHECK(result.success && result.ticket == "t=1&p=2");
        // The nexus never sees the password. Both login pages do.
        CHECK(nexus.requests[0].find("GET /nexus HTTP/1.1\r\n") == 0 && nexus.requests[0].find("pwd=") == std::string::npos);
        CHECK(login.requests[0].find("GET /first ") == 0 && login.requests[1].find("GET /second ") == 0);
        CHECK(login.requests[1].find("sign-in=a%2Bb%40example.com,pwd=p%20w%26%2C,lc=1033") != std::string::npos);
    }
    {
        WebServer login({"HTTP/1.1 401 Unauthorized\r\nWWW-Authenticate: Passport1.4 da-status=failed"});
        WebServer nexus({"HTTP/1.1 200 OK\r\nPassportURLs: DALogin=" + login.url("/login")});
        request.nexusUrl = nexus.url("/");
        const auto result = request_ticket(request);
        nexus.finish();
        login.finish();
        CHECK(!result.success && result.refused && !result.errorDetail.empty());
    }
    for (const char *answer : {"HTTP/1.1 200 OK", "HTTP/1.1 500 Oops", "nonsense", "HTTP/1.1 200 OK\r\nPassportURLs: DALogin=http://a@b/"}) {
        WebServer nexus({answer});
        request.nexusUrl = nexus.url("/");
        const auto result = request_ticket(request);
        nexus.finish();
        CHECK(!result.success && !result.refused && !result.errorDetail.empty());
    }
}
#endif

static void test_bl_object_and_msnftp() {
    msn::core::CBLObject bl;
    MsnpCommand c{};
    CHECK(parse_command("SYN 4 42 2 1\r\n", c) > 0 && bl.apply_command(c));
    CHECK(parse_command("GTC A\r\n", c) > 0 && bl.apply_command(c));
    CHECK(parse_command("BLP AL\r\n", c) > 0 && bl.apply_command(c));
    CHECK(parse_command("LSG 0 Friends%20List\r\n", c) > 0 && bl.apply_command(c));
    CHECK(parse_command("LST alice@hotmail.com Alice%20L 11 0\r\n", c) > 0 && bl.apply_command(c));
    CHECK(parse_command("LST bob@hotmail.com Bob 3 0\r\n", c) > 0 && bl.apply_command(c));
    CHECK(parse_command("ILN 5 NLN alice@hotmail.com Alice%20L 0\r\n", c) > 0 && bl.apply_command(c));
    CHECK(bl.listVersion == 42);
    CHECK(bl.groups().at(0).name == "Friends List");
    CHECK(bl.forward_list_online().size() == 1);
    CHECK(bl.forward_list_offline().size() == 1);
    CHECK(bl.find_buddy("alice@hotmail.com")->friendlyName == "Alice L");

    // MSNFTP invite MIME + 3-byte chunk codec
    using namespace msn::msnftp;
    FileTransferInvite inv{"INVITE", 987654, "comic.png", 4096, "", 6891, 0};
    std::string mime = build_invite_mime(inv);
    FileTransferInvite parsedInv{};
    CHECK(parse_invite_mime(mime, parsedInv));
    CHECK(parsedInv.command == "INVITE" && parsedInv.cookie == 987654);
    CHECK(parsedInv.filename == "comic.png" && parsedInv.fileSize == 4096);

    const uint8_t payload[] = {'M','S','N','5','!'};
    auto chunkWire = encode_ftp_chunk(payload, sizeof(payload));
    FtpChunk decoded{};
    size_t consumed = 0;
    CHECK(decode_ftp_chunk(chunkWire.data(), chunkWire.size(), decoded, &consumed));
    CHECK(consumed == chunkWire.size() && !decoded.cancelled && decoded.data.size() == 5);
    CHECK(decoded.data[0] == 'M' && decoded.data[4] == '!');
}

#ifndef _WIN32
static int bind_loopback(uint16_t &outPort) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    CHECK(fd >= 0);
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    CHECK(::bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);
    socklen_t len = sizeof(addr);
    CHECK(::getsockname(fd, reinterpret_cast<sockaddr *>(&addr), &len) == 0);
    outPort = ntohs(addr.sin_port);
    CHECK(::listen(fd, 2) == 0);
    return fd;
}

static bool send_str(int fd, const std::string &s) {
    size_t off = 0;
    while (off < s.size()) {
        ssize_t n = ::send(fd, s.data() + off, s.size() - off, MSG_NOSIGNAL);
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
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kVER);
        CHECK(send_str(c, "VER 1 MSNP8 CVR0\r\n"));
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kCVR);
        CHECK(send_str(c, "CVR 2 5.0.0540 5.0.0540 5.0.0540 http://escargot.chat http://escargot.chat\r\n"));
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kUSR);
        CHECK(send_str(c, "XFR 3 NS 127.0.0.1:" + std::to_string(nsPort) + " 0 127.0.0.1:" + std::to_string(dsPort) + "\r\n"));
        ::close(c);
    });

    // 2. Mock Notification Server (TWN auth, SYN/LSG/LST, CHG, CHL/QRY, XFR SB)
    std::thread nsThread([&]() {
        int c = ::accept(nsSrv, nullptr, nullptr);
        std::string buf; MsnpCommand cmd{};
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kVER);
        CHECK(send_str(c, "VER 1 MSNP8 CVR0\r\n"));
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kCVR);
        CHECK(send_str(c, "CVR 2 5.0.0540 5.0.0540 5.0.0540 http://escargot.chat http://escargot.chat\r\n"));
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kUSR);
        CHECK(send_str(c, "USR 3 TWN S lc=1033,id=507,tw=40\r\n"));
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kUSR && cmd.params[3] == "t=MOCKTICKET");
        CHECK(send_str(c, "USR 4 OK vespera@escargot.chat Vespera 1 0\r\n"));

        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kSYN);
        CHECK(send_str(c,
            "SYN 5 100 1 1\r\n"
            "GTC A\r\n"
            "BLP AL\r\n"
            "LSG 0 Engineering\r\n"
            "LST andrei@escargot.chat Darkahn 11 0\r\n"));

        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kCHG);
        CHECK(send_str(c, "CHG 6 NLN 0\r\n"));

        // Send ILN + CHL challenge and verify exact QRY MD5 answer!
        CHECK(send_str(c, "ILN 6 NLN andrei@escargot.chat Darkahn 0\r\n"));
        const std::string chl = "15570131571988941333";
        CHECK(send_str(c, "CHL 0 " + chl + "\r\n"));
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kQRY);
        qryMatched = (cmd.params[1] == msn::crypto::kMsnp8ProductId &&
                      cmd.payload == msn::crypto::solve_msnp8_chl(chl));
        CHECK(send_str(c, "QRY 7\r\n"));

        // Handle XFR SB
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kXFR);
        CHECK(send_str(c, "XFR 8 SB 127.0.0.1:" + std::to_string(sbPort) + " CKI 998877.6655\r\n"));

        // Expect OUT on sign_out
        recv_cmd(c, buf, cmd);
        ::close(c);
    });

    // 3. Mock Switchboard Server (USR, CAL -> JOI, MSG -> ACK + reply)
    std::thread sbThread([&]() {
        int c = ::accept(sbSrv, nullptr, nullptr);
        std::string buf; MsnpCommand cmd{};
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kUSR);
        CHECK(send_str(c, "USR 1 OK vespera@escargot.chat Vespera\r\n"));
        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kCAL);
        CHECK(send_str(c, "CAL 2 RINGING 555\r\n"));
        CHECK(send_str(c, "JOI andrei@escargot.chat Darkahn\r\n"));

        CHECK(recv_cmd(c, buf, cmd) && cmd.fourcc == cmd::kMSG);
        MimeMessage mime{};
        CHECK(parse_mime_payload(cmd.payload, mime));
        sbReceivedIm = mime.body;
        CHECK(send_str(c, "ACK 3\r\n"));

        std::string replyBody =
            "MIME-Version: 1.0\r\nContent-Type: text/plain; charset=UTF-8\r\n\r\nCopy that, Vespera!";
        CHECK(send_str(c, "MSG andrei@escargot.chat Darkahn " + std::to_string(replyBody.size()) + "\r\n" + replyBody));
        recv_cmd(c, buf, cmd); // BYE
        ::close(c);
    });

    // Drive real CMNSNet + CSWBNet client!
    msn::net::CMNSNet mns;
    std::string err;
    CHECK(mns.login({"127.0.0.1", dsPort}, "vespera@escargot.chat",
                     [](const std::string &chl) {
                         CHECK(chl.find("lc=1033") != std::string::npos);
                         return "t=MOCKTICKET";
                     }, err));
    CHECK(mns.friendly_name() == "Vespera");

    msn::core::CBLObject bl;
    CHECK(mns.sync_and_go_online(bl, "NLN"));
    CHECK(bl.listVersion == 100 && bl.buddy_count() == 1);

    // Process ILN, CHL (auto-sends QRY!), and QRY ack
    CHECK(mns.process_one_server_command(bl)); // ILN
    CHECK(bl.forward_list_online().size() == 1);
    CHECK(mns.process_one_server_command(bl)); // CHL -> QRY
    CHECK(mns.process_one_server_command(bl)); // QRY ack

    // Request Switchboard and exchange live IMs
    msn::net::SwitchboardInviteInfo sbInfo{};
    CHECK(mns.request_switchboard(sbInfo));

    msn::net::CSWBNet sb;
    CHECK(sb.connect_and_invite(sbInfo, "vespera@escargot.chat", "andrei@escargot.chat"));
    CHECK(sb.send_im("MSN Messenger 5.0 is alive!"));
    std::string from, reply;
    CHECK(sb.recv_im(from, reply));
    CHECK(from == "andrei@escargot.chat" && reply == "Copy that, Vespera!");

    sb.close();
    mns.sign_out();

    dsThread.join();
    nsThread.join();
    sbThread.join();
    ::close(dsSrv);
    ::close(nsSrv);
    ::close(sbSrv);

    CHECK(qryMatched);
    CHECK(sbReceivedIm == "MSN Messenger 5.0 is alive!");
}
#endif

static void test_emoticons() {
    CHECK(msn::core::CEmoticons::table_size() >= 50);
    auto toks = msn::core::CEmoticons::scan("Hey :-) check this out (Y) :'( (M)!");
    CHECK(toks.size() == 4);
    CHECK(toks[0].shortcut == ":-)" && toks[0].canonicalName == "smile");
    CHECK(toks[1].shortcut == "(Y)" && toks[1].canonicalName == "thumbs_up");
    CHECK(toks[2].shortcut == ":'(" && toks[2].canonicalName == "crying");
    CHECK(toks[3].shortcut == "(M)" && toks[3].canonicalName == "msn_butterfly");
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
                CHECK(r > 0);
                buf.append(tmp, static_cast<size_t>(r));
            }
        };

        CHECK(recvLine() == "VER MSNFTP");
        CHECK(send_str(c, format_ver()));
        CHECK(recvLine() == "USR andrei@escargot.chat 424242");
        CHECK(send_str(c, format_fil(originalFile.size())));
        CHECK(recvLine() == "TFR");

        // Stream chunks using exact 3-byte MSNFTP header framing
        size_t off = 0;
        while (off < originalFile.size()) {
            size_t n = std::min(kMaxChunkSize, originalFile.size() - off);
            auto frame = encode_ftp_chunk(originalFile.data() + off, n, false);
            CHECK(send_str(c, std::string(reinterpret_cast<const char *>(frame.data()), frame.size())));
            off += n;
        }
        recvBye = recvLine();
        ::close(c);
    });

    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    CHECK(fd >= 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(ftpPort);
    CHECK(::connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);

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
            CHECK(r > 0);
            rx.append(tmp, static_cast<size_t>(r));
        }
    };

    CHECK(send_str(fd, format_ver()));
    CHECK(readLine() == "VER MSNFTP");
    CHECK(send_str(fd, format_usr("andrei@escargot.chat", 424242)));
    CHECK(readLine() == "FIL 5000");
    CHECK(send_str(fd, format_tfr()));

    std::vector<uint8_t> received;
    received.reserve(5000);
    std::vector<uint8_t> binBuf(rx.begin(), rx.end());
    rx.clear();
    while (received.size() < 5000) {
        FtpChunk chunk{};
        size_t consumed = 0;
        if (decode_ftp_chunk(binBuf.data(), binBuf.size(), chunk, &consumed)) {
            CHECK(!chunk.cancelled);
            received.insert(received.end(), chunk.data.begin(), chunk.data.end());
            binBuf.erase(binBuf.begin(), binBuf.begin() + static_cast<ptrdiff_t>(consumed));
            continue;
        }
        uint8_t tmp[1024];
        ssize_t r = ::recv(fd, tmp, sizeof(tmp), 0);
        CHECK(r > 0);
        binBuf.insert(binBuf.end(), tmp, tmp + r);
    }

    CHECK(send_str(fd, format_bye(kByeSuccessCode)));
    ::close(fd);
    senderThread.join();
    ::close(srv);

    CHECK(received == originalFile);
    CHECK(recvBye == "BYE 16777989");
}
#endif

int main() {
    test_fourcc_parity();
    test_command_reader();
    test_messages();
    test_list_changes();
    test_md5_and_chl_solver();
    test_passport_tweener();
    test_bl_object_and_msnftp();
    test_emoticons();
#ifndef _WIN32
    test_passport_requests();
    test_end_to_end_msnp8_loopback();
    test_live_msnftp_loopback_transfer();
#endif
    std::cout << "All MSN Messenger 5.0 unit + live MSNP8/MSNFTP loopback TCP tests passed.\n";
    return 0;
}
