#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <winhttp.h>
#endif

#include "passport_http.h"
#include "tcp_stream.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace msn::passport {

namespace {

struct Response {
    int status = 0; // 0 when there was no usable answer
    std::string passportUrls, authenticationInfo, location;
    std::string problem;
};

#ifdef _WIN32
// Everything sent here is ASCII. parse_web_address() and the percent encoding see to that.
std::wstring wide(const std::string &text) { return {text.begin(), text.end()}; }

struct Handle {
    HINTERNET value;
    ~Handle() { if (value) WinHttpCloseHandle(value); }
};

std::string header(HINTERNET request, const wchar_t *name) {
    DWORD size = 0;
    WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, name, WINHTTP_NO_OUTPUT_BUFFER, &size, WINHTTP_NO_HEADER_INDEX);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || size < sizeof(wchar_t) || size > 65536) return {};
    std::wstring text(size / sizeof(wchar_t), L'\0');
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, name, &text[0], &size, WINHTTP_NO_HEADER_INDEX)) return {};
    std::string out;
    for (wchar_t c : text) {
        if (!c) break;
        out += c < 128 ? static_cast<char>(c) : '?';
    }
    return out;
}

std::string problem_text(DWORD error, const std::string &host) {
    switch (error) {
        case ERROR_WINHTTP_NAME_NOT_RESOLVED: return "The Passport server " + host + " could not be found.";
        case ERROR_WINHTTP_TIMEOUT: return "The Passport server " + host + " did not answer in time.";
        case ERROR_WINHTTP_SECURE_FAILURE:
            return "The certificate of the Passport server " + host + " could not be trusted, so nothing was sent.";
        case ERROR_WINHTTP_SECURE_CHANNEL_ERROR: // Wine reports untrusted certificates like this, too.
            return "A secure connection to the Passport server " + host + " was not possible, so nothing was sent.";
        default: return "The Passport server " + host + " could not be reached.";
    }
}

