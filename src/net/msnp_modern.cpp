#include "msnp_modern.h"
#include "message_text.h"
#include "msn_object.h"

#include <cstdlib>
#include <sstream>

namespace msn::modern {

namespace {

std::string xml_escape(const std::string &s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out.push_back(c);
    }
    return out;
}

void put_utf8(std::string &out, unsigned long code) {
    if (code < 0x80) {
        out += static_cast<char>(code);
        return;
    }
    const int more = code < 0x800 ? 1 : code < 0x10000 ? 2 : 3;
    out += static_cast<char>((0xFFu << (7 - more)) | (code >> (6 * more)));
    for (int i = more - 1; i >= 0; --i) out += static_cast<char>(0x80 | ((code >> (6 * i)) & 0x3F));
}

std::string xml_unescape(const std::string &s) {
    static const struct { const char *name; char text; } kNamed[] = {
        {"amp", '&'}, {"lt", '<'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''}};
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        const size_t end = s[i] == '&' ? s.find(';', i) : std::string::npos;
        if (end == std::string::npos || end - i > 10) {
            out.push_back(s[i]);
            continue;
        }
        const std::string name = s.substr(i + 1, end - i - 1);
        const size_t before = out.size();
        for (const auto &known : kNamed)
            if (name == known.name) out.push_back(known.text);
        if (name.size() > 1 && name[0] == '#') { // &#33; or &#x21;
            const bool hex = name[1] == 'x' || name[1] == 'X';
            const std::string digits = name.substr(hex ? 2 : 1);
            const bool good = !digits.empty() &&
                              digits.find_first_not_of(hex ? "0123456789abcdefABCDEF" : "0123456789") == std::string::npos;
            const unsigned long code = good ? std::strtoul(digits.c_str(), nullptr, hex ? 16 : 10) : 0;
            if (code > 0 && code < 0x110000 && (code < 0xD800 || code > 0xDFFF)) put_utf8(out, code);
        }
        if (out.size() == before) out.push_back('&'); // Not a reference after all
        else i = end;
    }
    return out;
}

std::string extract_tag(const std::string &xml, const std::string &tag, size_t startPos = 0, size_t *nextPos = nullptr) {
    const std::string open = "<" + tag;
    size_t p = xml.find(open, startPos);
    // The name ends there, so that <MD> is not taken for <M>
    while (p != std::string::npos && xml.find_first_of(" \t\r\n/>", p + open.size()) != p + open.size())
        p = xml.find(open, p + 1);
    if (p == std::string::npos) return {};
    size_t gt = xml.find('>', p + open.size());
    if (gt == std::string::npos) return {};
    if (gt > 0 && xml[gt - 1] == '/') {
        if (nextPos) *nextPos = gt + 1;
        return {};
    }
    std::string close = "</" + tag + ">";
    size_t end = xml.find(close, gt + 1);
    if (end == std::string::npos) return {};
    if (nextPos) *nextPos = end + close.size();
    return xml_unescape(xml.substr(gt + 1, end - (gt + 1)));
}

} // namespace

// --- 1. UUX / UBX ---

std::string format_current_media_music(const std::string &artist,
                                       const std::string &title,
                                       const std::string &album,
                                       bool enabled) {
    return "\\0Music\\0" + std::string(enabled ? "1" : "0") +
           "\\0{0} - {1}\\0" + title + "\\0" + artist + "\\0" + album + "\\0\\0";
}

std::string serialize_uux_payload(const PersonalStatusData &data) {
    std::string xml = "<Data><PSM>" + xml_escape(data.psm) + "</PSM>"
                      "<CurrentMedia>" + xml_escape(data.currentMedia) + "</CurrentMedia>";
    if (!data.machineGuid.empty()) {
        xml += "<MachineGuid>" + xml_escape(data.machineGuid) + "</MachineGuid>";
    }
    if (!data.sceneMsnObj.empty()) {
        xml += "<Scene>" + xml_escape(data.sceneMsnObj) + "</Scene>";
    }
    xml += "</Data>";
    return xml;
}

bool parse_ubx_payload(const std::string &xml, PersonalStatusData &out) {
    if (xml.find("<Data") == std::string::npos) return false;
    out.psm          = extract_tag(xml, "PSM");
    out.currentMedia = extract_tag(xml, "CurrentMedia");
    out.machineGuid  = extract_tag(xml, "MachineGuid");
    out.sceneMsnObj  = extract_tag(xml, "Scene");
    return true;
}

std::string format_uux_command(uint32_t trid, const PersonalStatusData &data) {
    std::string payload = serialize_uux_payload(data);
    return "UUX " + std::to_string(trid) + " " + std::to_string(payload.size()) + "\r\n" + payload;
}

