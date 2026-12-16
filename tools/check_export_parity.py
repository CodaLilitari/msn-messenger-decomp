#!/usr/bin/env python3
"""Verify exact ordinal + name PE export-table parity for rebuilt MSN Messenger 5.0 DLLs."""
import os
import sys
import pefile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REF_MAP = {
    "msgsc.dll": os.path.join(ROOT, "reference", "extracted", "msn-5.0.0540",
                              "msgscdll.ADEB440D_7847_4F65_80BD_899870ED2EC9"),
}
BUILD_DIR = os.path.join(ROOT, "build-win32")

def main() -> int:
    total = 0
    for dll, ref_path in REF_MAP.items():
        ref = pefile.PE(ref_path, fast_load=False)
        our = pefile.PE(os.path.join(BUILD_DIR, dll), fast_load=False)
        ref_exp = sorted((s.ordinal, s.name.decode()) for s in ref.DIRECTORY_ENTRY_EXPORT.symbols)
        our_exp = sorted((s.ordinal, s.name.decode()) for s in our.DIRECTORY_ENTRY_EXPORT.symbols)
        if ref_exp != our_exp:
            print(f"[FAIL] {dll}:\n  REF={ref_exp}\n  OUR={our_exp}")
            return 1
        print(f"[PASS] {dll:15s}: {len(our_exp):2d}/{len(ref_exp):2d} exact ordinal+name exports")
        total += len(our_exp)
    print(f"ALL {len(REF_MAP)} MSN Messenger 5.0 DLLs verified ({total}/{total} exports match 100%).")
    return 0

if __name__ == "__main__":
    sys.exit(main())
