#!/usr/bin/env python3
"""Verify unmodified retail MSN Messenger 5.0–7.5 and Windows Live Messenger 8.5–2012 reference archives."""
import hashlib
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DL = os.path.join(ROOT, "reference", "downloads")
EXT = os.path.join(ROOT, "reference", "extracted")

ARCHIVES = [
    {
        "name": "msn-5.0.0540.zip",
        "era": "MSN Messenger 5.0.0540 (MSNP8)",
        "sha1": "bbaa288512d0c3129f3c2714669b7c68fa19fd45",
        "sha256": "5857d1008788b88b44a524c086564960d293afb8de18c9bbbe811e7a97016b3d",
        "required": [
            os.path.join("msn-5.0.0540", "msnmsgrexe.ADEB440D_7847_4F65_80BD_899870ED2EC9"),
            os.path.join("msn-5.0.0540", "msgscdll.ADEB440D_7847_4F65_80BD_899870ED2EC9"),
            os.path.join("msn-5.0.0540", "msgslangdll.ADEB440D_7847_4F65_80BD_899870ED2EC9"),
            os.path.join("msn-5.0.0540", "msmsgsexe.ADEB440D_7847_4F65_80BD_899870ED2EC9"),
        ],
    },
    {
        "name": "msn-6.2.0205.zip",
        "era": "MSN Messenger 6.2.0205 (MSNP10)",
        "sha1": "b3facf3dec2ad251dd0404162adafd23ec250e88",
        "sha256": "72298a742fc11701585f41f0b1cda267ba3baf1111586b05682c32519e248a67",
        "required": [
            os.path.join("msn-6.2.0205", "files", "msnmsgrexe.ADEB440D_7847_4F65_80BD_899870ED2EC9"),
            os.path.join("msn-6.2.0205", "files", "msgscdll.ADEB440D_7847_4F65_80BD_899870ED2EC9"),
        ],
    },
    {
        "name": "msn-7.5.0324.zip",
        "era": "MSN Messenger 7.5.0324.0 (MSNP12)",
        "sha1": "6e894d19f2e45f4c865037ddb265886412c72991",
        "sha256": "a53b6fe03dd5a42acc2ffdb109f37aa360db1cb3ee7a3d6749907d434948b230",
        "required": [
            os.path.join("msn-7.5.0324", "files", "msnmsgrexe"),
            os.path.join("msn-7.5.0324", "files", "msgscdll"),
            os.path.join("msn-7.5.0324", "files", "psmsongdll"),
            os.path.join("msn-7.5.0324", "files", "msgrappdll"),
            os.path.join("msn-7.5.0324", "files", "sirenacmdll"),
        ],
    },
    {
        "name": "wlm-8.5.1302.zip",
        "era": "Windows Live Messenger 8.5.1302.1018 (MSNP15)",
        "sha1": "f0b66098a60f8bed5d04f5a0b4e4756ebec0b407",
        "sha256": "fb0686df910a651fb194a7cbab0451dd449d3bd7a2659ebf784220495bcde2f2",
        "required": [
            os.path.join("wlm-8.5.1302", "files", "msnmsgrexe"),
            os.path.join("wlm-8.5.1302", "files", "msncoredll"),
            os.path.join("wlm-8.5.1302", "files", "msgsresdll"),
        ],
    },
    {
        "name": "wlm-14.0.8117.zip",
        "era": "Windows Live Messenger 2009 14.0.8117.0416 (MSNP18)",
        "sha1": "952311a9c7fa9113d51ce08c78af4db57b419e3a",
        "sha256": "291955f57d30f1f2f9090dac7a5ed00234554e428562aaaee93c2524ed89686c",
        "required": [
            os.path.join("wlm-14.0.8117", "files", "msnmsgrexe"),
            os.path.join("wlm-14.0.8117", "files", "uxcoredll"),
            os.path.join("wlm-14.0.8117", "files", "transpdll"),
            os.path.join("wlm-14.0.8117", "files", "presimdll"),
        ],
    },
    {
        "name": "wlm-16.4.3528-core.zip",
        "era": "Windows Live Messenger 2012 16.4.3528.0331 (MSNP21)",
        "sha1": "39aa1bdfdbbe5bab43eed4941d47f0d8f3322b4b",
        "sha256": "2eca2129c2b2dd749bf50221d9421e0517fa96aae948f823c7636bfe417d064c",
        "required": [
            os.path.join("wlm-16.4.3528-core", "files", "msnmsgrexe"),
            os.path.join("wlm-16.4.3528-core", "files", "presimdll"),
            os.path.join("wlm-16.4.3528-core", "files", "transpdll"),
        ],
    },
]


def main() -> int:
    verified = 0
    for item in ARCHIVES:
        zpath = os.path.join(DL, item["name"])
        if not os.path.isfile(zpath):
            print(f"[MISSING] {item['name']} ({item['era']}). It belongs in reference/downloads/.")
            return 1
        data = open(zpath, "rb").read()
        sha1 = hashlib.sha1(data).hexdigest()
        sha256 = hashlib.sha256(data).hexdigest()
        if sha1 != item["sha1"] or sha256 != item["sha256"]:
            print(f"[HASH FAIL] {item['name']}: sha1={sha1} sha256={sha256}")
            return 2
        missing = [r for r in item["required"] if not os.path.isfile(os.path.join(EXT, r))]
        if missing:
            print(f"[EXTRACT MISSING] {item['name']}: {', '.join(missing)}. Run tools/unpack_reference.sh.")
            return 3
        print(f"[PASS] {item['name']:24s} ({len(data):>10,} B) sha256={sha256[:16]}...  {len(item['required'])} core modules")
        verified += 1
    print(f"ALL {verified}/{len(ARCHIVES)} MSN / Windows Live Messenger reference archives verified.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