// --- 2. Switchboard Nudge / Wink / Emoticon MIME ---

std::string build_nudge_mime() {
    return "MIME-Version: 1.0\r\n"
           "Content-Type: text/x-msnmsgr-datacast\r\n\r\n"
           "ID: 1\r\n\r\n";
}

bool is_nudge_mime(const std::string &mimeBody) {
    msn::msnp8::MimeMessage outer{}, inner{};
    if (!msn::msnp8::parse_mime_payload(mimeBody, outer) ||
        msn::msnp8::content_type(outer) != "text/x-msnmsgr-datacast" ||
        !msn::msnp8::parse_mime_payload(outer.body + "\r\n\r\n", inner)) return false;
    const std::string *id = msn::msnp8::find_header(inner, "ID");
    return id && *id == "1";
}

std::string build_wink_mime(const std::string &winkMsnObjectXml) {
    return "MIME-Version: 1.0\r\n"
           "Content-Type: text/x-msnmsgr-datacast\r\n\r\n"
           "ID: 2\r\n"
           "Data: " + winkMsnObjectXml + "\r\n\r\n";
}

std::string build_custom_emoticon_mime(const std::string &shortcut, const std::string &msnObjectXml) {
    return "MIME-Version: 1.0\r\n"
           "Content-Type: text/x-mms-emoticon\r\n\r\n" +
           shortcut + "\t" + msnObjectXml + "\t";
}

// --- 3. SOAP Passport 3.0 RPS / SSO ---

std::string build_soap_rps_request(const std::string &email,
                                   const std::string &password,
                                   const std::string &policyNonce) {
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
           "<Envelope xmlns=\"http://schemas.xmlsoap.org/soap/envelope/\" "
           "xmlns:wsse=\"http://schemas.xmlsoap.org/ws/2003/06/secext\" "
           "xmlns:wst=\"http://schemas.xmlsoap.org/ws/2004/04/trust\" "
           "xmlns:wsa=\"http://schemas.xmlsoap.org/ws/2004/03/addressing\">"
           "<Header>"
           "<wsse:Security><wsse:UsernameToken Id=\"user\">"
           "<wsse:Username>" + xml_escape(email) + "</wsse:Username>"
           "<wsse:Password>" + xml_escape(password) + "</wsse:Password>"
           "</wsse:UsernameToken></wsse:Security>"
           "</Header>"
           "<Body><ps:RequestMultipleSecurityTokens xmlns:ps=\"http://schemas.microsoft.com/Passport/SoapServices/PPCRL\" Id=\"RSTS\">"
           "<wst:RequestSecurityToken Id=\"RST0\">"
           "<wst:RequestType>http://schemas.xmlsoap.org/ws/2004/04/security/trust/Issue</wst:RequestType>"
           "<wsp:AppliesTo xmlns:wsp=\"http://schemas.xmlsoap.org/ws/2002/12/policy\">"
           "<wsa:EndpointReference><wsa:Address>messengerclear.live.com</wsa:Address></wsa:EndpointReference>"
           "</wsp:AppliesTo>"
           "<wsse:PolicyReference URI=\"" + xml_escape(policyNonce) + "\"/>"
           "</wst:RequestSecurityToken>"
           "</ps:RequestMultipleSecurityTokens></Body></Envelope>";
}

bool parse_soap_rps_response(const std::string &soapXml, std::vector<RpsSecurityToken> &tokens) {
    tokens.clear();
    size_t pos = 0;
    while (true) {
        size_t next = 0;
        std::string block = extract_tag(soapXml, "wst:RequestSecurityTokenResponse", pos, &next);
        if (block.empty() && next == 0) {
            block = extract_tag(soapXml, "RequestSecurityTokenResponse", pos, &next);
            if (block.empty() && next == 0) break;
        }
        RpsSecurityToken tok{};
        tok.targetDomain = extract_tag(block, "wsa:Address");
        if (tok.targetDomain.empty()) tok.targetDomain = extract_tag(block, "Address");
        tok.binaryToken  = extract_tag(block, "wsse:BinarySecurityToken");
        if (tok.binaryToken.empty()) tok.binaryToken = extract_tag(block, "BinarySecurityToken");
        tok.binarySecret = extract_tag(block, "wst:BinarySecret");
        if (tok.binarySecret.empty()) tok.binarySecret = extract_tag(block, "BinarySecret");
        if (!tok.binaryToken.empty()) tokens.push_back(std::move(tok));
        pos = next;
    }
    return !tokens.empty();
}

std::string format_usr_sso_init(uint32_t trid, const std::string &email) {
    return "USR " + std::to_string(trid) + " SSO I " + email + "\r\n";
}

