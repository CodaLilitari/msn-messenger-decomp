#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "check.h"
#include "msn_eras.h"
#include "msnp8.h"
#include "msnp_chl.h"
#include "msn_object.h"
#include "msnslp_p2p.h"
#include "msnp_modern.h"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

namespace {

void send_all(int fd, const std::string &s) {
    size_t off = 0;
    while (off < s.size()) {
        ssize_t n = ::send(fd, s.data() + off, s.size() - off, MSG_NOSIGNAL);
        CHECK(n > 0);
        off += static_cast<size_t>(n);
    }
}

bool recv_cmd(int fd, std::string &buf, msn::msnp8::MsnpCommand &out) {
    char tmp[2048];
    while (true) {
        size_t n = msn::msnp8::parse_command(buf, out);
        if (n > 0) {
            buf.erase(0, n);
            return true;
        }
        ssize_t r = ::recv(fd, tmp, sizeof(tmp), 0);
        if (r <= 0) return false;
        buf.append(tmp, static_cast<size_t>(r));
    }
}

int bind_loopback(uint16_t &portOut) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    CHECK(fd >= 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    CHECK(::bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);
    CHECK(::listen(fd, 2) == 0);
    socklen_t len = sizeof(addr);
    CHECK(::getsockname(fd, reinterpret_cast<sockaddr *>(&addr), &len) == 0);
    portOut = ntohs(addr.sin_port);
    return fd;
}

int connect_loopback(uint16_t port) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    CHECK(fd >= 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port);
    CHECK(::connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);
    return fd;
}

void test_era_profiles_and_chl() {
    using namespace msn::eras;
    using namespace msn::msnp;

    // 1. Classic MD5 (5.0 & 6.2)
    auto &p50 = get_era_profile(EraId::Msn50);
    auto &p62 = get_era_profile(EraId::Msn62);
    CHECK(std::string(p50.productId) == "PROD0038W!61ZTF9");
    CHECK(std::string(p62.productId) == "PROD0076ENE8*@AW");
    CHECK(solve_chl_for_era(p50, "29409134351025259292").size() == 32);
    CHECK(solve_chl_for_era(p62, "29409134351025259292").size() == 32);

    // 2. Binary-verified MSNP11–21 64-bit hash (matches 7.5.0324 msnmsgr.exe @ 0x007B221A)
    std::string vec = solve_chl_msnp11("22240294591312304409", "PROD0090YUAUV{2B", "YMM8C_H7KCQ2S_KL");
    CHECK(vec == "603de411e97b94fff9820a8ffae81736");

    auto &p75   = get_era_profile(EraId::Msn75);
    auto &p85   = get_era_profile(EraId::Wlm85);
    auto &p2009 = get_era_profile(EraId::Wlm2009);
    auto &p2012 = get_era_profile(EraId::Wlm2012);
    CHECK(std::string(p75.productId)   == "PROD0101{0RM?UBW");
    CHECK(std::string(p85.productId)   == "PROD0119GSJUC$18");
    CHECK(std::string(p2009.productId) == "PROD0119GSJUC$18");
    CHECK(std::string(p2012.productId) == "PROD0120PW!CCV9@");
    CHECK(p2012.retailXorMask == 0x00);

    for (const auto &era : kEraProfiles) {
        std::string qry = format_qry_for_era(7, era, "15737020471493342784");
        msn::msnp8::MsnpCommand parsed{};
        CHECK(msn::msnp8::parse_command(qry, parsed) == qry.size());
        CHECK(parsed.verb == "QRY");
        CHECK(parsed.params[1] == era.productId);
        CHECK(parsed.payload.size() == 32);
    }
    std::cout << "[PASS] All 6 eras CHL/QRY (MD5 + 7.5 0x007B221A 64-bit hash)\n";
}

