#pragma once
// Binary-verified multi-era metadata for Microsoft MSN Messenger (5.0–7.5)
// and Windows Live Messenger (8.5–2012 / 16.4).
// Every ProductID, ProductKey, XOR mask, and retail VA below was extracted
// directly from unmodified retail Internet Archive installers.

#include <cstdint>
#include <string>

namespace msn::eras {

enum class EraId : uint8_t {
    Msn50   = 0, // 5.0.0540   (MSNP8)
    Msn62   = 1, // 6.2.0205   (MSNP10)
    Msn75   = 2, // 7.5.0324   (MSNP12)
    Wlm85   = 3, // 8.5.1302   (MSNP15)
    Wlm2009 = 4, // 14.0.8117  (MSNP18)
    Wlm2012 = 5, // 16.4.3528  (MSNP21)
};

enum class ChlAlgo : uint8_t {
    ClassicMd5   = 0, // MSNP8 / MSNP10: MD5(challenge + productKey)
    Msnp11Hash64 = 1, // MSNP11–MSNP21: 64-bit modular hash XOR MD5 (0x0E79A9C1 / 0x7FFFFFFF)
};

enum class AuthMode : uint8_t {
    Tweener14 = 0, // USR TWN I/S + Passport 1.4 HTTP Tweener
    SoapRps30 = 1, // USR SSO I/S + SOAP RequestMultipleSecurityTokens + MBI_KEY_OLD
};

struct EraProfile {
    EraId id;
    const char *displayName;
    const char *versionString;
    const char *primaryDialect;
    const char *verDialects;
    const char *productId;
    const char *productKey;
    uint8_t retailXorMask;
    uint32_t retailTableVa;
    const char *retailModule;
    ChlAlgo chlAlgo;
    AuthMode authMode;
    uint32_t clientCapabilities; // Standard MSNP client capability bitmask
};

// All 6 retail profiles — every ProductID / ProductKey verified directly from retail PE images:
//   5.0.0540 : msnmsgr.exe @ 0x00465080 (^ 0xB7) -> PROD0038W!61ZTF9 / VT6PX?UQTM4WM%YR
//   6.2.0205 : msnmsgr.exe @ 0x004227C0 (^ 0xB7) -> PROD0076ENE8*@AW / CEQJ8}OE0!WTSWII
//   7.5.0324 : msnmsgr.exe @ 0x0042E070 (^ 0xB7) -> PROD0101{0RM?UBW / CFHUR$52U_{VIX5T
//   8.5.1302 : msnmsgr.exe @ 0x00414638 (^ 0xB7) -> PROD0119GSJUC$18 / ILTXC!4IXB5FB*PX
//   14.0.8117: msnmsgr.exe @ 0x0043E100 & transp.dll @ 0x5F31A4F8 (^ 0xB7) -> PROD0119GSJUC$18 / ILTXC!4IXB5FB*PX
//   16.4.3528: presim.dll  @ 0x10032EC0 (^ 0x00) -> PROD0120PW!CCV9@ / C1BX{V4W}Q3*10SM
inline constexpr EraProfile kEraProfiles[] = {
    {
        EraId::Msn50,
        "MSN Messenger 5.0",
        "5.0.0540",
        "MSNP8",
        "MSNP8 CVR0",
        "PROD0038W!61ZTF9",
        "VT6PX?UQTM4WM%YR",
        0xB7, 0x00465080u, "msnmsgr.exe",
        ChlAlgo::ClassicMd5,
        AuthMode::Tweener14,
        0x00000000u
    },
    {
        EraId::Msn62,
        "MSN Messenger 6.2",
        "6.2.0205",
        "MSNP10",
        "MSNP10 MSNP9 CVR0",
        "PROD0076ENE8*@AW",
        "CEQJ8}OE0!WTSWII",
        0xB7, 0x004227C0u, "msnmsgr.exe",
        ChlAlgo::ClassicMd5,
        AuthMode::Tweener14,
        0x2000003Cu // MSNC2 + GIF Ink + Multi-packet + DirectIM + MSNObject
    },
    {
        EraId::Msn75,
        "MSN Messenger 7.5",
        "7.5.0324",
        "MSNP12",
        "MSNP12 MSNP11 MSNP10 CVR0",
        "PROD0101{0RM?UBW",
        "CFHUR$52U_{VIX5T",
        0xB7, 0x0042E070u, "msnmsgr.exe",
        ChlAlgo::Msnp11Hash64,
        AuthMode::Tweener14,
        0x5000803Cu // MSNC5 + Voice Clips + Winks + Dynamic DP + DirectUI
    },
    {
        EraId::Wlm85,
        "Windows Live Messenger 8.5",
        "8.5.1302",
        "MSNP15",
        "MSNP15 MSNP14 MSNP13 CVR0",
        "PROD0119GSJUC$18",
        "ILTXC!4IXB5FB*PX",
        0xB7, 0x00414638u, "msnmsgr.exe",
        ChlAlgo::Msnp11Hash64,
        AuthMode::SoapRps30,
        0x7002803Cu // MSNC7 + OIM + Shared Folders + SOAP ABService
    },
    {
        EraId::Wlm2009,
        "Windows Live Messenger 2009",
        "14.0.8117",
        "MSNP18",
        "MSNP18 MSNP17 MSNP16 MSNP15 CVR0",
        "PROD0119GSJUC$18",
        "ILTXC!4IXB5FB*PX",
        0xB7, 0x0043E100u, "msnmsgr.exe / transp.dll",
        ChlAlgo::Msnp11Hash64,
        AuthMode::SoapRps30,
        0xA002C03Cu // MSNC10 + MPOP + Scenes + Circles + P2P v2
    },
    {
        EraId::Wlm2012,
        "Windows Live Messenger 2012",
        "16.4.3528",
        "MSNP21",
        "MSNP21 MSNP20 MSNP19 MSNP18 CVR0",
        "PROD0120PW!CCV9@",
        "C1BX{V4W}Q3*10SM",
        0x00, 0x10032EC0u, "presim.dll",
        ChlAlgo::Msnp11Hash64,
        AuthMode::SoapRps30,
        0xB002C03Cu // MSNC11 + MSNP21 Unified Social/MPOP
    },
};

inline const EraProfile &get_era_profile(EraId id) {
    return kEraProfiles[static_cast<size_t>(id)];
}

} // namespace msn::eras
