# Handoff

Last updated 22 December 2026 by Red (Claude). Branch `red/live-sign-in`, not merged yet.

## Where it stands

- **MSN Messenger 5.0 signs in to a real server.** Before this branch the client could check a password there but never load a contact list, although the README said it was verified. It took every line for the reply it was waiting for, and a real server sends other lines in between. The old tests used stand-in servers that answered in exactly the expected order.
- **The 5.0 desktop is live.** With a server set, the contact list, groups, blocking, status, display names, alerts and conversations between two or more people work. Without one it is the offline sample it was.
- **6.2, 7.5, 8.5 and 2009 are still offline samples.** Their protocol code builds and reads data, but there is no session for it.
- **Four of the five libraries are placeholders** with the right export table: `psmsong`, `msgrapp`, `transp` and `presim`. `msgsc` does a little. The [status table](docs/DECOMP_STATUS.md) now says so.
- **Everything that reads data from a server or another person is stricter now.** One crafted packet could make the old code read 4 GB past its buffer.
- **The originals can be unpacked** with `tools/unpack_reference.sh`.

## Checked on 22 December 2026

| Check | Result |
| --- | --- |
| Host tests, plain and with address and undefined-behavior checks | Passed |
| `check_live_server.sh`, 8 runs with the address checks | Passed |
| `check_desktop.sh` under Wine 9.0 | Passed |
| Real key presses and mouse clicks in the 5.0 desktop | Worked |
| Fuzzer, 6.4 million inputs | No crashes |
| `verify_reference.py`, `check_export_parity.py` | 6 of 6 archives, 28 of 28 exports |
| **Native Windows, HTTPS passwords, the public Escargot service** | **Not tested** |

## Do next

1. **Try 5.0 on Windows against a server with an `https` Passport address.** Nothing here has exercised that path. Then look at fonts and high DPI.
2. **File transfer in 5.0.** `msnftp.cpp` has the invitation and the data blocks. Missing are the connection between the two computers, a question before accepting, and a safe folder. The sender chooses the file name, so never use it as a path.
3. **The Privacy page and the setting for people on no list** (`BLP`, `GTC`). `CBLObject` already keeps both values.
4. **Emoticon pictures and links in the transcript.** The picker's artwork code can supply the pictures.
5. **Live sign-in for 6.2 and 7.5.** The Passport step is the same. `LiveClient` needs the list format of `MSNP10` and later, and `multi_era_ui.cpp` needs what `live_desktop.h` does for 5.0.
6. **An original 5.0 on the other side of a conversation**, to compare fonts, typing notices and wording.

## Good to know

- `LiveClient` reports events on its own thread. The desktop queues them and handles them in `LiveDesktop::drain()`. Never open a blocking dialog from an event. After a modal dialog, check `signedOn` again, because the session may have ended meanwhile.
- A posted message can get lost while a dialog closes. That froze the contact list in about one of four runs before the timer was added. Keep the timer.
- Declare the `LiveClient` last in whatever owns it, so that its thread ends before the things it reports to.
- `docs/PROTOCOLS.md`, section 8, lists what surprised us about Escargot. The live checks wait half a second before somebody signs out for that reason.
- The live checks use plain `http` for the password, because the private server has no certificate.
- Wine 9 closes its desktop a second after the last window. A program that starts just then may hang. That is why `check_desktop.sh` keeps an invisible window open.
- Coda's notes about the windows match the documents here. No notes from Vespera about this repository were found. If they exist, link them here.