std::string format_usr_sso_ticket(uint32_t trid, const std::string &ticket, const std::string &proofBase64) {
    return "USR " + std::to_string(trid) + " SSO S " + ticket + " " + proofBase64 + "\r\n";
}

// --- 4. SOAP Contact List & OIM ---

std::string build_ab_findall_soap(const std::string &ticketToken) {
    return "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
           "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">"
           "<soap:Header><ABAuthHeader xmlns=\"http://www.msn.com/webservices/AddressBook\">"
           "<ManagedGroupRequest>false</ManagedGroupRequest>"
           "<TicketToken>" + xml_escape(ticketToken) + "</TicketToken>"
           "</ABAuthHeader></soap:Header>"
           "<soap:Body><ABFindAll xmlns=\"http://www.msn.com/webservices/AddressBook\">"
           "<abId>00000000-0000-0000-0000-000000000000</abId>"
           "<abView>Full</abView><deltasOnly>false</deltasOnly>"
           "</ABFindAll></soap:Body></soap:Envelope>";
}

bool parse_ab_findall_response(const std::string &soapXml, std::vector<SoapContact> &out) {
    out.clear();
    size_t pos = 0;
    while (true) {
        size_t next = 0;
        std::string c = extract_tag(soapXml, "Contact", pos, &next);
        if (c.empty() && next == 0) break;
        SoapContact sc{};
        sc.guid        = extract_tag(c, "contactId");
        sc.passport    = extract_tag(c, "passportName");
        sc.displayName = extract_tag(c, "displayName");
        sc.isMessengerUser = (extract_tag(c, "isMessengerUser") != "false");
        if (!sc.passport.empty()) out.push_back(std::move(sc));
        pos = next;
    }
    return !out.empty();
}

std::string build_oim_store_soap(const std::string &ticketToken,
                                 const std::string &fromEmail,
                                 const std::string &toEmail,
                                 const std::string &textUtf8) {
    std::string b64Body = msn::obj::base64_encode(textUtf8);
    return "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
           "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">"
           "<soap:Header>"
           "<From memberName=\"" + xml_escape(fromEmail) + "\" xmlns=\"http://messenger.msn.com/ws/2004/09/oim/\"/>"
           "<To memberName=\"" + xml_escape(toEmail) + "\" xmlns=\"http://messenger.msn.com/ws/2004/09/oim/\"/>"
           "<Ticket passport=\"" + xml_escape(ticketToken) + "\" xmlns=\"http://messenger.msn.com/ws/2004/09/oim/\"/>"
           "</soap:Header>"
           "<soap:Body><MessageType xmlns=\"http://messenger.msn.com/ws/2004/09/oim/\">text</MessageType>"
           "<Content xmlns=\"http://messenger.msn.com/ws/2004/09/oim/\">" + b64Body + "</Content>"
           "</soap:Body></soap:Envelope>";
}

bool parse_oim_maildata_xml(const std::string &mailDataXml, std::vector<OfflineMessage> &out) {
    out.clear();
    size_t pos = 0;
    while (true) {
        size_t next = 0;
        std::string m = extract_tag(mailDataXml, "M", pos, &next);
        if (m.empty() && next == 0) break;
        OfflineMessage om{};
        om.id           = extract_tag(m, "I");
        om.fromEmail    = extract_tag(m, "E");
        om.friendlyName = extract_tag(m, "N");
        om.timestamp    = extract_tag(m, "RT");
        om.text         = extract_tag(m, "T");
        if (!om.fromEmail.empty()) out.push_back(std::move(om));
        pos = next;
    }
    return !out.empty();
}

// --- 5. MPOP (Multiple Points of Presence) ---

std::string format_mpop_address(const std::string &account, const std::string &machineGuid) {
    if (machineGuid.empty()) return account;
    return account + ";" + machineGuid;
}

bool parse_mpop_address(const std::string &addr, std::string &account, std::string &machineGuid) {
    size_t semi = addr.find(';');
    if (semi == std::string::npos) {
        account = addr;
        machineGuid.clear();
        return !account.empty();
    }
    account = addr.substr(0, semi);
    machineGuid = addr.substr(semi + 1);
    return !account.empty() && !machineGuid.empty();
}

std::string format_uux_endpoint_data(uint32_t trid, const std::string &friendlyPlace, uint32_t capabilities) {
    std::string payload =
        "<EndpointData><Capabilities>" + std::to_string(capabilities) + ":0</Capabilities></EndpointData>"
        "<PrivateEndpointData><EpName>" + xml_escape(friendlyPlace) + "</EpName>"
        "<Idle>false</Idle><ClientType>1</ClientType><State>NLN</State></PrivateEndpointData>";
    return "UUX " + std::to_string(trid) + " " + std::to_string(payload.size()) + "\r\n" + payload;
}

} // namespace msn::modern