void test_sha1_base64_and_msn_object() {
    using namespace msn::obj;

    // RFC 3174 standard SHA-1 test vector: SHA1("abc") = a9993e364706816aba3e25717850c26c9cd0d89d
    auto d = sha1_digest("abc");
    CHECK(d[0] == 0xA9 && d[1] == 0x99 && d[2] == 0x3E && d[19] == 0x9D);

    std::vector<uint8_t> avatar(256, 0x5A);
    avatar[0] = 0x89; avatar[1] = 'P'; avatar[2] = 'N'; avatar[3] = 'G';
    MsnObject obj = create_msn_object("vespera@escargot.chat", MsnObjectType::DisplayPicture,
                                      "TFR12.dat", avatar, "Vespera");
    std::string xml = serialize_msn_object(obj);
    MsnObject parsed{};
    CHECK(parse_msn_object(xml, parsed));
    CHECK(parsed.creator == "vespera@escargot.chat");
    CHECK(parsed.size == 256);
    CHECK(parsed.type == MsnObjectType::DisplayPicture);
    CHECK(verify_msn_object_sha1c(parsed));
    std::cout << "[PASS] SHA-1, Base64, and <msnobj> SHA1D/SHA1C verification\n";
}

void test_live_msnslp_p2p_over_tcp() {
    using namespace msn::p2p;
    using namespace msn::obj;

    // 4,200-byte synthetic Display Picture transferred in 4 Switchboard MSNP2P chunks over live TCP!
    std::vector<uint8_t> picture(4200);
    for (size_t i = 0; i < picture.size(); ++i) picture[i] = static_cast<uint8_t>((i * 37 + 13) & 0xFF);
    MsnObject picObj = create_msn_object("andrei@escargot.chat", MsnObjectType::DisplayPicture, "DP01.tmp", picture, "Darkahn");
    std::string ctxB64 = base64_encode(serialize_msn_object(picObj));

    uint16_t port = 0;
    int srv = bind_loopback(port);

    std::thread serverThread([&]() {
        int c = ::accept(srv, nullptr, nullptr);
        CHECK(c >= 0);
        std::string buf;
        msn::msnp8::MsnpCommand cmd{};

        // 1. Receive MSNSLP INVITE wrapped in MSNP2P Switchboard MSG
        CHECK(recv_cmd(c, buf, cmd) && cmd.verb == "MSG");
        std::string dest; std::vector<uint8_t> rawP2P;
        CHECK(unwrap_switchboard_p2p_mime(cmd.payload, dest, rawP2P));
        P2PPacket invPkt{};
        CHECK(decode_p2p_packet(rawP2P.data(), rawP2P.size(), invPkt));
        SlpMessage slp{};
        CHECK(parse_slp_message(std::string(invPkt.payload.begin(), invPkt.payload.end()), slp));
        CHECK(slp.startLine.find("INVITE MSNMSGR:") == 0);
        CHECK(slp.body.find(kEufDisplayPicture) != std::string::npos);

        // 2. Send P2P ACK + MSNSLP 200 OK
        auto ackRaw = encode_p2p_packet(make_p2p_ack(invPkt.header, 500));
        std::string ackMime = wrap_switchboard_p2p_mime("vespera@escargot.chat", ackRaw);
        send_all(c, "MSG andrei@escargot.chat Darkahn " + std::to_string(ackMime.size()) + "\r\n" + ackMime);

        std::string okSlp = build_slp_200_ok("vespera@escargot.chat", "andrei@escargot.chat", slp.branch, slp.callId, 9001);
        P2PPacket okPkt{};
        okPkt.header.sessionId = 0;
        okPkt.header.identifier = 501;
        okPkt.header.totalSize = okSlp.size();
        okPkt.payload.assign(okSlp.begin(), okSlp.end());
        auto okRaw = encode_p2p_packet(okPkt);
        std::string okMime = wrap_switchboard_p2p_mime("vespera@escargot.chat", okRaw);
        send_all(c, "MSG andrei@escargot.chat Darkahn " + std::to_string(okMime.size()) + "\r\n" + okMime);

        // 3. Stream all 4 MSNP2P chunks of the 4,200-byte Display Picture
        auto chunks = chunk_p2p_data(9001, 502, kFlagData, 1, picture, 1202);
        CHECK(chunks.size() == 4);
        for (const auto &ch : chunks) {
            auto raw = encode_p2p_packet(ch);
            std::string mime = wrap_switchboard_p2p_mime("vespera@escargot.chat", raw);
            send_all(c, "MSG andrei@escargot.chat Darkahn " + std::to_string(mime.size()) + "\r\n" + mime);
        }

        // 4. Expect MSNSLP BYE
        CHECK(recv_cmd(c, buf, cmd) && cmd.verb == "MSG");
        CHECK(unwrap_switchboard_p2p_mime(cmd.payload, dest, rawP2P));
        P2PPacket byePkt{};
        CHECK(decode_p2p_packet(rawP2P.data(), rawP2P.size(), byePkt));
        CHECK(parse_slp_message(std::string(byePkt.payload.begin(), byePkt.payload.end()), slp));
        CHECK(slp.startLine.find("BYE MSNMSGR:") == 0);
        ::close(c);
    });

    int cli = connect_loopback(port);
    std::string buf;
    msn::msnp8::MsnpCommand cmd{};

    // Send MSNSLP INVITE
    std::string inv = build_slp_invite_msnobj("andrei@escargot.chat", "vespera@escargot.chat",
                                              "{BR-620205}", "{CALL-9001}", 9001, 1, kEufDisplayPicture, ctxB64);
    P2PPacket invPkt{};
    invPkt.header.sessionId = 0;
    invPkt.header.identifier = 100;
    invPkt.header.totalSize = inv.size();
    invPkt.payload.assign(inv.begin(), inv.end());
    auto invRaw = encode_p2p_packet(invPkt);
    std::string invMime = wrap_switchboard_p2p_mime("andrei@escargot.chat", invRaw);
    send_all(cli, "MSG 1 D " + std::to_string(invMime.size()) + "\r\n" + invMime);

    // Receive ACK + 200 OK + 4 chunks
    bool gotAck = false, gotOk = false;
    P2PReassembler reasm;
    for (int i = 0; i < 6; ++i) {
        CHECK(recv_cmd(cli, buf, cmd) && cmd.verb == "MSG");
        std::string dest; std::vector<uint8_t> raw;
        CHECK(unwrap_switchboard_p2p_mime(cmd.payload, dest, raw));
        P2PPacket pkt{};
        CHECK(decode_p2p_packet(raw.data(), raw.size(), pkt));
        if (pkt.header.flags & kFlagAck) {
            gotAck = true;
        } else if (pkt.header.sessionId == 0) {
            SlpMessage slp{};
            CHECK(parse_slp_message(std::string(pkt.payload.begin(), pkt.payload.end()), slp));
            CHECK(slp.startLine == "MSNSLP/1.0 200 OK");
            gotOk = true;
        } else {
            reasm.feed(pkt);
        }
    }
    CHECK(gotAck && gotOk && reasm.complete());
    CHECK(reasm.data() == picture);

    // Verify SHA1D of transferred Display Picture matches <msnobj>
    auto rxHash = base64_encode(sha1_digest(reasm.data().data(), reasm.data().size()).data(), 20);
    CHECK(rxHash == picObj.sha1d);

    // Send BYE
    std::string bye = build_slp_bye("andrei@escargot.chat", "vespera@escargot.chat", "{BR-620205}", "{CALL-9001}");
    P2PPacket byePkt{};
    byePkt.header.identifier = 101;
    byePkt.header.totalSize = bye.size();
    byePkt.payload.assign(bye.begin(), bye.end());
    auto byeRaw = encode_p2p_packet(byePkt);
    std::string byeMime = wrap_switchboard_p2p_mime("andrei@escargot.chat", byeRaw);
    send_all(cli, "MSG 2 D " + std::to_string(byeMime.size()) + "\r\n" + byeMime);

    ::close(cli);
    serverThread.join();
    ::close(srv);
    std::cout << "[PASS] Live TCP MSNSLP/1.0 + 4-chunk 4,200B MSNP2P Display Picture transfer\n";
}

