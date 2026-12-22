#include "message_text.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "passport_twn.h"

namespace msn::msnp8 {

namespace {
std::string lower(std::string text) {
    for (char &c : text)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
    return text;
}

std::string trimmed(const std::string &text) {
    const size_t from = text.find_first_not_of(" \t\r\n");
    return from == std::string::npos ? "" : text.substr(from, text.find_last_not_of(" \t\r\n") - from + 1);
}
} // namespace

MessageStyle read_style(const std::string &format) {
    MessageStyle out;
    size_t at = 0;
    while (at < format.size()) {
        const size_t end = std::min(format.find(';', at), format.size());
        const std::string part = trimmed(format.substr(at, end - at));
        at = end + 1;
        const size_t equals = part.find('=');
        if (equals == std::string::npos) continue;
        const std::string key = part.substr(0, equals), value = part.substr(equals + 1);
        const auto number = [&] { return std::strtoul(value.c_str(), nullptr, 16); };
        if (key == "FN" && !value.empty()) out.font = clean_utf8(msn::passport::url_decode(value));
        if (key == "CO") out.color = static_cast<uint32_t>(number()) & 0xFFFFFF;
        if (key == "CS") out.charset = static_cast<unsigned>(number()) & 0xFF;
        if (key == "PF") out.pitch = static_cast<unsigned>(number()) & 0xFF;
        if (key == "EF") {
            out.bold = value.find('B') != std::string::npos;
            out.italic = value.find('I') != std::string::npos;
            out.underline = value.find('U') != std::string::npos;
            out.strikeout = value.find('S') != std::string::npos;
        }
    }
    return out;
}

std::string write_style(const MessageStyle &style) {
    std::string effects;
    if (style.bold) effects += 'B';
    if (style.italic) effects += 'I';
    if (style.underline) effects += 'U';
    if (style.strikeout) effects += 'S';
    char rest[64];
    std::snprintf(rest, sizeof(rest), "CO=%lx; CS=%x; PF=%x", static_cast<unsigned long>(style.color), style.charset, style.pitch);
    return "FN=" + msn::passport::url_encode_passport(style.font) + "; EF=" + effects + "; " + rest;
}

const std::string *find_header(const MimeMessage &message, const std::string &name) {
    for (const auto &header : message.headers)
        if (lower(header.first) == lower(name)) return &header.second;
    return nullptr;
}

std::string content_type(const MimeMessage &message) {
    const auto *value = find_header(message, "Content-Type");
    return value ? lower(trimmed(value->substr(0, value->find(';')))) : "";
}

std::string build_text_message(const std::string &text, const MessageStyle &style) {
    std::string body;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') continue;
        if (text[i] == '\r' || text[i] == '\n') body += "\r\n";
        else body += text[i];
    }
    return "MIME-Version: 1.0\r\nContent-Type: text/plain; charset=UTF-8\r\nX-MMS-IM-Format: " + write_style(style) +
           "\r\n\r\n" + body;
}

std::string build_typing_message(const std::string &address) {
    return "MIME-Version: 1.0\r\nContent-Type: text/x-msmsgscontrol\r\nTypingUser: " + address + "\r\n\r\n\r\n";
}

std::string clean_utf8(const std::string &text) {
    std::string out;
    for (size_t i = 0; i < text.size();) {
        const auto c = static_cast<unsigned char>(text[i]);
        const size_t length = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
        bool good = length && i + length <= text.size();
        for (size_t k = 1; good && k < length; ++k) good = (static_cast<unsigned char>(text[i + k]) & 0xC0) == 0x80;
        if (good && length > 2) { // Overlong forms, surrogates and values past the end of Unicode
            const auto next = static_cast<unsigned char>(text[i + 1]);
            good = !((c == 0xE0 && next < 0xA0) || (c == 0xED && next > 0x9F) || (c == 0xF0 && next < 0x90) || (c == 0xF4 && next > 0x8F));
        }
        if (good) out.append(text, i, length);
        else out += "\xEF\xBF\xBD"; // The replacement character
        i += good ? length : 1;
    }
    return out;
}

} // namespace msn::msnp8
