# MSN Messenger & Windows Live Messenger Multi-Era Lineage (`5.0` – `2012`)

![MSN & Windows Live Messenger 6-Era Lineage](screenshots/eras-evolution.png)

Every table, virtual address, RTTI count, export ordinal, and `PROD` key below was extracted directly from unmodified retail Internet Archive installers (`MsnMessengerClients2`), hash-verified locally by `tools/verify_reference.py`.

---

## 1. Verified Retail Reference Baselines (`6/6` Verified)

| Era | Version | Protocol | Archive Filename | Size (B) | SHA-256 |
|---|---|---|---:|---:|---|
| **MSN Messenger 5.0** | `5.0.0540` | `MSNP8` | `msn-5.0.0540.zip` | `2,316,681` | `5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d` |
| **MSN Messenger 6.2** | `6.2.0205` | `MSNP10` | `msn-6.2.0205.zip` | `5,194,129` | `72298a742fc11701585f41f0b1cda267ba3baf1111586b05682c32519e248a67` |
| **MSN Messenger 7.5** | `7.5.0324.0` | `MSNP12` | `msn-7.5.0324.zip` | `9,362,688` | `a53b6fe03dd5a42acc2ffdb109f37aa360db1cb3ee7a3d6749907d434948b230` |
| **Windows Live Messenger 8.5** | `8.5.1302.1018` | `MSNP15` | `wlm-8.5.1302.zip` | `16,623,444` | `fb0686df910a651fb194a7cbab0451dd449d3bd7a2659ebf784220495bcde2f2` |
| **Windows Live Messenger 2009** | `14.0.8117.0416` | `MSNP18` | `wlm-14.0.8117.zip` | `24,824,961` | `291955f57d30f1f2f9090dac7a5ed00234554e428562aaaee93c2524ed89686c` |
| **Windows Live Messenger 2012** | `16.4.3528.0331` | `MSNP21` | `wlm-16.4.3528-core.zip` | `29,258,520` | `2eca2129c2b2dd749bf50221d9421e0517fa96aae948f823c7636bfe417d064c` |

---

## 2. Binary & Architectural Evolution (`msnmsgr.exe` + Core DLLs)

| Build | `msnmsgr.exe` Size | `.text` Size | Linker | RTTI Types | TypeLibs | UI Engine / Key Companion DLLs | Embedded PDB Path |
|---|---:|---:|---|---:|---:|---|---|
| **5.0.0540** | `2,185,800` | `1,336,656` | MSVC 7.0 | **529** | 3 | Pure Win32/ATL; `msgsc.dll` (`69` RTTI), `msgslang.dll`, `msmsgs.exe` | `E:\Messenger\bld0540\opt\msnmsgr.pdb` |
| **6.2.0205** | `4,886,528` | `2,920,946` | MSVC 7.0 | **1,215** | 6 | Embedded **DirectUI** (`3` `UIFILE`s, `192` PNGs); `msgsc.dll` (`119` RTTI), `msmsgs.exe` | `e:\messenger\clientv6.2\private\client\msbl\obj\i386\msnmsgr.pdb` |
| **7.5.0324** | `7,094,272` | `4,359,260` | MSVC 7.10 | **2,841** | 7 | Embedded DirectUI (`25` `UIFILE`s, `318` PNGs); `psmsong.dll`, `msgrapp.dll`, `sirenacm.dll`, `MSIDCRL.DLL`, `msgslang.dll` (`15` Winks) | `e:\bt\127064\private\client\msbl\obj\i386\msnmsgr.pdb` |
| **8.5.1302** | `5,724,184` | `4,964,294` | MSVC 8.0 | **4,795** | 8 | DirectUI split into **`msncore.dll`** (`1,771` C++ exports, `377` RTTI) + **`msgsres.dll`** (`422` `ID_4000` resources) + **`dfsr.dll`** (Shared Folders) | `msnmsgr.pdb` |
| **14.0.8117** | `3,872,080` | `3,106,428` | MSVC 8.0 | Stripped (0) | 8 | Split into **`uxcore.dll`** (`1,862` DirectUI exports), **`uxctx.dll`** (`815` AB UI exports), **`transp.dll`** (`8` exports), **`presim.dll`** (`9` exports, `MSNP17`/`18`), **`msgsres.dll`** (`11.3 MB`) | `msnmsgr.pdb` |
| **16.4.3528** | `4,272,840` | `3,471,772` | MSVC 11.0 | Stripped (0) | 9 | Protocol completely moved to **`presim.dll`** (`10` exports, `MSNP17..MSNP21`) + **`transp.dll`** (`9` exports) + **`abssm.dll`** + **`LivePlatform.dll`** | `msnmsgr.pdb` |

