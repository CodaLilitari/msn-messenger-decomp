#pragma once
// Clean-room MSNP11–MSNP21 extensions:
// - UUX / UBX Personal Status Message (PSM) & "CurrentMedia" (Now Playing — 7.5 psmsong.dll+)
// - Switchboard Nudge (ID: 1), Wink, Voice Clip, and Custom Emoticon MIME codecs
// - SOAP Passport 3.0 RPS / SSO (MSNP15+ RST.srf / RequestMultipleSecurityTokens / USR SSO)
// - SOAP Address Book (ABFindAll / FindMembership) & Offline Instant Messaging (OIM — 8.5+)
// - MPOP (Multiple Points of Presence {MachineGUID}, UBN/UUN, Scenes, Circles — WLM 2009/2012)

#include <cstdint>
#include <string>
#include <vector>

namespace msn::modern {

// --- 1. UUX / UBX Personal Status Message & CurrentMedia (MSNP11–MSNP21) ---
struct PersonalStatusData {
    std::string psm;          // <PSM>...</PSM>
    std::string currentMedia; // <CurrentMedia>\0Music\01\0{0} - {1}\0Artist\0Title\0Album\0\0</CurrentMedia>
    std::string machineGuid;  // <MachineGuid>{...}</MachineGuid> (MSNP16/18+)
    std::string sceneMsnObj;  // <Scene>...</Scene> (WLM 2009+)
};

std::string format_current_media_music(const std::string &artist,
                                       const std::string &title,
                                       const std::string &album = "",
                                       bool enabled = true);
std::string serialize_uux_payload(const PersonalStatusData &data);
bool parse_ubx_payload(const std::string &xml, PersonalStatusData &out);
std::string format_uux_command(uint32_t trid, const PersonalStatusData &data);

// --- 2. Switchboard Nudge / Wink / Custom Emoticon MIME (MSNP10–MSNP18) ---
std::string build_nudge_mime();
bool is_nudge_mime(const std::string &mimeBody);
std::string build_wink_mime(const std::string &winkMsnObjectXml);
std::string build_custom_emoticon_mime(const std::string &shortcut, const std::string &msnObjectXml);

// --- 3. SOAP Passport 3.0 RPS / SSO (MSNP15+ — WLM 8.5 / 2009 / 2012) ---
struct RpsSecurityToken {
    std::string targetDomain; // e.g., "messengerclear.live.com" or "contacts.msn.com"
    std::string binaryToken;  // "t=...&p=..."
    std::string binarySecret; // Base64 key used for MBI_KEY_OLD proof
};

std::string build_soap_rps_request(const std::string &email,
                                   const std::string &password,
                                   const std::string &policyNonce = "MBI_KEY_OLD");
bool parse_soap_rps_response(const std::string &soapXml, std::vector<RpsSecurityToken> &tokens);
std::string format_usr_sso_init(uint32_t trid, const std::string &email);
std::string format_usr_sso_ticket(uint32_t trid, const std::string &ticket, const std::string &proofBase64);

// --- 4. SOAP Contact List (ABService) & Offline Instant Messaging (OIM — MSNP13+) ---
struct SoapContact {
    std::string passport;
    std::string displayName;
    std::string guid;
    bool isMessengerUser = true;
};

struct OfflineMessage {
    std::string id;
    std::string fromEmail;
    std::string friendlyName;
    std::string timestamp;
    std::string text;
};

std::string build_ab_findall_soap(const std::string &ticketToken);
bool parse_ab_findall_response(const std::string &soapXml, std::vector<SoapContact> &out);
std::string build_oim_store_soap(const std::string &ticketToken,
                                 const std::string &fromEmail,
                                 const std::string &toEmail,
                                 const std::string &textUtf8);
bool parse_oim_maildata_xml(const std::string &mailDataXml, std::vector<OfflineMessage> &out);

// --- 5. MPOP (Multiple Points of Presence — MSNP16 / MSNP18 / MSNP21) ---
struct MpopEndpoint {
    std::string account;     // e.g., "vespera@escargot.chat"
    std::string machineGuid; // e.g., "{7E5A9B10-1400-2009-8117-000000000001}"
    std::string friendlyName;
    uint32_t capabilities = 0;
};

std::string format_mpop_address(const std::string &account, const std::string &machineGuid);
bool parse_mpop_address(const std::string &addr, std::string &account, std::string &machineGuid);
std::string format_uux_endpoint_data(uint32_t trid, const std::string &friendlyPlace, uint32_t capabilities);

} // namespace msn::modern
