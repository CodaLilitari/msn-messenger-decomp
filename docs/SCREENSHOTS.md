# MSN Messenger & Windows Live Messenger Screenshots & Visual Gallery (`5.0` – `2012`)

> **These pictures show earlier builds.** Each program talks to a stand-in server inside itself (`--demo`), so "live" on this page does not mean a real service. The windows have been rebuilt since. See the [guide to the present windows](GUI.md), including [5.0 on a real server](GUI.md#sign-in-to-a-server-with-50).

All screenshots below are **live captures of our clean-room rebuilt Win32 x86 binaries** compiled with `i686-w64-mingw32-g++` (statically linked runtime) and executed natively under Wine 10 (`wine64 explorer /desktop=...`) on a headless Xvfb display (`ffmpeg -f x11grab -draw_mouse 0`). Zero original Microsoft icons, bitmaps, sounds, or binaries are used.

---

## Multi-Era Architectural Lineage (`2002` – `2012`)

![MSN & Windows Live Messenger 6-Era Lineage](screenshots/eras-evolution.png)

Generated reproducibly from [diagrams/eras-evolution.dot](diagrams/eras-evolution.dot).

---

## 1. MSN Messenger 5.0 (`5.0.0540`, `MSNP8`) — `msnmsgr.exe`

| Live MSNP8 Buddy List, Switchboard IM & Sign-In Toast (`--demo`) | Sign-In Dialog (`--signon`, Escargot + WinHTTP TLS 1.2/1.3) |
|---|---|
| ![MSN 5.0 Buddy List, IM & Toast](screenshots/msn5-buddylist-im.png) | ![MSN 5.0 Sign-In Dialog](screenshots/msn5-signon.png) |

- Drives a live localhost WinSock2 MSNP8 Notification + Switchboard loopback session (`VER`/`CVR`/`USR TWN`/`SYN`/`LSG`/`LST`/`ILN`/`CHG`/`CHL`->`QRY` `PROD0038W!61ZTF9` + `XFR SB` + `MSG`) with `CEmoticons` matching and classic `CMSBLWindow` / `CIMesg` / `CSignOnDlg` / `CPopupMsg` UI.

---

## 2. MSN Messenger 6.2 (`6.2.0205`, `MSNP10`) — `msn62.exe --demo`

![MSN Messenger 6.2 DirectUI, Display Pictures, and MSNSLP P2P](screenshots/msn62-directui-p2p.png)

- Iconic glossy pastel-blue DirectUI era with rounded Display Picture tiles in both Contact List and Conversation window, `Invite` / `Send Files` / `Webcam` / `Activities` / `Backgrounds` toolbar, live `MSNP10` `PROD0076ENE8*@AW` MD5 `CHL` verification, and live **MSNSLP/1.0 + 48-byte MSNP2P v1 Display Picture chunk transfer (`<msnobj>` SHA1D verified)**.

---

## 3. MSN Messenger 7.5 (`7.5.0324`, `MSNP12` — Golden Era) — `msn75.exe --demo`

![MSN Messenger 7.5 Nudges, UUX Now Playing, and 64-bit CHL](screenshots/msn75-nudge-uux.png)

- Iconic 2005 MSN 7.5 look featuring **Personal Status Messages (`UUX <PSM>`)**, **Now Playing (`UUX <CurrentMedia>` via `psmsong.dll`)**, **`Nudge!` (`text/x-msnmsgr-datacast ID: 1`)**, **`Winks`**, **`Voice Clip` (`sirenacm.dll`)**, **`Games` (`msgrapp.dll`)**, and live **MSNP12 64-bit `CHL` hash (`PROD0101{0RM?UBW`, matching retail `0x007B221A`)**.

---

## 4. Windows Live Messenger 8.5 (`8.5.1302`, `MSNP15` — Aero Aqua) — `wlm85.exe --demo`

![Windows Live Messenger 8.5 Aero Aqua, SOAP RPS/ABService, and OIM](screenshots/wlm85-aero-oim.png)

- Signature Windows Live aqua/teal gradient header, `Filter contacts...` search bar, **Offline Instant Messaging (`OIM`)** SOAP banner & delivery receipt, **Shared Folders (`dfsr`)** indicator, and live **MSNP15 `USR SSO` + SOAP `ABFindAll` + `PROD0119GSJUC$18` 64-bit `CHL`**.

---

## 5. Windows Live Messenger 2009 (`14.0.8117`, `MSNP18` — Classic Peak) — `wlm2009.exe --demo`

![Windows Live Messenger 2009 Scene Header, Square Status Frames, and MPOP](screenshots/wlm2009-scene-mpop.png)

- Iconic twilight/aurora **Scene** header (`<msnobj Type="12">`), **square Display Pictures with glowing green status borders**, **Favorites & Circles**, **What's New** activity feed, and live **MSNP18 `USR SSO` + `UUX <PrivateEndpointData>` MPOP multi-endpoint session**.

---

## 6. Core Architecture Graph (`MSN 5.0` Subsystem Detail)

![MSN Messenger 5.0 Architecture Graph](screenshots/architecture-graph.png)

Generated reproducibly from [diagrams/architecture.dot](diagrams/architecture.dot).

---

## Reproducing Captures Locally (Linux + Wine 10 + Xvfb)

```bash
# 1. Cross-compile all 11 standalone Win32 binaries
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build build-win32

# 2. Capture any era live under headless Xvfb + Wine 10
Xvfb :96 -screen 0 906x592x24 -ac -noreset &
(cd build-win32 && DISPLAY=:96 WINEDEBUG=-all wine64 explorer /desktop=Win32,906x592 msn75.exe --demo) &
sleep 4
ffmpeg -y -f x11grab -draw_mouse 0 -video_size 906x592 -i :96 -vframes 1 docs/screenshots/msn75-nudge-uux.png

# 3. Regenerate Graphviz diagrams
dot -Tpng -Gdpi=150 docs/diagrams/eras-evolution.dot -o docs/screenshots/eras-evolution.png
dot -Tpng -Gdpi=150 docs/diagrams/architecture.dot   -o docs/screenshots/architecture-graph.png
```