---

## 3. Binary-Decoded `CHL`/`QRY` Product ID & Key Table (`5.0` – `2012`)

A remarkable finding across seven consecutive years of Microsoft builds: **versions `5.0` through `14.0` all used the exact same `^ 0xB7` single-byte XOR obfuscation on their embedded `PROD` tables**, before **WLM 2012 (`16.4.3528` `presim.dll`) dropped the XOR mask completely to plain ASCII**!

| Era | Module & Retail VA | XOR Mask | Product ID | Product Key | CHL Algorithm & Core VA |
|---|---|---|---|---|---|
| **5.0 (`MSNP8`)** | `msnmsgr.exe` @ `0x00465080` | `0xB7` | `PROD0038W!61ZTF9` | `VT6PX?UQTM4WM%YR` | Classic MD5 (`0x004FC5CD`) |
| **6.2 (`MSNP10`)** | `msnmsgr.exe` @ `0x004227C0` | `0xB7` | `PROD0076ENE8*@AW` | `CEQJ8}OE0!WTSWII` | Classic MD5 |
| **7.5 (`MSNP12`)** | `msnmsgr.exe` @ `0x0042E070` | `0xB7` | `PROD0101{0RM?UBW` | `CFHUR$52U_{VIX5T` | 64-bit Hash (`0x007B221A` + `0x0073BB14`) |
| **8.5 (`MSNP15`)** | `msnmsgr.exe` @ `0x00414638` | `0xB7` | `PROD0119GSJUC$18` | `ILTXC!4IXB5FB*PX` | 64-bit Hash (`0x004DFC3F`) |
| **14.0 (`MSNP18`)** | `msnmsgr.exe` @ `0x0043E100` & `transp.dll` @ `0x5F31A4F8` | `0xB7` | `PROD0119GSJUC$18` | `ILTXC!4IXB5FB*PX` | 64-bit Hash (`presim.dll` @ `0x5F14A03F`) |
| **16.4 (`MSNP21`)** | `presim.dll` @ `0x10032EC0` | `0x00` (plain) | `PROD0120PW!CCV9@` | `C1BX{V4W}Q3*10SM` | 64-bit Hash (`presim.dll` @ `0x10032440`) |

*(Internal Microsoft test key pairs discovered adjacent to production keys in retail binaries: `6.2` `TEST0080XG5#CPKY` / `66GHU@VAOCK08_F2`, `7.5` `TEST0108LH4GU#JG` / `VV1IK@84I?TPBL6O`, `14.0` `TEST0122APR!OV1@` / `AIY5F!ZWSOT*5_Y6`.)*

---

## 4. Notable RTTI Subsystem Milestones Discovered

- **6.2 (`+768` new RTTI types over `5.0`):**
  - First appearance of `DirectUI` (`DirectUI::Element`, `DirectUI::Button`, `DirectUI::HWNDElement`, `CDUIConvHistory`, `CDUIConvInput`, `CDUIToastRoot`, `CDUIUserTilePreview`, `AvatarHost`, `BuddyView`).
  - First appearance of MSNSLP P2P (`CP2PEUFBase`, `IMsgrIMSessionP2P`, `CSWBNet::SBP2PData`).
- **7.5 (`+1,773` new RTTI types over `6.2`):**
  - **`FlashBang::Verify::CAllowListStackVerifier`:** Microsoft's embedded Flash SWF bytecode stack verifier built specifically to sandbox animated Winks (`CWink`, `CWinkSvr`, `CLSID_WINK`)!
  - **`CVoiceIMSvr` + `sirenacm.dll`** (`15` exports including `Siren7_InitEncoderContext`, `Siren7_EncodeFrame`, `Siren7_DecodeFrame`) for ITU-T G.722.1 Voice Clips.
  - **`psmsong.dll`** (`22` RTTI types, 4 COM exports) + **`msgrapp.dll`** (`26` RTTI types, 4 COM exports) for "What I'm Listening To" (`UUX <CurrentMedia>`) and Activities/Games.
- **8.5 (`+3,498` new RTTI types over `7.5` — peak RTTI visibility at `4,795` types!):**
  - **`COfflineMessage`** (OIM), **`CSharingUXService`** / **`SharingController`** / **`SharingScoreboard`** / **`dfsr.dll`** (Shared Folders), **`CMyPSManager`** / **`CMessengerPSMCopyData`**, and **`ToastManager::BuddyToastCallbackArgs`** / **`CRemoteLogoffToast`**.
