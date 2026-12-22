#include "msnslp_p2p.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <sstream>

#include "msnp8.h"

namespace msn::p2p {

namespace {

inline void put_le32(std::vector<uint8_t> &b, uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFFu));
}
inline void put_le64(std::vector<uint8_t> &b, uint64_t v) {
    for (int i = 0; i < 8; ++i) b.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFFu));
}
inline void put_be32(std::vector<uint8_t> &b, uint32_t v) {
    for (int i = 3; i >= 0; --i) b.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFFu));
}

inline uint32_t get_le32(const uint8_t *p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}
inline uint64_t get_le64(const uint8_t *p) {
    return static_cast<uint64_t>(get_le32(p)) | (static_cast<uint64_t>(get_le32(p + 4)) << 32);
}
inline uint32_t get_be32(const uint8_t *p) {
    return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) | static_cast<uint32_t>(p[3]);
}

} // namespace

std::vector<uint8_t> encode_p2p_packet(const P2PPacket &pkt) {
    std::vector<uint8_t> out;
    out.reserve(48 + pkt.payload.size() + 4);
    put_le32(out, pkt.header.sessionId);
    put_le32(out, pkt.header.identifier);
    put_le64(out, pkt.header.offset);
    put_le64(out, pkt.header.totalSize);
    put_le32(out, static_cast<uint32_t>(pkt.payload.size()));
    put_le32(out, pkt.header.flags);
    put_le32(out, pkt.header.ackId);
    put_le32(out, pkt.header.ackUniqueId);
    put_le64(out, pkt.header.ackDataSize);
    out.insert(out.end(), pkt.payload.begin(), pkt.payload.end());
    put_be32(out, pkt.footerAppId);
    return out;
}

bool decode_p2p_packet(const uint8_t *data, size_t len, P2PPacket &out) {
    constexpr size_t kHeader = 48, kFooter = 4;
    if (!data || len < kHeader + kFooter) return false;
    out.header.sessionId     = get_le32(data + 0);
    out.header.identifier    = get_le32(data + 4);
    out.header.offset        = get_le64(data + 8);
    out.header.totalSize     = get_le64(data + 16);
    out.header.messageLength = get_le32(data + 24);
    out.header.flags         = get_le32(data + 28);
    out.header.ackId         = get_le32(data + 32);
    out.header.ackUniqueId   = get_le32(data + 36);
    out.header.ackDataSize   = get_le64(data + 40);
    // Compared this way round because the length comes from the other side and could wrap a sum
    if (out.header.messageLength > len - kHeader - kFooter) return false;
    out.payload.assign(data + kHeader, data + kHeader + out.header.messageLength);
    out.footerAppId = get_be32(data + kHeader + out.header.messageLength);
    return true;
}

std::string wrap_switchboard_p2p_mime(const std::string &destEmail, const std::vector<uint8_t> &rawP2P) {
    std::string mime =
        "MIME-Version: 1.0\r\n"
        "Content-Type: application/x-msnmsgrp2p\r\n"
        "P2P-Dest: " + destEmail + "\r\n\r\n";
    mime.append(reinterpret_cast<const char *>(rawP2P.data()), rawP2P.size());
    return mime;
}

bool unwrap_switchboard_p2p_mime(const std::string &mimeBody, std::string &destEmail, std::vector<uint8_t> &rawP2P) {
    size_t sep = mimeBody.find("\r\n\r\n");
    if (sep == std::string::npos) return false;
    std::string headers = mimeBody.substr(0, sep);
    if (headers.find("application/x-msnmsgrp2p") == std::string::npos) return false;
    destEmail.clear();
    size_t dp = headers.find("P2P-Dest:");
    if (dp != std::string::npos) {
        dp += 9;
        while (dp < headers.size() && headers[dp] == ' ') ++dp;
        size_t de = headers.find("\r\n", dp);
        destEmail = (de == std::string::npos) ? headers.substr(dp) : headers.substr(dp, de - dp);
    }
    size_t bodyOff = sep + 4;
    rawP2P.assign(reinterpret_cast<const uint8_t *>(mimeBody.data() + bodyOff),
                  reinterpret_cast<const uint8_t *>(mimeBody.data() + mimeBody.size()));
    return true;
}

