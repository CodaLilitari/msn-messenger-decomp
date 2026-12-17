#include <cassert>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "msn_eras.h"
#include "msnp8.h"
#include "msnp_chl.h"
#include "msn_object.h"
#include "msnslp_p2p.h"
#include "msnp_modern.h"

namespace {

void send_all(int fd, const std::string &s) {
    size_t off = 0;
    while (off < s.size()) {
        ssize_t n = ::send(fd, s.data() + off, s.size() - off, 0);
        assert(n > 0);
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
    assert(fd >= 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    assert(::bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);
    assert(::listen(fd, 2) == 0);
    socklen_t len = sizeof(addr);
    assert(::getsockname(fd, reinterpret_cast<sockaddr *>(&addr), &len) == 0);
    portOut = ntohs(addr.sin_port);
    return fd;
}

int connect_loopback(uint16_t port) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port);
    assert(::connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0);
    return fd;
}

void test_era_profiles_and_chl() {
    using namespace msn::eras;
    using namespace msn::msnp;

    // 1. Classic MD5 (5.0 & 6.2)
    auto &p50 = get_era_profile(EraId::Msn50);
    auto &p62 = get_era_profile(EraId::Msn62);
    assert(std::string(p50.productId) == "PROD0038W!61ZTF9");
    assert(std::string(p62.productId) == "PROD0076ENE8*@AW");
    assert(solve_chl_for_era(p50, "29409134351025259292").size() == 32);
    assert(solve_chl_for_era(p62, "29409134351025259292").size() == 32);

    // 2. Binary-verified MSNP11–21 64-bit hash (matches 7.5.0324 msnmsgr.exe @ 0x007B221A)
    std::string vec = solve_chl_msnp11("22240294591312304409", "PROD0090YUAUV{2B", "YMM8C_H7KCQ2S_KL");
    assert(vec == "603de411e97b94fff9820a8ffae81736");

    auto &p75   = get_era_profile(EraId::Msn75);
    auto &p85   = get_era_profile(EraId::Wlm85);
    auto &p2009 = get_era_profile(EraId::Wlm2009);
    auto &p2012 = get_era_profile(EraId::Wlm2012);
    assert(std::string(p75.productId)   == "PROD0101{0RM?UBW");
    assert(std::string(p85.productId)   == "PROD0119GSJUC$18");
    assert(std::string(p2009.productId) == "PROD0119GSJUC$18");
    assert(std::string(p2012.productId) == "PROD0120PW!CCV9@");
    assert(p2012.retailXorMask == 0x00);

    for (const auto &era : kEraProfiles) {
        std::string qry = format_qry_for_era(7, era, "15737020471493342784");
        msn::msnp8::MsnpCommand parsed{};
        assert(msn::msnp8::parse_command(qry, parsed) == qry.size());
        assert(parsed.verb == "QRY");
        assert(parsed.params[1] == era.productId);
        assert(parsed.payload.size() == 32);
    }
    std::cout << "[PASS] All 6 eras CHL/QRY (MD5 + 7.5 0x007B221A 64-bit hash)\n";
}

void test_sha1_base64_and_msn_object() {
    using namespace msn::obj;

    // RFC 3174 standard SHA-1 test vector: SHA1("abc") = a9993e364706816aba3e25717850c26c9cd0d89d
    auto d = sha1_digest("abc");
    assert(d[0] == 0xA9 && d[1] == 0x99 && d[2] == 0x3E && d[19] == 0x9D);

    std::vector<uint8_t> avatar(256, 0x5A);
    avatar[0] = 0x89; avatar[1] = 'P'; avatar[2] = 'N'; avatar[3] = 'G';
    MsnObject obj = create_msn_object("vespera@escargot.chat", MsnObjectType::DisplayPicture,
                                      "TFR12.dat", avatar, "Vespera");
    std::string xml = serialize_msn_object(obj);
    MsnObject parsed{};
    assert(parse_msn_object(xml, parsed));
    assert(parsed.creator == "vespera@escargot.chat");
    assert(parsed.size == 256);
    assert(parsed.type == MsnObjectType::DisplayPicture);
    assert(verify_msn_object_sha1c(parsed));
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
        assert(c >= 0);
        std::string buf;
        msn::msnp8::MsnpCommand cmd{};

        // 1. Receive MSNSLP INVITE wrapped in MSNP2P Switchboard MSG
        assert(recv_cmd(c, buf, cmd) && cmd.verb == "MSG");
        std::string dest; std::vector<uint8_t> rawP2P;
        assert(unwrap_switchboard_p2p_mime(cmd.payload, dest, rawP2P));
        P2PPacket invPkt{};
        assert(decode_p2p_packet(rawP2P.data(), rawP2P.size(), invPkt));
        SlpMessage slp{};
        assert(parse_slp_message(std::string(invPkt.payload.begin(), invPkt.payload.end()), slp));
        assert(slp.startLine.find("INVITE MSNMSGR:") == 0);
        assert(slp.body.find(kEufDisplayPicture) != std::string::npos);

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
        assert(chunks.size() == 4);
        for (const auto &ch : chunks) {
            auto raw = encode_p2p_packet(ch);
            std::string mime = wrap_switchboard_p2p_mime("vespera@escargot.chat", raw);
            send_all(c, "MSG andrei@escargot.chat Darkahn " + std::to_string(mime.size()) + "\r\n" + mime);
        }

        // 4. Expect MSNSLP BYE
        assert(recv_cmd(c, buf, cmd) && cmd.verb == "MSG");
        assert(unwrap_switchboard_p2p_mime(cmd.payload, dest, rawP2P));
        P2PPacket byePkt{};
        assert(decode_p2p_packet(rawP2P.data(), rawP2P.size(), byePkt));
        assert(parse_slp_message(std::string(byePkt.payload.begin(), byePkt.payload.end()), slp));
        assert(slp.startLine.find("BYE MSNMSGR:") == 0);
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
        assert(recv_cmd(cli, buf, cmd) && cmd.verb == "MSG");
        std::string dest; std::vector<uint8_t> raw;
        assert(unwrap_switchboard_p2p_mime(cmd.payload, dest, raw));
        P2PPacket pkt{};
        assert(decode_p2p_packet(raw.data(), raw.size(), pkt));
        if (pkt.header.flags & kFlagAck) {
            gotAck = true;
        } else if (pkt.header.sessionId == 0) {
            SlpMessage slp{};
            assert(parse_slp_message(std::string(pkt.payload.begin(), pkt.payload.end()), slp));
            assert(slp.startLine == "MSNSLP/1.0 200 OK");
            gotOk = true;
        } else {
            reasm.feed(pkt);
        }
    }
    assert(gotAck && gotOk && reasm.complete());
    assert(reasm.data() == picture);

