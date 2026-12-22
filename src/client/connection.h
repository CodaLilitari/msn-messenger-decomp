#pragma once

// Where Sign In connects. The server, the Passport address and the last sign-in name are remembered for
// this Windows user. Passwords never are.
#include "unicode_text.h"
#include "passport_http.h"
#include <algorithm>

namespace messenger {

struct Connection {
    std::string server;   // host[:port]. Without one the client stays an offline sample.
    std::string passport; // The web page that starts the password check. Empty means the usual one on that server.
    std::string account;

    bool online() const { return !server.empty(); }
    msn::msnp8::Endpoint endpoint() const {
        msn::msnp8::Endpoint where{};
        msn::msnp8::parse_endpoint(server,where);
        return where;
    }
    std::string passportUrl() const {
        if (!passport.empty()) return passport;
        const auto host=endpoint().host;
        return "https://"+(host.find(':')==std::string::npos ? host : "["+host+"]")+"/rdr/pprdr.asp";
    }

    static bool validServer(const std::string &text) {
        msn::msnp8::Endpoint where{};
        return msn::msnp8::parse_endpoint(text,where) && std::none_of(text.begin(),text.end(),[](char c) {
            return c<=32 || c>126 || strchr("/\\@\"",c);
        });
    }
    static bool validPassport(const std::string &text) {
        msn::passport::WebAddress where;
        return msn::passport::parse_web_address(text,where);
    }

    static constexpr const wchar_t *key=L"Software\\CodaLilitari\\ClassicClients\\MSN-5.0.0540";

    static std::string read(const wchar_t *path,const wchar_t *name) {
        wchar_t text[600]{};
        DWORD bytes=sizeof(text)-sizeof(wchar_t);
        if (RegGetValueW(HKEY_CURRENT_USER,path,name,RRF_RT_REG_SZ,nullptr,text,&bytes)!=ERROR_SUCCESS) return {};
        return narrow(text);
    }

    // An empty value removes the entry.
    static bool write(const wchar_t *name,const std::string &value) {
        HKEY handle=nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER,key,0,nullptr,0,KEY_SET_VALUE,nullptr,&handle,nullptr)!=ERROR_SUCCESS)
            return false;
        const auto text=wide(value);
        auto status=value.empty() ? RegDeleteValueW(handle,name) :
            RegSetValueExW(handle,name,0,REG_SZ,reinterpret_cast<const BYTE *>(text.c_str()),
                           DWORD((text.size()+1)*sizeof(wchar_t)));
        RegCloseKey(handle);
        return status==ERROR_SUCCESS || (value.empty() && status==ERROR_FILE_NOT_FOUND);
    }

    static Connection load() {
        Connection saved{read(key,L"Server"),read(key,L"Passport"),read(key,L"SignInName")};
        if (saved.server.empty()) {
            // The retail client's own setting, which people change to use it with another server.
            // Microsoft's servers closed in 2014, so an old hotmail.com value is no server.
            saved.server=read(L"Software\\Microsoft\\MSNMessenger",L"Server");
            const std::string dead="hotmail.com";
            const auto host=saved.endpoint().host;
            if (host.size()>=dead.size() && !host.compare(host.size()-dead.size(),dead.size(),dead)) saved.server.clear();
        }
        if (!validServer(saved.server)) saved.server.clear();
        if (!validPassport(saved.passport)) saved.passport.clear();
        return saved;
    }

    bool save() const { return write(L"Server",server) && write(L"Passport",passport); }
};
} // namespace messenger
