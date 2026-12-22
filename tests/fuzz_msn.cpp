// Feeds arbitrary bytes to everything that reads data from a server or from another person's client.
// Optional, needs Clang:
//   cmake -S . -B build-fuzz -G Ninja -DOPENMSN_FUZZ=ON -DCMAKE_CXX_COMPILER=clang++
//   cmake --build build-fuzz --target fuzz_msn && build-fuzz/fuzz_msn -max_total_time=60
// The first byte chooses the reader. Besides memory errors this looks for wrong results.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "bl_object.h"
#include "emoticons.h"
#include "message_text.h"
#include "msn_object.h"
#include "msnftp.h"
#include "msnp8.h"
#include "msnp_chl.h"
#include "msnp_modern.h"
#include "msnslp_p2p.h"
#include "passport_http.h"
#include "passport_twn.h"

namespace {

void must(bool good) {
    if (!good) std::abort();
}

void commands(const std::string &bytes) {
    using namespace msn::msnp8;
    msn::core::CBLObject list;
    std::string left = bytes;
    for (;;) {
        MsnpCommand command{};
        size_t used = 0;
        const auto result = read_command(left, command, used);
        must((result == ReadResult::Command) == (used > 0) && used <= left.size());
        if (result != ReadResult::Command) break;
        must(command.verb.size() == 3);
        list.apply_command(command);
        left.erase(0, used);
    }
    must(list.forward_list_online().size() + list.forward_list_offline().size() <= list.buddy_count());
    Endpoint where{};
    if (parse_endpoint(bytes, where)) must(!where.host.empty() && where.port != 0);
}

void messages(const std::string &bytes) {
    using namespace msn::msnp8;
    const std::string clean = clean_utf8(bytes);
    must(clean_utf8(clean) == clean);
    MimeMessage message{};
    std::string format = bytes;
    if (parse_mime_payload(bytes, message)) {
        content_type(message);
        if (const auto *header = find_header(message, "X-MMS-IM-Format")) format = *header;
    }
    const std::string style = write_style(read_style(format));
    must(write_style(read_style(style)) == style);
    MimeMessage again{};
    must(parse_mime_payload(build_text_message(clean, read_style(format)), again) && content_type(again) == "text/plain");
    size_t end = 0;
    for (const auto &face : msn::core::CEmoticons::scan(bytes)) {
        must(face.offset >= end && face.length > 0 && bytes.compare(face.offset, face.length, face.shortcut) == 0);
        end = face.offset + face.length;
    }
}

void peer_packets(const std::vector<uint8_t> &bytes) {
    using namespace msn::p2p;
    P2PReassembler whole;
    // Packets one after the other, each behind its length, so that one input can build a transfer
    for (size_t at = 0; at < bytes.size();) {
        const size_t length = std::min<size_t>(bytes[at], bytes.size() - at - 1);
        const uint8_t *data = bytes.data() + at + 1;
        P2PPacket packet{};
        if (decode_p2p_packet(data, length, packet)) {
            const auto wire = encode_p2p_packet(packet);
            must(wire.size() <= length && std::equal(wire.begin(), wire.end(), data));
            if (packet.header.totalSize < 65536) whole.feed(packet); // Larger ones only slow the search down
        }
        at += length + 1;
    }
    if (whole.complete()) must(whole.data().size() == whole.total_size());
    const std::string text(bytes.begin(), bytes.end());
    std::string to;
    std::vector<uint8_t> raw;
    unwrap_switchboard_p2p_mime(text, to, raw);
    SlpMessage slp{};
    parse_slp_message(text, slp);
}

void pictures(const std::string &bytes) {
    using namespace msn::obj;
    std::vector<uint8_t> out;
    must(base64_decode(base64_encode(bytes), out) && std::string(out.begin(), out.end()) == bytes);
    base64_decode(bytes, out);
    MsnObject object{}, again{};
    if (parse_msn_object(bytes, object)) {
        verify_msn_object_sha1c(object);
        must(parse_msn_object(serialize_msn_object(object), again) && again.size == object.size && again.sha1d == object.sha1d);
    }
    create_msn_object("a@b.c", MsnObjectType::DisplayPicture, "0", {}, bytes);
}

void later_versions(const std::string &bytes) {
    using namespace msn::modern;
    PersonalStatusData status{}, again{};
    parse_ubx_payload(bytes, status);
    status.psm = bytes; // Whatever somebody writes there has to survive the trip
    must(parse_ubx_payload(serialize_uux_payload(status), again) && again.psm == status.psm && again.currentMedia == status.currentMedia);
    std::vector<RpsSecurityToken> tokens;
    parse_soap_rps_response(bytes, tokens);
    std::vector<SoapContact> contacts;
    parse_ab_findall_response(bytes, contacts);
    std::vector<OfflineMessage> mail;
    parse_oim_maildata_xml(bytes, mail);
    std::string account, machine;
    parse_mpop_address(bytes, account, machine);
    is_nudge_mime(bytes);
    for (const auto &era : msn::eras::kEraProfiles) msn::msnp::solve_chl_for_era(era, bytes);
}

void file_transfer(const std::vector<uint8_t> &bytes) {
    using namespace msn::msnftp;
    FileTransferInvite invite{}, again{};
    if (parse_invite_mime(std::string(bytes.begin(), bytes.end()), invite) && invite.command == "INVITE")
        must(parse_invite_mime(build_invite_mime(invite), again) && again.cookie == invite.cookie && again.fileSize == invite.fileSize);
    FtpChunk chunk{};
    size_t used = 0;
    if (decode_ftp_chunk(bytes.data(), bytes.size(), chunk, &used)) must(used >= 3 && used <= bytes.size());
}

void passport(const std::string &bytes) {
    using namespace msn::passport;
    must(url_decode(url_encode_passport(bytes)) == bytes);
    url_decode(bytes);
    parse_authentication_info(bytes);
    WebAddress address{};
    if (auto login = parse_nexus_dalogin(bytes)) parse_web_address(*login, address);
    if (parse_web_address(bytes, address)) must(!address.host.empty() && address.port != 0 && address.path.front() == '/');
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (!size) return 0;
    const std::vector<uint8_t> bytes(data + 1, data + size);
    const std::string text(bytes.begin(), bytes.end());
    switch (data[0] % 7) {
        case 0: commands(text); break;
        case 1: messages(text); break;
        case 2: peer_packets(bytes); break;
        case 3: pictures(text); break;
        case 4: later_versions(text); break;
        case 5: file_transfer(bytes); break;
        default: passport(text); break;
    }
    return 0;
}