void test_modern_msnp12_15_18_codecs_and_tcp() {
    using namespace msn::modern;
    using namespace msn::eras;

    // 1. MSNP12 UUX/UBX Personal Message + Now Playing + Nudge
    PersonalStatusData psd{};
    psd.psm = "Decompiling MSN 5.0 through WLM 2012!";
    psd.currentMedia = format_current_media_music("Daft Punk", "Digital Love", "Discovery", true);
    psd.machineGuid = "{7E5A9B10-1400-2009-8117-000000000001}";
    std::string uuxWire = format_uux_command(12, psd);
    msn::msnp8::MsnpCommand parsed{};
    CHECK(msn::msnp8::parse_command(uuxWire, parsed) == uuxWire.size());
    CHECK(parsed.verb == "UUX");
    PersonalStatusData rt{};
    CHECK(parse_ubx_payload(parsed.payload, rt));
    CHECK(rt.psm == psd.psm);
    CHECK(rt.currentMedia.find("Digital Love") != std::string::npos);
    CHECK(rt.machineGuid == psd.machineGuid);

    std::string nudge = build_nudge_mime();
    CHECK(is_nudge_mime(nudge));

    // 2. MSNP15 SOAP RPS + ABFindAll + OIM
    std::string rpsReq = build_soap_rps_request("vespera@escargot.chat", "secret", "MBI_KEY_OLD");
    CHECK(rpsReq.find("RequestMultipleSecurityTokens") != std::string::npos);
    std::string mockRpsResp =
        "<Envelope><Body><wst:RequestSecurityTokenResponse>"
        "<wsa:Address>messengerclear.live.com</wsa:Address>"
        "<wsse:BinarySecurityToken>t=MOCK_RPS_TICKET&amp;p=1</wsse:BinarySecurityToken>"
        "<wst:BinarySecret>YWJjZGVmZ2hpamtsbW5vcHFyc3R1dnd4</wst:BinarySecret>"
        "</wst:RequestSecurityTokenResponse></Body></Envelope>";
    std::vector<RpsSecurityToken> toks;
    CHECK(parse_soap_rps_response(mockRpsResp, toks) && toks.size() == 1);
    CHECK(toks[0].binaryToken == "t=MOCK_RPS_TICKET&p=1");

    std::string abReq = build_ab_findall_soap(toks[0].binaryToken);
    CHECK(abReq.find("ABFindAll") != std::string::npos);
    std::string mockAbResp =
        "<ABFindAllResponse><Contact><contactId>{C1}</contactId>"
        "<passportName>andrei@escargot.chat</passportName><displayName>Darkahn</displayName>"
        "<isMessengerUser>true</isMessengerUser></Contact></ABFindAllResponse>";
    std::vector<SoapContact> contacts;
    CHECK(parse_ab_findall_response(mockAbResp, contacts) && contacts.size() == 1);
    CHECK(contacts[0].displayName == "Darkahn");

    std::string oimReq = build_oim_store_soap(toks[0].binaryToken, "vespera@escargot.chat", "andrei@escargot.chat", "Ping when online!");
    CHECK(oimReq.find("MessageType") != std::string::npos);
    std::string mockOim = "<MD><M><I>oim-42</I><E>andrei@escargot.chat</E><N>Darkahn</N><RT>2026-12-17T10:00:00Z</RT><T>Caught your offline note!</T></M></MD>";
    std::vector<OfflineMessage> oims;
    CHECK(parse_oim_maildata_xml(mockOim, oims) && oims.size() == 1);
    CHECK(oims[0].text == "Caught your offline note!");

    // 3. MSNP18 MPOP endpoint parsing & live TCP MSNP18 handshake
    std::string mpop = format_mpop_address("vespera@escargot.chat", psd.machineGuid);
    std::string acc, guid;
    CHECK(parse_mpop_address(mpop, acc, guid));
    CHECK(acc == "vespera@escargot.chat" && guid == psd.machineGuid);

    uint16_t port = 0;
    int srv = bind_loopback(port);
    auto &wlm09 = get_era_profile(EraId::Wlm2009);
    std::thread ns([&]() {
        int c = ::accept(srv, nullptr, nullptr);
        std::string b; msn::msnp8::MsnpCommand cmd{};
        CHECK(recv_cmd(c, b, cmd) && cmd.verb == "VER");
        send_all(c, "VER 1 MSNP18 CVR0\r\n");
        CHECK(recv_cmd(c, b, cmd) && cmd.verb == "USR");
        send_all(c, "USR 2 SSO S MBI_KEY_OLD NONCE_2009\r\n");
        CHECK(recv_cmd(c, b, cmd) && cmd.verb == "USR");
        send_all(c, "USR 3 OK vespera@escargot.chat 1 0\r\n");
        send_all(c, "CHL 0 98765432101234567890\r\n");
        CHECK(recv_cmd(c, b, cmd) && cmd.verb == "QRY");
        CHECK(cmd.params[1] == "PROD0119GSJUC$18");
        CHECK(cmd.payload == msn::msnp::solve_chl_for_era(wlm09, "98765432101234567890"));
        send_all(c, "QRY 4\r\n");
        CHECK(recv_cmd(c, b, cmd) && cmd.verb == "UUX");
        CHECK(cmd.payload.find("PrivateEndpointData") != std::string::npos);
        send_all(c, "UUX 5 0\r\n");
        ::close(c);
    });

    int cli = connect_loopback(port);
    std::string b; msn::msnp8::MsnpCommand cmd{};
    send_all(cli, std::string("VER 1 ") + wlm09.verDialects + "\r\n");
    CHECK(recv_cmd(cli, b, cmd) && cmd.verb == "VER");
    send_all(cli, format_usr_sso_init(2, "vespera@escargot.chat"));
    CHECK(recv_cmd(cli, b, cmd) && cmd.verb == "USR");
    send_all(cli, format_usr_sso_ticket(3, toks[0].binaryToken, "PROOF_B64"));
    CHECK(recv_cmd(cli, b, cmd) && cmd.verb == "USR");
    CHECK(recv_cmd(cli, b, cmd) && cmd.verb == "CHL");
    send_all(cli, msn::msnp::format_qry_for_era(4, wlm09, cmd.params[1]));
    CHECK(recv_cmd(cli, b, cmd) && cmd.verb == "QRY");
    send_all(cli, format_uux_endpoint_data(5, "Vespera-Workstation", wlm09.clientCapabilities));
    CHECK(recv_cmd(cli, b, cmd) && cmd.verb == "UUX");
    ::close(cli);
    ns.join();
    ::close(srv);

    std::cout << "[PASS] MSNP12 UUX/Nudge, MSNP15 SOAP RPS/ABService/OIM, and live MSNP18 MPOP TCP session\n";
}

} // namespace

