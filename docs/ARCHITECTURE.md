# MSN Messenger 5.0 Architecture Map (`5.0.0540`)

Measured directly from unmodified `MsnMessenger5.0.0540.msi` (SHA-256 `5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d`, MSVC 7.0 linker).

## 1. Binary Inventory & Original Microsoft Build Paths

| Module | File Size | `.text` Size | ImageBase | RTTI | Embedded Original PDB Path | Role |
|---|---:|---:|---|---|---|---|
| `msmsgs.exe` (`dgstub`) | 36,864 | 23,580 (67B user) | `0x00400000` | No | `e:\messenger\clientv5.0\client\dgstub\obj\i386\msmsgs.pdb` | Downgrade/delegation launcher -> `CreateProcessA("msnmsgr.exe", ...)` |
| `msgslang.dll` | 240,200 | 174 | `0x69200000` | No | `e:\messenger\clientv5.0\client\msgslang\obj\i386\msgslang.pdb` | Resource-only localization DLL (1,238 strings, 38 dialogs, 16 menus, 8 PNGs, 4 BMPs) |
| `msgsc.dll` | 223,816 | 157,242 | `0x69000000` | **Yes (69 types, 110 vtables)** | `e:\messenger\clientv5.0\client\msmsgsc\msnmsgr\obj\i386\msgsc.pdb` | In-proc COM Automation proxy / client wrappers (`CMSNBLInstance`, `CMessengerHotmailImplC`, `CContactsPickerImplC`) |
| `msnmsgr.exe` | 2,185,800 | 1,336,656 | `0x00400000` | **Yes (529 types, 878 vtables)** | `E:\Messenger\bld0540\opt\msnmsgr.pdb` | Core MSN Messenger 5.0 client (ATL/Win32 UI, MSNP8, Switchboard, File Transfer, Passport, SOAP Address Book, 3 TypeLibs) |
| `rtcdll.dll` | 586,824 | 412,019 | `0x62100000` | Minimal (2) | `RTCDLL.pdb` (`4.0.3599.0`) | Microsoft RTC Client API (SIP / Voice / Video) |
| `rtcrtp.dll` | 452,168 | 414,409 | `0x00400000` | No | — (`4.0.3599.0`) | RTC RTP/RTCP audio capture & render stack |

*Auxiliary third-party/support files in MSI (not decomp targets): `unicows.dll` (Win9x Unicode Layer), `dw.exe` / `dwintl.dll` (Dr. Watson), `custsat.dll` (SQM), `qmgr.cab` (BITS).*

## 2. Subsystem Architecture (Recovered from MSVC RTTI)

![MSN Messenger 5.0 Clean-Room Architecture](screenshots/architecture-graph.png)

The 529 class names and 878 virtual tables in `msnmsgr.exe` fall into these groups:

### A. Networking & MSNP8 Protocol (`CMNSNet` / `CSWBNet` / `CFTNet`)
- **Inheritance chain:** `CNetConnection -> CVirtualConn -> CMNSConnection -> { CMNSNet, CSWBNet }`, plus `CMsgrWndBase` for async socket window messages.
- **FourCC Wire Dispatch (binary-verified at `0x004855D0..0x004856CF`):**
  - `CMNSNet` stores the incrementing transaction ID `m_dwTrID` at `this + 0x6CFC`.
  - Commands are dispatched and parsed using 4-byte little-endian ASCII FourCCs (`'VER '`, `'CVR '`, `'INF '`, `'USR '`, `'XFR '`, `'CHG '`, `'NLN '`, `'FLN '`, `'ILN '`, `'SYN '`, `'LST '`, `'BLP '`, `'GTC '`, `'ADG '`, `'RMG '`, `'REG '`, `'ADD '`, `'REM '`, `'REA '`, `'BPR '`, `'PRP '`, `'RNG '`, `'CAL '`, `'ANS '`, `'JOI '`, `'IRO '`, `'BYE '`, `'MSG '`, `'ACK '`, `'NAK '`, `'PNG '`, `'CHL '`, `'QRY '`, `'URL '`, `'NOT '`, `'OUT '`, `'PAG '`) via `CMNSConnection::SendCommand` (`vtable[16]`, offset `+0x40`).
- **Auth & Supporting HTTP/SOAP:** `CHttp`, `CPassportLogin` (`https://nexus.passport.com/rdr/pprdr.asp`, `DALogin=`, `Passport1.4 OrgVerb=GET,OrgURL=http%3A%2F%2Fmessenger%2Emsn%2Ecom,sign-in=%s,pwd=%s,%s`, `Authentication-Info:`), `CSoap`, `CSoapAddressBook` (`ABAdd`, `ABContactFind`, `ABContactUpdate`, `ABGroupAdd`, ...), `CFTNet` / `CFTConnection` (`MSNFTP`), `CNATMgr`, `CSensDetect`.
- **`CHL`/`QRY` Challenge Verification (binary-decoded from `0x0046505A`):** `msnmsgr.exe` `5.0.0540` stores its 17-byte `ProductID` (`0x00465080`) and `ProductKey` (`0x004079A8`) XOR-masked with `0xB7`, decoding to `PROD0038W!61ZTF9` and `VT6PX?UQTM4WM%YR`, hashed via `MD5HexDigest` (`0x00450E9C` -> `MD5Init` @ `0x004079B9`).
- **Choosing a server:** the original reads its first server from `HKCU\Software\Microsoft\MSNMessenger\Server`. The rebuilt client has a field for it in the sign-in dialog, keeps its own setting and falls back to the original's. It also takes the address that checks passwords, so nothing needs patching.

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

## 3. Where the rebuild stands

The [status table](DECOMP_STATUS.md) says what every file does. In short:

1. **Launcher, commands and constants: done.** `msmsgs.exe`, the command reader, the COM headers and the numbers of `msgslang.dll`'s dialogs and menus.
2. **Signing in and messaging with 5.0: done.** `LiveClient` in `src/net/live_client.cpp` runs a whole session on its own thread. `src/client/live_desktop.h` connects it to the contact list, the conversations and the dialogs.
3. **The rest of the 5.0 windows: in progress.** Next are file transfer between two people, the privacy page and "Preferences" beyond alerts, sounds and emoticon pictures in the text.
4. **Later versions: not started.** 6.2 and 7.5 use the same Passport step, so they are the nearest. Their sessions need the list format of `MSNP10` and above. 8.5 and 2009 need SOAP sign-in and an address book service.
5. **Automation objects and the NetMeeting bridge: barely started.** `msgsc.dll` knows the class IDs. The `IMessenger*` objects behind them are not rebuilt.

## 4. How the live client is put together

```
main.cpp          window procedure, menus, options
  live_desktop.h  one signed-in desktop: windows, dialogs, alerts
  sign_on_form.h, live_dialogs.h, connection.h, transcript.h
      | posts a message when events wait, and looks twice a second
live_client.h     one session on one background thread
  mns_session     request numbers, waiting for replies, conversations
  tcp_stream      connections with time limits and cancellation
  passport_http   the password step
  bl_object       the contact list
```

- Events come from the session's thread. The desktop handles them on the window's thread and never opens a blocking dialog for one, because that would hold up everything behind it.
- Posting a message is not enough. A dialog that is just closing can swallow it. That is why there is a timer as well.
- `cancel()` ends a session without waiting. The desktop keeps the old object until its thread has finished.
