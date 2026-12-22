#include "msnp8.h"

#include <cstdlib>
#include <sstream>

namespace msn::msnp8 {

namespace {

bool has_payload(uint32_t fourcc, size_t paramCount) {
    if (fourcc == cmd::kMSG) return paramCount >= 3;
    if (fourcc == cmd::kNOT) return paramCount >= 1;
    // Client->Server QRY has 3 params (<trid> <productId> <len>) + payload;
    // Server->Client QRY ack has 1 param (<trid>) and NO payload.
    if (fourcc == cmd::kQRY) return paramCount >= 3;
    // MSNP11–MSNP21 payload commands (last param is numeric byte length)
    if (fourcc == cmd::kUUX || fourcc == cmd::kUBX || fourcc == cmd::kADL ||
        fourcc == cmd::kRML || fourcc == cmd::kFQY) {
        return paramCount >= 2; // Server ack like "ADL 5 OK" has non-numeric last param handled below
    }
    if (fourcc == cmd::kUBN || fourcc == cmd::kUUN || fourcc == cmd::kSDG ||
        fourcc == cmd::kNFY || fourcc == cmd::kPUT || fourcc == cmd::kDEL ||
        fourcc == cmd::kGCF || fourcc == cmd::kUBM || fourcc == cmd::kUUM) {
        return paramCount >= 2;
    }
    return fourcc == cmd::kIPG && paramCount >= 1;
}

// Digits only. strtoul would also accept a sign or leading blanks, and wrap a huge value.
bool read_length(const std::string &text, size_t &out) {
    if (text.empty() || text.size() > 9 || text.find_first_not_of("0123456789") != std::string::npos) return false;
    out = std::strtoul(text.c_str(), nullptr, 10);
    return true;
}

uint32_t verb_to_fourcc(const std::string &verb) {
    char c0 = verb.size() > 0 ? verb[0] : ' ';
    char c1 = verb.size() > 1 ? verb[1] : ' ';
    char c2 = verb.size() > 2 ? verb[2] : ' ';
    char c3 = verb.size() > 3 ? verb[3] : ' ';
    return make_fourcc(c0, c1, c2, c3);
}

} // namespace

bool parse_endpoint(const std::string &spec, Endpoint &out, uint16_t defaultPort) {
    if (spec.empty()) return false;
    const size_t colon = spec.rfind(':');
    Endpoint where{spec, defaultPort};
    if (spec.front() == '[') { // [IPv6 address] with an optional port
        const size_t close = spec.find(']');
        if (close == std::string::npos || close < 2) return false;
        where.host = spec.substr(1, close - 1);
        if (close + 1 == spec.size()) {
            out = where;
            return true;
        }
        if (close + 1 != colon) return false;
    } else if (colon == std::string::npos || spec.find(':') != colon) {
        // No port. Several colons mean a bare IPv6 address.
        out = where;
        return true;
    } else {
        where.host = spec.substr(0, colon);
    }
    size_t port = 0;
    if (where.host.empty() || !read_length(spec.substr(colon + 1), port) || port == 0 || port > 65535) return false;
    where.port = static_cast<uint16_t>(port);
    out = where;
    return true;
}

ReadResult read_command(const std::string &stream, MsnpCommand &out, size_t &consumed) {
    consumed = 0;
    size_t start = 0;
    while (start < stream.size() && (stream[start] == '\r' || stream[start] == '\n')) ++start; // Blank lines
    const size_t eol = stream.find('\n', start);
    if (eol == std::string::npos) return stream.size() - start > kMaxLine ? ReadResult::Invalid : ReadResult::Incomplete;
    if (eol - start > kMaxLine) return ReadResult::Invalid;

    std::istringstream words(stream.substr(start, eol - start));
    MsnpCommand command;
    if (!(words >> command.verb) || command.verb.size() != 3) return ReadResult::Invalid;
    command.fourcc = verb_to_fourcc(command.verb);
    for (std::string word; words >> word;) command.params.push_back(word);

    size_t used = eol + 1;
    if (has_payload(command.fourcc, command.params.size())) {
        // The last word is the payload length. An answer such as "ADL 5 OK" has no payload.
        const std::string &last = command.params.back();
        const bool number = last.find_first_not_of("0123456789") == std::string::npos;
        size_t length = 0;
        if (number && (!read_length(last, length) || length > kMaxPayload)) return ReadResult::Invalid;
        if (stream.size() - used < length) return ReadResult::Incomplete;
        command.payload = stream.substr(used, length);
        used += length;
    }
    out = std::move(command);
    consumed = used;
    return ReadResult::Command;
}

size_t parse_command(const std::string &stream, MsnpCommand &out) {
    size_t consumed = 0;
    read_command(stream, out, consumed);
    return consumed;
}

std::string format_ver(uint32_t trid) {
    return "VER " + std::to_string(trid) + " " + kVerProtocols + "\r\n";
}

std::string format_cvr(uint32_t trid, const std::string &localeHex,
                       const std::string &osType, const std::string &osVer,
                       const std::string &arch, const std::string &signInName) {
    // The retail format at 0x0045A56C ends with the sign-in name.
    return "CVR " + std::to_string(trid) + " " + localeHex + " " + osType + " " +
           osVer + " " + arch + " MSNMSGR " + kClientVersion + " MSMSGS" +
           (signInName.empty() ? "" : " " + signInName) + "\r\n";
}

std::string format_usr_twn_init(uint32_t trid, const std::string &passportEmail) {
    return "USR " + std::to_string(trid) + " TWN I " + passportEmail + "\r\n";
}

std::string format_usr_twn_ticket(uint32_t trid, const std::string &ticket) {
    return "USR " + std::to_string(trid) + " TWN S " + ticket + "\r\n";
}

std::string format_chg(uint32_t trid, const std::string &statusCode, uint32_t capabilities) {
    return "CHG " + std::to_string(trid) + " " + statusCode + " " + std::to_string(capabilities) + "\r\n";
}

std::optional<std::string> format_qry(uint32_t trid,
                                      const std::string &productId,
                                      const std::string &digest) {
    // Exact guards verified in msnmsgr.exe @ 0x004855E7..0x00485630:
    //  - no '\n' (0x0A) or '\r' (0x0D) in productId
    //  - 1 <= productId.size() <= 0x40 (64)
    //  - digest.size() <= 0x100 (256)
    if (productId.empty() || productId.size() > 64 || digest.size() > 256) {
        return std::nullopt;
    }
    if (productId.find('\r') != std::string::npos || productId.find('\n') != std::string::npos) {
        return std::nullopt;
    }
    // Exact format string @ 0x004856D4: "%u %s %d\r\n%s" prefixed with 'QRY '
    return "QRY " + std::to_string(trid) + " " + productId + " " +
           std::to_string(digest.size()) + "\r\n" + digest;
}

std::string format_sb_im_msg(uint32_t trid, char ackMode, const std::string &text,
                             const std::string &fontName,
                             const std::string &effects,
                             const std::string &colorHex) {
    std::string payload =
        "MIME-Version: 1.0\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "X-MMS-IM-Format: FN=" + fontName + "; EF=" + effects + "; CO=" + colorHex + "; CS=0; PF=22\r\n"
        "\r\n" + text;

    return "MSG " + std::to_string(trid) + " " + ackMode + " " +
           std::to_string(payload.size()) + "\r\n" + payload;
}

bool parse_mime_payload(const std::string &payload, MimeMessage &out) {
    const size_t sep = payload.find("\r\n\r\n");
    if (sep == std::string::npos) {
        return false;
    }
    MimeMessage msg;
    msg.body = payload.substr(sep + 4);

    size_t pos = 0;
    while (pos < sep) {
        size_t next = payload.find("\r\n", pos);
        if (next == std::string::npos || next > sep) {
            next = sep;
        }
        std::string line = payload.substr(pos, next - pos);
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = line.substr(0, colon);
            std::string val = line.substr(colon + 1);
            while (!val.empty() && (val.front() == ' ' || val.front() == '\t')) {
                val.erase(val.begin());
            }
            msg.headers[key] = val;
        }
        pos = next + 2;
    }

    out = std::move(msg);
    return true;
}

} // namespace msn::msnp8
