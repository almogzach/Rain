#!/usr/bin/env python3
# Renders the manual's artboards (project/*.dc.html, from build.py) to one
# A4 PDF with headless Chromium (Playwright). Fonts: put the @fontsource
# files inter-latin-{400,500,600,700}-normal.woff2 and
# space-grotesk-latin-{500,600,700}-normal.woff2 in fonts/ (npm packages
# @fontsource/inter and @fontsource/space-grotesk).
#   python3 build.py && python3 render.py   -> out/manual.pdf
import asyncio, json, os, re, sys
from playwright.async_api import async_playwright
from pypdf import PdfWriter, PdfReader

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, 'project')
OUT = os.path.join(HERE, 'out')
FONTS = os.path.join(HERE, 'fonts')
os.makedirs(OUT, exist_ok=True)
canvas = json.load(open(os.path.join(SRC, 'canvas.json')))
faces = ''.join('@font-face{font-family:Inter;font-weight:%d;src:url(file://%s/inter-latin-%d-normal.woff2) format("woff2")}' % (w, FONTS, w) for w in (400, 500, 600, 700))
faces += ''.join("@font-face{font-family:'Space Grotesk';font-weight:%d;src:url(file://%s/space-grotesk-latin-%d-normal.woff2) format('woff2')}" % (w, FONTS, w) for w in (500, 600, 700))
pages = []
for name in canvas['order']:
    s = open(os.path.join(SRC, name)).read()
    helmet = re.sub(r'<link[^>]*>', '', re.search(r'<helmet>(.*?)</helmet>', s, re.S).group(1))
    body = re.search(r'</helmet>(.*?)</x-dc>', s, re.S).group(1)
    html = ('<!doctype html><html lang="en"><head><meta charset="utf-8"><style>%s @page{size:794px 1123px;margin:0} html,body{margin:0}</style>%s</head><body>%s</body></html>' % (faces, helmet, body))
    out = os.path.join(OUT, name.replace('.dc.html', '.html'))
    open(out, 'w').write(html)
    pages.append(out)

async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path=os.environ.get('CHROME'))
        pg = await b.new_page(viewport={'width': 794, 'height': 1123})
        w = PdfWriter()
        for i, f in enumerate(pages):
            await pg.goto('file://' + f)
            await pg.evaluate('document.fonts.ready')
            await pg.screenshot(path=os.path.join(OUT, 'p%d.png' % i))
            pdf = os.path.join(OUT, 'p%d.pdf' % i)
            await pg.pdf(path=pdf, width='794px', height='1123px', print_background=True,
                         margin={'top': '0', 'bottom': '0', 'left': '0', 'right': '0'})
            r = PdfReader(pdf)
            if len(r.pages) != 1:
                print('warning: %s runs over one page' % os.path.basename(f), file=sys.stderr)
            for page in r.pages:
                w.add_page(page)
        w.add_metadata({'/Title': 'Rain for Clouds: user manual'})
        w.write(os.path.join(OUT, 'manual.pdf'))
        await b.close()
asyncio.run(main())
