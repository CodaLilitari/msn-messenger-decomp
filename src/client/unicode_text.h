#pragma once

// Names and messages are UTF-8 inside the client and UTF-16 at the windows.
#include <windows.h>
#include <string>

namespace messenger {

inline std::wstring wide(const std::string &text) {
    int n=MultiByteToWideChar(CP_UTF8,0,text.data(),int(text.size()),nullptr,0);
    std::wstring out(size_t(n>0 ? n : 0),L'\0');
    if (n>0) MultiByteToWideChar(CP_UTF8,0,text.data(),int(text.size()),&out[0],n);
    return out;
}

inline std::string narrow(const std::wstring &text) {
    int n=WideCharToMultiByte(CP_UTF8,0,text.data(),int(text.size()),nullptr,0,nullptr,nullptr);
    std::string out(size_t(n>0 ? n : 0),'\0');
    if (n>0) WideCharToMultiByte(CP_UTF8,0,text.data(),int(text.size()),&out[0],n,nullptr,nullptr);
    return out;
}

inline std::string windowText(HWND w) {
    std::wstring text(size_t(GetWindowTextLengthW(w))+1,L'\0');
    text.resize(size_t(GetWindowTextW(w,&text[0],int(text.size()))));
    return narrow(text);
}

inline std::string trimmed(const std::string &text) {
    auto from=text.find_first_not_of(" \t\r\n");
    return from==std::string::npos ? "" : text.substr(from,text.find_last_not_of(" \t\r\n")-from+1);
}
} // namespace messenger
