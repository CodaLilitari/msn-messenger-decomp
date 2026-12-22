# Contributing

## Windows match their release

Every change to a window must move it toward the look and behavior of its exact original release. The [acceptance criteria](AGENTS.md) cover layout, input, artwork and evidence. Original artwork stays optional and local: people choose their own files in the first-run window, use the built-in artwork, and can change that later without a script.

## Clean-room rules

1. **Never commit original Microsoft programs, installers, sounds, pictures or texts**, and no pictures that show original artwork.
2. Keep originals in `reference/` and dumps made from them in `analysis/`. Git ignores both. [How to get and unpack them](docs/REVERSE_ENGINEERING.md#unpacking-the-originals).
3. Resource numbers, class and interface layouts, GUIDs, format strings of the protocol and your own code are fine.
4. Read originals as data. Never run them.

## Finding out how the original works

1. List the classes of a program or library:
   ```bash
   python3 tools/rtti_dump.py reference/extracted/msn-5.0.0540/msnmsgrexe.ADEB440D_7847_4F65_80BD_899870ED2EC9 --out analysis/msnmsgr_5.0_rtti.json
   ```
2. Look up the class in [docs/RTTI_CATALOG.md](docs/RTTI_CATALOG.md) and read its methods in a disassembler.
3. Compare with a real server. **A stand-in server written by the same person proves little**, because it answers the way its author expects. The 5.0 client passed all its stand-in tests and could not load a contact list from a real server.
4. Write down addresses in the code and in [docs/REVERSE_ENGINEERING.md](docs/REVERSE_ENGINEERING.md).

## Before opening a pull request

```bash
cmake -S . -B build-host -GNinja && cmake --build build-host && ctest --test-dir build-host --output-on-failure
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake && cmake --build build-win32 --target all desktop_tests
tools/check_live_server.sh build-host      # The library on a private Escargot server
tools/check_desktop.sh build-win32         # The desktops under Wine, offline and on that server
```

GitHub repeats all of this, adds a build with memory checks, and runs the last script on Windows itself, too. The two scripts download Escargot into `build/` on their first run. It is licensed for non-commercial use and is not part of this project. They need Python 3 with `venv`, `git` and `curl`. The second one also needs `openssl` and, on Linux, 32-bit Wine and Xvfb.

- **Code that reads data from a server or another person** belongs in `tests/fuzz_msn.cpp`, too. The first lines of that file say how to run it.
- **Checks in tests** use `CHECK` from `tests/check.h`. `assert()` disappears from optimized builds, together with the call inside it.
- **With the originals at hand**, run `python3 tools/check_export_parity.py`.
- **Update** the [status table](docs/DECOMP_STATUS.md), the [screen checklist](docs/GUI_PARITY.md) and [HANDOFF.md](HANDOFF.md). Say what does not work yet.
