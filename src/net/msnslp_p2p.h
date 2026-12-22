#pragma once
// Clean-room MSNP2P v1 / MSNSLP/1.0 peer-to-peer transfer layer (MSN 6.0–WLM 2009+).
// Mirrors retail RTTI classes: CP2PEUFBase, IMsgrIMSessionP2P, CSWBNet::SBP2PData.

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace msn::p2p {

inline constexpr const char *kEufDisplayPicture = "{A4268EEC-FEC5-49E5-95C3-F126696BDBF6}";
inline constexpr const char *kEufFileTransfer   = "{5D3E02AB-6190-11D3-BBBB-00C04F795683}";
inline constexpr const char *kEufWink           = "{5E288469-7693-4B64-A8DC-C56648E4397D}";

enum P2PFlags : uint32_t {
    kFlagNone      = 0x00000000u,
    kFlagAck       = 0x00000002u,
    kFlagError     = 0x00000008u,
    kFlagData      = 0x00000020u,
    kFlagFileData  = 0x01000030u,
};

// Exact 48-byte MSNP2P v1 binary header (little-endian wire layout)
struct P2PHeader {
    uint32_t sessionId = 0;
    uint32_t identifier = 0;
    uint64_t offset = 0;
    uint64_t totalSize = 0;
    uint32_t messageLength = 0;
    uint32_t flags = 0;
    uint32_t ackId = 0;
    uint32_t ackUniqueId = 0;
    uint64_t ackDataSize = 0;
};

struct P2PPacket {
    P2PHeader header{};
    std::vector<uint8_t> payload;
    uint32_t footerAppId = 0; // Big-endian 4-byte footer (0 = signaling, 1 = MSNObject, 2 = FileTransfer)
};

// Encode/decode 48-byte header + payload + 4-byte big-endian footer
std::vector<uint8_t> encode_p2p_packet(const P2PPacket &pkt);
bool decode_p2p_packet(const uint8_t *data, size_t len, P2PPacket &out);

// Wrap/unwrap inside an MSNP Switchboard application/x-msnmsgrp2p MIME MSG
std::string wrap_switchboard_p2p_mime(const std::string &destEmail, const std::vector<uint8_t> &rawP2P);
bool unwrap_switchboard_p2p_mime(const std::string &mimeBody, std::string &destEmail, std::vector<uint8_t> &rawP2P);

// MSNSLP/1.0 signaling message builders & parser
struct SlpMessage {
    std::string startLine; // e.g., "INVITE MSNMSGR:user@host MSNSLP/1.0" or "MSNSLP/1.0 200 OK"
    std::string to;
    std::string from;
    std::string branch;
    std::string callId;
    uint32_t cseq = 0;
    std::string contentType;
    std::string body;
};

std::string build_slp_invite_msnobj(const std::string &toEmail,
                                    const std::string &fromEmail,
                                    const std::string &branchGuid,
                                    const std::string &callIdGuid,
                                    uint32_t sessionId,
                                    uint32_t appId,
                                    const std::string &eufGuid,
                                    const std::string &contextBase64);

std::string build_slp_200_ok(const std::string &toEmail,
                             const std::string &fromEmail,
                             const std::string &branchGuid,
                             const std::string &callIdGuid,
                             uint32_t sessionId);

std::string build_slp_bye(const std::string &toEmail,
                          const std::string &fromEmail,
                          const std::string &branchGuid,
                          const std::string &callIdGuid);

bool parse_slp_message(const std::string &rawSlp, SlpMessage &out);

// Build a P2P Ack packet for a received packet
P2PPacket make_p2p_ack(const P2PHeader &received, uint32_t localId);

// Split an arbitrary binary blob into <= maxChunk (1202-byte Switchboard limit) P2P packets
std::vector<P2PPacket> chunk_p2p_data(uint32_t sessionId,
                                      uint32_t baseIdentifier,
                                      uint32_t flags,
                                      uint32_t footerAppId,
                                      const std::vector<uint8_t> &data,
                                      size_t maxChunk = 1202);

// Puts the parts of one transfer together, in any order. Parts that do not fit the transfer are ignored, and
// a part that arrives twice counts once.
class P2PReassembler {
public:
    // Everything is held in memory, and the sender names the size, so there is a limit. Pictures and winks are
    // far smaller. A file of any size should be written to disk instead.
    static constexpr size_t kMostBytes = 16 * 1024 * 1024;
    void feed(const P2PPacket &pkt);
    bool complete() const {
        return parts_.size() == 1 && parts_.begin()->first == 0 && parts_.begin()->second == totalSize_;
    }
    const std::vector<uint8_t> &data() const { return buffer_; }
    uint64_t total_size() const { return totalSize_; }

private:
    uint64_t totalSize_ = 0;
    std::map<uint64_t, uint64_t> parts_; // First byte and end of every stretch that has arrived
    std::vector<uint8_t> buffer_;
};

} // namespace msn::p2p
