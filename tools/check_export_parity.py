#!/usr/bin/env python3
"""Compare the export tables of the rebuilt DLLs with the originals: every ordinal and every name.

This says that other programs find the same entry points. It says nothing about what those do.
Needs the unpacked originals (tools/unpack_reference.sh) and a Windows build in build-win32/.
"""
import os
import sys
import pefile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REF_MAP = {
    "msgsc.dll":   os.path.join(ROOT, "reference", "extracted", "msn-5.0.0540",
                                "msgscdll.ADEB440D_7847_4F65_80BD_899870ED2EC9"),
    "psmsong.dll": os.path.join(ROOT, "reference", "extracted", "msn-7.5.0324", "files", "psmsongdll"),
    "msgrapp.dll": os.path.join(ROOT, "reference", "extracted", "msn-7.5.0324", "files", "msgrappdll"),
    "transp.dll":  os.path.join(ROOT, "reference", "extracted", "wlm-14.0.8117", "files", "transpdll"),
    "presim.dll":  os.path.join(ROOT, "reference", "extracted", "wlm-16.4.3528-core", "files", "presimdll"),
}
BUILD_DIR = os.path.join(ROOT, "build-win32")


def main() -> int:
    total = 0
    for dll, ref_path in REF_MAP.items():
        for needed in (ref_path, os.path.join(BUILD_DIR, dll)):
            if not os.path.isfile(needed):
                print(f"[MISSING] {os.path.relpath(needed, ROOT)}")
                return 2
        ref = pefile.PE(ref_path, fast_load=False)
        our = pefile.PE(os.path.join(BUILD_DIR, dll), fast_load=False)
        ref_exp = sorted((s.ordinal, s.name.decode()) for s in ref.DIRECTORY_ENTRY_EXPORT.symbols)
        our_exp = sorted((s.ordinal, s.name.decode()) for s in our.DIRECTORY_ENTRY_EXPORT.symbols)
        if ref_exp != our_exp:
            print(f"[FAIL] {dll}:\n  REF={ref_exp}\n  OUR={our_exp}")
            return 1
        print(f"[PASS] {dll:15s}: {len(our_exp):2d}/{len(ref_exp):2d} exact ordinal+name exports")
        total += len(our_exp)
    print(f"All {len(REF_MAP)} export tables match ({total} of {total} ordinals and names).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
