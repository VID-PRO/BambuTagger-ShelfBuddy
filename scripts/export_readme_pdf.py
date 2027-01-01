"""Render a README (default README.md) to a PDF for the repository root.

Equivalent headless export of the README (VS Code "Markdown PDF: Export (pdf)"
styling defaults: A4, 1cm margins, GitHub-like markdown body) so the PDF can be
refreshed non-interactively before a push. Requires `markdown-it-py` and a
Chrome/Chromium/Edge executable (found automatically or via --chrome).

Usage: python scripts/export_readme_pdf.py [--chrome PATH] [--readme PATH] [--output PATH]
"""
from __future__ import annotations

import argparse
import base64
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
README = ROOT / "README.md"
DEFAULT_OUTPUT = ROOT / "BambuTagger-ShelfBuddy-en.pdf"

CSS = """
@page { size: A4; margin: 0; }
html, body { background: #ffffff; color: #24292f; }
body {
  font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Helvetica, Arial, sans-serif;
  font-size: 14px; line-height: 1.55; margin: 0 auto; padding: 28px 36px; max-width: 980px;
}
h1, h2, h3, h4 { margin: 1.3em 0 0.55em; font-weight: 600; line-height: 1.25; page-break-after: avoid; }
h1 { font-size: 2em; border-bottom: 1px solid #d0d7de; padding-bottom: 0.3em; }
h2 { font-size: 1.5em; border-bottom: 1px solid #d0d7de; padding-bottom: 0.3em; }
h3 { font-size: 1.2em; }
p, ul, ol, table, pre, blockquote { margin: 0 0 12px; }
a { color: #0969da; text-decoration: none; }
code { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; font-size: 90%;
       background: #f6f8fa; padding: 0.15em 0.35em; border-radius: 4px; }
pre { background: #f6f8fa; padding: 12px; border-radius: 6px; overflow: hidden; white-space: pre-wrap;
      word-break: break-word; page-break-inside: avoid; }
pre code { background: transparent; padding: 0; }
table { border-collapse: collapse; width: 100%; page-break-inside: auto; }
tr { page-break-inside: avoid; }
th, td { border: 1px solid #d0d7de; padding: 6px 10px; vertical-align: top; text-align: left; }
th { background: #f6f8fa; font-weight: 600; }
blockquote { border-left: 4px solid #d0d7de; color: #57606a; margin: 0 0 12px; padding: 0 12px; }
img { max-width: 100%; }
p:has(> img:only-child) { text-align: center; }
li { margin: 0.2em 0; }
hr { border: 0; border-top: 1px solid #d0d7de; margin: 20px 0; }
""".strip()


def find_chrome(explicit: str | None) -> str:
    candidates = [explicit] if explicit else []
    for name in ("chrome", "google-chrome", "chromium", "chromium-browser", "msedge"):
        found = shutil.which(name)
        if found:
            candidates.append(found)
    candidates += [
        r"C:\Program Files\Google\Chrome\Application\chrome.exe",
        r"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe",
        r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
        "/usr/bin/google-chrome",
        "/usr/bin/chromium",
        "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    ]
    for path in candidates:
        if path and Path(path).exists():
            return path
    raise SystemExit("No Chrome/Chromium/Edge executable found; pass --chrome PATH")


def render_markdown(markdown_text: str) -> str:
    try:
        from markdown_it import MarkdownIt
    except ImportError as exc:  # pragma: no cover
        raise SystemExit("markdown-it-py is required (pip install markdown-it-py)") from exc
    md = MarkdownIt("commonmark", {"html": True, "linkify": False, "typographer": False})
    md.enable(["table", "strikethrough"])
    return md.render(markdown_text)


def export_pdf(chrome: str, output: Path, readme: Path = README) -> None:
    body = render_markdown(readme.read_text(encoding="utf-8"))
    base = ROOT.as_uri() + "/"
    html = (
        "<!doctype html><html><head><meta charset='utf-8'>"
        f"<base href='{base}'><title>BambuTagger-ShelfBuddy</title>"
        f"<style>{CSS}</style></head><body>{body}</body></html>"
    )
    tmp_dir = Path(tempfile.mkdtemp(prefix="bambuddy-pdf-"))
    html_path = tmp_dir / "readme.html"
    html_path.write_text(html, encoding="utf-8")
    profile = tmp_dir / "chrome-profile"
    output.parent.mkdir(parents=True, exist_ok=True)
    # Chrome may silently keep an existing PDF; remove it so a stale export is
    # never mistaken for the freshly rendered README.
    output.unlink(missing_ok=True)
    cmd = [
        chrome,
        "--headless=new",
        "--disable-gpu",
        "--no-sandbox",
        "--allow-file-access-from-files",
        f"--user-data-dir={profile}",
        "--no-pdf-header-footer",
        "--print-to-pdf-no-header",
        f"--print-to-pdf={str(output)}",
        html_path.as_uri(),
    ]
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
    if result.returncode != 0 or not output.exists() or output.stat().st_size < 1000:
        sys.stderr.write(result.stdout[-2000:] + "\n" + result.stderr[-2000:] + "\n")
        raise SystemExit(f"Chrome PDF export failed (exit {result.returncode})")
    shutil.rmtree(tmp_dir, ignore_errors=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--chrome", default=None)
    parser.add_argument("--readme", default=str(README))
    parser.add_argument("--output", default=str(DEFAULT_OUTPUT))
    args = parser.parse_args()
    output = Path(args.output).resolve()
    export_pdf(find_chrome(args.chrome), output, Path(args.readme).resolve())
    size = output.stat().st_size
    extra = ""
    try:
        from pypdf import PdfReader
        extra = f", {len(PdfReader(str(output)).pages)} pages"
    except ImportError:
        pass
    print(f"Wrote {output} ({size} bytes{extra})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
