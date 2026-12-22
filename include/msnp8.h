#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace msn::msnp8 {

// Constants verified directly from msnmsgr.exe 5.0.0540
static constexpr const char *kProtocolVersion   = "MSNP8";
static constexpr const char *kVerProtocols      = "MSNP8 CVR0";
static constexpr const char *kClientVersion     = "5.0.0540";
static constexpr const char *kDefaultLocaleHex  = "0x0409";
static constexpr const char *kDefaultHost       = "messenger.hotmail.com";
// Named by https://escargot.chat/connecting in December 2026. Nothing connects to it by default.
static constexpr const char *kEscargotHost      = "ds.escargot.nina.chat";
static constexpr uint16_t    kDefaultPort       = 1863;
static constexpr const char *kDefaultNexusUrl   = "https://nexus.passport.com/rdr/pprdr.asp";
static constexpr const char *kRegKeyMsn         = "Software\\Microsoft\\MSNMessenger";
static constexpr const char *kRegValServer      = "Server";

// Exact 4-byte little-endian ASCII FourCC encoding used by CMNSNet / CSWBNet
// (verified at msnmsgr.exe 0x004856AB: `push 0x20595251` == 'QRY ').
constexpr uint32_t make_fourcc(char c0, char c1, char c2, char c3 = ' ') {
    return static_cast<uint32_t>(static_cast<uint8_t>(c0)) |
           (static_cast<uint32_t>(static_cast<uint8_t>(c1)) << 8) |
           (static_cast<uint32_t>(static_cast<uint8_t>(c2)) << 16) |
           (static_cast<uint32_t>(static_cast<uint8_t>(c3)) << 24);
}

namespace cmd {
static constexpr uint32_t kVER = make_fourcc('V','E','R',' ');
static constexpr uint32_t kCVR = make_fourcc('C','V','R',' ');
static constexpr uint32_t kINF = make_fourcc('I','N','F',' ');
static constexpr uint32_t kUSR = make_fourcc('U','S','R',' ');
static constexpr uint32_t kXFR = make_fourcc('X','F','R',' ');
static constexpr uint32_t kCHG = make_fourcc('C','H','G',' ');
static constexpr uint32_t kNLN = make_fourcc('N','L','N',' ');
static constexpr uint32_t kFLN = make_fourcc('F','L','N',' ');
static constexpr uint32_t kILN = make_fourcc('I','L','N',' ');
static constexpr uint32_t kSYN = make_fourcc('S','Y','N',' ');
static constexpr uint32_t kLST = make_fourcc('L','S','T',' ');
static constexpr uint32_t kBLP = make_fourcc('B','L','P',' ');
static constexpr uint32_t kGTC = make_fourcc('G','T','C',' ');
static constexpr uint32_t kADG = make_fourcc('A','D','G',' ');
static constexpr uint32_t kRMG = make_fourcc('R','M','G',' ');
static constexpr uint32_t kREG = make_fourcc('R','E','G',' ');
static constexpr uint32_t kADD = make_fourcc('A','D','D',' ');
static constexpr uint32_t kREM = make_fourcc('R','E','M',' ');
static constexpr uint32_t kREA = make_fourcc('R','E','A',' ');
static constexpr uint32_t kBPR = make_fourcc('B','P','R',' ');
static constexpr uint32_t kPRP = make_fourcc('P','R','P',' ');
static constexpr uint32_t kRNG = make_fourcc('R','N','G',' ');
static constexpr uint32_t kCAL = make_fourcc('C','A','L',' ');
static constexpr uint32_t kANS = make_fourcc('A','N','S',' ');
static constexpr uint32_t kJOI = make_fourcc('J','O','I',' ');
static constexpr uint32_t kIRO = make_fourcc('I','R','O',' ');
static constexpr uint32_t kBYE = make_fourcc('B','Y','E',' ');
static constexpr uint32_t kMSG = make_fourcc('M','S','G',' ');
static constexpr uint32_t kACK = make_fourcc('A','C','K',' ');
static constexpr uint32_t kNAK = make_fourcc('N','A','K',' ');
static constexpr uint32_t kPNG = make_fourcc('P','N','G',' ');
static constexpr uint32_t kQNG = make_fourcc('Q','N','G',' ');
static constexpr uint32_t kCHL = make_fourcc('C','H','L',' ');
static constexpr uint32_t kQRY = make_fourcc('Q','R','Y',' ');
static constexpr uint32_t kURL = make_fourcc('U','R','L',' ');
static constexpr uint32_t kNOT = make_fourcc('N','O','T',' ');
static constexpr uint32_t kOUT = make_fourcc('O','U','T',' ');
static constexpr uint32_t kPAG = make_fourcc('P','A','G',' ');
// MSNP11–MSNP21 extensions (7.5 / 8.5 / WLM 2009 / WLM 2012)
static constexpr uint32_t kUUX = make_fourcc('U','U','X',' ');
static constexpr uint32_t kUBX = make_fourcc('U','B','X',' ');
static constexpr uint32_t kUBN = make_fourcc('U','B','N',' ');
static constexpr uint32_t kUUN = make_fourcc('U','U','N',' ');
static constexpr uint32_t kADL = make_fourcc('A','D','L',' ');
static constexpr uint32_t kRML = make_fourcc('R','M','L',' ');
static constexpr uint32_t kFQY = make_fourcc('F','Q','Y',' ');
static constexpr uint32_t kSBS = make_fourcc('S','B','S',' ');
static constexpr uint32_t kSDG = make_fourcc('S','D','G',' ');
static constexpr uint32_t kNFY = make_fourcc('N','F','Y',' ');
static constexpr uint32_t kPUT = make_fourcc('P','U','T',' ');
static constexpr uint32_t kDEL = make_fourcc('D','E','L',' ');
static constexpr uint32_t kGCF = make_fourcc('G','C','F',' ');
static constexpr uint32_t kIPG = make_fourcc('I','P','G',' ');
static constexpr uint32_t kUBM = make_fourcc('U','B','M',' ');
static constexpr uint32_t kUUM = make_fourcc('U','U','M',' ');
// One group of the contact list. Not among the FourCC constants found in the retail program.
static constexpr uint32_t kLSG = make_fourcc('L','S','G',' ');
} // namespace cmd

