#!/usr/bin/env python3
"""Embed web/index.html + Logo/klein.png into src/web_assets.cpp/.h."""
from __future__ import annotations

import base64
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HTML = ROOT / "web" / "index.html"
LOGO = ROOT / "Logo" / "bambutagger.png"
OUT_CPP = ROOT / "src" / "web_assets.cpp"
OUT_H = ROOT / "src" / "web_assets.h"

html = HTML.read_text(encoding="utf-8")
logo_b64 = base64.b64encode(LOGO.read_bytes()).decode("ascii")
html = html.replace("{{LOGO_DATA_URI}}", "data:image/png;base64," + logo_b64)

if ")rawliteral" in html:
    raise SystemExit("HTML contains the raw literal delimiter")

OUT_CPP.write_text(
    '#include "web_assets.h"\n\n'
    'const char WEB_INDEX_HTML[] PROGMEM = R"rawliteral(' + html + ')rawliteral";\n',
    encoding="utf-8",
)
OUT_H.write_text(
    "#pragma once\n"
    "#include <Arduino.h>\n\n"
    "extern const char WEB_INDEX_HTML[] PROGMEM;\n",
    encoding="utf-8",
)
print(f"embedded {len(html)} bytes of HTML (logo {len(logo_b64)} b64 chars)")
