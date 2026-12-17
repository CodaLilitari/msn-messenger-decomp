# MSN Messenger & Windows Live Messenger Decompilation Status Ledger (`5.0` – `2012`)

Baselines: **6/6 unmodified Archive.org installers verified** (`5.0.0540`, `6.2.0205`, `7.5.0324`, `8.5.1302`, `14.0.8117`, `16.4.3528-core`) via `tools/verify_reference.py`.
Automated parity checker: `tools/check_export_parity.py` (**28/28 exact ordinal+name exports across 5 rebuilt DLLs**; **11 standalone Win32 x86 binaries** built cleanly).

## Built Binaries & DLLs

| Target Binary | Era / Dialect | Exports | Status | Notes |
|---|---|---:|---|---|
| `msmsgs.exe` (`dgstub`) | `5.0` / `6.2` | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401F60..0x00401FA2`) |
| `msgsc.dll` | `5.0` / `6.2` / `7.5` | 2/2 | **Decompiled & Building** | Exact ordinal+name parity (`@1 DllCanUnloadNow`, `@2 DllGetClassObject`) + all 9 CLSIDs |
| `psmsong.dll` | `7.5` (`MSNP12`) | 4/4 | **Decompiled & Building** | Exact parity (`@1..@4`); WMP "What I'm Listening To" (`UUX <CurrentMedia>`) |
| `msgrapp.dll` | `7.5` (`MSNP12`) | 4/4 | **Decompiled & Building** | Exact parity (`@1..@4`); Activities & Games COM host |
| `transp.dll` | `14.0` (`MSNP18`) | 8/8 | **Decompiled & Building** | Exact parity (`@1..@8`); WLM 2009 transport & ObjectStore factory |
| `presim.dll` | `16.4` (`MSNP21`) | 10/10 | **Decompiled & Building** | Exact parity (`@1..@10`); WLM 2012 `MSNP17..MSNP21` identity & platform factories |
| `msnmsgr.exe` | `5.0.0540` (`MSNP8`) | 0 | **Interactive Win32 UI + Live Demo** | `CMSBLWindow`, `CIMesg`, `CSignOnDlg`, `CPopupMsg`, WinHTTP TLS 1.2/1.3, live MSNP8 loopback |
| `msn62.exe` | `6.2.0205` (`MSNP10`) | 0 | **Interactive Win32 UI + Live Demo** | DirectUI-inspired glossy theme, Display Picture tiles, `<msnobj>`, live MSNSLP/1.0 P2P transfer |
| `msn75.exe` | `7.5.0324` (`MSNP12`) | 0 | **Interactive Win32 UI + Live Demo** | Personal Message + Now Playing (`UUX`), `Nudge!`, Winks/Voice bar, 64-bit `CHL` (`0x007B221A`) |
| `wlm85.exe` | `8.5.1302` (`MSNP15`) | 0 | **Interactive Win32 UI + Live Demo** | Aero Aqua header, Contact Filter, SOAP RPS/SSO + `ABFindAll` + `OIM` + Shared Folders |
| `wlm2009.exe` | `14.0.8117` (`MSNP18`) | 0 | **Interactive Win32 UI + Live Demo** | Scene header (`<msnobj Type="12">`), square status frames, MPOP `{GUID}`, Circles, What's New |
| `msn5_cli` (host) | `MSNP8` | — | **Building** | Portable Linux/macOS/Windows terminal client for Escargot / LAN servers |

## Protocol & Subsystem Breakdown (`MSNP8` – `MSNP21`)

| Subsystem | Eras | Status |
|---|---|---|
| MSNP8–MSNP21 FourCC Parser & Framing | `5.0`–`2012` | **Implemented & Tested** (`MSG`, `QRY`, `NOT`, `UUX`, `UBX`, `UBN`, `UUN`, `ADL`, `RML`, `FQY`, `SDG`, `NFY`) |
| `CHL`/`QRY` Challenge Engine (MD5 + 64-bit Hash) | `5.0`–`2012` | **100% Decoded & Instruction-Verified** (`PROD0038`..`PROD0120`, `^ 0xB7` & plaintext, `0x007B221A`) |
| Passport 1.4 Tweener & WinHTTP TLS 1.2/1.3 | `5.0`–`7.5` | **Implemented & Tested** (`CPassportLogin`, `win32_passport_http.cpp`) |
| `<msnobj>` SHA-1/Base64 + MSNSLP/1.0 & MSNP2P v1 | `6.2`–`2009` | **Implemented & Live 4-Chunk TCP Test Passing** (`48`-byte header + 4-byte footer + reassembler) |
| `UUX`/`UBX` PSM, `CurrentMedia`, Nudges & Winks | `7.5`–`2012` | **Implemented & Tested** (`ID: 1` Nudge, `ID: 2` Wink, `psmsong.dll` music string) |
| SOAP Passport 3.0 RPS/SSO, `ABFindAll` & `OIM` | `8.5`–`2012` | **Implemented & Tested** (`RequestMultipleSecurityTokens`, `ABFindAll`, `Store2`, `<MD>`) |
| MPOP `{MachineGUID}` & `PrivateEndpointData` | `2009`–`2012` | **Implemented & Live MSNP18 TCP Test Passing** |
| Contact Model (`CBLObject`) & `CEmoticons` (57) | `5.0`–`2009` | **Implemented & Tested** |
| Classic File Transfer (`MSNFTP`) | `5.0`–`6.2` | **Implemented & Live 5KB Multi-Chunk TCP Test Passing** |
| Reference Binary Archival & RTTI Cataloging | `5.0`–`2012` | **6/6 Archives Verified** (`529 -> 1,215 -> 2,841 -> 4,795` RTTI types cataloged) |
