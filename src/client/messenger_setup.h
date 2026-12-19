#pragma once
#include "local_artwork.h"
#include "art_setup.h"

namespace messenger {
constexpr UINT chooseArtId=40302;

inline std::wstring chooseArtwork(HWND owner,bool change) {
    constexpr bool liveSource=MSN_TARGET_ERA>=85;
    const std::vector<art_setup::Source> inputs={{
        liveSource ? L"msgsres.dll" : L"msnmsgr.exe",
        liveSource ? L"*.dll" : L"*.exe",validateArtwork
    }};
    const wchar_t *profile,*title,*description;
    switch (MSN_TARGET_ERA) {
    case 50:
        profile=L"MSN-5.0.0540";
        title=L"MSN Messenger 5.0";
        description=L"Choose the original English 5.0.0540 program for the window icon, smiley and banner.";
        break;
    case 62:
        profile=L"MSN-6.2.0205";
        title=L"MSN Messenger 6.2";
        description=L"Choose the English 6.2.0205 program for its toolbar, display pictures, smiley and banner.";
        break;
    case 75:
        profile=L"MSN-7.5.0324";
        title=L"MSN Messenger 7.5";
        description=L"Choose the English 7.5.0324 program for its toolbar, profile icons, pictures and banner.";
        break;
    case 85:
        profile=L"WLM-8.5.1302";
        title=L"Windows Live Messenger 8.5";
        description=L"Choose the English 8.5.1302 resource library for its display pictures, smiley, icon and banner.";
        break;
    default:
        profile=L"WLM-14.0.8117";
        title=L"Windows Live Messenger 2009";
        description=L"Choose the English 14.0.8117 resource library for its user tile, group picture, smiley and banner.";
        break;
    }
    return art_setup::choose(owner,profile,title,description,inputs,change).front();
}

inline std::wstring initialArtwork(const Options &options) {
    if (options.check) return options.artwork;
    if (options.builtIn) return {};
    if (options.explicitSource || options.demo) return options.artwork;
    return chooseArtwork(nullptr,false);
}
} // namespace messenger
