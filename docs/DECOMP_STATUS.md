# MSN Messenger 5.0 Decompilation Status Ledger

Baseline: `MsnMessenger5.0.0540.msi` (`5.0.0540`, SHA-256 `5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d`).
Automated parity checker: `tools/check_export_parity.py` (**2/2 exact ordinal+name exports on `msgsc.dll`**).

## Modules

| Module | `.text` Bytes | RTTI / Exports | Status | Notes |
|---|---:|---|---|---|
| `msmsgs.exe` (`dgstub`) | 23,580 (67B user) | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401F60..0x00401FA2`) |
| `msgsc.dll` | 157,242 | 69 RTTI / 2 exp | **Decompiled & Building** | 2/2 exact ordinal+name export parity (`@1 DllCanUnloadNow`, `@2 DllGetClassObject`) + all 9 CLSIDs |
| `msgslang.dll` | 174 | 16 menus, 38 dlgs | **IDs Cataloged** | Numeric resource IDs extracted in `include/msn_res_ids.h` |
| `msnmsgr.exe` | 1,336,656 | 368 RTTI (849 vtables) | **Phase 1+2 Core Building & Tested** | MSNP8 TCP client, MD5/CHL (`PROD0038W!61ZTF9`), WinHTTP TLS Passport TWN, `CBLObject`, `CEmoticons`, `MSNFTP`, Win32 UI |
| `msn5_cli` (host tool) | — | — | **Building** | Portable Linux/macOS/Windows MSNP8 CLI for Escargot / LAN servers |
| `rtcdll.dll` / `rtcrtp.dll` | 826,428 | 2 RTTI | Inventoried | Optional modern replacement (WebRTC / SIP) in Phase 4 |

## `msnmsgr.exe` Subsystem Breakdown

| Subsystem | Key RTTI Classes | Status |
|---|---|---|
| MSNP8 Protocol Core | `CMNSConnection`, `CMNSNet`, `CSWBNet` | **Live TCP Engine + 3-Server Loopback Test Passing** |
| MD5 & `CHL`/`QRY` Auth | `0x004079B9` / `0x004FC5CD` / `0x0046505A` | **100% Decoded & Verified** (`PROD0038W!61ZTF9` / `VT6PX?UQTM4WM%YR`, `^ 0xB7`) |
| Passport 1.4 Tweener | `CPassportLogin`, `CHttp` | **Nexus + Auth Header + Modern WinHTTP TLS 1.2/1.3 Transport** |
| Contact & Group Model | `CBLObject`, `CBuddy`, `CBuddyList`, `CGroup`, `CGroups` | **Implemented & Tested** (`FL/AL/BL/RL`, `SYN`, `LSG`, `LST`, `ILN`, `NLN`, `FLN`) |
| Emoticon Scanner | `CEmoticons` (`0x0040D3F0`) | **57 Classic Shortcuts Verified & Tested** |
| File Transfer (`MSNFTP`) | `CFTNet`, `CFTConnection` | **Invite MIME + Live 5KB Multi-Chunk TCP Loopback Test Passing** |
| Main Buddy List, IM, Sign-In & Toast UI | `CMessengerModule`, `CMSBLWindow`, `CIMesg`, `CSignOnDlg`, `CPopupMsg` | **Interactive Win32 UI Building & Verified Live** (gradient header, buddy list, task pane, Switchboard IM, Escargot sign-in dialog, toast, `--demo`/`--signon`) |
| COM Automation (TypeLibs 1–3) | `CMSNMessengerInst`, `CWinMessengerInst`, `CCLClassFactory` | Enums (`include/msn_com.h`) + all 9 CLSIDs (`include/msn_guids.h`) |
| T.120 / NetMeeting Bridge | `CSBControlT120`, `CTLEWhiteboard`, `CTLEAppSharing` | Cross-repo integration planned with `netmeeting-decomp` |
