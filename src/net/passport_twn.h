#pragma once

#include <optional>
#include <string>

namespace msn::passport {

// Reconstructed from CPassportLogin strings in msnmsgr.exe 5.0.0540:
//   - Nexus URL: https://nexus.passport.com/rdr/pprdr.asp
//   - PassportURLs header: DALogin=...
//   - Authorization header:
//       Passport1.4 OrgVerb=GET,OrgURL=http%3A%2F%2Fmessenger%2Emsn%2Ecom,sign-in=<enc>,pwd=<enc>,<challenge>
//   - Authentication-Info header:
//       Passport1.4 da-status=success,from-PP='<ticket>'

struct TwnAuthResult {
    bool success = false;
    bool redirect = false;
    bool refused = false;    // The name or password was not accepted
    std::string ticket;      // from-PP='...'
    std::string redirectUrl; // Location header on HTTP 302
    std::string errorDetail;
};

std::string url_encode_passport(const std::string &raw);
std::string url_decode(const std::string &encoded);

// Extract DALogin URL from the HTTP `PassportURLs:` header returned by Nexus.
std::optional<std::string> parse_nexus_dalogin(const std::string &passportUrlsHeader);

// Build exact Passport 1.4 Authorization header value (verified verbatim in msnmsgr.exe 5.0.0540).
std::string build_passport14_auth_header(const std::string &email,
                                         const std::string &password,
                                         const std::string &twnChallenge);

// Parse `Authentication-Info:` response header from the Passport Login Server (or Escargot Tweener).
TwnAuthResult parse_authentication_info(const std::string &authInfoHeader);

} // namespace msn::passport