// Data from another person's client can say anything.
static void test_hostile_input() {
    using namespace msn::p2p;
    P2PPacket good{};
    good.header.totalSize = 8;
    good.payload = {1, 2, 3, 4};
    good.footerAppId = 1;
    auto wire = encode_p2p_packet(good);
    P2PPacket out{};
    CHECK(decode_p2p_packet(wire.data(), wire.size(), out) && out.payload == good.payload);
    CHECK(!decode_p2p_packet(wire.data(), 51, out) && !decode_p2p_packet(nullptr, 0, out));
    // Lengths that wrap around when the header size is added to them
    for (uint32_t length : {5u, 0x7FFFFFFFu, 0xFFFFFFCCu, 0xFFFFFFFFu}) {
        for (int i = 0; i < 4; ++i) wire[24 + static_cast<size_t>(i)] = static_cast<uint8_t>(length >> (8 * i));
        CHECK(!decode_p2p_packet(wire.data(), wire.size(), out));
    }

    auto part = [](uint64_t offset, uint64_t total, std::vector<uint8_t> bytes) {
        P2PPacket p{};
        p.header.offset = offset;
        p.header.totalSize = total;
        p.payload = std::move(bytes);
        return p;
    };
    P2PReassembler pieces;
    pieces.feed(part(4, 8, {5, 6, 7, 8}));
    pieces.feed(part(4, 8, {5, 6, 7, 8})); // The same part twice does not complete the whole
    CHECK(!pieces.complete());
    pieces.feed(part(~uint64_t{0} - 1, 8, {9, 9, 9, 9})); // Would land in front of the buffer
    pieces.feed(part(6, 8, {9, 9, 9}));                   // Would run past its end
    pieces.feed(part(0, 4, {9, 9, 9, 9}));                // Another total size is another transfer
    CHECK(!pieces.complete());
    pieces.feed(part(0, 8, {1, 2, 3, 4}));
    CHECK(pieces.complete() && pieces.data() == std::vector<uint8_t>({1, 2, 3, 4, 5, 6, 7, 8}));
    P2PReassembler huge;
    huge.feed(part(0, ~uint64_t{0}, {1}));
    huge.feed(part(0, P2PReassembler::kMostBytes + 1, {1}));
    CHECK(!huge.complete() && huge.data().empty());

    SlpMessage slp{};
    CHECK(parse_slp_message("INVITE MSNMSGR:a MSNSLP/1.0\r\nCSeq: many\r\nTo: b\r\n\r\n", slp) && slp.cseq == 0 && slp.to == "b");
    CHECK(parse_slp_message("BYE MSNMSGR:a MSNSLP/1.0\r\nCSeq: 99999999999999999999\r\n\r\n", slp));

    msn::obj::MsnObject object{};
    auto xml = [](const std::string &size, const std::string &type) {
        return "<msnobj Creator=\"a@b.c\" Size=\"" + size + "\" Type=\"" + type + "\" Location=\"0\" SHA1D=\"x\"/>";
    };
    CHECK(msn::obj::parse_msn_object(xml("12", "3"), object) && object.size == 12);
    for (const char *bad : {"big", "-1", "99999999999999999999", " 1"}) {
        CHECK(!msn::obj::parse_msn_object(xml(bad, "3"), object));
        CHECK(!msn::obj::parse_msn_object(xml("1", bad), object));
    }
    // Text inside a value is not another attribute
    CHECK(msn::obj::parse_msn_object("<msnobj Creator=\"a@b.c\" Size=\"1\" Type=\"3\" Location=\" SHA1D=\" SHA1D=\"x\"/>", object));
    CHECK(object.location == " SHA1D=" && object.sha1d == "x");
    // The friendly name is UTF-16. "é😀" takes one and two units.
    const auto named = msn::obj::create_msn_object("a@b.c", msn::obj::MsnObjectType::DisplayPicture, "0", {1}, "\xC3\xA9\xF0\x9F\x98\x80");
    std::vector<uint8_t> units;
    CHECK(msn::obj::base64_decode(named.friendly, units));
    CHECK(units == std::vector<uint8_t>({0xE9, 0x00, 0x3D, 0xD8, 0x00, 0xDE, 0x00, 0x00}));

    // A tag is its whole name. <MD> is not <M>, and <Name> is not <N>.
    std::vector<msn::modern::OfflineMessage> mail;
    CHECK(msn::modern::parse_oim_maildata_xml("<MD><E>none</E><M a=\"1\"><Name>x</Name><N>Ann &amp; &apos;Co&apos; &#x263A;&#33;</N><E>a@b.c</E></M><M/>"
                                              "<M><E>d@e.f</E></M></MD>", mail));
    CHECK(mail.size() == 2 && mail[0].friendlyName == "Ann & 'Co' \xE2\x98\xBA!" && mail[0].fromEmail == "a@b.c" && mail[1].fromEmail == "d@e.f");
}

int main() {
    test_hostile_input();
    test_era_profiles_and_chl();
    test_sha1_base64_and_msn_object();
    test_live_msnslp_p2p_over_tcp();
    test_modern_msnp12_15_18_codecs_and_tcp();
    std::cout << "ALL MULTI-ERA MSNP10-MSNP21 TESTS PASSED!\n";
    return 0;
}
