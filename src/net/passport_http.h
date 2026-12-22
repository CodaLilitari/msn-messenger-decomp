#pragma once
// Ask a Passport server for a sign-in ticket, the way MSN Messenger 5.0 does: a "nexus" page names the
// login page, and the login page checks the name and password.
//
// Windows uses WinHTTP, which checks certificates and speaks current TLS. Other systems have no TLS
// here, so only http addresses work there. That is enough for a private server on the same computer.

#include <atomic>
#include <cstdint>
#include <string>

#include "passport_twn.h"

namespace msn::passport {

struct WebAddress {
    bool secure = true;
    std::string host;
    uint16_t port = 443;
    std::string path = "/"; // With the query
};

// Accepts http:// and https:// addresses made of printable ASCII.
bool parse_web_address(const std::string &text, WebAddress &out);

struct TicketRequest {
    std::string nexusUrl;  // Such as https://nexus.passport.com/rdr/pprdr.asp
    std::string email, password;
    std::string challenge; // From USR TWN S
    int timeoutMs = 20000;
    const std::atomic<bool> *cancel = nullptr;
};

// Blocks until there is an answer. The password goes only to the login page the nexus names, and never
// over plain http when the nexus address is https. On failure `errorDetail` holds a sentence for the
// user, and `refused` tells a wrong name or password from a connection problem.
TwnAuthResult request_ticket(const TicketRequest &request);

} // namespace msn::passport
