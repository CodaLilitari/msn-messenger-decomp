#pragma once
// Clean-room RFC 3174 SHA-1, Base64, and <msnobj> descriptor codec (MSNP9–MSNP21).
// Used for Display Pictures (Type 3), Custom Emoticons (Type 2), Backgrounds (Type 5),
// Dynamic Display Pictures (Type 7), Winks (Type 8), Voice Clips (Type 11), and Scenes (Type 12).

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace msn::obj {

enum class MsnObjectType : uint32_t {
    CustomEmoticon        = 2,
    DisplayPicture        = 3,
    Background            = 5,
    DynamicDisplayPicture = 7,
    Wink                  = 8,
    VoiceClip             = 11,
    Scene                 = 12,
};

struct MsnObject {
    std::string creator;
    uint32_t size = 0;
    MsnObjectType type = MsnObjectType::DisplayPicture;
    std::string location;
    std::string friendly = "AAA="; // Base64 UTF-16LE NUL
    std::string sha1d;             // Base64(SHA-1(payload bytes))
    std::string sha1c;             // Base64(SHA-1(canonical attribute string))
};

std::array<uint8_t, 20> sha1_digest(const uint8_t *data, size_t len);
std::array<uint8_t, 20> sha1_digest(const std::string &s);
std::string base64_encode(const uint8_t *data, size_t len);
std::string base64_encode(const std::string &s);
bool base64_decode(const std::string &b64, std::vector<uint8_t> &out);

// Build an MsnObject directly from raw asset bytes (computes SHA1D & SHA1C automatically)
MsnObject create_msn_object(const std::string &creator,
                            MsnObjectType type,
                            const std::string &location,
                            const std::vector<uint8_t> &payloadBytes,
                            const std::string &friendlyUtf8 = "");

std::string serialize_msn_object(const MsnObject &obj);
bool parse_msn_object(const std::string &xml, MsnObject &out);
bool verify_msn_object_sha1c(const MsnObject &obj);

} // namespace msn::obj
