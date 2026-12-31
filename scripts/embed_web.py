#!/usr/bin/env python3
"""Embed web/index.html + logos/icons into src/web_assets.cpp/.h."""
from __future__ import annotations

import base64
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HTML = ROOT / "web" / "index.html"
LOGO = ROOT / "Logo" / "bambutagger.png"
ICONS = [
    ("WEB_FAVICON_SVG", ROOT / "Logo" / "favicon.svg"),
    ("WEB_FAVICON_ICO", ROOT / "Logo" / "favicon.ico"),
    ("WEB_APPLE_TOUCH", ROOT / "Logo" / "bambutagger32.png"),
]
OUT_CPP = ROOT / "src" / "web_assets.cpp"
OUT_H = ROOT / "src" / "web_assets.h"


def c_bytes(name: str, data: bytes) -> str:
    lines = []
    for i in range(0, len(data), 24):
        chunk = data[i:i + 24]
        lines.append("  " + ", ".join(f"0x{b:02x}" for b in chunk) + ",")
    body = "\n".join(lines)
    return (
        f"extern const unsigned char {name}[] = {{\n{body}\n}};\n"
        f"extern const size_t {name}_LEN = sizeof({name});\n"
    )


html = HTML.read_text(encoding="utf-8")
logo_b64 = base64.b64encode(LOGO.read_bytes()).decode("ascii")
html = html.replace("{{LOGO_DATA_URI}}", "data:image/png;base64," + logo_b64)

if ")rawliteral" in html:
    raise SystemExit("HTML contains the raw literal delimiter")

cpp = ['#include "web_assets.h"', ""]
cpp.append(
    'extern const char WEB_INDEX_HTML[] PROGMEM = R"rawliteral('
    + html
    + ')rawliteral";\n'
)
for name, path in ICONS:
    cpp.append(c_bytes(name, path.read_bytes()))
OUT_CPP.write_text("\n".join(cpp), encoding="utf-8")

hdr = [
    "#pragma once",
    "#include <Arduino.h>",
    "",
    "extern const char WEB_INDEX_HTML[] PROGMEM;",
]
for name, _ in ICONS:
    hdr.append(f"extern const unsigned char {name}[];")
    hdr.append(f"extern const size_t {name}_LEN;")
OUT_H.write_text("\n".join(hdr) + "\n", encoding="utf-8")
print(
    f"embedded {len(html)} bytes of HTML, logo {len(logo_b64)} b64 chars, "
    f"icons: " + ", ".join(f"{p.name} ({p.stat().st_size} B)" for _, p in ICONS)
)
