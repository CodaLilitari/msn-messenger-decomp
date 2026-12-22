#pragma once

// Opt-in, read-only compatibility with a specific locally owned release.
// Only the separate setup dialog remembers a path. This loader never exports files.
#include <windows.h>
#include <shellapi.h>
#include <wincrypt.h>
#include <objidl.h>
#include <gdiplus.h>
#include <string>
#include <memory>

namespace messenger {

struct Options {
    bool demo=false,preview=false,signon=false,check=false,explicitSource=false,builtIn=false;
    std::wstring artwork;
    std::wstring server,passport,account; // MSN Messenger 5.0 only. For this run, not saved.
    bool offline=false;
    Options() {
        int count=0;
        auto args=CommandLineToArgvW(GetCommandLineW(),&count);
        if (!args) return;
        for (int i=1;i<count;++i) {
            std::wstring flag=args[i];
            if (flag==L"--preview") preview=true;
            if (flag==L"--demo") demo=true;
            if (flag==L"--signon") signon=true;
            if (flag==L"--built-in") builtIn=true;
            if (flag==L"--offline") offline=true;
            if (flag==L"--server" && i+1<count) server=args[++i];
            if (flag==L"--passport" && i+1<count) passport=args[++i];
            if (flag==L"--account" && i+1<count) account=args[++i];
            if (flag==L"--artwork" || flag==L"--check-artwork") {
                explicitSource=true;
                check=flag==L"--check-artwork";
                if (i+1<count) artwork=args[++i];
            }
        }
        LocalFree(args);
        if (preview || signon || check) demo=false;
    }
};

inline const char *artworkDigest() {
    switch (MSN_TARGET_ERA) {
        case 50: return "879a118f8945ccff5d77684ca0a9f74da905e8aea790fcaa830918211abbe7d1";
        case 62: return "89d0f3d9a097276d7c39d1ed737c2a4ff5a6a5e6a89e98474d4ce579da7d9504";
        case 75: return "521e12eae6e006922abe2d388454733f1a81b5ea93f280ef1d1db1222c8a77e4";
        case 85: return "7e2384789a5d2a40107c177639b90988fd2ddfa31cd6053ddfe238312d016d46";
        case 2009: return "39be9f1a387ea1d861a24a2454f3ddedd957e975d9a219ecd36d2ed7fcfbb29d";
        default: return "";
    }
}

inline bool matchesBuild(HANDLE file) {
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file,&size) || size.QuadPart<1 || size.QuadPart>16*1024*1024) return false;
    HCRYPTPROV provider=0;
    HCRYPTHASH hash=0;
    if (!CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)) return false;
    bool ok=CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)!=0;
    BYTE buffer[16384];
    DWORD n=0;
    while (ok) {
        ok=ReadFile(file,buffer,sizeof(buffer),&n,nullptr)!=0;
        if (!ok || !n) break;
        ok=CryptHashData(hash,buffer,n,0)!=0;
    }
    BYTE bytes[32]; n=sizeof(bytes);
    ok=ok && CryptGetHashParam(hash,HP_HASHVAL,bytes,&n,0) && n==sizeof(bytes);
    if (hash) CryptDestroyHash(hash);
    CryptReleaseContext(provider,0);
    if (!ok) return false;
    std::string result;
    const char *hex="0123456789abcdef";
    for (auto byte : bytes) {result+=hex[byte>>4];result+=hex[byte&15];}
    return result==artworkDigest();
}

// This function only opens the user-selected file for reading. A successful
// caller owns the verified handle, keeping writes blocked until it is closed.
inline HANDLE openMatchingFile(const std::wstring &path) {
    if (path.size()<4 || path[1]!=L':' || (path[2]!=L'\\' && path[2]!=L'/'))
        return INVALID_HANDLE_VALUE;
    wchar_t drive[]={path[0],L':',L'\\',0};
    UINT kind=GetDriveTypeW(drive);
    if (kind!=DRIVE_FIXED && kind!=DRIVE_REMOVABLE && kind!=DRIVE_CDROM) return INVALID_HANDLE_VALUE;
    HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file!=INVALID_HANDLE_VALUE && !matchesBuild(file)) {
        CloseHandle(file);
        return INVALID_HANDLE_VALUE;
    }
    return file;
}

inline bool validateArtwork(const std::wstring &path) {
    auto file=openMatchingFile(path);
    if (file==INVALID_HANDLE_VALUE) return false;
    CloseHandle(file);
    return true;
}

struct LocalImage {
    IStream *stream=nullptr;
    std::unique_ptr<Gdiplus::Image> image;
    ~LocalImage() { clear(); }
    void clear() {
        image.reset();
        if (stream) stream->Release();
        stream=nullptr;
    }
    bool read(HMODULE source,LPCWSTR kind,int number,UINT width,UINT height) {
        auto entry=FindResourceW(source,MAKEINTRESOURCEW(number),kind);
        if (!entry) return false;
        auto n=SizeofResource(source,entry);
        auto data=LockResource(LoadResource(source,entry));
        if (!data || !n || n>1024*1024 || FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream))) return false;
        ULONG written=0;
        if (FAILED(stream->Write(data,n,&written)) || written!=n || FAILED(stream->Seek({},STREAM_SEEK_SET,nullptr))) return false;
        image.reset(Gdiplus::Image::FromStream(stream));
        return image && image->GetLastStatus()==Gdiplus::Ok &&
               image->GetWidth()==width && image->GetHeight()==height;
    }
    bool draw(HDC dc,int x,int y,int w,int h) const {
        if (!image) return false;
        Gdiplus::Graphics g(dc);
        return g.DrawImage(image.get(),x,y,w,h)==Gdiplus::Ok;
    }
    bool drawNative(HDC dc,int centerX,int centerY) const {
        if (!image) return false;
        int w=image->GetWidth(),h=image->GetHeight();
        return draw(dc,centerX-w/2,centerY-h/2,w,h);
    }
    bool drawFace(HDC dc,int x,int y,UINT index=0) const {
        if (!image || index>=image->GetWidth()/19) return false;
        Gdiplus::Graphics g(dc);
        return g.DrawImage(image.get(),Gdiplus::Rect(x,y,19,19),19*index,0,19,19,Gdiplus::UnitPixel)
                ==Gdiplus::Ok;
    }
};

