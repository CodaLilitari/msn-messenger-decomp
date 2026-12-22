#!/usr/bin/env python3
"""Extract MSVC x86 RTTI TypeDescriptors, ClassHierarchyDescriptors, and VTables from PE32 binaries."""
import argparse
import json
import re
import struct
import pefile

def extract_rtti(fp: str) -> dict:
    pe = pefile.PE(fp, fast_load=False)
    img_base = pe.OPTIONAL_HEADER.ImageBase
    sec_ranges = []
    for s in pe.sections:
        va = img_base + s.VirtualAddress
        data = s.get_data()
        sec_ranges.append((va, va + len(data), data, s.Characteristics))

    def read_va(va: int, size: int) -> bytes | None:
        for start, end, data, _ in sec_ranges:
            if start <= va and va + size <= end:
                off = va - start
                return data[off : off + size]
        return None

    def is_exec_va(va: int) -> bool:
        for start, end, _, ch in sec_ranges:
            if start <= va < end:
                return bool(ch & 0x20000000)
        return False

    td_by_va = {}
    for start, _, data, _ in sec_ranges:
        # Names of templates run to several hundred characters
        for m in re.finditer(rb"\.\?A[VU][^\x00]{1,4000}\x00", data):
            if m.start() < 8:
                continue
            td_by_va[start + m.start() - 8] = m.group(0)[:-1].decode("ascii", "replace")

    col_by_va = {}
    for start, _, data, _ in sec_ranges:
        for off in range(0, len(data) - 20, 4):
            sig, offset, cd_off, p_td, p_chd = struct.unpack_from("<IIIII", data, off)
            if sig == 0 and offset < 0x10000 and cd_off == 0 and p_td in td_by_va:
                chd = read_va(p_chd, 16)
                if not chd:
                    continue
                chd_sig, _, num_bases, p_base_arr = struct.unpack("<IIII", chd)
                if chd_sig == 0 and 1 <= num_bases <= 64:
                    arr_bytes = read_va(p_base_arr, num_bases * 4)
                    if not arr_bytes:
                        continue
                    bases = []
                    ok = True
                    for i in range(num_bases):
                        p_bcd = struct.unpack_from("<I", arr_bytes, i * 4)[0]
                        bcd = read_va(p_bcd, 24)
                        if not bcd:
                            ok = False
                            break
                        b_td, _, mdisp, _, _, _ = struct.unpack("<IIiiiI", bcd)
                        if b_td not in td_by_va:
                            ok = False
                            break
                        bases.append((td_by_va[b_td], mdisp))
                    if ok:
                        col_by_va[start + off] = {"type": td_by_va[p_td], "offset": offset, "bases": bases}

    vtables = []
    for start, _, data, _ in sec_ranges:
        for off in range(0, len(data) - 8, 4):
            val = struct.unpack_from("<I", data, off)[0]
            if val in col_by_va:
                first_fn = struct.unpack_from("<I", data, off + 4)[0]
                if is_exec_va(first_fn):
                    fns = []
                    pos = off + 4
                    while pos + 4 <= len(data):
                        fn = struct.unpack_from("<I", data, pos)[0]
                        if not is_exec_va(fn):
                            break
                        fns.append(fn)
                        pos += 4
                    info = col_by_va[val]
                    vtables.append({
                        "vtable_va": f"0x{start + off + 4:08X}",
                        "type": info["type"],
                        "this_offset": info["offset"],
                        "method_count": len(fns),
                        "methods": [f"0x{x:08X}" for x in fns],
                        "bases": info["bases"],
                    })
    return {"type_count": len(td_by_va), "vtable_count": len(vtables), "vtables": vtables}

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("pe_path")
    ap.add_argument("--out", default=None)
    args = ap.parse_args()
    res = extract_rtti(args.pe_path)
    print(f"{res['type_count']} classes and structs, {res['vtable_count']} virtual tables.")
    if args.out:
        with open(args.out, "w") as f:
            json.dump(res, f, indent=2)
