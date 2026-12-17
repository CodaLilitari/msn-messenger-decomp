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
        fourcc == cmd::kNFY || fourcc == cmd::kPUT || fourcc == cmd::kDEL) {
        return paramCount >= 2;
    }
    return false;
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
    if (spec.empty()) {
        return false;
    }
    auto colon = spec.rfind(':');
    if (colon == std::string::npos) {
        out.host = spec;
        out.port = defaultPort;
        return !out.host.empty();
    }
    std::string host = spec.substr(0, colon);
    std::string portStr = spec.substr(colon + 1);
    if (host.empty() || portStr.empty()) {
        return false;
    }
    char *end = nullptr;
    unsigned long p = std::strtoul(portStr.c_str(), &end, 10);
    if (!end || *end != '\0' || p == 0 || p > 65535) {
        return false;
    }
    out.host = host;
    out.port = static_cast<uint16_t>(p);
    return true;
}

size_t parse_command(const std::string &stream, MsnpCommand &out) {
    const size_t eol = stream.find("\r\n");
    if (eol == std::string::npos) {
        return 0;
    }
    const std::string line = stream.substr(0, eol);
    if (line.empty()) {
        return 0;
    }

    std::istringstream iss(line);
    std::string tok;
    if (!(iss >> tok) || tok.size() != 3) {
        return 0;
    }

    MsnpCommand cmdObj;
    cmdObj.verb = tok;
    cmdObj.fourcc = verb_to_fourcc(tok);
    while (iss >> tok) {
        cmdObj.params.push_back(tok);
    }

    size_t consumed = eol + 2;
    if (has_payload(cmdObj.fourcc, cmdObj.params.size())) {
        // Last token is the payload length in bytes (note: server acks like "ADL 5 OK" have non-numeric tail -> no payload)
        const std::string &lenStr = cmdObj.params.back();
        char *end = nullptr;
        unsigned long payLen = std::strtoul(lenStr.c_str(), &end, 10);
        if (end && *end == '\0' && !lenStr.empty()) {
            if (stream.size() < consumed + payLen) {
                return 0; // wait for remaining payload bytes
            }
            cmdObj.payload = stream.substr(consumed, payLen);
            consumed += payLen;
        }
    }

    out = std::move(cmdObj);
    return consumed;
}

std::string format_ver(uint32_t trid) {
    return "VER " + std::to_string(trid) + " " + kVerProtocols + "\r\n";
}

std::string format_cvr(uint32_t trid, const std::string &localeHex,
                       const std::string &osType, const std::string &osVer,
                       const std::string &arch) {
    return "CVR " + std::to_string(trid) + " " + localeHex + " " + osType + " " +
           osVer + " " + arch + " MSNMSGR " + kClientVersion + " MSMSGS\r\n";
}

std::string format_usr_twn_init(uint32_t trid, const std::string &passportEmail) {
    return "USR " + std::to_string(trid) + " TWN I " + passportEmail + "\r\n";
}

std::string format_usr_twn_ticket(uint32_t trid, const std::string &ticket) {
    return "USR " + std::to_string(trid) + " TWN S " + ticket + "\r\n";
}

std::string format_chg(uint32_t trid, const std::string &statusCode) {
    return "CHG " + std::to_string(trid) + " " + statusCode + "\r\n";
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
