# MSN Messenger 5.0 Screenshots & Visual Gallery

All screenshots below are **live captures of our clean-room rebuilt Win32 x86 `msnmsgr.exe`** compiled with `i686-w64-mingw32-g++` (statically linked with `-static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic`) and executed natively under Wine 10 (`wine64 explorer /desktop=...`) on a headless Xvfb display. No original Microsoft icons, bitmaps, sounds, or binaries are used.

---

## 1. Buddy List (`CMSBLWindow`), Live Switchboard Conversation (`CIMesg`), and Sign-In Toast (`CPopupMsg`)

![MSN Messenger 5.0 Buddy List, Live Conversation, and Sign-In Toast](screenshots/msn5-buddylist-im.png)

**What is running live in this screenshot (`msnmsgr.exe --demo`):**
- Spawns real localhost WinSock2 TCP Notification Server + Switchboard threads and drives our `CMNSNet` and `CSWBNet` engines through a complete **MSNP8 session**:
  1. `VER` -> `CVR` (`5.0.0540`) -> `USR TWN I/S` -> `SYN` -> `GTC`/`BLP`/`LSG`/`LST` -> `CHG NLN` -> `ILN` presence notifications
  2. Live `CHL` -> `QRY` challenge solved with our binary-decoded XOR-`0xB7` product credentials (`PROD0038W!61ZTF9` / `VT6PX?UQTM4WM%YR`) and RFC 1321 MD5 digest
  3. `XFR SB` -> Switchboard `USR` -> `CAL` -> `JOI` -> bidirectional `MSG` MIME text exchange
- **`CMSBLWindow` (left):** Steel-blue gradient header, drawn green status pip (`Vespera (Online)`), Hotmail strip (`CMailLineItem`), `Online (3)` / `Offline (2)` Buddy List (`CBLObject`), `"I want to..."` Task Pane (`CMainTaskList` / `CTLE*`), and Escargot status bar (`m1.escargot.chat:1863`).
- **`CIMesg` (top-right):** Action bar (`Invite`, `Send a File`, `Whiteboard (T.120)`, `Block`), live Switchboard transcript with `CEmoticons` shortcut scanning (`(Y)->thumbs_up`, `:-)->smile`), message input, `&Send`, and Switchboard typing indicator status bar.
- **`CPopupMsg` (bottom-right):** Classic pale-blue lower-right sign-in notification card (`Darkahn (Andrei) has just signed in.`).

---

## 2. Sign-In Dialog (`CSignOnDlg`) & Escargot MSNP8 Endpoint Configuration

![MSN Messenger 5.0 Sign-In Dialog](screenshots/msn5-signon.png)

**What is running live in this screenshot (`msnmsgr.exe --signon`):**
- Classic `CSignOnDlg` modal window for configuring Passport / Escargot credentials and the MSNP8 dispatch server (`m1.escargot.chat:1863`, persisted via `HKCU\Software\Microsoft\MSNMessenger\Server`) with modern **WinHTTP TLS 1.2/1.3** Tweener authentication.

---

## 3. Clean-Room RTTI Subsystem & Escargot Architecture

![MSN Messenger 5.0 Clean-Room Architecture Graph](screenshots/architecture-graph.png)

Generated reproducibly from [diagrams/architecture.dot](diagrams/architecture.dot) via Graphviz (`dot -Tpng -Gdpi=150`), showing all 3 standalone Win32 binaries (`msnmsgr.exe`, `msmsgs.exe`, `msgsc.dll` with **2/2 exact export parity**), the `CMSBLWindow` / `CIMesg` / `CSignOnDlg` / `CPopupMsg` Win32 UI layer, and the MSNP8 + WinHTTP TLS 1.2/1.3 Escargot modernization stack.

---

## Reproducing Captures Locally (Linux + Wine + Xvfb)

```bash
# 1. Cross-compile standalone Win32 binaries
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build build-win32

# 2. Capture live Win32 windows under headless Xvfb + Wine 10
Xvfb :97 -screen 0 856x590x24 -ac -noreset &
(cd build-win32 && DISPLAY=:97 WINEDEBUG=-all wine64 explorer /desktop=Win32,856x590 msnmsgr.exe --demo) &
sleep 4
ffmpeg -y -f x11grab -draw_mouse 0 -video_size 856x590 -i :97 -vframes 1 docs/screenshots/msn5-buddylist-im.png

# 3. Regenerate the architecture graph
dot -Tpng -Gdpi=150 docs/diagrams/architecture.dot -o docs/screenshots/architecture-graph.png
```
