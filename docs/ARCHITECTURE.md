# MSN Messenger 5.0 Architecture Map (`5.0.0540`)

Measured directly from unmodified `MsnMessenger5.0.0540.msi` (SHA-256 `5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d`, MSVC 7.0 linker).

## 1. Binary Inventory & Original Microsoft Build Paths

| Module | File Size | `.text` Size | ImageBase | RTTI | Embedded Original PDB Path | Role |
|---|---:|---:|---|---|---|---|
| `msmsgs.exe` (`dgstub`) | 36,864 | 23,580 (67B user) | `0x00400000` | No | `e:\messenger\clientv5.0\client\dgstub\obj\i386\msmsgs.pdb` | Downgrade/delegation launcher -> `CreateProcessA("msnmsgr.exe", ...)` |
| `msgslang.dll` | 240,200 | 174 | `0x69200000` | No | `e:\messenger\clientv5.0\client\msgslang\obj\i386\msgslang.pdb` | Resource-only localization DLL (1,238 strings, 38 dialogs, 16 menus, 8 PNGs, 4 BMPs) |
| `msgsc.dll` | 223,816 | 157,242 | `0x69000000` | **Yes (69 types, 110 vtables)** | `e:\messenger\clientv5.0\client\msmsgsc\msnmsgr\obj\i386\msgsc.pdb` | In-proc COM Automation proxy / client wrappers (`CMSNBLInstance`, `CMessengerHotmailImplC`, `CContactsPickerImplC`) |
| `msnmsgr.exe` | 2,185,800 | 1,336,656 | `0x00400000` | **Yes (525 types, 849 vtables)** | `E:\Messenger\bld0540\opt\msnmsgr.pdb` | Core MSN Messenger 5.0 client (ATL/Win32 UI, MSNP8, Switchboard, File Transfer, Passport, SOAP Address Book, 3 TypeLibs) |
| `rtcdll.dll` | 586,824 | 412,019 | `0x62100000` | Minimal (2) | `RTCDLL.pdb` (`4.0.3599.0`) | Microsoft RTC Client API (SIP / Voice / Video) |
| `rtcrtp.dll` | 452,168 | 414,409 | `0x00400000` | No | — (`4.0.3599.0`) | RTC RTP/RTCP audio capture & render stack |

*Auxiliary third-party/support files in MSI (not decomp targets): `unicows.dll` (Win9x Unicode Layer), `dw.exe` / `dwintl.dll` (Dr. Watson), `custsat.dll` (SQM), `qmgr.cab` (BITS).*

## 2. Subsystem Architecture (Recovered from MSVC RTTI)

![MSN Messenger 5.0 Clean-Room Architecture](screenshots/architecture-graph.png)

Parsing all `525` TypeDescriptors and `849` VTables in `msnmsgr.exe` reveals six cleanly separated C++ subsystems:

### A. Networking & MSNP8 Protocol (`CMNSNet` / `CSWBNet` / `CFTNet`)
- **Inheritance chain:** `CNetConnection -> CVirtualConn -> CMNSConnection -> { CMNSNet, CSWBNet }`, plus `CMsgrWndBase` for async socket window messages.
- **FourCC Wire Dispatch (binary-verified at `0x004855D0..0x004856CF`):**
  - `CMNSNet` stores the incrementing transaction ID `m_dwTrID` at `this + 0x6CFC`.
  - Commands are dispatched and parsed using 4-byte little-endian ASCII FourCCs (`'VER '`, `'CVR '`, `'INF '`, `'USR '`, `'XFR '`, `'CHG '`, `'NLN '`, `'FLN '`, `'ILN '`, `'SYN '`, `'LST '`, `'BLP '`, `'GTC '`, `'ADG '`, `'RMG '`, `'REG '`, `'ADD '`, `'REM '`, `'REA '`, `'BPR '`, `'PRP '`, `'RNG '`, `'CAL '`, `'ANS '`, `'JOI '`, `'IRO '`, `'BYE '`, `'MSG '`, `'ACK '`, `'NAK '`, `'PNG '`, `'CHL '`, `'QRY '`, `'URL '`, `'NOT '`, `'OUT '`, `'PAG '`) via `CMNSConnection::SendCommand` (`vtable[16]`, offset `+0x40`).
