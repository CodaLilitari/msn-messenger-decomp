# MSN Messenger 5.0 Decompilation & Modernization

[![CI](https://github.com/CodaLilitari/msn-messenger-decomp/actions/workflows/ci.yml/badge.svg)](https://github.com/CodaLilitari/msn-messenger-decomp/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

Binary-verified hybrid reverse engineering, decompilation, and modernized C/C++ restoration of **MSN Messenger 5.0** (`5.0.0540`), built to connect cleanly to open-source MSNP8 revival networks such as [Escargot](https://escargot.chat/) and self-hosted LAN servers without relying on unpatched 2002 binaries or DLL-injection patchers.

## Why MSN Messenger `5.0.0540` as Baseline?
We audited both `4.7.2009` (`msmsgs.exe`, Windows Messenger XP branch) and `5.0.0540` (`msnmsgr.exe`, standalone MSN Messenger RTM) from the Internet Archive `MsnMessengerClients2` collection:
- **Full MSVC C++ RTTI intact:** Retail `msnmsgr.exe` (`5.0.0540`) retains **525 TypeDescriptors and 849 VTables across 368 polymorphic classes**, and `msgsc.dll` retains **69 TypeDescriptors / 110 VTables** — exposing the full internal Microsoft class architecture (`CMNSNet`, `CSWBNet`, `CBLObject`, `CMSBLWindow`, `CIMesg`, `CPassportLogin`, `CFTNet`, `CEmoticons`, `CSBControlT120`). By contrast, `4.7.2009` shipped with RTTI stripped.
- **Original Microsoft build paths & 3 COM TypeLibs:** Embedded CodeView records preserve original source tree paths (`e:\messenger\clientv5.0\client\...`), plus 3 complete COM TypeLibs (`MessengerPriv`, `MessengerAPI`, `MsgrHost`).
- **Pre-DirectUI / pre-Flash sweet spot:** `5.0.0540` is the final pure Win32/ATL classic MSN Messenger before MSN 6.x introduced DirectUI/Flash/MSNSLP bloat, while speaking **MSNP8** — natively supported by Escargot.

## Highlights
- **3 standalone Win32 x86 binaries + portable CLI building cleanly** (statically linked MinGW runtime + MSVC/CMake):
  - `msmsgs.exe` (`dgstub`) — **100% instruction-verified** (`0x00401F60..0x00401FA2`).
  - `msgsc.dll` — **2/2 exact ordinal + name PE export parity** (`@1 DllCanUnloadNow`, `@2 DllGetClassObject`) + all 9 binary-verified COM CLSIDs (including `CLSID_Messenger`).
  - `msnmsgr.exe` — Interactive Win32 UI (`CMSBLWindow` gradient header + status pip + `"I want to..."` task pane, `CIMesg` conversation window with `CEmoticons`, `CSignOnDlg` Escargot server dialog, and `CPopupMsg` sign-in toast) with native `HKCU\Software\Microsoft\MSNMessenger\Server` override, `--demo` / `--signon` modes, and modern **WinHTTP TLS 1.2/1.3** Passport 1.4 Tweener authentication (eliminating 2002 IE6/SSLv3 breakage).
  - `msn5_cli` — Portable Linux/macOS/Windows MSNP8 CLI client.
- **Binary-decoded MSNP8 `CHL`/`QRY` engine:** Decoded `msnmsgr.exe`'s XOR-`0xB7` secret tables at `0x00465080` and `0x004079A8` (`PROD0038W!61ZTF9` / `VT6PX?UQTM4WM%YR`) and verified the FourCC dispatch (`'QRY ' == 0x20595251`) and RFC 1321 MD5 digest routine.
- **Real end-to-end localhost TCP integration tests:** Exercises a live 3-server MSNP8 flow (Dispatch `XFR NS` -> Notification Server -> Passport TWN -> `SYN`/`LSG`/`LST`/`ILN` -> `CHG NLN` -> `CHL`/`QRY` -> `XFR SB` -> Switchboard `USR`/`CAL`/`JOI`/`MSG`/`ACK` -> reply) PLUS a live 5,000-byte multi-chunk `MSNFTP` binary file transfer (`VER MSNFTP` -> `USR` -> `FIL` -> `TFR` -> 3-byte chunks -> `BYE 16777989`).

## Screenshots

Live captures of our clean-room rebuilt Win32 `msnmsgr.exe` running under Wine 10 + Xvfb (see [docs/SCREENSHOTS.md](docs/SCREENSHOTS.md) for reproduction commands):

| Buddy List, Live MSNP8 Conversation & Sign-In Toast (`--demo`) | Sign-In Dialog (`--signon`, Escargot MSNP8) |
|---|---|
| ![MSN Messenger 5.0 Buddy List and Conversation](docs/screenshots/msn5-buddylist-im.png) | ![MSN Messenger 5.0 Sign-In Dialog](docs/screenshots/msn5-signon.png) |

![MSN Messenger 5.0 Clean-Room Architecture](docs/screenshots/architecture-graph.png)

## Clean-Room & Legal Policy
- **Zero original Microsoft binaries, installers, WAV sounds, GIFs/PNGs, or copyrighted localization strings are committed to this repository.**
- Reference installers live strictly under `reference/` (gitignored) and are verified locally via `tools/verify_reference.py`.
- Primary unmodified baseline:
  - Archive: `MSN Messenger 5.0.0540 (English - United States).zip` (`MsnMessenger5.0.0540.msi`, `2,316,681` bytes)
  - SHA-1: `bbaa288512d0c3129f3c2714669b7c68fa19fd45`
  - SHA-256: `5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d`

## Documentation Index
| Document | Contents |
|---|---|
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | PE inventory, original PDB paths, RTTI subsystem architecture, COM TypeLibs 1–3, and phased roadmap |
| [docs/PROTOCOLS.md](docs/PROTOCOLS.md) | Complete MSNP8 wire specification, FourCC verbs, `CHL`/`QRY` MD5 auth, Passport 1.4 Tweener, `CBLObject` bitmasks, Switchboard MIME, and `MSNFTP` |
| [docs/REVERSE_ENGINEERING.md](docs/REVERSE_ENGINEERING.md) | Reproducible binary receipts (VAs, XOR-`0xB7` key decoding, `CMNSNet` struct offsets, `msgsc.dll` 9-CLSID table, `CEmoticons` table) |
| [docs/RTTI_CATALOG.md](docs/RTTI_CATALOG.md) | Auto-generated catalog of polymorphic C++ classes, primary VTable VAs, method counts, and base hierarchies from `msnmsgr.exe` & `msgsc.dll` |
| [docs/SCREENSHOTS.md](docs/SCREENSHOTS.md) | Live Wine 10 + Xvfb Win32 captures (`CMSBLWindow`, `CIMesg`, `CSignOnDlg`, `CPopupMsg`) and capture commands |
| [docs/DECOMP_STATUS.md](docs/DECOMP_STATUS.md) | Module & subsystem progress ledger |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Clean-room rules, RTTI/RE workflow, Escargot testing, and CI guidelines |

## Quick Start

### 1. Build & Run Host Unit + Live MSNP8 / MSNFTP TCP Tests (Linux / macOS / Windows)
```bash
cmake -S . -B build-host -GNinja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

### 2. Cross-Compile Win32 x86 Binaries (Linux via MinGW-w64)
```bash
sudo apt-get install -y cmake ninja-build g++-mingw-w64-i686
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build build-win32
```

### 3. Native Windows Build (MSVC / Visual Studio 2022+)
```powershell
cmake -S . -B build-msvc -A Win32
cmake --build build-msvc --config Release
```

### 4. Escargot / Custom Server Configuration
`msnmsgr.exe` defaults to `m1.escargot.chat:1863` and respects the classic registry override without binary patching:
```
HKCU\Software\Microsoft\MSNMessenger
  Server (REG_SZ) = "m1.escargot.chat:1863"
```
You can also test against an Escargot or LAN MSNP8 server directly from the terminal:
```bash
./build-host/msn5_cli m1.escargot.chat:1863 user@escargot.chat 't=...'
```

### 5. Local Reference & PE Export Parity Verification (Optional — Requires Local MSI)
Place unmodified `msn-5.0.0540.zip` at `reference/downloads/msn-5.0.0540.zip`, unzip `MsnMessenger5.0.0540.msi`, extract streams with `cabextract -d reference/extracted/msn-5.0.0540 MsnMessenger5.0.0540.msi`, and run:
```bash
python3 tools/verify_reference.py
python3 tools/check_export_parity.py
```

## Repository Layout
```
msn-messenger-decomp/
├── cmake/mingw-i686.cmake       # MinGW-w64 32-bit Windows cross-compile toolchain
├── docs/                        # Architecture, MSNP8/MSNFTP specs, RE receipts, RTTI catalog
├── include/                     # MSNP8 FourCCs, COM TypeLib enums, msgsc CLSIDs, msgslang IDs
├── src/
│   ├── dgstub/                  # 100% decompiled msmsgs.exe launcher stub
│   ├── msgsc/                   # Decompiled msgsc.dll (2/2 exports + all 9 CLSIDs)
│   ├── net/                     # MSNP8 parser, MD5/CHL, Passport TWN + WinHTTP, MSNFTP, TCP sessions
│   ├── core/                    # CBLObject (CBuddy/CGroup) + CEmoticons (57 classic shortcuts)
│   ├── client/                  # Modernized Win32 msnmsgr.exe (CMSBLWindow, CIMesg, CSignOnDlg, CPopupMsg)
│   └── cli/                     # Portable msn5_cli terminal client
├── tests/                       # Unit + live 3-server MSNP8 & 5KB MSNFTP loopback TCP tests
└── tools/                       # MSVC RTTI extractor, hash verifier, export parity checker
```

## Related Sister Project
- **[CodaLilitari/netmeeting-decomp](https://github.com/CodaLilitari/netmeeting-decomp)** — Decompilation & modernization of Microsoft NetMeeting 3.01 (`4.4.3399.0`), which provides the T.120 Whiteboard and Application Sharing stack bridged by MSN Messenger 5.0's `CSBControlT120`.

## Provenance
Initiated by Richard Andrei Pemberton (`Coda Lilitari`) with binary reverse-engineering, RTTI analysis, and verification tooling by `Vespera (Antigravity, Google DeepMind)`.
