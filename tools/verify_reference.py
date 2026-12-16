#!/usr/bin/env python3
"""Verify unmodified MSN Messenger 5.0.0540 (and optional 4.7.2009) reference archives."""
import hashlib
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZIP50 = os.path.join(ROOT, "reference", "downloads", "msn-5.0.0540.zip")
EXT50 = os.path.join(ROOT, "reference", "extracted", "msn-5.0.0540")

EXPECTED_SHA1 = "bbaa288512d0c3129f3c2714669b7c68fa19fd45"
EXPECTED_SHA256 = "5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d"

REQUIRED_50 = [
    "msnmsgrexe.ADEB440D_7847_4F65_80BD_899870ED2EC9",
    "msgscdll.ADEB440D_7847_4F65_80BD_899870ED2EC9",
    "msgslangdll.ADEB440D_7847_4F65_80BD_899870ED2EC9",
    "msmsgsexe.ADEB440D_7847_4F65_80BD_899870ED2EC9",
]

def main() -> int:
    if not os.path.isfile(ZIP50):
        print(f"MISSING: {ZIP50}")
        print("Place unmodified MSN Messenger 5.0.0540 archive there and extract MsnMessenger5.0.0540.msi with cabextract.")
        return 1
    data = open(ZIP50, "rb").read()
    sha1 = hashlib.sha1(data).hexdigest()
    sha256 = hashlib.sha256(data).hexdigest()
    ok = (sha1 == EXPECTED_SHA1 and sha256 == EXPECTED_SHA256)
    print(f"msn-5.0.0540.zip: bytes={len(data)} sha1={sha1} sha256={sha256} match={ok}")
    if not ok:
        return 2
    missing = [m for m in REQUIRED_50 if not os.path.isfile(os.path.join(EXT50, m))]
    if missing:
        print(f"Missing extracted MSI streams ({len(missing)}): {', '.join(missing)}")
        return 3
    print(f"All {len(REQUIRED_50)} core MSN Messenger 5.0.0540 modules verified.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