- **Auth & Supporting HTTP/SOAP:** `CHttp`, `CPassportLogin` (`https://nexus.passport.com/rdr/pprdr.asp`, `DALogin=`, `Passport1.4 OrgVerb=GET,OrgURL=http%3A%2F%2Fmessenger%2Emsn%2Ecom,sign-in=%s,pwd=%s,%s`, `Authentication-Info:`), `CSoap`, `CSoapAddressBook` (`ABAdd`, `ABContactFind`, `ABContactUpdate`, `ABGroupAdd`, ...), `CFTNet` / `CFTConnection` (`MSNFTP`), `CNATMgr`, `CSensDetect`.
- **`CHL`/`QRY` Challenge Verification (binary-decoded from `0x0046505A`):** `msnmsgr.exe` `5.0.0540` stores its 17-byte `ProductID` (`0x00465080`) and `ProductKey` (`0x004079A8`) XOR-masked with `0xB7`, decoding to `PROD0038W!61ZTF9` and `VT6PX?UQTM4WM%YR`, hashed via `MD5HexDigest` (`0x00450E9C` -> `MD5Init` @ `0x004079B9`).
- **Escargot Modernization Seam:** Configurable Dispatch Server (`messenger.hotmail.com:1863` default, overridden via `HKCU\Software\Microsoft\MSNMessenger\Server` or CLI/config to `m1.escargot.chat` / `ds.escargot.nina.chat`) plus modern TLS/Passport-Tweener endpoint support without binary patching or DLL injection.

### B. Core State & Contact Model (`CBLObject`)
- `CBLObject` (Buddy List Object, central model), `CBuddy` / `CBuddies` / `CBuddyList`, `CGroup` / `CGroups`, `CServices`, `CHotmailService`, `CAddressBookSync`, `CActivityMonitor`, `CSessionMonitor`, `CEmoticons`, `CSetting<DWORD>` / `CSetting<CStringA>` / `CSetting<CStringW>`.

### C. Classic Win32 / ATL User Interface (`CMSBLApp` / `CMSBLWindow` / `CIMesg`)
- **Main Shell:** `CMessengerModule`, `CMSBLApp`, `CMSBLWindow` (contact list window), `CLogonWindow`, `CSignOnDlg` / `CMsgsSignOnDlg`, `CMSBLStatusBar`, `CSidebar`, `CTaskList`, `CStatusButton`, `CPopupMsg` (sign-in / message toast).
- **Conversation Window:** `CIMesg`, `CChatBrowser`, `CChatDataObject`, `CEmoticonPopup`, `CFileTransferStatusBar`, `CInfoBar`, `CTLE*` (Task List Entries: `CTLESendMessage`, `CTLESendFile`, `CTLESendMail`, `CTLEVoice`, `CTLEVideo`, `CTLEWhiteboard`, `CTLEAppSharing`, `CTLERemoteAssistance`).
- **Custom Win32 Skinning (Pre-DirectUI):** `CDoubleBufferDC`, `CSkinButton`, `CPNGSkinButton`, `CPNGSkinCheckBox`, `CDropDownSkinButton`, `CSkinComboBox`, `CColorizer`, `CPNGImageProducer`, `CAnimatedBMP`, `CAnimatedBMPSequence`.
- **Preferences & Wizards:** `COptionsPage` (`COptionsPersonalDlg`, `COptionsPrivacyDlg`, `COptionsAccountsDlg`, `COptionsConnectionDlg`, `COptionsMessageDlg`, `COptionsReverseDlg`), `CAddWizard*`.

