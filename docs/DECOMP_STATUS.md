# MSN Messenger 5.0 Decompilation Status Ledger

Baseline: `MsnMessenger5.0.0540.msi` (`5.0.0540`, SHA-256 `5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d`).

## Modules

| Module | `.text` Bytes | RTTI Classes | Status | Notes |
|---|---:|---:|---|---|
| `msmsgs.exe` (`dgstub`) | 23,580 (67B user) | 0 | **Decompiled & Building** | 100% instruction-verified (`0x00401F60..0x00401FA2`) |
| `msgslang.dll` | 174 | 0 | Inventoried | Resource-only (1,238 strings, 38 dialogs, 16 menus) |
| `msgsc.dll` | 157,242 | 69 (110 vtables) | RTTI & Exports Mapped | COM Automation wrapper DLL |
| `msnmsgr.exe` | 1,336,656 | 368 (849 vtables) | **Core MSNP8 + Shell Started** | RTTI cataloged; FourCC MSNP8 engine + Win32 shell building |
| `rtcdll.dll` / `rtcrtp.dll` | 826,428 | 2 | Inventoried | Optional modern replacement (WebRTC / SIP) in Phase 4 |

## `msnmsgr.exe` Subsystem Breakdown

| Subsystem | Key RTTI Classes | Status |
|---|---|---|
| MSNP8 Protocol Core | `CMNSConnection`, `CMNSNet`, `CSWBNet` | **Codec & Parser Implemented + Tested** |
| Passport / Escargot Auth | `CPassportLogin`, `CHttp` | Designed (modern TLS Tweener next) |
| Contact & Group Model | `CBLObject`, `CBuddy`, `CBuddyList`, `CGroup`, `CGroups` | Headers & state types started |
| Main Buddy List UI | `CMessengerModule`, `CMSBLApp`, `CMSBLWindow`, `CSignOnDlg` | **Win32 Shell Building** |
| IM Conversation Window | `CIMesg`, `CChatBrowser`, `CEmoticons`, `CPopupMsg` | Queued (Phase 2) |
| File Transfer (`MSNFTP`) | `CFTNet`, `CFTConnection`, `CFileTransferStatusBar` | Queued (Phase 3) |
| COM Automation (TypeLibs 1–3) | `CMSNMessengerInst`, `CWinMessengerInst`, `CSessionManagerWinInst` | Enums & IIDs extracted (`include/msn_com.h`) |
| T.120 / NetMeeting Bridge | `CSBControlT120`, `CTLEWhiteboard`, `CTLEAppSharing` | Cross-repo integration planned with `netmeeting-decomp` |
