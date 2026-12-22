# Messenger protocols (`MSNP8` in detail, `MSNP10` to `MSNP21` in outline)

Sections 1 to 7 describe `MSNP8`, the protocol of 5.0. Addresses refer to the unmodified `msnmsgr.exe` 5.0.0540. The library speaks this protocol with a real server, checked by `tools/check_live_server.sh`. Section 8 says how that server behaves where the original gives no answer. Section 9 covers the later versions, which are built and read by the library but have not met a real server.

---

## 1. MSNP8 Framing & FourCC Command Dispatch

In `msnmsgr.exe`, `CMNSNet` and `CSWBNet` encode every 3-letter command verb plus trailing space as a little-endian 32-bit ASCII FourCC (verified at `0x004856AB`: `push 0x20595251` = `'QRY '`).

- Standard line delimiter: `\r\n`.
- Transaction ID (`m_dwTrID`, stored at `CMNSNet + 0x6CFC`) starts at `1` and increments per outgoing request.
- **Payload commands** (followed immediately by `<length>` raw bytes with no extra trailing `\r\n`):
  - `MSG <trid> <ack> <len>\r\n<payload>` (Client -> SB) / `MSG <email> <friendly> <len>\r\n<payload>` (Server -> Client)
  - `NOT <len>\r\n<payload>` (Server -> Client)
  - `QRY <trid> <productId> <len>\r\n<digest>` (Client -> NS, **3 params -> has payload**)
  - **Important distinction:** Server -> Client `QRY <trid>\r\n` has **1 param and NO payload**.
- Replies carry the number of their request, but **other commands can arrive in between**. A client must wait for the reply it needs and handle everything else on the way. The server greets with `MSG Hotmail Hotmail <len>` right after the sign-in, for example, before it answers `SYN`.
- This library ends the connection when a line passes 16 KiB, a payload passes 1 MiB or a length is not a number. Those limits are ours.

---

## 2. Dispatch -> Notification Server Login State Machine (`CMNSNet`)

