#include <cassert>
#include <iostream>

#include "msn_com.h"
#include "msnp8.h"

using namespace msn::msnp8;

static void test_fourcc_parity() {
    // Verified directly against msnmsgr.exe 5.0.0540 @ 0x004856AB (`push 0x20595251`)
    assert(cmd::kQRY == 0x20595251u);
    assert(cmd::kCHL == 0x204C4843u);
    assert(cmd::kOUT == 0x2054554Fu);
    assert(cmd::kPAG == 0x20474150u);
    assert(cmd::kVER == 0x20524556u);
}

static void test_endpoint_parsing() {
    Endpoint ep{};
    assert(parse_endpoint("m1.escargot.chat", ep));
    assert(ep.host == "m1.escargot.chat" && ep.port == 1863);

    assert(parse_endpoint("207.46.106.145:1863", ep));
    assert(ep.host == "207.46.106.145" && ep.port == 1863);

    assert(!parse_endpoint("", ep));
    assert(!parse_endpoint("host:99999", ep));
}

static void test_handshake_and_qry() {
    assert(format_ver(1) == "VER 1 MSNP8 CVR0\r\n");
    assert(format_cvr(2).find("MSNMSGR 5.0.0540 MSMSGS\r\n") != std::string::npos);
    assert(format_usr_twn_init(3, "user@hotmail.com") == "USR 3 TWN I user@hotmail.com\r\n");
    assert(format_chg(4, msn::com::mistatus_to_msnp8_code(msn::com::MISTATUS_ONLINE)) == "CHG 4 NLN\r\n");

    // CMNSNet::SendQRY exact format & guards (0x004855D0..0x004856CF)
    auto okQry = format_qry(5, "msmsgs@msnmsgr.com", "0123456789abcdef0123456789abcdef");
    assert(okQry.has_value());
    assert(*okQry == "QRY 5 msmsgs@msnmsgr.com 32\r\n0123456789abcdef0123456789abcdef");

    assert(!format_qry(6, "", "abc").has_value());
    assert(!format_qry(6, "bad\r\nid", "abc").has_value());
    assert(!format_qry(6, std::string(65, 'A'), "abc").has_value());
    assert(!format_qry(6, "ok", std::string(257, 'f')).has_value());

    MsnpCommand parsed{};
    size_t n = parse_command(*okQry, parsed);
    assert(n == okQry->size());
    assert(parsed.fourcc == cmd::kQRY);
    assert(parsed.params.size() == 3);
    assert(parsed.payload == "0123456789abcdef0123456789abcdef");
}

static void test_switchboard_mime() {
    std::string wire = format_sb_im_msg(7, 'A', "Hello from MSN 5.0!");
    MsnpCommand parsed{};
    size_t consumed = parse_command(wire, parsed);
    assert(consumed == wire.size());
    assert(parsed.fourcc == cmd::kMSG);
    assert(parsed.params[0] == "7");
    assert(parsed.params[1] == "A");

    MimeMessage mime{};
    assert(parse_mime_payload(parsed.payload, mime));
    assert(mime.headers["MIME-Version"] == "1.0");
    assert(mime.headers["Content-Type"] == "text/plain; charset=UTF-8");
    assert(mime.headers["X-MMS-IM-Format"].find("FN=MS%20Sans%20Serif") != std::string::npos);
    assert(mime.body == "Hello from MSN 5.0!");

    // Partial payload must return 0 (wait for more socket data)
    assert(parse_command(wire.substr(0, wire.size() - 3), parsed) == 0);
}

int main() {
    test_fourcc_parity();
    test_endpoint_parsing();
    test_handshake_and_qry();
    test_switchboard_mime();
    std::cout << "All MSN Messenger 5.0 MSNP8 core tests passed.\n";
    return 0;
}
