#include "msn_object.h"

#include <cstring>

namespace msn::obj {

namespace {

inline uint32_t rol32(uint32_t x, uint32_t n) {
    return (x << n) | (x >> (32 - n));
}

std::string extract_attr(const std::string &xml, const std::string &key) {
    std::string needle = key + "=\"";
    size_t p = xml.find(needle);
    if (p == std::string::npos) return {};
    p += needle.size();
    size_t end = xml.find('"', p);
    if (end == std::string::npos) return {};
    return xml.substr(p, end - p);
}

std::string compute_sha1c(const MsnObject &o) {
    std::string canonical =
        "Creator" + o.creator +
        "Size" + std::to_string(o.size) +
        "Type" + std::to_string(static_cast<uint32_t>(o.type)) +
        "Location" + o.location +
        "Friendly" + o.friendly +
        "SHA1D" + o.sha1d;
    auto d = sha1_digest(canonical);
    return base64_encode(d.data(), d.size());
}

} // namespace

std::array<uint8_t, 20> sha1_digest(const uint8_t *data, size_t len) {
    uint32_t h0 = 0x67452301u;
    uint32_t h1 = 0xEFCDAB89u;
    uint32_t h2 = 0x98BADCFEu;
    uint32_t h3 = 0x10325476u;
    uint32_t h4 = 0xC3D2E1F0u;

    std::vector<uint8_t> msg(data, data + len);
    uint64_t bitLen = static_cast<uint64_t>(len) * 8ULL;
    msg.push_back(0x80u);
    while ((msg.size() % 64) != 56) msg.push_back(0x00u);
    for (int i = 7; i >= 0; --i) {
        msg.push_back(static_cast<uint8_t>((bitLen >> (i * 8)) & 0xFFu));
    }

    uint32_t w[80];
    for (size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(msg[chunk + i * 4]) << 24) |
                   (static_cast<uint32_t>(msg[chunk + i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(msg[chunk + i * 4 + 2]) << 8) |
                   static_cast<uint32_t>(msg[chunk + i * 4 + 3]);
        }
        for (int i = 16; i < 80; ++i) {
            w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }

        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        for (int i = 0; i < 80; ++i) {
            uint32_t f = 0, k = 0;
            if (i < 20)      { f = (b & c) | ((~b) & d); k = 0x5A827999u; }
            else if (i < 40) { f = b ^ c ^ d;            k = 0x6ED9EBA1u; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDCu; }
            else             { f = b ^ c ^ d;            k = 0xCA62C1D6u; }
            uint32_t tmp = rol32(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rol32(b, 30); b = a; a = tmp;
        }
        h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
    }

    std::array<uint8_t, 20> out{};
    uint32_t hs[5] = {h0, h1, h2, h3, h4};
    for (int i = 0; i < 5; ++i) {
        out[i * 4]     = static_cast<uint8_t>((hs[i] >> 24) & 0xFFu);
        out[i * 4 + 1] = static_cast<uint8_t>((hs[i] >> 16) & 0xFFu);
        out[i * 4 + 2] = static_cast<uint8_t>((hs[i] >> 8) & 0xFFu);
        out[i * 4 + 3] = static_cast<uint8_t>(hs[i] & 0xFFu);
    }
    return out;
}

std::array<uint8_t, 20> sha1_digest(const std::string &s) {
    return sha1_digest(reinterpret_cast<const uint8_t *>(s.data()), s.size());
}

std::string base64_encode(const uint8_t *data, size_t len) {
    static constexpr char kTab[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    for (size_t i = 0; i < len; i += 3) {
        uint32_t n = static_cast<uint32_t>(data[i]) << 16;
        if (i + 1 < len) n |= static_cast<uint32_t>(data[i + 1]) << 8;
        if (i + 2 < len) n |= static_cast<uint32_t>(data[i + 2]);
        out.push_back(kTab[(n >> 18) & 0x3Fu]);
        out.push_back(kTab[(n >> 12) & 0x3Fu]);
        out.push_back((i + 1 < len) ? kTab[(n >> 6) & 0x3Fu] : '=');
        out.push_back((i + 2 < len) ? kTab[n & 0x3Fu] : '=');
    }
    return out;
}

std::string base64_encode(const std::string &s) {
    return base64_encode(reinterpret_cast<const uint8_t *>(s.data()), s.size());
}

bool base64_decode(const std::string &b64, std::vector<uint8_t> &out) {
    out.clear();
    int val = 0, valb = -8;
    for (unsigned char c : b64) {
        if (c == '=') break;
        if (c == ' ' || c == '\r' || c == '\n' || c == '\t') continue;
        int d = -1;
        if (c >= 'A' && c <= 'Z') d = c - 'A';
        else if (c >= 'a' && c <= 'z') d = c - 'a' + 26;
        else if (c >= '0' && c <= '9') d = c - '0' + 52;
        else if (c == '+') d = 62;
        else if (c == '/') d = 63;
        else return false;
        val = (val << 6) + d;
        valb += 6;
        if (valb >= 0) {
            out.push_back(static_cast<uint8_t>((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return true;
}

MsnObject create_msn_object(const std::string &creator,
                            MsnObjectType type,
                            const std::string &location,
                            const std::vector<uint8_t> &payloadBytes,
                            const std::string &friendlyUtf8) {
    MsnObject obj{};
    obj.creator = creator;
    obj.size = static_cast<uint32_t>(payloadBytes.size());
    obj.type = type;
    obj.location = location;

    // Friendly is Base64-encoded UTF-16LE NUL-terminated string
    std::vector<uint8_t> utf16;
    for (unsigned char ch : friendlyUtf8) {
        utf16.push_back(ch);
        utf16.push_back(0x00);
    }
    utf16.push_back(0x00);
    utf16.push_back(0x00);
    obj.friendly = base64_encode(utf16.data(), utf16.size());

    auto d = sha1_digest(payloadBytes.data(), payloadBytes.size());
    obj.sha1d = base64_encode(d.data(), d.size());
    obj.sha1c = compute_sha1c(obj);
    return obj;
}

std::string serialize_msn_object(const MsnObject &obj) {
    return "<msnobj Creator=\"" + obj.creator +
           "\" Size=\"" + std::to_string(obj.size) +
           "\" Type=\"" + std::to_string(static_cast<uint32_t>(obj.type)) +
           "\" Location=\"" + obj.location +
           "\" Friendly=\"" + obj.friendly +
           "\" SHA1D=\"" + obj.sha1d +
           "\" SHA1C=\"" + obj.sha1c + "\"/>";
}

bool parse_msn_object(const std::string &xml, MsnObject &out) {
    if (xml.find("<msnobj") == std::string::npos) return false;
    out.creator = extract_attr(xml, "Creator");
    std::string sz = extract_attr(xml, "Size");
    std::string tp = extract_attr(xml, "Type");
    out.location = extract_attr(xml, "Location");
    out.friendly = extract_attr(xml, "Friendly");
    out.sha1d = extract_attr(xml, "SHA1D");
    out.sha1c = extract_attr(xml, "SHA1C");
    if (out.creator.empty() || sz.empty() || tp.empty() || out.sha1d.empty()) return false;
    out.size = static_cast<uint32_t>(std::stoul(sz));
    out.type = static_cast<MsnObjectType>(std::stoul(tp));
    return true;
}

bool verify_msn_object_sha1c(const MsnObject &obj) {
    return !obj.sha1c.empty() && obj.sha1c == compute_sha1c(obj);
}

} // namespace msn::obj
