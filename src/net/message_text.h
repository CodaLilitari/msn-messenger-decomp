#pragma once
// The parts of a conversation message: MIME headers, the sender's font and the text.

#include <cstdint>
#include <string>

#include "msnp8.h"

namespace msn::msnp8 {

// "X-MMS-IM-Format: FN=MS%20Shell%20Dlg; EF=BI; CO=ff; CS=0; PF=22". The retail client writes it with
// "FN=%s; EF=%s; CO=%lx; CS=%x; PF=%x" (0x004434E8).
struct MessageStyle {
    std::string font = "Microsoft Sans Serif"; // UTF-8
    bool bold = false, italic = false, underline = false, strikeout = false;
    uint32_t color = 0; // 0x00BBGGRR, the same as a Windows COLORREF
    unsigned charset = 0, pitch = 0x22;
};

MessageStyle read_style(const std::string &format);
std::string write_style(const MessageStyle &style);

// Header names are compared without regard to case. Null when the header is missing.
const std::string *find_header(const MimeMessage &message, const std::string &name);
// "text/plain" for "Text/Plain; charset=UTF-8". Empty when there is no such header.
std::string content_type(const MimeMessage &message);

// Payloads for MSG. Line breaks in `text` may be \n, \r or \r\n.
std::string build_text_message(const std::string &text, const MessageStyle &style);
std::string build_typing_message(const std::string &address);

// Longest payload a conversation server accepts. A longer one ends the conversation.
static constexpr size_t kMaxMessage = 1664;
// The retail client stops typing after this many characters. With any font name that always fits.
static constexpr size_t kMaxTyped = 400;

// UTF-8 without the parts that are not valid, which some programs refuse to show.
std::string clean_utf8(const std::string &text);

} // namespace msn::msnp8