    // Verify SHA1D of transferred Display Picture matches <msnobj>
    auto rxHash = base64_encode(sha1_digest(reasm.data().data(), reasm.data().size()).data(), 20);
    assert(rxHash == picObj.sha1d);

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
    assert(msn::msnp8::parse_command(uuxWire, parsed) == uuxWire.size());
    assert(parsed.verb == "UUX");
    PersonalStatusData rt{};
    assert(parse_ubx_payload(parsed.payload, rt));
    assert(rt.psm == psd.psm);
    assert(rt.currentMedia.find("Digital Love") != std::string::npos);
    assert(rt.machineGuid == psd.machineGuid);

    std::string nudge = build_nudge_mime();
    assert(is_nudge_mime(nudge));

    // 2. MSNP15 SOAP RPS + ABFindAll + OIM
    std::string rpsReq = build_soap_rps_request("vespera@escargot.chat", "secret", "MBI_KEY_OLD");
    assert(rpsReq.find("RequestMultipleSecurityTokens") != std::string::npos);
    std::string mockRpsResp =
        "<Envelope><Body><wst:RequestSecurityTokenResponse>"
        "<wsa:Address>messengerclear.live.com</wsa:Address>"
        "<wsse:BinarySecurityToken>t=MOCK_RPS_TICKET&amp;p=1</wsse:BinarySecurityToken>"
        "<wst:BinarySecret>YWJjZGVmZ2hpamtsbW5vcHFyc3R1dnd4</wst:BinarySecret>"
        "</wst:RequestSecurityTokenResponse></Body></Envelope>";
    std::vector<RpsSecurityToken> toks;
    assert(parse_soap_rps_response(mockRpsResp, toks) && toks.size() == 1);
    assert(toks[0].binaryToken == "t=MOCK_RPS_TICKET&p=1");

    std::string abReq = build_ab_findall_soap(toks[0].binaryToken);
    assert(abReq.find("ABFindAll") != std::string::npos);
    std::string mockAbResp =
        "<ABFindAllResponse><Contact><contactId>{C1}</contactId>"
        "<passportName>andrei@escargot.chat</passportName><displayName>Darkahn</displayName>"
        "<isMessengerUser>true</isMessengerUser></Contact></ABFindAllResponse>";
    std::vector<SoapContact> contacts;
    assert(parse_ab_findall_response(mockAbResp, contacts) && contacts.size() == 1);
    assert(contacts[0].displayName == "Darkahn");