Response get(const WebAddress &where, const std::string &authorization, const TicketRequest &options) {
    Response out;
    Handle session{WinHttpOpen(L"MSMSGS", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                               WINHTTP_NO_PROXY_BYPASS, 0)};
    const int limit = options.timeoutMs;
    if (session.value) WinHttpSetTimeouts(session.value, limit, limit, limit, limit);
    Handle connection{session.value ? WinHttpConnect(session.value, wide(where.host).c_str(), where.port, 0) : nullptr};
    Handle request{connection.value ? WinHttpOpenRequest(connection.value, L"GET", wide(where.path).c_str(), nullptr,
                                                         WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                         where.secure ? WINHTTP_FLAG_SECURE : 0)
                                    : nullptr};
    if (request.value) {
        // Redirects are followed by request_ticket(), which checks each address before it sends anything.
        DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        DWORD off = WINHTTP_DISABLE_AUTHENTICATION | WINHTTP_DISABLE_COOKIES;
        WinHttpSetOption(request.value, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof(never));
        WinHttpSetOption(request.value, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof(off));
        const auto headers = authorization.empty() ? std::wstring() : wide("Authorization: " + authorization);
        if (WinHttpSendRequest(request.value, headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str(),
                               headers.empty() ? 0 : static_cast<DWORD>(-1), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
            WinHttpReceiveResponse(request.value, nullptr)) {
            DWORD status = 0, size = sizeof(status);
            WinHttpQueryHeaders(request.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
            out.status = static_cast<int>(status);
            out.passportUrls = header(request.value, L"PassportURLs");
            out.authenticationInfo = header(request.value, L"Authentication-Info");
            out.location = header(request.value, L"Location");
            return out;
        }
    }
    out.problem = problem_text(GetLastError(), where.host);
    return out;
}
#else
Response get(const WebAddress &where, const std::string &authorization, const TicketRequest &options) {
    Response out;
    if (where.secure) {
        out.problem = "This build cannot use https. Use the Windows client, or a private server with an http address.";
        return out;
    }
    msn::net::TcpStream stream;
    stream.set_timeout(options.timeoutMs);
    stream.set_cancel(options.cancel);
    if (!stream.connect(where.host, where.port)) {
        out.problem = "The Passport server " + where.host + " could not be reached.";
        return out;
    }
    const std::string host = where.host.find(':') == std::string::npos ? where.host : "[" + where.host + "]";
    std::string request = "GET " + where.path + " HTTP/1.1\r\nHost: " + host + ":" + std::to_string(where.port) +
                          "\r\nUser-Agent: MSMSGS\r\nConnection: close\r\n";
    if (!authorization.empty()) request += "Authorization: " + authorization + "\r\n";
    std::string head;
    if (!stream.send_all(request + "\r\n") || !stream.read_until("\r\n\r\n", 32768, head) || head.compare(0, 7, "HTTP/1.") != 0) {
        out.problem = "The Passport server " + where.host + " did not send a usable answer.";
        return out;
    }
    std::istringstream lines(head);
    std::string line;
    std::getline(lines, line);
    out.status = std::atoi(line.c_str() + std::min<size_t>(line.size(), 9));
    while (std::getline(lines, line)) {
        const size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string name = line.substr(0, colon), value = line.substr(colon + 1);
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t\r") + 1);
        if (name == "passporturls") out.passportUrls = value;
        if (name == "authentication-info") out.authenticationInfo = value;
        if (name == "location") out.location = value;
    }
    return out;
}
#endif

TwnAuthResult failure(const std::string &text, bool refused = false) {
    TwnAuthResult out;
    out.errorDetail = text;
    out.refused = refused;
    return out;
}

} // namespace

bool parse_web_address(const std::string &text, WebAddress &out) {
    if (std::any_of(text.begin(), text.end(), [](char c) { return c <= 32 || c > 126; })) return false;
    WebAddress where;
    size_t at;
    std::string scheme = text.substr(0, 8);
    std::transform(scheme.begin(), scheme.end(), scheme.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (scheme == "https://") {
        at = 8;
    } else if (scheme.compare(0, 7, "http://") == 0) {
        at = 7;
        where.secure = false;
        where.port = 80;
    } else {
        return false;
    }
    const size_t end = std::min(text.find_first_of("/?#", at), text.size());
    const std::string server = text.substr(at, end - at);
    msn::msnp8::Endpoint endpoint{};
    // A name before "@" would hide the real server.
    if (server.find('@') != std::string::npos || !msn::msnp8::parse_endpoint(server, endpoint, where.port)) return false;
    where.host = endpoint.host;
    where.port = endpoint.port;
    where.path = text.substr(end, text.find('#', end) - end);
    if (where.path.empty() || where.path[0] != '/') where.path.insert(0, "/");
    out = where;
    return true;
}

TwnAuthResult request_ticket(const TicketRequest &request) {
    WebAddress where;
    if (!parse_web_address(request.nexusUrl, where)) return failure("The Passport address is not a valid web address.");
    const bool secure = where.secure;
    auto cancelled = [&] { return request.cancel && request.cancel->load(); };

    Response answer = get(where, {}, request);
    if (!answer.status) return failure(answer.problem);
    auto login = parse_nexus_dalogin(answer.passportUrls);
    if (!login) return failure("The Passport address answered, but it does not name a sign-in page.");

    const std::string authorization = build_passport14_auth_header(request.email, request.password, request.challenge);
    std::string next = *login;
    for (int hop = 0; hop < 5; ++hop) {
        if (cancelled()) return failure("Cancelled.");
        if (!parse_web_address(next, where)) return failure("The Passport server named a page that cannot be used.");
        if (secure && !where.secure)
            return failure("The Passport server asked for the password without encryption, so it was not sent.");
        answer = get(where, authorization, request);
        if (!answer.status) return failure(answer.problem);
        if (answer.status == 200) {
            auto result = parse_authentication_info(answer.authenticationInfo);
            // The ticket goes into a command as one word.
            if (!result.success || result.ticket.empty() || std::any_of(result.ticket.begin(), result.ticket.end(), [](char c) { return c <= 32 || c > 126; }))
                result = failure("The Passport server did not send a sign-in ticket.");
            return result;
        }
        if (answer.status == 401 || answer.status == 403)
            return failure("The sign-in name or password was not accepted.", true);
        if (answer.status < 300 || answer.status > 399 || answer.location.empty())
            return failure("The Passport server reported a problem (HTTP " + std::to_string(answer.status) + ").");
        next = answer.location;
        // A redirect may leave out the server.
        if (next[0] == '/' && next.compare(0, 2, "//") != 0) {
            const std::string host = where.host.find(':') == std::string::npos ? where.host : "[" + where.host + "]";
            next = std::string(where.secure ? "https://" : "http://") + host + ":" + std::to_string(where.port) + next;
        }
    }
    return failure("The Passport server sent too many redirects.");
}

} // namespace msn::passport