struct LocalArtwork {
    ULONG_PTR token=0;
    HICON icon=nullptr;
    LocalImage banner,remote,self,group,faces,logo;
    LocalImage toolbar[6],alertBrand,alertClose[3];
    LocalImage song,mail,space,today,add,watermark;
    void shutdown() {
        clear();
        if (token) Gdiplus::GdiplusShutdown(token);
        token=0;
    }
    void clear() {
        banner.clear();remote.clear();self.clear();group.clear();faces.clear();logo.clear();
        for (auto &image : toolbar) image.clear();
        alertBrand.clear();
        for (auto &image : alertClose) image.clear();
        song.clear();mail.clear();space.clear();today.clear();add.clear();watermark.clear();
        if (icon) DestroyIcon(icon);
        icon=nullptr;
    }
    bool load(const std::wstring &path) {
        HANDLE file=openMatchingFile(path);
        if (file==INVALID_HANDLE_VALUE) return false;
        auto source=LoadLibraryExW(path.c_str(),nullptr,
            LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
        CloseHandle(file);
        if (!source) return false;
        icon=static_cast<HICON>(LoadImageW(source,MAKEINTRESOURCEW(1),IMAGE_ICON,16,16,0));
        Gdiplus::GdiplusStartupInput input;
        bool ok=icon && Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok;
        if (MSN_TARGET_ERA<=75) {
            ok=ok && banner.read(source,L"GIF",415,237,50) &&
                faces.read(source,L"PNG",727,MSN_TARGET_ERA==50 ? 893 : 1501,19);
        } else {
            ok=ok && banner.read(source,MAKEINTRESOURCEW(4000),1472,234,60) &&
                faces.read(source,MAKEINTRESOURCEW(4000),202,MSN_TARGET_ERA==85 ? 1843 : 1520,19);
        }
        if (MSN_TARGET_ERA==62 || MSN_TARGET_ERA==75) {
            ok=ok && remote.read(source,L"PNG",298,96,96) && self.read(source,L"PNG",299,96,96) &&
                logo.read(source,L"PNG",1041,50,21) && watermark.read(source,L"PNG",735,141,132);
            // UI 921 uses the small brand and normal, hot and pressed close images.
            ok=ok && alertBrand.read(source,L"PNG",215,13,13);
            for (int i=0;i<3;++i) ok=ok && alertClose[i].read(source,L"PNG",1013+i,13,13);
            // Native toolbar order from each release's UIFILE 920.
            struct Glyph { int id; UINT w,h; };
            constexpr Glyph msn62[]={{808,32,29},{810,31,29},{812,23,29},{811,31,29},{809,34,29}};
            constexpr Glyph msn75[]={{808,32,29},{811,31,29},{813,45,29},{812,28,27},{809,32,29},{810,32,29}};
            for (int i=0;i<(MSN_TARGET_ERA==62 ? 5 : 6);++i) {
                auto g=MSN_TARGET_ERA==62 ? msn62[i] : msn75[i];
                ok=ok && toolbar[i].read(source,L"PNG",g.id,g.w,g.h);
            }
        }
        if (MSN_TARGET_ERA==75) {
            ok=ok && song.read(source,L"PNG",2044,15,11) && mail.read(source,L"PNG",1091,17,14) &&
                space.read(source,L"PNG",2006,16,16) && today.read(source,L"PNG",1092,18,16) &&
                add.read(source,L"PNG",1096,20,20);
        }
        if (MSN_TARGET_ERA==85) {
            ok=ok && remote.read(source,MAKEINTRESOURCEW(4000),234,96,96) &&
                     self.read(source,MAKEINTRESOURCEW(4000),235,96,96);
        }
        if (MSN_TARGET_ERA==2009) {
            ok=ok && remote.read(source,MAKEINTRESOURCEW(4000),582,96,96) &&
                group.read(source,MAKEINTRESOURCEW(4000),608,139,139);
        }
        FreeLibrary(source);
        if (!ok) clear();
        return ok;
    }
};
inline LocalArtwork artwork;
// Shut down GDI+ while WinMain still owns the event loop, before CRT teardown.
struct ArtworkSession {
    explicit ArtworkSession(const std::wstring& path) : loaded(artwork.load(path)) {}
    ArtworkSession(const ArtworkSession&)=delete;
    ArtworkSession& operator=(const ArtworkSession&)=delete;
    ~ArtworkSession() { artwork.shutdown(); }
    const bool loaded;
};
} // namespace messenger
