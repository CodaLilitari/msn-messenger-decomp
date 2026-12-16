#include "passport_twn.h"

#include <cctype>

namespace msn::passport {

std::string url_encode_passport(const std::string &raw) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(raw.size() * 2);
    for (unsigned char c : raw) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back('%');
            out.push_back(kHex[(c >> 4) & 0x0F]);
            out.push_back(kHex[c & 0x0F]);
        }
    }
    return out;
}

std::string url_decode(const std::string &encoded) {
    auto hexVal = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
        if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
        return -1;
    };
    std::string out;
    out.reserve(encoded.size());
    for (size_t i = 0; i < encoded.size(); ++i) {
        if (encoded[i] == '%' && i + 2 < encoded.size()) {
            int hi = hexVal(encoded[i + 1]);
            int lo = hexVal(encoded[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out.push_back(static_cast<char>((hi << 4) | lo));
                i += 2;
                continue;
            }
        }
        out.push_back(encoded[i]);
    }
    return out;
}

std::optional<std::string> parse_nexus_dalogin(const std::string &passportUrlsHeader) {
    const std::string key = "DALogin=";
    size_t pos = passportUrlsHeader.find(key);
    if (pos == std::string::npos) {
        return std::nullopt;
    }
    pos += key.size();
    size_t end = passportUrlsHeader.find(',', pos);
    std::string val = (end == std::string::npos)
        ? passportUrlsHeader.substr(pos)
        : passportUrlsHeader.substr(pos, end - pos);
    if (val.empty()) {
        return std::nullopt;
    }
    if (val.rfind("http://", 0) != 0 && val.rfind("https://", 0) != 0) {
        return "https://" + val;
    }
    return val;
}

std::string build_passport14_auth_header(const std::string &email,
                                         const std::string &password,
                                         const std::string &twnChallenge) {
    return "Passport1.4 OrgVerb=GET,OrgURL=http%3A%2F%2Fmessenger%2Emsn%2Ecom,sign-in=" +
           url_encode_passport(email) + ",pwd=" + url_encode_passport(password) + "," +
           twnChallenge;
}

TwnAuthResult parse_authentication_info(const std::string &authInfoHeader) {
    TwnAuthResult res{};
    if (authInfoHeader.find("da-status=success") != std::string::npos) {
        const std::string tag = "from-PP='";
        size_t pos = authInfoHeader.find(tag);
        if (pos != std::string::npos) {
            pos += tag.size();
            size_t end = authInfoHeader.find('\'', pos);
            if (end != std::string::npos) {
                res.success = true;
                res.ticket = authInfoHeader.substr(pos, end - pos);
                return res;
            }
        }
    }
    if (authInfoHeader.find("da-status=redir") != std::string::npos) {
        res.redirect = true;
    } else {
        res.errorDetail = authInfoHeader;
    }
    return res;
}

} // namespace msn::passport
