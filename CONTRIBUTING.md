# Contributing to `msn-messenger-decomp`

## Standing GUI parity requirement

Every desktop change must move the client toward the documented appearance and behavior of its exact original release. Follow the [GUI acceptance criteria](AGENTS.md) for layout, input, artwork and runtime evidence. Keep original media optional and local. Users must be able to choose their own files in a first-run window, use built-in artwork and change that choice later without a script.

## Clean-Room & Asset Policy
1. **Never commit original Microsoft binaries, MSI installers, `.wav` sounds, `.gif`/`.png` artwork, or copyrighted localized strings from `msgslang.dll`.**
2. Keep local reference installers strictly inside `reference/` and generated JSON dumps inside `analysis/` (both are covered by `.gitignore`).
3. Only numeric resource IDs (`include/msn_res_ids.h`), class/interface structures, GUIDs, and clean-room code belong in git.

## RTTI-Driven Reverse Engineering Workflow
1. Regenerate the local RTTI JSON dump for `msnmsgr.exe` or `msgsc.dll` if needed:
   ```bash
   python3 tools/rtti_dump.py reference/extracted/msn-5.0.0540/msnmsgrexe.ADEB440D_7847_4F65_80BD_899870ED2EC9 --out analysis/msnmsgr_5.0_rtti.json
   ```
2. Look up the target class's VTable virtual address and inheritance tree in `docs/RTTI_CATALOG.md`.
3. Cross-check wire behavior against both binary disassembly and live Escargot / loopback mock servers.
4. Cite exact virtual addresses and struct offsets in code comments and `docs/REVERSE_ENGINEERING.md`.

## Verification Checklist Before Opening a PR
- Host build & unit + live TCP loopback tests pass:
  ```bash
  cmake -S . -B build-host -GNinja && cmake --build build-host && ctest --test-dir build-host --output-on-failure --timeout 15
  ```
- Win32 x86 MinGW cross-build passes cleanly:
  ```bash
  cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake && cmake --build build-win32
  ```
- PE export parity passes (when local reference MSI streams are present):
  ```bash
  python3 tools/check_export_parity.py
  ```
- Update `docs/DECOMP_STATUS.md` and `docs/REVERSE_ENGINEERING.md` for newly verified modules or methods.