std::string build_slp_invite_msnobj(const std::string &toEmail,
                                    const std::string &fromEmail,
                                    const std::string &branchGuid,
                                    const std::string &callIdGuid,
                                    uint32_t sessionId,
                                    uint32_t appId,
                                    const std::string &eufGuid,
                                    const std::string &contextBase64) {
    std::string body =
        "EUF-GUID: " + eufGuid + "\r\n"
        "SessionID: " + std::to_string(sessionId) + "\r\n"
        "AppID: " + std::to_string(appId) + "\r\n"
        "Context: " + contextBase64 + "\r\n\r\n";
    body.push_back('\0');

    return "INVITE MSNMSGR:" + toEmail + " MSNSLP/1.0\r\n"
           "To: <msnmsgr:" + toEmail + ">\r\n"
           "From: <msnmsgr:" + fromEmail + ">\r\n"
           "Via: MSNSLP/1.0/TLP ;branch=" + branchGuid + "\r\n"
           "CSeq: 0\r\n"
           "Call-ID: " + callIdGuid + "\r\n"
           "Max-Forwards: 0\r\n"
           "Content-Type: application/x-msnmsgr-sessionreqbody\r\n"
           "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}

std::string build_slp_200_ok(const std::string &toEmail,
                             const std::string &fromEmail,
                             const std::string &branchGuid,
                             const std::string &callIdGuid,
                             uint32_t sessionId) {
    std::string body = "SessionID: " + std::to_string(sessionId) + "\r\n\r\n";
    body.push_back('\0');
    return "MSNSLP/1.0 200 OK\r\n"
           "To: <msnmsgr:" + toEmail + ">\r\n"
           "From: <msnmsgr:" + fromEmail + ">\r\n"
           "Via: MSNSLP/1.0/TLP ;branch=" + branchGuid + "\r\n"
           "CSeq: 1\r\n"
           "Call-ID: " + callIdGuid + "\r\n"
           "Max-Forwards: 0\r\n"
           "Content-Type: application/x-msnmsgr-sessionreqbody\r\n"
           "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}

std::string build_slp_bye(const std::string &toEmail,
                          const std::string &fromEmail,
                          const std::string &branchGuid,
                          const std::string &callIdGuid) {
    std::string body = "\r\n";
    body.push_back('\0');
    return "BYE MSNMSGR:" + toEmail + " MSNSLP/1.0\r\n"
           "To: <msnmsgr:" + toEmail + ">\r\n"
           "From: <msnmsgr:" + fromEmail + ">\r\n"
           "Via: MSNSLP/1.0/TLP ;branch=" + branchGuid + "\r\n"
           "CSeq: 0\r\n"
           "Call-ID: " + callIdGuid + "\r\n"
           "Max-Forwards: 0\r\n"
           "Content-Type: application/x-msnmsgr-sessionclosebody\r\n"
           "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}

bool parse_slp_message(const std::string &rawSlp, SlpMessage &out) {
    size_t sep = rawSlp.find("\r\n\r\n");
    if (sep == std::string::npos) return false;
    out = SlpMessage{};
    std::string headerBlock = rawSlp.substr(0, sep);
    out.body = rawSlp.substr(sep + 4);
    while (!out.body.empty() && out.body.back() == '\0') out.body.pop_back();

    std::istringstream iss(headerBlock);
    std::string line;
    if (!std::getline(iss, out.startLine)) return false;
    if (!out.startLine.empty() && out.startLine.back() == '\r') out.startLine.pop_back();

    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        const std::string k = line.substr(0, colon);
        const size_t from = line.find_first_not_of(' ', colon + 1);
        const std::string v = from == std::string::npos ? "" : line.substr(from);
        if (k == "To") out.to = v;
        else if (k == "From") out.from = v;
        else if (k == "Call-ID") out.callId = v;
        else if (k == "CSeq") msn::msnp8::read_number(v, out.cseq);
        else if (k == "Content-Type") out.contentType = v;
        else if (k == "Via") {
            size_t bp = v.find("branch=");
            if (bp != std::string::npos) out.branch = v.substr(bp + 7);
        }
    }
    return !out.startLine.empty();
}

P2PPacket make_p2p_ack(const P2PHeader &received, uint32_t localId) {
    P2PPacket ack{};
    ack.header.sessionId     = received.sessionId;
    ack.header.identifier    = localId;
    ack.header.offset        = 0;
    ack.header.totalSize     = received.totalSize;
    ack.header.messageLength = 0;
    ack.header.flags         = kFlagAck;
    ack.header.ackId         = received.identifier;
    ack.header.ackUniqueId   = received.ackId;
    ack.header.ackDataSize   = received.totalSize;
    ack.footerAppId          = 0;
    return ack;
}

std::vector<P2PPacket> chunk_p2p_data(uint32_t sessionId,
                                      uint32_t baseIdentifier,
                                      uint32_t flags,
                                      uint32_t footerAppId,
                                      const std::vector<uint8_t> &data,
                                      size_t maxChunk) {
    std::vector<P2PPacket> pkts;
    if (maxChunk == 0) maxChunk = 1202;
    size_t offset = 0;
    uint32_t seq = 0;
    while (offset < data.size()) {
        size_t n = std::min(maxChunk, data.size() - offset);
        P2PPacket p{};
        p.header.sessionId     = sessionId;
        p.header.identifier    = baseIdentifier + seq;
        p.header.offset        = offset;
        p.header.totalSize     = data.size();
        p.header.messageLength = static_cast<uint32_t>(n);
        p.header.flags         = flags;
        p.header.ackId         = baseIdentifier;
        p.payload.assign(data.begin() + static_cast<ptrdiff_t>(offset),
                         data.begin() + static_cast<ptrdiff_t>(offset + n));
        p.footerAppId          = footerAppId;
        pkts.push_back(std::move(p));
        offset += n;
        ++seq;
    }
    return pkts;
}

void P2PReassembler::feed(const P2PPacket &pkt) {
    const uint64_t total = pkt.header.totalSize, length = pkt.payload.size();
    uint64_t from = pkt.header.offset;
    if (total == 0 || total > kMostBytes || length == 0 || (totalSize_ && total != totalSize_)) return;
    if (from > total || length > total - from) return;
    if (totalSize_ == 0) {
        totalSize_ = total;
        buffer_.assign(static_cast<size_t>(total), 0);
    }
    std::memcpy(buffer_.data() + from, pkt.payload.data(), pkt.payload.size());

    // Join the new stretch with those that it touches
    uint64_t to = from + length;
    auto next = parts_.upper_bound(from);
    if (next != parts_.begin() && std::prev(next)->second >= from) --next;
    while (next != parts_.end() && next->first <= to) {
        from = std::min(from, next->first);
        to = std::max(to, next->second);
        next = parts_.erase(next);
    }
    parts_[from] = to;
}

} // namespace msn::p2p
