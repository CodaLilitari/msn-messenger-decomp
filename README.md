# MSN Messenger 5.0 Decompilation & Modernization

Clean-room-verified hybrid reverse engineering, decompilation, and modernized C/C++ restoration of **MSN Messenger 5.0** (`5.0.0540`), designed to interoperate cleanly with open-source MSNP8 revival servers such as [Escargot](https://escargot.chat/) and LAN servers without relying on aging DLL-injected binaries.

## Why MSN Messenger `5.0.0540` as Primary Baseline?
We audited both `4.7.2009` (`msmsgs.exe`, Windows Messenger XP branch) and `5.0.0540` (`msnmsgr.exe`, standalone MSN Messenger RTM) from the Internet Archive `MsnMessengerClients2` collection:
- **`5.0.0540` retains full MSVC C++ RTTI** (`525` TypeDescriptors and `849` VTables across `368` polymorphic classes in `msnmsgr.exe`, plus `69` TypeDescriptors and `110` VTables in `msgsc.dll`), whereas `4.7.2009` was compiled with RTTI stripped.
- **`5.0.0540` embeds original Microsoft PDB build tree paths** (`e:\messenger\clientv5.0\client\...`) and **3 complete COM TypeLibs** (`MessengerPriv`, `MessengerAPI`, `MsgrHost`).
- **`5.0.0540` is the final pure Win32/ATL classic MSN Messenger** right before MSN 6.x introduced DirectUI/Flash/MSNSLP bloat, and speaks **MSNP8**, which is natively supported by Escargot.
- `4.7.2009` is also retained locally in `reference/` (gitignored) for cross-version protocol/UI comparison.

## Clean-Room & Legal Policy
- **No original Microsoft binaries, installers, WAV sounds, GIFs/PNGs, or proprietary localization tables are committed to this repository.**
- Reference installers live strictly under `reference/` (gitignored) and are verified via `tools/verify_reference.py`.
- Primary reference archive: `MSN Messenger 5.0.0540 (English - United States).zip` (`MsnMessenger5.0.0540.msi`, SHA-1 `bbaa288512d0c3129f3c2714669b7c68fa19fd45`, SHA-256 `5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d`).

## Repository Layout
- `include/` — Reconstructed MSNP8 wire structures (`msnp8.h`), COM interfaces/enums (`msn_com.h`), `msgsc.dll` CLSIDs (`msn_guids.h`), and `msgslang.dll` numeric resource IDs (`msn_res_ids.h`).
- `src/dgstub/` — 100% instruction-verified `msmsgs.exe` (`e:\messenger\clientv5.0\client\dgstub\`).
- `src/msgsc/` — Decompiled `msgsc.dll` COM Automation wrapper DLL (`2/2` exact ordinal+name export parity + all 9 CLSIDs).
- `src/net/` — FourCC MSNP8 codec, RFC 1321 MD5 + binary-decoded `CHL`/`QRY` solver (`PROD0038W!61ZTF9` / `VT6PX?UQTM4WM%YR`), `CPassportLogin` Tweener parser + modern WinHTTP TLS 1.2/1.3 client, `MSNFTP` (`CFTNet`) invite/chunk codec, and cross-platform TCP `CMNSNet`/`CSWBNet` sessions.
- `src/core/` — `CBLObject` (`CBuddy`/`CGroup` FL/AL/BL/RL model) and `CEmoticons` (57 binary-verified classic shortcuts).
- `src/client/` & `src/cli/` — Modernized Win32 `msnmsgr.exe` (`CMSBLWindow` + `CIMesg` UI) and portable `msn5_cli` terminal client.
- `tests/` — Host unit tests + live multi-server localhost TCP MSNP8 (Dispatch + Notification + Switchboard) and 5KB multi-chunk `MSNFTP` integration tests.
- `docs/` — [ARCHITECTURE.md](docs/ARCHITECTURE.md), [DECOMP_STATUS.md](docs/DECOMP_STATUS.md), and [RTTI_CATALOG.md](docs/RTTI_CATALOG.md).
- `tools/` — MSVC RTTI/VTable extractor (`rtti_dump.py`), reference verifier (`verify_reference.py`), and PE export parity audit (`check_export_parity.py`).

## Building

### Host Unit Tests (Linux / macOS / Windows)
```bash
cmake -S . -B build-host -GNinja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

### Win32 x86 Binaries (Cross-compile on Linux via MinGW-w64)
```bash
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build build-win32
```

## Provenance
Initiated by Richard Andrei Pemberton (`Coda Lilitari`) with analysis and decompilation tooling by `Vespera (Antigravity, Google DeepMind)`.
