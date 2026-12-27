#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MANUAL.md -> docs/FM1x_manual.pdf. Needs: pip install markdown playwright, and Google Chrome or Chromium."""
import re
import shutil
import tempfile
from pathlib import Path
import markdown
from playwright.sync_api import sync_playwright
R = Path(__file__).resolve().parents[1]
OUT = R / "docs/FM1x_manual.pdf"
text = (R / "MANUAL.md").read_text().replace("[release folder](release)", "**release** folder of the FM1x repository")
slug = lambda v, sep: re.sub(r"[^\w\- ]", "", v.lower()).strip().replace(" ", "-")   # as GitHub makes them
body = markdown.markdown(text, extensions=["tables", "fenced_code", "toc", "sane_lists"], extension_configs={"toc": {"slugify": slug}})
# a heading, its picture and its table side by side
body = re.sub(r"(<h3[^>]*>[^\n]*</h3>)\s*<p>(<img[^>]*>)</p>\s*((?:<p>(?:(?!</p>).)*</p>\s*)?)(<table>.*?</table>)",
              r'<section>\1\3<div class="row"><div class="pic">\2</div>\4</div></section>', body, flags=re.S)
body = re.sub(r'(<h2 id="10-[^>]*>.*?</h2>\s*)<table>', r'\1<table class="wrap">', body, flags=re.S)
CSS = """@page{size:Letter;margin:17mm 17mm 18mm}
*{box-sizing:border-box}body{font:10.8pt/1.45 'Liberation Sans',Arial,sans-serif;color:#1c2433;margin:0}
h1{font-size:30pt;margin:0 0 2mm;color:#1a3e94;border-bottom:3px solid #1a3e94;padding-bottom:3mm}
h2{font-size:18pt;margin:9mm 0 3mm;color:#1a3e94;border-bottom:2px solid #1a3e94;padding-bottom:1mm;break-after:avoid}
h3{font-size:13pt;margin:6mm 0 2mm;break-after:avoid}p,li{orphans:3;widows:3}a{color:#1a56b0;text-decoration:none}
img{image-rendering:pixelated;border-radius:2px;margin-right:2mm;width:50mm;height:auto}
table{border-collapse:collapse;width:100%;margin:2mm 0 4mm;font-size:10pt;break-inside:avoid}
th{background:#1a3e94;color:#fff;text-align:left}td,th{padding:1.05mm 2.4mm;border-bottom:1px solid #cfd8ea;vertical-align:top}
tr{break-inside:avoid}td:first-child{white-space:nowrap}.wrap td:first-child{white-space:normal;width:32%}
pre{background:#e9f2e2;border-left:3px solid #1a3e94;padding:2.5mm 3.5mm;break-inside:avoid;font-size:9.6pt}
code{font-family:'Liberation Mono',monospace;font-size:.93em}hr{border:0;border-top:1px solid #bbb;margin:4mm 0 2mm}
section{break-inside:avoid}.row{display:flex;gap:5mm;align-items:flex-start}.pic{flex:0 0 46mm}.pic img{width:46mm;margin-top:2mm}.row table{flex:1}
p:has(+pre),p:has(+table),p:has(+p>img:first-child){break-after:avoid}h2[id^="3-"],h2[id^="5-"],h2[id^="6-"],h2[id^="8-"]{break-before:page;margin-top:0}"""
page = f'<!doctype html><html lang="en"><meta charset="utf-8"><title>FM1x manual</title><base href="{R.as_uri()}/"><style>{CSS}</style><body>{body}</body></html>'
chrome = next(c for c in map(shutil.which, ("google-chrome", "chromium", "chromium-browser")) if c)
with tempfile.TemporaryDirectory() as d, sync_playwright() as w:
    f = Path(d) / "m.html"
    f.write_text(page)
    b = w.chromium.launch(executable_path=chrome)
    g = b.new_page()
    g.goto(f.as_uri())
    g.pdf(path=str(OUT), prefer_css_page_size=True, print_background=True, display_header_footer=True, header_template="<span></span>",
          footer_template='<div style="font:8px sans-serif;width:100%;text-align:center;color:#777"><span class="pageNumber"></span></div>', tagged=True, outline=True)
    b.close()
print(OUT)