    std::string oimReq = build_oim_store_soap(toks[0].binaryToken, "vespera@escargot.chat", "andrei@escargot.chat", "Ping when online!");
    assert(oimReq.find("MessageType") != std::string::npos);
    std::string mockOim = "<MD><M><I>oim-42</I><E>andrei@escargot.chat</E><N>Darkahn</N><RT>2026-12-17T10:00:00Z</RT><T>Caught your offline note!</T></M></MD>";
    std::vector<OfflineMessage> oims;
    assert(parse_oim_maildata_xml(mockOim, oims) && oims.size() == 1);
    assert(oims[0].text == "Caught your offline note!");

    // 3. MSNP18 MPOP endpoint parsing & live TCP MSNP18 handshake
    std::string mpop = format_mpop_address("vespera@escargot.chat", psd.machineGuid);
    std::string acc, guid;
    assert(parse_mpop_address(mpop, acc, guid));
    assert(acc == "vespera@escargot.chat" && guid == psd.machineGuid);

    uint16_t port = 0;
    int srv = bind_loopback(port);
    auto &wlm09 = get_era_profile(EraId::Wlm2009);
    std::thread ns([&]() {
        int c = ::accept(srv, nullptr, nullptr);
        std::string b; msn::msnp8::MsnpCommand cmd{};
        assert(recv_cmd(c, b, cmd) && cmd.verb == "VER");
        send_all(c, "VER 1 MSNP18 CVR0\r\n");
        assert(recv_cmd(c, b, cmd) && cmd.verb == "USR");
        send_all(c, "USR 2 SSO S MBI_KEY_OLD NONCE_2009\r\n");
        assert(recv_cmd(c, b, cmd) && cmd.verb == "USR");
        send_all(c, "USR 3 OK vespera@escargot.chat 1 0\r\n");
        send_all(c, "CHL 0 98765432101234567890\r\n");
        assert(recv_cmd(c, b, cmd) && cmd.verb == "QRY");
        assert(cmd.params[1] == "PROD0119GSJUC$18");
        assert(cmd.payload == msn::msnp::solve_chl_for_era(wlm09, "98765432101234567890"));
        send_all(c, "QRY 4\r\n");
        assert(recv_cmd(c, b, cmd) && cmd.verb == "UUX");
        assert(cmd.payload.find("PrivateEndpointData") != std::string::npos);
        send_all(c, "UUX 5 0\r\n");
        ::close(c);
    });

    int cli = connect_loopback(port);
    std::string b; msn::msnp8::MsnpCommand cmd{};
    send_all(cli, std::string("VER 1 ") + wlm09.verDialects + "\r\n");
    assert(recv_cmd(cli, b, cmd) && cmd.verb == "VER");
    send_all(cli, format_usr_sso_init(2, "vespera@escargot.chat"));
    assert(recv_cmd(cli, b, cmd) && cmd.verb == "USR");
    send_all(cli, format_usr_sso_ticket(3, toks[0].binaryToken, "PROOF_B64"));
    assert(recv_cmd(cli, b, cmd) && cmd.verb == "USR");
    assert(recv_cmd(cli, b, cmd) && cmd.verb == "CHL");
    send_all(cli, msn::msnp::format_qry_for_era(4, wlm09, cmd.params[1]));
    assert(recv_cmd(cli, b, cmd) && cmd.verb == "QRY");
    send_all(cli, format_uux_endpoint_data(5, "Vespera-Workstation", wlm09.clientCapabilities));
    assert(recv_cmd(cli, b, cmd) && cmd.verb == "UUX");
    ::close(cli);
    ns.join();
    ::close(srv);

    std::cout << "[PASS] MSNP12 UUX/Nudge, MSNP15 SOAP RPS/ABService/OIM, and live MSNP18 MPOP TCP session\n";
}

} // namespace

int main() {
    test_era_profiles_and_chl();
    test_sha1_base64_and_msn_object();
    test_live_msnslp_p2p_over_tcp();
    test_modern_msnp12_15_18_codecs_and_tcp();
    std::cout << "ALL MULTI-ERA MSNP10-MSNP21 TESTS PASSED!\n";
    return 0;
}
