#ifdef _WIN32
#include "win32_passport_http.h"

#include <windows.h>
#include <winhttp.h>

#include <vector>

namespace msn::passport {

namespace {

std::wstring Utf8ToWide(const std::string &s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, NULL, 0);
    if (n <= 1) return {};
    std::wstring w(static_cast<size_t>(n - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n - 1);
    return w;
}

std::string WideToUtf8(const std::wstring &w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, NULL, 0, NULL, NULL);
    if (n <= 1) return {};
    std::string s(static_cast<size_t>(n - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n - 1, NULL, NULL);
    return s;
}

std::string QueryHeaderUtf8(HINTERNET hReq, const wchar_t *headerName) {
    DWORD cb = 0;
    WinHttpQueryHeaders(hReq, WINHTTP_QUERY_CUSTOM, headerName, WINHTTP_NO_OUTPUT_BUFFER, &cb, WINHTTP_NO_HEADER_INDEX);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || cb == 0) return {};
    std::wstring buf(cb / sizeof(wchar_t), L'\0');
    if (!WinHttpQueryHeaders(hReq, WINHTTP_QUERY_CUSTOM, headerName, &buf[0], &cb, WINHTTP_NO_HEADER_INDEX)) {
        return {};
    }
    while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
    return WideToUtf8(buf);
}

bool HttpGetHeaders(HINTERNET hSession,
                    const std::string &url,
                    const std::string &extraHeaders,
                    DWORD &outStatus,
                    std::string &outPassportUrls,
                    std::string &outAuthInfo,
                    std::string &outLocation) {
    std::wstring wurl = Utf8ToWide(url);
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {0};
    wchar_t path[1024] = {0};
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(wurl.c_str(), 0, 0, &uc)) return false;

    HINTERNET hConn = WinHttpConnect(hSession, host, uc.nPort, 0);
    if (!hConn) return false;

    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET hReq = WinHttpOpenRequest(hConn, L"GET", path, NULL, WINHTTP_NO_REFERER,
                                        WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!hReq) {
        WinHttpCloseHandle(hConn);
        return false;
    }

    // Handle 302 redirects manually so Passport1.4 Authorization header is preserved
    DWORD disableRedir = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    WinHttpSetOption(hReq, WINHTTP_OPTION_REDIRECT_POLICY, &disableRedir, sizeof(disableRedir));

    std::wstring wextra = Utf8ToWide(extraHeaders);
    BOOL ok = WinHttpSendRequest(
        hReq,
        wextra.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : wextra.c_str(),
        wextra.empty() ? 0 : static_cast<DWORD>(wextra.size()),
        WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) {
        ok = WinHttpReceiveResponse(hReq, NULL);
    }

    if (ok) {
        DWORD statusSize = sizeof(outStatus);
        WinHttpQueryHeaders(hReq, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &outStatus, &statusSize, WINHTTP_NO_HEADER_INDEX);
        outPassportUrls = QueryHeaderUtf8(hReq, L"PassportURLs");
        outAuthInfo     = QueryHeaderUtf8(hReq, L"Authentication-Info");
        outLocation     = QueryHeaderUtf8(hReq, L"Location");
    }

    WinHttpCloseHandle(hReq);
    WinHttpCloseHandle(hConn);
    return ok != FALSE;
}

} // namespace

TwnAuthResult win32_tweener_authenticate(const std::string &nexusUrl,
                                         const std::string &email,
                                         const std::string &password,
                                         const std::string &twnChallenge) {
    TwnAuthResult out{};
    HINTERNET hSession = WinHttpOpen(L"MSMSGS", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) {
        out.errorDetail = "WinHttpOpen failed";
        return out;
    }

    DWORD status = 0;
    std::string ppUrls, authInfo, location;
    if (!HttpGetHeaders(hSession, nexusUrl, "", status, ppUrls, authInfo, location)) {
        WinHttpCloseHandle(hSession);
        out.errorDetail = "Nexus request failed";
        return out;
    }

    auto daLogin = parse_nexus_dalogin(ppUrls);
    if (!daLogin) {
        WinHttpCloseHandle(hSession);
        out.errorDetail = "Missing DALogin in PassportURLs";
        return out;
    }

    std::string authHdr = "Authorization: " + build_passport14_auth_header(email, password, twnChallenge) + "\r\n";
    std::string target = *daLogin;

    for (int hops = 0; hops < 4; ++hops) {
        status = 0;
        ppUrls.clear(); authInfo.clear(); location.clear();
        if (!HttpGetHeaders(hSession, target, authHdr, status, ppUrls, authInfo, location)) {
            out.errorDetail = "DALogin request failed";
            break;
        }
        if (status == 200) {
            out = parse_authentication_info(authInfo);
            break;
        }
        if (status == 302 && !location.empty()) {
            target = location;
            continue;
        }
        out.errorDetail = "HTTP " + std::to_string(status);
        break;
    }

    WinHttpCloseHandle(hSession);
    return out;
}

} // namespace msn::passport
#endif