1. **TCP Connect** to the first server, port 1863. The original uses `messenger.hotmail.com`, or the name in `HKCU\Software\Microsoft\MSNMessenger\Server`. For 5.0 the public Escargot service names `ds.escargot.nina.chat` on its [connection page](https://escargot.chat/connecting).
2. **Protocol & Version Negotiation:**
   ```
   C->S: VER 1 MSNP8 CVR0\r\n
   S->C: VER 1 MSNP8 CVR0\r\n
   C->S: CVR 2 0x0409 winnt 5.1 i386 MSNMSGR 5.0.0540 MSMSGS <passportEmail>\r\n
   S->C: CVR 2 <recommended> <min> <latest> <downloadUrl> <infoUrl>\r\n
   ```
   The format string at `0x0045A56C` ends with the sign-in name.
3. **Dispatch Redirect (`XFR NS`):**
   ```
   C->S: USR 3 TWN I <passportEmail>\r\n
   S->C: XFR 3 NS <nsHost:nsPort> 0 <dsHost:dsPort>\r\n
   ```
   Client closes the Dispatch socket, connects to `<nsHost:nsPort>`, and repeats `VER` / `CVR` / `USR TWN I`. A server that needs no second machine skips this step.
4. **Passport 1.4 Tweener Challenge (`USR TWN S`):**
   ```
   S->C: USR 3 TWN S <challengeString>\r\n
   ```
   Client authenticates over HTTPS via `CPassportLogin` (see Section 3) to obtain ticket `t=...&p=...`, then sends:
   ```
   C->S: USR 4 TWN S <ticket>\r\n
   S->C: USR 4 OK <passportEmail> <urlEncodedFriendlyName> <verified> <kids>\r\n
   ```
5. **Contact List Synchronization (`SYN` / `GTC` / `BLP` / `LSG` / `LST`):**
   ```
   C->S: SYN 5 0\r\n
   S->C: SYN 5 <listVersion> <contactCount> <groupCount>\r\n
   S->C: GTC <A|N>\r\n
   S->C: BLP <AL|BL>\r\n
   S->C: LSG <groupId> <urlEncodedGroupName> 0\r\n
   S->C: LST <passport> <urlEncodedFriendlyName> <listBitmask> [groupCsv]\r\n
   ```
   **`LST` Bitmasks (`msn::core::ListMask`):**
   - `1` (`0x01`): `FL` (Forward List)
   - `2` (`0x02`): `AL` (Allow List)
   - `4` (`0x04`): `BL` (Block List)
   - `8` (`0x08`): `RL` (Reverse List)
6. **Initial Presence (`CHG` / `ILN` / `NLN` / `FLN`):**
   ```
   C->S: CHG 6 NLN <capabilities>\r\n
   S->C: CHG 6 NLN <capabilities>\r\n
   S->C: ILN 6 <status> <passport> <friendlyName> [clientId]\r\n
   ```
   The original writes `"%lu %s %d"` at `0x0045B73C`. **The number is required.** A server may ignore the command without it and then never report anybody's status. 5.0 sends 0.

   Valid presence codes (`include/msn_com.h`): `NLN` (Online), `BSY` (Busy), `IDL` (Idle), `BRB` (Be Right Back), `AWY` (Away), `PHN` (On the Phone), `LUN` (Out to Lunch), `HDN` (Appear Offline), `FLN` (Offline).

---

## 3. Passport 1.4 Tweener (`CPassportLogin`)

Implemented in `src/net/passport_twn.cpp` and `src/net/passport_http.cpp`. On Windows the requests use WinHTTP, which follows the system's TLS settings. Elsewhere only plain `http` addresses work.

1. `GET https://nexus.passport.com/rdr/pprdr.asp` (or Escargot Nexus URL).
2. Read `PassportURLs:` response header and extract `DALogin=<host/path>`.
3. `GET https://<DALogin>` with exact header verified in `msnmsgr.exe`:
   ```http
   Authorization: Passport1.4 OrgVerb=GET,OrgURL=http%3A%2F%2Fmessenger%2Emsn%2Ecom,sign-in=<urlenc_email>,pwd=<urlenc_pwd>,<twnChallenge>
   ```
4. Follow HTTP `302` `Location:` redirects manually (preserving the `Authorization` header). A request that began with `https` never continues over `http`, because the header holds the password.
5. On HTTP `200`, parse `Authentication-Info:` for `da-status=success` and extract `from-PP='<ticket>'`.

---

## 4. Client Challenge-Response (`CHL` / `QRY`)

Verified directly from `msnmsgr.exe` `5.0.0540` (`0x004FC5CD`, `0x0046505A`, `0x004855D0`):
- **Product ID** (`0x00465080 ^ 0xB7`): `PROD0038W!61ZTF9`
- **Product Key** (`0x004079A8 ^ 0xB7`): `VT6PX?UQTM4WM%YR`
- **Exchange:**
  ```
  S->C: CHL 0 <challenge>\r\n
  C->S: QRY <trid> PROD0038W!61ZTF9 32\r\n<lowercase_hex_md5(challenge + "VT6PX?UQTM4WM%YR")>
  S->C: QRY <trid>\r\n
  ```
- The server used for the live checks sends 5.0 clients no challenge, so this step is covered by unit tests only.
- Exact `CMNSNet::SendQRY` guards (`0x004855E7..0x00485630`): rejects `productId` containing `\r`/`\n`, length `0` or `> 64`, or digest length `> 256`.

---

## 5. Switchboard Messaging (`CSWBNet`)

1. Request SB on NS: `XFR <trid> SB\r\n` -> `XFR <trid> SB <sbHost:sbPort> CKI <authKey>\r\n`.
2. Connect to `<sbHost:sbPort>`:
   - Initiator: `USR 1 <myEmail> <authKey>\r\n` -> `USR 1 OK ...`, then `CAL 2 <peerEmail>\r\n` -> `CAL 2 RINGING ...` -> `JOI <peerEmail> <peerFriendly>\r\n`.
   - Callee (triggered by NS `RNG <sessionId> <sbHost:sbPort> CKI <authKey> <caller> <callerFriendly>`): `ANS 1 <myEmail> <authKey> <sessionId>\r\n` -> `IRO ...` -> `ANS 1 OK\r\n`.
3. Instant message payload (`MSG <trid> A <len>\r\n`):
   ```
   MIME-Version: 1.0\r\n
   Content-Type: text/plain; charset=UTF-8\r\n
   X-MMS-IM-Format: FN=MS%20Sans%20Serif; EF=; CO=0; CS=0; PF=22\r\n
   \r\n
   <UTF-8 message body>
   ```
   The style line is written by `"FN=%s; EF=%s; CO=%lx; CS=%x; PF=%x"` at `0x004434E8`: font name, effects (`B`, `I`, `U`, `S`), color as blue-green-red in hexadecimal, character set and pitch. Typing notices use `Content-Type: text/x-msmsgscontrol` and `TypingUser: <email>`, followed by two empty lines (`0x00443385`).
4. The original stops accepting text after 400 characters, or 119 for a mobile phone (`0x00430B95`).
5. More people: `CAL` again in the same conversation. Everybody present gets `JOI`, the newcomer gets one `IRO` per person. `BYE <email>` reports somebody leaving, with a trailing `1` when the server closed an idle connection.

---

## 6. Changing the contact list

Every reply and notice carries the new list version. Notices about other people use request number 0.

| Command | Request, with its place in the original | Reply |
| --- | --- | --- |
| Add to a list | `ADD <trid> <FL,AL,BL> <email> <name> [group]` (`0x0048C172`) | `ADD <trid> <list> <version> <email> <name> [group]` |
| Remove | `REM <trid> <list> <email> [group]` (`0x0052381A`) | `REM <trid> <list> <version> <email> [group]` |
| Change a name | `REA <trid> <email> <name>` (`0x0052481E`) | `REA <trid> <version> <email> <name>` |
| Groups | `ADG`, `REG` and `RMG` | The same with the version and the group's number |

- Your own display name changes with `REA` on your own address.
- `ADD 0 RL <version> <email> <name>` means that somebody added you. The original then asks whether that person may see you (dialog 221).
- Blocking moves a person from the allow list to the block list: `REM AL`, then `ADD BL`.
- Moving a contact to another group adds the new copy first and removes the old one second. A contact without a group left would disappear.

---

## 7. Classic File Transfer (`MSNFTP`, `CFTNet` / `CFTConnection`)

1. **Negotiation over Switchboard** (`Content-Type: text/x-msmsgsinvite; charset=UTF-8`):
   - `Application-GUID: {5D3E02AB-6190-11d3-BBBB-00C04F795683}` (verified in `msnmsgr.exe` @ `0x0040D3F0`)
   - `Invitation-Command`: `INVITE` -> `ACCEPT` (with `IP-Address`, `Port` default `6891`, `AuthCookie`) or `CANCEL`.
2. **Direct TCP Transfer (`src/net/msnftp.cpp`):**
   ```
   Receiver -> Sender: VER MSNFTP\r\n
   Sender -> Receiver: VER MSNFTP\r\n
   Receiver -> Sender: USR <receiverEmail> <authCookie>\r\n
   Sender -> Receiver: FIL <fileSizeBytes>\r\n
   Receiver -> Sender: TFR\r\n
   Sender -> Receiver: [binary chunks until fileSizeBytes sent]
   Receiver -> Sender: BYE 16777989\r\n
   ```
3. **3-Byte Binary Chunk Header:**
   - Byte 0: `0x00` = data chunk, `0x01` = cancel (`CCL`)
   - Byte 1: `len & 0xFF` (little-endian low byte)
   - Byte 2: `(len >> 8) & 0xFF` (little-endian high byte, max classic payload `2045` bytes per 2048-byte frame)
   - Followed immediately by `len` raw file bytes.

---

## 8. How a real server behaves

Observed with [Escargot](https://gitlab.com/escargot-chat/server) at commit `9cddb9cf`, the version that `tools/with_msn_server.sh` runs. Others may differ.

- It ignores `CHG` without the capability number and says nothing.
- It closes a conversation when a `MSG` payload passes 1,664 bytes.
- It removes a contact and may still answer error 216 or 205. Removing somebody from a group also removes the reverse entry of the other person.
- Changes that concern somebody who is offline are stored about a second later.
- A notice can get lost when somebody signs out within about 0.2 seconds of another change.
- Signing in from a second place ends the first session with `OUT OTH`. A shutdown sends `OUT SSD`.

---

## 9. Later versions (`MSNP10` to `MSNP21`), building and reading only

### A. MSNP11–MSNP21 64-Bit `CHL`/`QRY` Hash (`src/net/msnp_chl.cpp`)
Reconstructed instruction by instruction from the original `7.5.0324` `msnmsgr.exe` (`0x007B221A` + caller `0x0073BB14`), identical in `8.5` (`0x004DFC3F`), `14.0` `presim.dll` (`0x5F14A03F`), and `16.4` `presim.dll` (`0x10032440`):
1. Compute raw 16-byte `MD5(challenge + productKey)`, interpret as 4 little-endian `uint32_t` words masked by `0x7FFFFFFF`.
2. Concatenate `challenge + productId`, pad with ASCII `'0'` (`0x30`) to an 8-byte boundary, and read as little-endian `uint32_t` pairs `(w0, w1)`.
3. Accumulate `high` and `low` modulo `0x7FFFFFFF` using multiplier `0x0E79A9C1` and `md5Int[0..3]`.
4. Finalize `keyHigh = (high + md5Int[1]) % 0x7FFFFFFF`, `keyLow = (low + md5Int[3]) % 0x7FFFFFFF`, XOR `[keyHigh, keyLow, keyHigh, keyLow]` into the 4 little-endian MD5 dwords, and lowercase-hex encode all 16 bytes.

### B. `<msnobj>` Descriptors (`src/net/msn_object.cpp`)
Used for Custom Emoticons (`Type="2"`), Display Pictures (`Type="3"`), Backgrounds (`Type="5"`), Dynamic Display Pictures (`Type="7"`), Winks (`Type="8"`), Voice Clips (`Type="11"`), and WLM 2009 Scenes (`Type="12"`):
- `SHA1D = Base64(SHA-1(payloadBytes))`
- `SHA1C = Base64(SHA-1("Creator" + creator + "Size" + size + "Type" + type + "Location" + location + "Friendly" + friendly + "SHA1D" + sha1d))`

### C. MSNP2P v1 Binary Header & MSNSLP/1.0 Signaling (`src/net/msnslp_p2p.cpp`)
Wrapped inside Switchboard `MSG` payloads with `Content-Type: application/x-msnmsgrp2p` and `P2P-Dest: <email>`:
- **48-byte little-endian binary header:** `sessionId (4)`, `identifier (4)`, `offset (8)`, `totalSize (8)`, `messageLength (4)`, `flags (4)`, `ackId (4)`, `ackUniqueId (4)`, `ackDataSize (8)`.
- **Payload:** Either SIP-like `MSNSLP/1.0` signaling (`INVITE MSNMSGR:...`, `MSNSLP/1.0 200 OK`, `BYE MSNMSGR:...`, `EUF-GUID: {A4268EEC-FEC5-49E5-95C3-F126696BDBF6}` for Display Pictures / `{5D3E02AB-6190-11D3-BBBB-00C04F795683}` for File Transfer) or binary data chunks (`<= 1202` bytes over Switchboard).
- **4-byte big-endian footer:** `ApplicationID` (`0` = signaling, `1` = MSNObject, `2` = File Transfer).

### D. `UUX`/`UBX`, Nudges, SOAP RPS/ABService/OIM & MPOP (`src/net/msnp_modern.cpp`)
- **MSNP11/12 (`7.5`):** `UUX <trid> <len>\r\n<Data><PSM>...</PSM><CurrentMedia>\0Music\01\0{0} - {1}\0Title\0Artist\0Album\0\0</CurrentMedia></Data>`, plus Switchboard Nudges (`Content-Type: text/x-msnmsgr-datacast\r\n\r\nID: 1\r\n\r\n`) and Winks (`ID: 2`).
- **MSNP13–15 (`8.5`):** `USR <trid> SSO I <email>` -> `USR <trid> SSO S <policy> <nonce>` -> SOAP `RequestMultipleSecurityTokens` (`BinarySecurityToken`) -> SOAP `ABFindAll` / `FindMembership` contact sync -> SOAP `OIM` (`Store2` / `<MD><M>...</M></MD>`).
- **MSNP16–21 (`2009` / `2012`):** **MPOP** endpoint addressing (`email;{MachineGUID}`), `UUX <EndpointData>` / `<PrivateEndpointData>`, `UBN`/`UUN` endpoint notifications, Scenes, and Circles.
