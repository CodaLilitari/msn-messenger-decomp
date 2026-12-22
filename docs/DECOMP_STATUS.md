# Status of every program, library and protocol part

What the code in this repository really does. "Checked" names the test that shows it. An original can export ten functions and do a hundred things behind them, so a matching export table is listed separately from working code.

## Programs and libraries

| File | Release | Exports | What it does today |
| --- | --- | ---: | --- |
| `msnmsgr.exe` | 5.0.0540 | none | **Signs in to a server.** Contact list, groups, blocking, status, conversations, alerts. [What is missing](GUI_PARITY.md#msn-messenger-500540) |
| `msn62.exe`, `msn75.exe`, `wlm85.exe`, `wlm2009.exe` | 6.2 to 2009 | none | Offline windows with sample contacts. `--demo` runs their protocol against a stand-in inside the same program |
| `msmsgs.exe` | 5.0 | none | **Complete.** A launcher that starts `msnmsgr.exe`, as at `0x00401F60` in the original |
| `msgsc.dll` | 5.0 | 2 of 2 | Partly. Knows the nine class IDs and passes requests on to a registered Messenger program. The original's 157 KB of automation objects are not rebuilt, and `msnmsgr.exe` does not register itself |
| `psmsong.dll` | 7.5 | 4 of 4 | Placeholder. The original hands the playing song from Windows Media Player to Messenger |
| `msgrapp.dll` | 7.5 | 4 of 4 | Placeholder. The original hosts activities and games |
| `transp.dll` | 2009 | 8 of 8 | Placeholder. The original carries the connection and picture transfers |
| `presim.dll` | 2012 | 10 of 10 | Placeholder. The original holds identities, presence and the protocol |
| `msn5_cli` | any | none | **Signs in**, shows the contact list, sends messages. Runs on Linux and macOS, too |

A placeholder has the original's export table, so that a program finds the entry points it expects. Its class factory creates nothing, and its service functions return `E_NOTIMPL`. The five messengers use none of these libraries. `tools/check_export_parity.py` compares the tables: 28 of 28 ordinals and names.

## Protocol library

| Part | Releases | State | Checked |
| --- | --- | --- | --- |
| Reading commands (`msnp8_parser.cpp`) | all | Works. Broken and oversized commands end the connection | Unit tests, fuzzer |
| A whole session (`live_client.cpp`) | 5.0 (`MSNP8`) | Works: sign-in, list, groups, blocking, status, name, conversations | Real server |
| Passport 1.4 sign-in (`passport_twn.cpp`, `passport_http.cpp`) | 5.0 to 7.5 | Works. HTTPS on Windows only | Real server, over plain HTTP and over HTTPS. When the certificate cannot be trusted, nothing is sent |
| Challenge answers (`msnp_chl.cpp`) | all | Work for both kinds of answer | Unit tests only. The Escargot version used here sends 5.0 clients no challenge |
| Contact list (`bl_object.cpp`) | 5.0 | Follows every list command | Unit tests, real server |
| Text messages (`message_text.cpp`) | all | Font, color, style, typing notices, any alphabet | Unit tests, fuzzer, real server |
| Picture objects and peer packets (`msn_object.cpp`, `msnslp_p2p.cpp`) | 6.2 to 2009 | Reading, writing and reassembly. No program uses them for a transfer yet | Unit tests, fuzzer |
| File transfer (`msnftp.cpp`) | 5.0, 6.2 | Invitations and data blocks. No program offers it yet | Unit tests, fuzzer |
| Status messages, nudges, SOAP sign-in, address book, offline messages, several places | 7.5 to 2012 | Building and reading the data. There is no session for these protocol versions yet | Unit tests, fuzzer |
| Emoticon shortcuts (`emoticons.cpp`) | 5.0 | All 58 in the table are recognized. The desktops offer 30 in the picker and show them as text | Unit tests |

The unit tests used to be described as live tests of all versions. They talk to small stand-in servers inside the test program, which answer exactly as the client expects. Only the 5.0 protocol has met an independent server.

## Original files

`tools/verify_reference.py` checks the six original archives and `tools/unpack_reference.sh` unpacks them. `tools/rtti_dump.py` lists their classes: 529 in 5.0, 1,215 in 6.2, 2,841 in 7.5 and 4,795 in 8.5. The 2009 and 2012 programs contain none.
