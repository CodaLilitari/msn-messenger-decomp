#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace msn::msnftp {

// Reconstructed from CFTNet / CFTConnection in msnmsgr.exe 5.0.0540
// Verified wire strings: "MSNFTP", "VER MSNFTP", "FIL ", "TFR", "CCL", "text/x-msmsgsinvite; charset=UTF-8"
static constexpr const char *kFileTransferGuid = "{5D3E02AB-6190-11d3-BBBB-00C04F795683}";
static constexpr uint16_t    kDefaultFtpPort   = 6891;
static constexpr uint32_t    kByeSuccessCode   = 16777989u;
static constexpr size_t      kMaxChunkSize     = 2045; // classic MSNFTP 2048-byte frame (3-byte header + 2045 data)

struct FileTransferInvite {
    std::string command;     // INVITE | ACCEPT | CANCEL
    uint32_t    cookie = 0;  // Invitation-Cookie
    std::string filename;    // Application-File, as the sender wrote it. Do not use it as a path.
    uint64_t    fileSize = 0;// Application-FileSize
    std::string ipAddress;   // IP-Address (in ACCEPT response)
    uint16_t    port = kDefaultFtpPort;
    uint32_t    authCookie = 0;
};

struct FtpChunk {
    bool cancelled = false; // byte 0 == 0x01
    std::vector<uint8_t> data;
};

// Build/parse Switchboard `text/x-msmsgsinvite` payload for MSNFTP
std::string build_invite_mime(const FileTransferInvite &inv);
bool parse_invite_mime(const std::string &mimePayload, FileTransferInvite &out);

// MSNFTP TCP control lines
std::string format_ver();
std::string format_usr(const std::string &passport, uint32_t authCookie);
std::string format_fil(uint64_t fileSize);
std::string format_tfr();
std::string format_ccl();
std::string format_bye(uint32_t code = kByeSuccessCode);

// 3-byte MSNFTP binary data chunk framing: [flag:1][len_lo:1][len_hi:1][payload...]
std::vector<uint8_t> encode_ftp_chunk(const uint8_t *data, size_t len, bool cancel = false);
bool decode_ftp_chunk(const uint8_t *buf, size_t len, FtpChunk &out, size_t *outConsumed = nullptr);

} // namespace msn::msnftp
