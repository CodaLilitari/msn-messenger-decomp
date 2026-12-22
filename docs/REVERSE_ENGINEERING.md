# MSN Messenger 5.0 Reverse Engineering Receipts (`5.0.0540`)

Every protocol constant, class hierarchy, CLSID, and decompiled routine in this repository is verified directly against unmodified `MsnMessenger5.0.0540.msi` (SHA-256 `5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d`). CodeView RSDS PDBs (`msnmsgr.pdb/5C5B1664B412471EA0BED362FC7823962`, `msgsc.pdb/F3CB3923885C4D4D8EF83E913BA26A871`, `msmsgs.pdb/029B39495679487288F72AFEE89F9E5A1`) were probed against `msdl.microsoft.com` and confirmed unavailable (HTTP 404).

## Unpacking the originals

Nothing in this repository needs the original files. To repeat the measurements below:

1. Get the six archives from the collection [MsnMessengerClients2](https://archive.org/details/MsnMessengerClients2) on the Internet Archive and save them in `reference/downloads/`, which Git ignores, under these names:

   | Save as | File in the collection |
   | --- | --- |
   | `msn-5.0.0540.zip` | MSN Messenger 5.0.0540 (English - United States).zip |
   | `msn-6.2.0205.zip` | MSN Messenger 6.2.0205 (English - United States).zip |
   | `msn-7.5.0324.zip` | MSN Messenger 7.5.0324.0 (English - United States).zip |
   | `wlm-8.5.1302.zip` | Windows Live Messenger 8.5.1302.1018 (English - United States).zip |
   | `wlm-14.0.8117.zip` | Windows Live Messenger 14.0.8117.0416 (English).zip |
   | `wlm-16.4.3528-core.zip` | Windows Live Messenger 16.4.3528.0331.zip |

2. Run `tools/unpack_reference.sh`. It needs `7z` and `cabextract`, and it runs nothing from the archives.
3. Run `python3 tools/verify_reference.py`. It compares the fingerprints and should report 6 of 6.

The Python tools need `pip install pefile`. The export check also needs a Windows build in `build-win32/`.

## Tooling
- `tools/verify_reference.py` — Validates all 6 unmodified Archive.org installers (`5.0.0540`, `6.2.0205`, `7.5.0324`, `8.5.1302`, `14.0.8117`, `16.4.3528-core`) SHA-1/SHA-256 and extracted MSI streams.
- `tools/rtti_dump.py <pe_path> --out <json>` — Extracts MSVC x86 `TypeDescriptor`, `CompleteObjectLocator`, `ClassHierarchyDescriptor`, and `VTable` method arrays.
- `tools/check_export_parity.py` — Compares the export tables of the five rebuilt DLLs with the originals (28 of 28 ordinals and names). It says nothing about [what those functions do](DECOMP_STATUS.md#programs-and-libraries).

---

## Verified Binary Receipts

### 1. `msmsgs.exe` (`dgstub`, Base `0x00400000`)
- Embedded PDB path: `e:\messenger\clientv5.0\client\dgstub\obj\i386\msmsgs.pdb`.
- CRT entry `0x00401FEC` calls `main` at `0x00401F60..0x00401FA2` (67 bytes of user code): zeroes `STARTUPINFOA` (`0x44` bytes) and `PROCESS_INFORMATION` (`0x10` bytes), sets `si.cb = 0x44`, calls `CreateProcessA("msnmsgr.exe", NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)`, and returns `ok ? 0 : 1` (`neg eax; sbb eax, eax; inc eax`).

### 2. `msnmsgr.exe` (`5.0.0540`, Base `0x00400000`, `.text` `1,336,656` B)
- Embedded PDB path: `E:\Messenger\bld0540\opt\msnmsgr.pdb`.
- **MSVC RTTI:** `529` TypeDescriptors, `878` VTables (listing in [RTTI_CATALOG.md](RTTI_CATALOG.md)). Earlier notes said 525 and 849, because the tool skipped names over 240 characters.
- **Key `CMNSNet` / `CSWBNet` Structure & Methods:**
  - `CMNSNet` primary VTable: `0x004A0AD4` (18 methods); `CSWBNet` primary VTable: `0x004A09DC` (18 methods). Both inherit `CMNSConnection -> CVirtualConn -> CNetConnection -> RefCount` + `CMsgrWndBase`.
  - `this + 0x6C88`: `m_dwProtocolVer` (`cmp dword ptr [ecx + 0x6c88], 8` in `OnCHL` @ `0x0052315F` -> `MSNP8`).
  - `this + 0x6CFC`: `m_dwTrID` (incrementing MSNP transaction ID, verified in `SendQRY` @ `0x00485676` and `SendCHL` @ `0x00523114`).
  - `vtable[16]` (`+0x40`): `CMNSConnection::SendCommand(DWORD dwFourCC, DWORD cbData, const char *pszData)`.
  - `CMNSNet::SendQRY` (`0x004855D0..0x004856CF`): validates ProductID (`1..64` bytes, no `\r`/`\n`) and digest (`<= 256` bytes), formats `"%u %s %d\r\n%s"` (`0x004856D4`), calls `SendCommand(0x20595251 /* 'QRY ' */, ...)`.
- **Command formats (used by the live client):**
  - `CVR` `"%lu %s %s %lu.%lu %s %s%s%s %s %s %s"` (`0x0045A56C`) ends with the sign-in name. `CHG` `"%lu %s %d"` (`0x0045B73C`) ends with the capability number. `SYN` `"%lu %lu"` (`0x00405A38`). `ANS` `"%lu %s %s %s"` (`0x004C1BE4`).
  - `ADD` is assembled up to `0x0048C172`: list, address, name, optional group. `REM` at `0x0052381A`, `REA` at `0x0052481E`.
  - Typing notices are written at `0x00443385..0x004433CE`, the font line with the string at `0x004434E8`. The editor's limit of 400 characters, or 119 for a mobile phone, is set at `0x00430B95`.
- **MD5 & `CHL` Secret Decoder:**
  - `MD5Init` (`0x004079B9`): standard RFC 1321 IV (`0x67452301`, `0xEFCDAB89`, ...).
  - `MD5HexDigest` (`0x00450E9C`): calls `MD5Init` (`0x4079B9`), `MD5Update` (`0x457102`), `MD5Final` (`0x450F44`), formats 32 lowercase hex digits using table at `0x00450F34`.
  - `CHL` challenge builder (`0x004FC5CD`): calls `0x0046505A(buf, 1)` for ProductID and `0x0046505A(buf, 0)` for ProductKey, concatenates `challenge + productKey` (`"%s%s"` @ `0x0040DF60`), and calls `MD5HexDigest`.
  - XOR decoder (`0x0046505A` / `0x00465091`): XORs 17-byte buffers with `0xB7`:
    - `0x00465080 ^ 0xB7` -> `"PROD0038W!61ZTF9\0"`
    - `0x004079A8 ^ 0xB7` -> `"VT6PX?UQTM4WM%YR\0"`
- **`CEmoticons` & `MSNFTP` GUID (`0x0040D3F0`):**
  - UTF-16LE `"{5D3E02AB-6190-11d3-BBBB-00C04F795683}"` immediately precedes the UTF-16LE emoticon shortcut table (`(?)`, `(})`, `({)`, `(^)`, ..., `:-)`, `:)`) reconstructed in `src/core/emoticons.cpp`.
- **Embedded COM TypeLibs (`TYPELIB` resources `#1..#3`):**
  - `#1` (`11,740` B): `MessengerPriv` (`IMessengerPrivate`, `IMsgrSessionManager`, `IMsgrSession`, `LOCK_STATUS`, `SESSION_STATE`).
  - `#2` (`24,124` B): `MessengerAPI` (`IMessenger`/`2`/`3`, `IMessengerContact(s)`, `IMessengerGroup(s)`, `IMessengerConversationWnd`, `MISTATUS`, `MOPT_*`).
  - `#3` (`2,736` B): `MsgrHost` (`IMsgrHost`, `IMsgrPassportClient`, `IMsgrWebScriptManager`).

### 3. `msgsc.dll` (`5.0.0540`, Base `0x69000000`, `.text` `157,242` B)
- Embedded PDB path: `e:\messenger\clientv5.0\client\msmsgsc\msnmsgr\obj\i386\msgsc.pdb`.
- **Exports:** `@1 DllCanUnloadNow` (`0x6901239E`), `@2 DllGetClassObject` (`0x69012482`).
- **MSVC RTTI:** `69` TypeDescriptors, `110` VTables (`CMSNBLInstance`, `CMSNMessengerAppInstance`, `CMessengerHotmailImplC`, `CContactsPickerImplC`, `CCLClassFactory`, etc.).
- **CLSID Dispatch Tables (`0x690122E8`):**
  - Special ATL @ `0x69001570`: `{0A8E9E0A-10F6-4BB4-A076-D89D1C446CFF}`
  - Primary (6 entries @ `0x69001540`): `{F4C30BB5-...}`, `{F81CD990-...}`, `{323C0F99-...}`, `{F5F545A6-...}`, `{111C85E9-...}`, `{4F07F79F-...}`
  - Secondary (2 entries @ `0x69001530`): `CLSID_Messenger` (`{B69003B3-C55E-4B48-836C-BC5946FC3B28}`) and `CLSID_MessengerApp` (`{AB1D8565-40E9-4616-984D-98465687E82C}`).

### 4. `msgslang.dll` (`5.0.0540`, Base `0x69200000`)
- Embedded PDB path: `e:\messenger\clientv5.0\client\msgslang\obj\i386\msgslang.pdb`.
- Resource-only DLL (`174` bytes `.text`) containing `1,238` strings, `38` dialogs, `16` menus, `8` PNGs, `4` BMPs. Numeric dialog/menu IDs are cataloged in `include/msn_res_ids.h`.

### 5. Later-Era Companion DLLs (`7.5`, `14.0`, `16.4`) — Full Export Parity Receipts
See [ERAS_EVOLUTION.md](ERAS_EVOLUTION.md) for the complete 6-era `PROD` key table and RTTI lineage.
- **`7.5` `psmsong.dll`** (Base `0x00400000`, 22 RTTI types, 4 exports): `@1 DllCanUnloadNow` (`0x00404B05`), `@2 DllGetClassObject` (`0x00406769`), `@3 DllRegisterServer` (`0x00406DE2`), `@4 DllUnregisterServer` (`0x00406DFC`).
- **`7.5` `msgrapp.dll`** (Base `0x00400000`, 26 RTTI types, 4 exports): `@1 DllCanUnloadNow` (`0x00403DBE`), `@2 DllGetClassObject` (`0x00405B34`), `@3 DllRegisterServer` (`0x0040679B`), `@4 DllUnregisterServer` (`0x004067AA`).
- **`7.5` `sirenacm.dll`** (Base `0x00400000`, 15 exports): `@1 Siren7_DecodeFrame` (`0x0040D5AC`), `@2 Siren7_EncodeFrame` (`0x0040D54A`), `@8 DriverProc` (`0x00405DD6`), plus stdcall aliases `@9..@15`.
- **`14.0` `transp.dll`** (Base `0x5F300000`, 8 exports): `@1 CreateObjectStoreService` (`0x5F32E785`), `@2 CreateTransportComObject` (`0x5F32BC1A`), `@3 CreateTransportService` (`0x5F32A9F1`), `@4 InitTransportExeLogging` (`0x5F32AA41`), `@5..@8` COM exports; embeds `^ 0xB7` `PROD0119GSJUC$18` at `0x5F31A4F8`.
- **`16.4` `presim.dll`** (Base `0x10000000`, 10 exports, speaks `MSNP17..MSNP21`): `@1 CreateIdentity` (`0x1002906F`), `@2 GetAutoSigninIdentity` (`0x100730DC`), `@3 InitializeIdentity` (`0x10029C03`), `@4 UninitializeIdentity` (`0x10024707`), `@5 CreatePlatformService` (`0x100835C7`), `@6 CreatePlatformUserServices` (`0x1003CA83`), `@7..@10` COM exports; embeds plaintext `PROD0120PW!CCV9@` / `C1BX{V4W}Q3*10SM` at `0x10032EC0` and 64-bit `CHL` hash at `0x10032440`.
