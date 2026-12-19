# MSN Messenger & Windows Live Messenger Decompilation & Modernization (`5.0` – `2012`)

[![CI](https://github.com/CodaLilitari/msn-messenger-decomp/actions/workflows/ci.yml/badge.svg)](https://github.com/CodaLilitari/msn-messenger-decomp/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

Binary-verified clean-room reverse engineering, decompilation, and modernized C/C++ restoration of the entire **Microsoft MSN Messenger (`5.0` – `7.5`) and Windows Live Messenger (`8.5` – `2012`)** lineage, built for open-source revival networks such as [Escargot](https://escargot.chat/) and self-hosted LAN servers without relying on unpatched legacy binaries or DLL-injection patchers.

![MSN & Windows Live Messenger 6-Era Clean-Room Lineage](docs/screenshots/eras-evolution.png)

## First launch

Open the rebuilt desktop client. Choose **Browse** and **Use selected artwork** to read matching files from your own copy, **Use built-in artwork** to continue without them, or **Decide later**. Revisit **Help → Artwork** to change the next launch or reset the saved choice. No script is required. [See supported files and screenshots](docs/GUI.md).

**For contributors** — [Release-specific GUI parity](AGENTS.md) is a standing requirement. Document the original screen, verify the running client and identify remaining differences.

## Highlights
- **6 unmodified retail eras reverse-engineered & hash-verified (`2002` – `2012`):** `5.0.0540` (`MSNP8`), `6.2.0205` (`MSNP10`), `7.5.0324` (`MSNP12`), `8.5.1302` (`MSNP15`), `14.0.8117` / WLM 2009 (`MSNP18`), and `16.4.3528` / WLM 2012 (`MSNP21`).
- **11 standalone Win32 x86 binaries + portable CLI building cleanly** (statically linked MinGW-w64 runtime + MSVC/CMake):
  - **6 Win32 Executables:** `msmsgs.exe` (100% instruction-verified `dgstub`), `msnmsgr.exe` (`5.0`), `msn62.exe` (`6.2`), `msn75.exe` (`7.5`), `wlm85.exe` (`8.5`), and `wlm2009.exe` (`2009` / `14.0`).
  - **5 Rebuilt DLLs with `28/28` exact ordinal + name PE export parity:** `msgsc.dll` (`2/2`), `psmsong.dll` (`4/4`), `msgrapp.dll` (`4/4`), `transp.dll` (`8/8`), and `presim.dll` (`10/10`), audited continuously by `tools/check_export_parity.py`.
- **Binary-decoded `CHL`/`QRY` engine across all 6 eras:** Decoded every retail `PROD` ID/key pair (`^ 0xB7` from `5.0` through `14.0`, and plaintext in `16.4` `presim.dll`) and instruction-verified `7.5.0324`'s 64-bit modular `CHL` hash at `0x007B221A` (`0x0E79A9C1` / `0x7FFFFFFF`).
- **Unified `MSNP8` – `MSNP21` wire stack & live TCP tests:**
  - `test_msnp8`: Live 3-server `MSNP8` Dispatch -> NS -> Switchboard session + 5KB multi-chunk `MSNFTP` transfer.
  - `test_msnp_eras`: All 6 eras' `CHL`/`QRY` hashes, RFC 3174 SHA-1 + `<msnobj>` `SHA1D`/`SHA1C`, live 4-chunk 4,200B **MSNSLP/1.0 + MSNP2P v1** Display Picture TCP transfer, `UUX`/`UBX` Personal Status Message + `CurrentMedia`, Nudges (`ID: 1`), SOAP Passport 3.0 RPS/SSO, SOAP `ABFindAll` + `OIM`, and live **MSNP18 MPOP** TCP handshake!

## Desktop windows

MSN Messenger 6.2 through Windows Live Messenger 2009 start at their [signed-out windows](docs/GUI.md#try-the-sign-in-screens). Choose **Sign In** to enter the offline sample roster. Password entry is disabled. The 5.0 dialog opens from **File → Sign In** and retains its local server settings.

Run `msn75.exe --preview` to open an offline contact list, conversation and alert. The same switch works in the 5.0, 6.2, 8.5 and 2009 clients. The [window reconstruction notes](docs/GUI.md) describe the per-version layouts, controls, optional local artwork, reference evidence and remaining gaps. For a matching installation, `--artwork` accepts an explicit resource file at launch.

| MSN Messenger 5.0 | MSN Messenger 7.5 | Windows Live Messenger 2009 |
|---|---|---|
| ![5.0 offline](docs/screenshots/desktop-msnmsgr.png) | ![7.5 offline](docs/screenshots/desktop-msn75.png) | ![2009 offline](docs/screenshots/desktop-wlm2009.png) |

[Offline alerts and settings](docs/GUI.md#try-the-offline-alerts) · [Current desktop views](docs/GUI.md#desktop-captures) · [Emoticon picker](docs/GUI.md#insert-an-emoticon) · [Release and screen parity checklist](docs/GUI_PARITY.md) · [Earlier protocol demonstrations](docs/SCREENSHOTS.md)

## Clean-Room & Legal Policy
- **Zero original Microsoft binaries, installers, WAV sounds, GIFs/PNGs, Winks, or copyrighted localization strings are committed to this repository.**
- Reference installers live strictly under `reference/` (gitignored) and are hash-verified locally via `tools/verify_reference.py` (`6/6` baselines listed in [docs/ERAS_EVOLUTION.md](docs/ERAS_EVOLUTION.md)).

## Documentation Index
| Document | Contents |
|---|---|
| [docs/ERAS_EVOLUTION.md](docs/ERAS_EVOLUTION.md) | Complete 6-era (`5.0`–`2012`) binary archaeology: SHA-256 baselines, RTTI growth (`529 -> 4,795`), `^ 0xB7` `PROD` key table, `FlashBang` Wink verifier, and DLL split history |
| [docs/SCREENSHOTS.md](docs/SCREENSHOTS.md) | Live Wine 10 + Xvfb captures for `5.0`, `6.2`, `7.5`, `8.5`, and `2009`, plus exact capture commands |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | PE inventory, original PDB paths, RTTI subsystem architecture, COM TypeLibs, and phased roadmap |
| [docs/PROTOCOLS.md](docs/PROTOCOLS.md) | Wire specifications for `MSNP8`–`MSNP21`, 64-bit `CHL`, `<msnobj>`, MSNSLP/MSNP2P, `UUX`/Nudges, Passport Tweener & SOAP RPS, `ABFindAll`, `OIM`, `MSNFTP`, and MPOP |
| [docs/REVERSE_ENGINEERING.md](docs/REVERSE_ENGINEERING.md) | Reproducible binary receipts (VAs, XOR key decoding, `CMNSNet` offsets, `msgsc`/`psmsong`/`msgrapp`/`transp`/`presim` exports) |
| [docs/RTTI_CATALOG.md](docs/RTTI_CATALOG.md) | Auto-generated catalog of polymorphic C++ classes, primary VTable VAs, method counts, and hierarchies from `5.0` `msnmsgr.exe` & `msgsc.dll` |
| [docs/DECOMP_STATUS.md](docs/DECOMP_STATUS.md) | Module, binary, export parity (`28/28`), and subsystem progress ledger |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Clean-room rules, RTTI/RE workflow, Escargot testing, and CI guidelines |

## Quick Start

### 1. Build & Run Host Unit + Live MSNP8 / MSNP10–21 / MSNSLP P2P / MSNFTP TCP Tests
```bash
cmake -S . -B build-host -GNinja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

### 2. Cross-Compile All 11 Standalone Win32 x86 Binaries (Linux via MinGW-w64)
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

### 4. Local Reference & PE Export Parity Verification (Optional — Requires Local Archive.org Zips)
```bash
python3 tools/verify_reference.py       # Verifies all 6/6 unmodified retail archives
python3 tools/check_export_parity.py    # Verifies 28/28 exact ordinal+name exports across 5 DLLs
```

## Repository Layout
```
msn-messenger-decomp/
├── cmake/mingw-i686.cmake       # MinGW-w64 32-bit Windows cross-compile toolchain
├── docs/                        # Multi-era lineage, protocols, RE receipts, screenshots, diagrams
├── include/                     # msn_eras.h (5.0–2012 keys/metadata), MSNP FourCCs, COM headers
├── src/
│   ├── dgstub/                  # 100% decompiled msmsgs.exe launcher stub
│   ├── msgsc/                   # Rebuilt msgsc.dll (2/2 exports + all 9 CLSIDs)
│   ├── psmsong/                 # Rebuilt 7.5 psmsong.dll (4/4 exports, Now Playing)
│   ├── msgrapp/                 # Rebuilt 7.5 msgrapp.dll (4/4 exports, Activities/Games)
│   ├── transp/                  # Rebuilt 14.0 transp.dll (8/8 exports, WLM 2009 transport)
│   ├── presim/                  # Rebuilt 16.4 presim.dll (10/10 exports, MSNP17–21 presence/IM)
│   ├── net/                     # MSNP8–21 parser, MD5 + 64-bit CHL, <msnobj>, MSNSLP P2P, SOAP/RPS/OIM/MPOP, MSNFTP
│   ├── core/                    # CBLObject (CBuddy/CGroup) + CEmoticons (57 classic shortcuts)
│   ├── client/                  # Interactive Win32 clients: msnmsgr.exe (5.0) + msn62/msn75/wlm85/wlm2009
│   └── cli/                     # Portable msn5_cli terminal client
├── tests/                       # test_msnp8 + test_msnp_eras (live MSNP8–21, MSNSLP P2P, MSNFTP TCP tests)
└── tools/                       # MSVC RTTI extractor, 6-era hash verifier, 28/28 export parity checker
```

## Related Sister Project
- **[CodaLilitari/netmeeting-decomp](https://github.com/CodaLilitari/netmeeting-decomp)** — Decompilation & modernization of Microsoft NetMeeting 3.01 (`4.4.3399.0`), which provides the T.120 Whiteboard and Application Sharing stack bridged by MSN Messenger's `CSBControlT120`.

## Provenance
Initiated by Richard Andrei Pemberton (`Coda Lilitari`) with binary reverse-engineering, RTTI analysis, multi-era protocol implementation, and verification tooling by `Vespera (Antigravity, Google DeepMind)`.
