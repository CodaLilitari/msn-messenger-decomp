#include "msnftp.h"

#include <cstdlib>

#include "msnp8.h"

namespace msn::msnftp {

std::string build_invite_mime(const FileTransferInvite &inv) {
    std::string out =
        "MIME-Version: 1.0\r\n"
        "Content-Type: text/x-msmsgsinvite; charset=UTF-8\r\n"
        "\r\n";

    if (inv.command == "INVITE") {
        out += "Application-Name: File Transfer\r\n";
        out += std::string("Application-GUID: ") + kFileTransferGuid + "\r\n";
        out += "Invitation-Command: INVITE\r\n";
        out += "Invitation-Cookie: " + std::to_string(inv.cookie) + "\r\n";
        out += "Application-File: " + inv.filename + "\r\n";
        out += "Application-FileSize: " + std::to_string(inv.fileSize) + "\r\n";
    } else if (inv.command == "ACCEPT") {
        out += "Invitation-Command: ACCEPT\r\n";
        out += "Invitation-Cookie: " + std::to_string(inv.cookie) + "\r\n";
        if (!inv.ipAddress.empty()) {
            out += "IP-Address: " + inv.ipAddress + "\r\n";
            out += "Port: " + std::to_string(inv.port) + "\r\n";
            out += "AuthCookie: " + std::to_string(inv.authCookie) + "\r\n";
            out += "Launch-Application: FALSE\r\n";
            out += "Request-Data: IP-Address:\r\n";
        } else {
            out += "Launch-Application: FALSE\r\n";
            out += "Request-Data: IP-Address:\r\n";
        }
    } else {
        out += "Invitation-Command: CANCEL\r\n";
        out += "Invitation-Cookie: " + std::to_string(inv.cookie) + "\r\n";
        out += "Cancel-Code: REJECT\r\n";
    }
    return out;
}

bool parse_invite_mime(const std::string &mimePayload, FileTransferInvite &out) {
    msn::msnp8::MimeMessage outer{};
    if (!msn::msnp8::parse_mime_payload(mimePayload, outer)) {
        return false;
    }
    auto ctIt = outer.headers.find("Content-Type");
    if (ctIt == outer.headers.end() ||
        ctIt->second.find("text/x-msmsgsinvite") == std::string::npos) {
        return false;
    }

    // Inner body is also key: value\r\n lines
    msn::msnp8::MimeMessage inner{};
    if (!msn::msnp8::parse_mime_payload(outer.body + "\r\n\r\n", inner)) {
        return false;
    }
    out = FileTransferInvite{};
    if (auto it = inner.headers.find("Invitation-Command"); it != inner.headers.end())
        out.command = it->second;
    if (auto it = inner.headers.find("Invitation-Cookie"); it != inner.headers.end())
        out.cookie = static_cast<uint32_t>(std::strtoul(it->second.c_str(), nullptr, 10));
    if (auto it = inner.headers.find("Application-File"); it != inner.headers.end())
        out.filename = it->second;
    if (auto it = inner.headers.find("Application-FileSize"); it != inner.headers.end())
        out.fileSize = std::strtoull(it->second.c_str(), nullptr, 10);
    if (auto it = inner.headers.find("IP-Address"); it != inner.headers.end())
        out.ipAddress = it->second;
    if (auto it = inner.headers.find("Port"); it != inner.headers.end())
        out.port = static_cast<uint16_t>(std::strtoul(it->second.c_str(), nullptr, 10));
    if (auto it = inner.headers.find("AuthCookie"); it != inner.headers.end())
        out.authCookie = static_cast<uint32_t>(std::strtoul(it->second.c_str(), nullptr, 10));
    return !out.command.empty();
}

std::string format_ver() { return "VER MSNFTP\r\n"; }
std::string format_usr(const std::string &passport, uint32_t authCookie) {
    return "USR " + passport + " " + std::to_string(authCookie) + "\r\n";
}
std::string format_fil(uint64_t fileSize) { return "FIL " + std::to_string(fileSize) + "\r\n"; }
std::string format_tfr() { return "TFR\r\n"; }
std::string format_ccl() { return "CCL\r\n"; }
std::string format_bye(uint32_t code) { return "BYE " + std::to_string(code) + "\r\n"; }

std::vector<uint8_t> encode_ftp_chunk(const uint8_t *data, size_t len, bool cancel) {
    if (len > kMaxChunkSize) {
        len = kMaxChunkSize;
    }
    std::vector<uint8_t> out;
    out.reserve(3 + (cancel ? 0 : len));
    out.push_back(cancel ? 0x01 : 0x00);
    if (cancel) {
        out.push_back(0x00);
        out.push_back(0x00);
        return out;
    }
    out.push_back(static_cast<uint8_t>(len & 0xFF));
    out.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));
    if (data && len > 0) {
        out.insert(out.end(), data, data + len);
    }
    return out;
}

bool decode_ftp_chunk(const uint8_t *buf, size_t len, FtpChunk &out, size_t *outConsumed) {
    if (!buf || len < 3) return false;
    out = FtpChunk{};
    out.cancelled = (buf[0] != 0);
    if (out.cancelled) {
        if (outConsumed) *outConsumed = 3;
        return true;
    }
    const size_t chunkLen = static_cast<size_t>(buf[1]) | (static_cast<size_t>(buf[2]) << 8);
    if (3 + chunkLen > len) return false;
    out.data.assign(buf + 3, buf + 3 + chunkLen);
    if (outConsumed) *outConsumed = 3 + chunkLen;
    return true;
}

} // namespace msn::msnftp
