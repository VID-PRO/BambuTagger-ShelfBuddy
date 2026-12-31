#!/usr/bin/env python3
"""Create dist/firmware.json for the GitHub OTA updater.

Reads the version that scripts/version.py stamped into include/build_version.h
and hashes dist/firmware.bin (the app-only image that Update.h writes to the
inactive OTA slot). Upload dist/firmware.json next to firmware.bin in the
GitHub release; the device checks the SHA-256 from this manifest before it
marks a downloaded image as bootable.
"""
from __future__ import annotations

import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VERSION_HEADER = ROOT / "include" / "build_version.h"
FIRMWARE = ROOT / "dist" / "firmware.bin"
OUT = ROOT / "dist" / "firmware.json"
VERSION_RE = re.compile(r'#define\s+SHELFBUDDY_VERSION\s+"([^"]+)"')


def main() -> int:
    if not VERSION_HEADER.exists():
        print(f"error: {VERSION_HEADER} not found - run the firmware build first", file=sys.stderr)
        return 1
    if not FIRMWARE.exists():
        print(f"error: {FIRMWARE} not found - copy the built firmware.bin to dist/ first", file=sys.stderr)
        return 1
    m = VERSION_RE.search(VERSION_HEADER.read_text(encoding="utf-8"))
    if not m:
        print(f"error: no SHELFBUDDY_VERSION in {VERSION_HEADER}", file=sys.stderr)
        return 1
    version = m.group(1)
    data = FIRMWARE.read_bytes()
    manifest = {
        "version": version,
        "file": "firmware.bin",
        "size": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
        "chip": "esp32s3",
        "board": "wt32-sc01-plus",
    }
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)}: {json.dumps(manifest)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
