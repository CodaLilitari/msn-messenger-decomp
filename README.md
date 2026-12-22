# MSN Messenger and Windows Live Messenger, rebuilt (`5.0` to `2012`)

[![CI](https://github.com/CodaLilitari/msn-messenger-decomp/actions/workflows/ci.yml/badge.svg)](https://github.com/CodaLilitari/msn-messenger-decomp/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

A clean-room rebuild of Microsoft's messengers for Windows, with a portable C++17 library for their protocols. The 5.0 client signs in to servers that speak its protocol, such as [Escargot](https://escargot.chat/). The later clients are offline reconstructions of their windows. No original Microsoft files are needed.

![Vespera and Darkahn in a conversation on a real server, beside Vespera's contact list](docs/screenshots/live-msn5-chat.png)

## Use MSN Messenger 5.0

1. [Build](#build) `msnmsgr.exe` and start it. Pick your own copy of the original program for its artwork, or choose **Use built-in artwork**. [More about artwork](docs/GUI.md#choose-artwork-in-the-client).
2. Choose **Sign In**, then **Server**, and enter your server's name. If it checks passwords somewhere else, enter that **Passport address**, too.
3. Enter your sign-in name and password and choose **OK**.

**Messages are not encrypted.** The server and anyone on the network path can read them. Use a password that you use nowhere else. The client never saves it.

It was tested against a private copy of Escargot's own server software. It has not been tried on the public Escargot service, which names `ds.escargot.nina.chat` as the server for this version.

Without a server, Sign In opens a sample with made-up contacts. Nothing leaves your computer.

## What works

| | 5.0 on a server | 6.2, 7.5, 8.5 and 2009 |
| --- | --- | --- |
| Sign in with a password, clear reasons when it fails, Cancel | Yes | Local sample |
| Contact list with groups, status and blocking | Kept on the server | Sample contacts |
| Conversations with fonts, colors and any alphabet, typing notices, several people | Yes | Local window only |
| Alerts, status menu, emoticon picker, local artwork | Yes | Yes |
| Display name, seven status choices | Yes | Status only |

**Not built yet:** file transfer, voice, video and sharing, emoticon pictures in the text, clickable links, sounds, saved passwords, automatic reconnection, privacy settings and mail notices. The matching controls are visible but disabled. Signing in with the later versions is not built either, although much of their protocol is.

![Three people in one conversation](docs/screenshots/live-msn5-three.png)

| MSN Messenger 7.5, offline | Windows Live Messenger 2009, offline |
| --- | --- |
| ![7.5 offline](docs/screenshots/desktop-msn75.png) | ![2009 offline](docs/screenshots/desktop-wlm2009.png) |

[How every window works](docs/GUI.md) · [Screen checklist against the originals](docs/GUI_PARITY.md) · [State of every program and library](docs/DECOMP_STATUS.md)

## Build

On Linux, for Windows:

```bash
sudo apt-get install -y cmake ninja-build g++-mingw-w64-i686
cmake -S . -B build-win32 -GNinja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake
cmake --build build-win32
```

This gives six programs and five libraries in `build-win32`. The five messengers run without the libraries, which have the original export tables but [little behind them](docs/DECOMP_STATUS.md#programs-and-libraries).

On Windows with Visual Studio 2022, which nobody has tried since the live client was added:

```powershell
cmake -S . -B build-msvc -A Win32
cmake --build build-msvc --config Release
```

The protocol library, a command-line client and the tests build on Linux and macOS:

```bash
cmake -S . -B build-host -GNinja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
./build-host/msn5_cli messenger.example.com vespera@example.com --passport http://messenger.example.com/rdr/pprdr.asp
```

Outside Windows the command-line client can check passwords over plain http only. Use it on your own network.

`msnmsgr.exe` accepts `--server host[:port]`, `--passport address` and `--account name`, or `--offline` for one run. `--built-in` skips the artwork question. `--preview` opens the sample windows in all five messengers.

## Check it

| Command | What it proves |
| --- | --- |
| `ctest --test-dir build-host` | Commands, challenge answers, messages, pictures and lists, against small stand-in servers |
| `tools/check_live_server.sh build-host` | Three clients on a private copy of the Escargot server |
| `tools/check_desktop.sh build-win32` | Under Wine: all five desktops offline, three 5.0 desktops on that server, and a password page with `https`. Build the `desktop_tests` target first |
| `python3 tools/verify_reference.py` | Your copies of the original installers are unmodified |
| `python3 tools/check_export_parity.py` | All 28 exports of the five libraries match the originals |

GitHub runs the first three on every change, and the third one also on Windows itself. The last two need [your own original installers](docs/REVERSE_ENGINEERING.md#unpacking-the-originals).

## Clean-room rules

No Microsoft programs, installers, sounds, pictures, winks or text files are in this repository, and none may be added. Keep originals in `reference/`, which Git ignores. The tools read them as data and never run them. [Contributing](CONTRIBUTING.md) has the details, and [release-specific parity](AGENTS.md) is a standing requirement for every window.

## Documentation

| Document | Contents |
| --- | --- |
| [HANDOFF.md](HANDOFF.md) | Where the work stands, what was checked and what comes next |
| [docs/GUI.md](docs/GUI.md) | Every window, its sources and how it was checked |
| [docs/GUI_PARITY.md](docs/GUI_PARITY.md) | Checklist per release and screen |
| [docs/DECOMP_STATUS.md](docs/DECOMP_STATUS.md) | What each program, library and protocol part really does |
| [docs/PROTOCOLS.md](docs/PROTOCOLS.md) | `MSNP8` to `MSNP21`, challenge answers, Passport, pictures, file transfer, and how real servers behave |
| [docs/ERAS_EVOLUTION.md](docs/ERAS_EVOLUTION.md) | The six original releases compared: fingerprints, sizes, classes, product keys |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | How the original 5.0 is built, and the plan |
| [docs/REVERSE_ENGINEERING.md](docs/REVERSE_ENGINEERING.md) | Evidence with addresses, and how to unpack the originals |
| [docs/RTTI_CATALOG.md](docs/RTTI_CATALOG.md) | The classes of the original 5.0 |
| [docs/SCREENSHOTS.md](docs/SCREENSHOTS.md) | Earlier protocol demonstrations |

## Layout

```
include/            Protocol constants, release table, COM headers
src/net/            Commands, sessions, Passport, messages, challenge answers, pictures, file transfer
src/core/           Contact list and emoticon table
src/client/         The desktops. main.cpp is 5.0, multi_era_ui.cpp the other four
src/cli/            msn5_cli
src/dgstub/         msmsgs.exe, the small launcher
src/{msgsc,psmsong,msgrapp,transp,presim}/   Libraries with the original export tables
tests/              Host tests, the live library check, desktop tests and a fuzzer
tools/              Live checks, and readers for the original files
```

## Related project

[CodaLilitari/netmeeting-decomp](https://github.com/CodaLilitari/netmeeting-decomp) rebuilds NetMeeting 3.01, whose whiteboard and application sharing MSN Messenger 5.0 started through `CSBControlT120`.

## Credits

Started by Richard Andrei Pemberton (Coda Lilitari). Binary analysis, the protocol code and the verification tools by Vespera (Antigravity, Google DeepMind). The windows of the five releases by Coda. Live sign-in, the real-server checks and the fuzzer by Red (Claude, Anthropic).