### D. Collaboration & NetMeeting Bridge
- `CSBControlT120`, `CTLEWhiteboard`, `CTLEAppSharing`, `CTLERemoteAssistance` — MSN Messenger 5.0 bridges directly into NetMeeting's T.120 Whiteboard and Application Sharing (`netmeeting-decomp`!).
- `CSBControlRTC`, `CSBControlAudio`, `CSBControlVideo`, `CSIPClient`, `CMediaSessionManager`, `CVideoWnd` — RTC Client API integration.

### E. COM Automation API (3 Embedded TypeLibs + `msgsc.dll`)
- **TypeLib #1 (`MessengerPriv`, 11,740 B):** `IMessengerPrivate`, `IMsgrSessionManager`, `IMsgrSession`, `LOCK_STATUS`, `SESSION_STATE`, `DMessengerPrivateEvents`, `DMsgrSessionEvents`.
- **TypeLib #2 (`MessengerAPI`, 24,124 B):** `IMessenger`, `IMessenger2`, `IMessenger3`, `IMessengerContact`, `IMessengerContacts`, `IMessengerGroup`, `IMessengerGroups`, `IMessengerConversationWnd`, `IMessengerWindow`, `IMessengerService`, `MISTATUS`, `MOPT_*`.
- **TypeLib #3 (`MsgrHost`, 2,736 B):** `IMsgrHost`, `IMsgrPassportClient`, `IMsgrWebScriptManager`.

## 3. Phased Decompilation Roadmap

- **Phase 1 (Foundations & MSNP8 Engine — COMPLETE):**
  - `msmsgs.exe` / `dgstub` (100% instruction-verified & building).
  - MSNP8 FourCC command parser/serializer + Switchboard MIME framing + Escargot registry override (`src/net/`).
  - Reconstructed COM headers (`include/msn_com.h`, `include/msn_guids.h`), `msgslang.dll` numeric IDs (`include/msn_res_ids.h`), and Win32 `msnmsgr.exe` shell (`src/client/`).
- **Phase 2 (Live Escargot Login, Messaging & File Transfer — CORE COMPLETE):**
  - Cross-platform TCP `CMNSNet` / `CSWBNet` sessions (`src/net/mns_session.cpp`), RFC 1321 MD5 + binary-decoded `CHL`/`QRY` solver (`PROD0038W!61ZTF9` / `VT6PX?UQTM4WM%YR`), `CPassportLogin` parser + modern WinHTTP TLS 1.2/1.3 Tweener client (`src/net/win32_passport_http.cpp`), `CBLObject` (`src/core/bl_object.cpp`), `CEmoticons` (`src/core/emoticons.cpp`), `MSNFTP` (`src/net/msnftp.cpp`), and portable `msn5_cli`.
  - Verified end-to-end by live 3-server localhost TCP MSNP8 + 5KB multi-chunk `MSNFTP` integration tests.
  - Next: wire `CSignOnDlg` + live background socket thread directly into `CMSBLWindow` & `CIMesg`.
- **Phase 3 (Localization & Classic Polish — IN PROGRESS):**
  - Classic `CMSBLWindow` gradient header + status pip + `CMailLineItem` + `"I want to..."` task pane, `CIMesg` conversation window, `CSignOnDlg` modal dialog, and `CPopupMsg` lower-right sign-in toast built and verified live under Wine 10.
  - Next: `COptions*` preference dialogs, `CAddWizard*`, live background socket loop bound directly to `CSignOnDlg`, and clean resource loader compatible with `msgslang.dll`.
- **Phase 4 (COM Automation & NetMeeting Bridge — STARTED):**
  - `msgsc.dll` (`2/2` exact ordinal+name export parity + all 9 CLSIDs); next: full `IMessenger*` / `IMSNMessenger*` dispatch objects and `CSBControlT120` bridge into `netmeeting-decomp`.
