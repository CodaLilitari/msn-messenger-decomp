#pragma once

#ifdef _WIN32
#include <string>
#include "passport_twn.h"

namespace msn::passport {

// Modern TLS 1.2/1.3 WinHTTP implementation of CPassportLogin (replaces 2002 IE6 WinINet/SSLv3).
// Compatible with Escargot's Passport 1.4 Tweener endpoint on Windows 10/11.
TwnAuthResult win32_tweener_authenticate(const std::string &nexusUrl,
                                         const std::string &email,
                                         const std::string &password,
                                         const std::string &twnChallenge);

} // namespace msn::passport
#endif