struct MsnpCommand {
    std::string verb;
    uint32_t fourcc = 0;
    std::vector<std::string> params;
    std::string payload; // non-empty for payload commands (MSG, NOT, QRY)
};

struct MimeMessage {
    std::map<std::string, std::string> headers;
    std::string body;
};

// Digits only, up to 4294967295. Signs, blanks and larger values are refused, and `out` is left alone.
bool read_number(const std::string &text, uint32_t &out);

struct Endpoint {
    std::string host = kDefaultHost;
    uint16_t port = kDefaultPort;
};

// Parse "host[:port]" server override string (as stored in HKCU\...\MSNMessenger\Server or XFR responses)
bool parse_endpoint(const std::string &spec, Endpoint &out, uint16_t defaultPort = kDefaultPort);

// Limits that keep a broken or hostile stream from filling memory. Real traffic is far smaller.
static constexpr size_t kMaxLine    = 16 * 1024;
static constexpr size_t kMaxPayload = 1024 * 1024;

enum class ReadResult { Command, Incomplete, Invalid };

// Take one command, with its payload if it has one, from the front of `stream`. `consumed` receives the
// number of bytes used. After Invalid the stream cannot be followed any further.
ReadResult read_command(const std::string &stream, MsnpCommand &out, size_t &consumed);

// The same for callers that do not need to tell "wait for more" from "never valid". Both return 0.
size_t parse_command(const std::string &stream, MsnpCommand &out);

// Format MSNP8 client commands (matching CMNSNet / CSWBNet wire formatting)
std::string format_ver(uint32_t trid);
std::string format_cvr(uint32_t trid, const std::string &localeHex = kDefaultLocaleHex,
                       const std::string &osType = "winnt", const std::string &osVer = "5.1",
                       const std::string &arch = "i386",
                       const std::string &signInName = "");
std::string format_usr_twn_init(uint32_t trid, const std::string &passportEmail);
std::string format_usr_twn_ticket(uint32_t trid, const std::string &ticket);
// The retail format is "%lu %s %d" (0x0045B73C). Servers ignore a status without the client's
// capability number, so it is always sent. MSN Messenger 5.0 without a camera has none to report.
std::string format_chg(uint32_t trid, const std::string &statusCode, uint32_t capabilities = 0);

// Binary-verified CMNSNet::SendQRY (msnmsgr.exe 0x004855D0..0x004856CF):
// Validates productId (1..64 bytes, no CR/LF) and digest (<= 256 bytes),
// formats "QRY <trid> <productId> <len>\r\n<digest>".
std::optional<std::string> format_qry(uint32_t trid, const std::string &productId, const std::string &digest);

// Switchboard MIME IM framing (Content-Type: text/plain; charset=UTF-8 + X-MMS-IM-Format)
std::string format_sb_im_msg(uint32_t trid, char ackMode, const std::string &text,
                             const std::string &fontName = "MS%20Sans%20Serif",
                             const std::string &effects = "",
                             const std::string &colorHex = "0");
bool parse_mime_payload(const std::string &payload, MimeMessage &out);

} // namespace msn::msnp8
