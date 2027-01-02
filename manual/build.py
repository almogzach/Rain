#!/usr/bin/env python3
# Builds the Rain for Clouds manual: one .dc.html artboard per A4 page, plus
# canvas.json, under project/.
import html, json, os, random, re, datetime
# Run: python3 build.py  (writes project/, the artboards of the Rain manual
# canvas, in the Design canvas format; render.py makes the PDF).

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'project')
os.makedirs(OUT, exist_ok=True)

VER = 'v0.1 beta 20'
NPAGES = 15
GREEN, ORANGE, RED = '#2F9E61', '#D9822B', '#D64545'
TINT = {GREEN: '#DDEFE4', ORANGE: '#F6E3CF', RED: '#F7DEDB'}
GROUP = [GREEN, ORANGE, RED]
KRED, KTEAL = '#E24A5C', '#2FA89B'

HELMET = """<helmet>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&amp;family=Space+Grotesk:wght@500;600;700&amp;display=swap" rel="stylesheet">
<style>
body{margin:0;background:#FBFAF7}
a{color:#5d5a55}a:hover{color:#1c1b19}
.n{font-size:11px;letter-spacing:.08em;text-transform:uppercase;color:#5d5a55;font-weight:600}
.f{font-size:14px;line-height:18px;font-weight:700;color:#1c1b19}
.s{font-size:12px;line-height:16px;color:#3b3935}
.cell{display:flex;flex-direction:column;align-items:center;text-align:center;gap:3px}
.ld{display:inline-flex;align-items:center;gap:5px;font-size:12px;line-height:16px;font-weight:600;background:#ffffff;border:1px solid #c9c5bb;border-radius:6px;padding:2px 6px}
.ld b{background:#1c1b19;color:#fff;border-radius:3px;padding:0 4px;font-size:10px;letter-spacing:.06em}
.led{width:13px;height:13px;border-radius:50%;box-sizing:border-box;border:2px solid #c9c5bb}
.chip{font-size:12px;line-height:15px;font-weight:600;background:#ffffff;border:1px solid #d8d4cb;border-radius:6px;padding:4px 2px;text-align:center}
.h2{font-family:'Space Grotesk',Inter,sans-serif;font-size:20px;line-height:26px;font-weight:700}
.box{background:#F1EFE9;border-radius:12px;padding:12px 16px;font-size:14px;line-height:20px}
</style>
</helmet>"""

SCRIPT = """<script type="text/x-dc" data-dc-script data-props='{"$preview":{"width":794,"height":1123}}'>
class Component extends DCLogic {
  renderVals() {
    return {};
  }
}
</script>"""


def page(title, body):
    return ('<!doctype html>\n<html lang="en">\n<head>\n<meta charset="utf-8">\n'
            '<title>%s</title>\n<script src="./support.js"></script>\n</head>\n<body>\n<x-dc>\n'
            '%s\n%s\n</x-dc>\n%s\n</body>\n</html>\n' % (title, HELMET, body, SCRIPT))


def frame(label, num, inner, gap=14):
    return ('<div style="width: 794px; height: 1123px; box-sizing: border-box; padding: 44px 56px; '
            'background: #FBFAF7; color: #1c1b19; font-family: Inter, system-ui, sans-serif; display: flex; '
            'flex-direction: column; gap: %dpx">\n'
            '  <div style="display: flex; justify-content: space-between; align-items: baseline">'
            '<div class="n">%s</div><div class="n">%d / %d</div></div>\n%s\n</div>' % (gap, label, num, NPAGES, inner))


def heading(title, intro=None, leds=None):
    lead = ''
    if leds is not None:
        lead = '<div style="display: flex; gap: 6px; flex: none">%s</div>' % leds
    h = ('<div style="display: flex; align-items: center; gap: 14px">%s<h1 style="margin: 0; font-family: '
         "'Space Grotesk', Inter, sans-serif; font-size: 38px; line-height: 44px; font-weight: 700\">%s</h1></div>" % (lead, title))
    if intro:
        h += ('<p style="margin: 0; font-size: 15px; line-height: 22px; color: #3b3935">%s</p>' % intro)
    return '<div style="display: flex; flex-direction: column; gap: 6px">%s</div>' % h


def led(color=None, size=13, dim=False):
    if color is None:
        return '<div class="led" style="width: %dpx; height: %dpx"></div>' % (size, size)
    op = '; opacity: .35' if dim else ''
    return ('<div class="led" style="width: %dpx; height: %dpx; background: %s; border: none%s"></div>'
            % (size, size, color, op))


def leds(spec, size=13):
    # spec: 4 items, each None (off), a color, or (color, 'dim')
    out = []
    for x in spec:
        if isinstance(x, tuple):
            out.append(led(x[0], size, dim=True))
        else:
            out.append(led(x, size))
    return ''.join(out)


def step_leds(index, size=7):
    # The step display: light (index & 3), colour of its group.
    spec = [None] * 4
    spec[index & 3] = GROUP[(index >> 2) % 3]
    return '<div style="display: flex; gap: 3px; justify-content: center">%s</div>' % leds(spec, size)


def knob(size, color, name, title=None, sub=None, load=None, accent='#c9c5bb', muted=False):
    border = 6 if color == '#ffffff' and size > 50 else 5
    h = ['<div class="cell">',
         '<div style="width: %dpx; height: %dpx; border-radius: 50%%; background: %s; border: %dpx solid #2b2a28; box-sizing: border-box"></div>' % (size, size, color, border),
         '<div class="n">%s</div>' % name]
    if title:
        h.append('<div class="f"%s>%s</div>' % (' style="color: #5d5a55"' if muted else '', title))
    if sub:
        h.append('<div class="s">%s</div>' % sub)
    if load:
        h.append('<div class="ld" style="border-color: %s"><b>LOAD</b>%s</div>' % (accent, load))
    h.append('</div>')
    return ''.join(h)


def panel_box(accent, top, bottom, extra=''):
    return ('<div style="background: %s; border: 2px solid %s; border-radius: 16px; padding: 14px 20px; '
            'display: flex; flex-direction: column; gap: 12px">'
            '<div style="display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 12px">%s</div>'
            '<div style="display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 12px">%s</div>%s</div>'
            % (TINT[accent], accent, ''.join(top), ''.join(bottom), extra))


def step_row(labels, highlight=None, cols=12, accent=GREEN, big=False):
    cells = []
    for i, lab in enumerate(labels):
        style = ''
        if highlight == i:
            style = ' style="border: 2px solid %s; padding: 3px 1px"' % accent
        fs = 15 if big else 13
        cells.append('<div class="chip"%s><div style="font-size: %dpx; line-height: 18px; font-weight: 700">%s</div>%s</div>'
                     % (style, fs, lab, step_leds(i)))
    return ('<div style="display: grid; grid-template-columns: repeat(%d, minmax(0, 1fr)); gap: 4px">%s</div>'
            % (cols, ''.join(cells)))


def table(cols, header, rows, size=13):
    out = ['<div style="display: grid; grid-template-columns: %s; font-size: %dpx; line-height: 18px; border-top: 1px solid #1c1b19">' % (cols, size)]
    for h in header:
        out.append('<div class="n" style="padding: 6px 8px 6px 0; border-bottom: 1px solid #cfcbc2">%s</div>' % h)
    for r in rows:
        for k, c in enumerate(r):
            w = '; font-weight: 700' if k == 0 else ''
            out.append('<div style="padding: 5px 8px 5px 0; border-bottom: 1px solid #e2dfd8%s">%s</div>' % (w, c))
    out.append('</div>')
    return ''.join(out)


def two(a, b, gap=14):
    return ('<div style="display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: %dpx">%s%s</div>' % (gap, a, b))


def boxes(*items, cols=None, small=False):
    cols = cols or len(items)
    st = ' style="font-size: 13px; line-height: 18px; padding: 10px 14px"' if small else ''
    return ('<div style="display: grid; grid-template-columns: repeat(%d, minmax(0, 1fr)); gap: 12px">%s</div>'
            % (cols, ''.join('<div class="box"%s>%s</div>' % (st, x) for x in items)))


def flow(items):
    out = []
    for i, (txt, col) in enumerate(items):
        if i:
            out.append('<span style="color: #8a867d">›</span>')
        out.append('<span style="background: %s; border-radius: 8px; padding: 5px 8px">%s</span>' % (col, txt))
    return ('<div style="display: flex; align-items: center; gap: 4px; flex-wrap: wrap; font-size: 12px; font-weight: 600">%s</div>' % ''.join(out))


PITCH = lambda: knob(56, '#ffffff', 'Pitch', 'Key', 'always · noon = C')

pages = {}

# ---------------------------------------------------------------- cover
mod = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'module.svg')).read()
mod = mod.replace('aria-label="Sketch of the Clouds module running Overcast, with patch cables"',
                  'aria-label="Sketch of the Clouds module running Rain, its four lights red, with patch cables"')
for cx in ('130', '190'):
    mod = re.sub(r'<circle cx="%s" cy="74" r="12" fill="#[0-9A-F]{6}"' % cx,
                 '<circle cx="%s" cy="74" r="12" fill="%s"' % (cx, RED), mod)
    mod = re.sub(r'<circle cx="%s" cy="74" r="6.5" fill="#[0-9A-F]{6}"' % cx,
                 '<circle cx="%s" cy="74" r="6.5" fill="%s"' % (cx, RED), mod)
for cx in ('160', '220'):
    mod = mod.replace('<circle cx="%s" cy="74" r="6.5" fill="#FFFFFF"' % cx,
                      '<circle cx="%s" cy="74" r="6.5" fill="#F2B8B3"' % cx)
assert mod.count(RED) >= 4

rnd = random.Random(7)
streaks = []
for _ in range(150):
    x = rnd.uniform(-20, 820)
    y = rnd.uniform(70, 515)
    L = rnd.uniform(14, 34)
    op = rnd.uniform(.3, .65)
    streaks.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke-opacity="%.2f"/>' % (x, y, x - .28 * L, y + L, op))
clouds = []
rnd = random.Random(3)
x = -40
while x < 840:
    r = rnd.uniform(40, 72)
    clouds.append('<circle cx="%.1f" cy="%.1f" r="%.1f"/>' % (x, rnd.uniform(36, 50), r))
    x += r * rnd.uniform(.9, 1.3)
rain_svg = ('<svg aria-hidden="true" width="794" height="680" viewBox="0 0 794 680" style="position: absolute; left: 0; top: 404px">'
            '<g fill="#E6E2DA">%s<rect x="-20" y="0" width="834" height="48"/></g>'
            '<g stroke="#7E98AE" stroke-width="2.2" stroke-linecap="round">%s</g></svg>' % (''.join(clouds), ''.join(streaks)))

toc = ['The panel', 'Lanes', 'DX7 voices', 'The generator', 'Scales', 'Presets', 'Delay and chorus',
       'Reverb and sends', 'Master and outputs', 'Split outputs',
       'Every control: lanes, generator', 'Every control: effects', 'Buttons, jacks and lights',
       'Flashing and first steps', 'Moving chords']
toc_html = ''.join('<div><span style="font-weight: 700; display: inline-block; width: 22px">%d</span>%s</div>' % (i + 1, t)
                   for i, t in enumerate(toc))
cover = ('<div style="position: relative; width: 794px; height: 1123px; box-sizing: border-box; padding: 52px 56px; background: #FBFAF7; color: #1c1b19; font-family: Inter, system-ui, sans-serif; overflow: hidden">\n'
         '  %s\n'
         '  <div style="position: relative; display: flex; justify-content: space-between; align-items: baseline"><div class="n">User manual</div><div class="n">Firmware %s</div></div>\n'
         '  <h1 style="position: relative; margin: 34px 0 0; font-family: \'Space Grotesk\', Inter, sans-serif; font-weight: 700; letter-spacing: -0.03em; line-height: 1">'
         '<span style="display: block; font-size: 128px; line-height: 120px">Rain</span>'
         '<span style="display: block; margin-top: 8px; font-size: 46px; line-height: 50px; font-weight: 500; letter-spacing: -0.01em; color: #5d5a55">for Clouds</span></h1>\n'
         '  <p style="position: relative; margin: 20px 0 0; max-width: 600px; font-size: 17px; line-height: 26px; color: #3b3935">Random notes in a scale, on four lanes with their own sounds, through delay, chorus and plate reverb: generative firmware for the Mutable Instruments Clouds module.</p>\n'
         '  %s\n'
         '  <div style="position: absolute; left: 56px; right: 56px; bottom: 38px; display: flex; flex-direction: column; gap: 10px">'
         '<div style="display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 3px 24px; font-size: 13px; line-height: 18px; color: #1c1b19">%s</div>'
         '<div style="font-size: 11px; line-height: 16px; color: #5d5a55">Rain is unofficial firmware. It is not made or endorsed by Mutable Instruments.</div></div>\n'
         '</div>' % (rain_svg, VER, mod, toc_html))
pages['Cover.dc.html'] = ('Cover', page('Rain for Clouds: user manual', cover))

# ---------------------------------------------------------------- 1 panel
def jack(name, text, out=False):
    ring = ('background: #ffffff; border: 4px solid #1c1b19' if out else 'background: #1c1b19; border: 4px solid #b9b5ab')
    return ('<div class="cell"><div style="width: 18px; height: 18px; border-radius: 50%%; %s; box-sizing: border-box"></div>'
            '<div class="n">%s</div><div class="f" style="font-size: 12px; line-height: 16px">%s</div></div>' % (ring, name, text))

def screen_card(color, spec, title, text):
    return ('<div style="background: #ffffff; border: 2px solid %s; border-radius: 14px; padding: 12px 14px; display: flex; flex-direction: column; gap: 6px">'
            '<div style="display: flex; align-items: center; gap: 8px"><div style="display: flex; gap: 5px">%s</div>'
            '<div style="font-family: \'Space Grotesk\', Inter, sans-serif; font-size: 16px; font-weight: 700">%s</div></div>'
            '<p style="margin: 0; font-size: 13px; line-height: 18px">%s</p></div>' % (color, leds(spec, 11), title, text))

panel = (
    '<div style="background: #E9E7E1; border: 1px solid #d3d0c8; border-radius: 16px; padding: 14px 20px; display: flex; flex-direction: column; gap: 10px">'
    '<div style="display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 12px; align-items: start">'
    '<div class="cell"><div style="width: 32px; height: 32px; border-radius: 50%%; background: #ffffff; border: 3px solid #b9b5ab; box-sizing: border-box; box-shadow: 0 0 0 3px #f3f1ec"></div><div class="n">Freeze button</div><div class="f">Tap: hold loops<br>Hold + Position: presets</div></div>'
    '<div class="cell"><div style="display: flex; gap: 8px; height: 32px; align-items: center">%s</div><div class="n">4 lights</div><div class="f">Screen, lane and notes</div></div>'
    '<div class="cell"><div style="width: 20px; height: 20px; margin: 6px 0; border-radius: 5px; background: #2b2a28"></div><div class="n">Mode · left button</div><div class="f">Screens; hold: master<br>+ Load: play / stop</div></div>'
    '<div class="cell"><div style="width: 20px; height: 20px; margin: 6px 0; border-radius: 5px; background: #2b2a28"></div><div class="n">Load · pencil button</div><div class="f">Orange lanes<br>Hold + knob: 2nd job</div></div>'
    '</div>' % leds([ORANGE, None, RED, GREEN], 14) +
    '<div style="display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 12px">%s%s%s</div>' % (
        knob(56, KRED, 'Position', 'Changes per screen'), knob(56, KTEAL, 'Size', 'Changes per screen'),
        knob(56, '#ffffff', 'Pitch', 'Key, always')) +
    '<div style="display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 12px">%s%s%s%s</div>' % (
        knob(38, KRED, 'In gain', 'Audio input level', muted=True), knob(38, KRED, 'Density', 'Changes per screen'),
        knob(38, KTEAL, 'Texture', 'Changes per screen'), knob(38, '#ffffff', 'Blend', 'Changes per screen')) +
    '<div style="border-top: 1px solid #cfcbc2; padding-top: 10px; display: grid; grid-template-columns: repeat(6, minmax(0, 1fr)); row-gap: 8px; column-gap: 8px">%s</div></div>' % ''.join([
        jack('Freeze', 'Holds delay + reverb'), jack('Trig', 'Clock in'), jack('Pos', 'Adds to the knob'),
        jack('Size', 'Lock CV'), jack('V/Oct', 'Moves the key'), jack('Blend', 'Range CV, all lanes'),
        jack('In L', 'Audio in'), jack('In R', 'Audio in'), jack('Dens', 'Adds to the knob'),
        jack('Text', 'Density CV, all lanes'), jack('Out L', 'Mix left, or dry', True), jack('Out R', 'Mix right, or effects', True)]))

cards = ('<div style="display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 12px">%s%s%s</div>' % (
    screen_card(ORANGE, [ORANGE, None, None, None], 'Orange: lanes',
                'Tap <b>LOAD</b>; tap again for the next lane. Each lane has its own sound, rhythm and register. Pages 2–3.'),
    screen_card(RED, [(RED, 'dim'), RED, (RED, 'dim'), (RED, 'dim')], 'Red: generator',
                'Tap <b>MODE</b> from a lane. Scale, lock, loop length, tempo: for all four lanes. Pages 4–5.'),
    screen_card(GREEN, [GREEN, None, None, None], 'Green: effects',
                'Tap <b>MODE</b> again for each page; hold it for 4. 1 Delay · 2 Chorus · 3 Reverb · 4 Master. Pages 7–10.')))

how = ('<div style="display: flex; flex-direction: column; gap: 8px"><div class="h2">How it plays</div>'
       '<div style="display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 6px 20px; font-size: 13px; line-height: 19px">'
       '<div><b>A clock ticks.</b> Each pulse at TRIG is a tick. With no clock, press <b>MODE + LOAD</b> to play.</div>'
       '<div><b>Each lane rolls a die.</b> On every step of its rate, a lane plays a note with the chance its density sets.</div>'
       '<div><b>The note is random, in key.</b> Drawn around the lane\'s register, as far as its range allows, and snapped to the scale.</div>'
       '<div><b>Lock remembers.</b> Each lane keeps its last draws in a loop. LOCK decides how much of the loop comes back.</div>'
       '</div></div>')

knobs_note = ('<div style="display: flex; gap: 14px; align-items: flex-start; background: #F1EFE9; border-radius: 12px; padding: 12px 16px">'
              '<div style="flex: none; width: 26px; height: 26px; border-radius: 50%; background: #1c1b19; color: #ffffff; font-size: 14px; font-weight: 700; display: flex; align-items: center; justify-content: center">!</div>'
              '<p style="margin: 0; font-size: 13px; line-height: 19px"><b>Knobs are relative.</b> After a screen, lane or LOAD change, a knob moves the setting from where it is, with no jump, and reaches the end together with the knob.</p></div>')

sig = ('<div style="display: flex; flex-direction: column; gap: 8px"><div class="n">Signal path</div>%s</div>' % flow([
    ('4 lanes', TINT[ORANGE]), ('Juno filter each', TINT[ORANGE]), ('Sends', TINT[GREEN]),
    ('Delay', TINT[GREEN]), ('Chorus', TINT[GREEN]), ('Plate reverb', TINT[GREEN]), ('Master + limiter', TINT[GREEN]), ('Out', '#E9E7E1')]))

p1 = frame('Rain for Clouds · firmware %s' % VER, 1,
           heading('The panel', 'Rain plays random notes in a scale on four lanes, each with its own sound, from a clock at TRIG. PITCH sets the key; the other five knobs change job with the screen.')
           + panel + cards + how + knobs_note + sig)
pages['Main.dc.html'] = ('1 · The panel', page('Rain manual: the panel', p1))

# ---------------------------------------------------------------- 2 lanes
O = ORANGE
lane_box = panel_box(O, [
    knob(56, KRED, 'Position', 'Density', 'chance of a note per step · fully left = lane off', 'Rate', O),
    knob(56, KTEAL, 'Size', 'Range', 'one note → ±2 octaves of the scale', 'Register', O),
    PITCH()], [
    knob(38, KRED, 'In gain', None, 'Audio input level'),
    knob(38, KRED, 'Density', 'Filter', '250 Hz – 14.4 kHz', 'Attack', O),
    knob(38, KTEAL, 'Texture', 'Timbre', 'DX7: voice 1–32, page 3', 'Release', O),
    knob(38, '#ffffff', 'Blend', 'Character', 'DX7: brightness', 'Sound', O)])

rates = ['÷16', '÷8', '÷6', '÷4', '÷3', '÷2', '×1', '×3/2', '×2', '×3', '×4', '×6']
rate_block = ('<div style="display: flex; flex-direction: column; gap: 6px"><div style="display: flex; justify-content: space-between; align-items: baseline">'
              '<div class="n">Rate: steps per clock tick (LOAD + POSITION)</div><div class="s">Register (LOAD + SIZE): C2 C3 <b>C4</b> C5 C6, PITCH at noon</div></div>%s'
              '<div class="s">The lights show the step as you turn: green 1–4, orange 5–8, red 9–12, all red 13. Attack 1 ms – 8 s, release 30 ms – 12 s.</div></div>'
              % step_row(rates, highlight=6, accent=O))

sounds = [
    ('1', 'Strings', 'Warm body → detuned, bright saws', 'Ensemble depth'),
    ('2', 'Organ', '8 drawbar settings, flute → full', 'Rotary: off · slow · fast'),
    ('3', 'Choir', 'Vowel oo → oh → ah → eh → ee', 'Deep chest → light head voice'),
    ('4', 'FM', 'Ratio 1:1 warm → 1:7 glass', 'Brightness, then grit'),
    ('5–13', 'DX7 banks', 'Voice 1–32 of the bank', 'Brightness · noon = as programmed'),
]
snd = ('<div style="display: flex; flex-direction: column; gap: 6px"><div style="display: flex; justify-content: space-between; align-items: baseline"><div class="h2">The 13 sounds (LOAD + BLEND)</div><div class="s">One voice per lane: a new note takes over</div></div>%s'
       '<div class="s"><b>DX7 banks:</b> 5 bass and synth · 6 keys, mallets, bells · 7 organ, pads, strings · 8 orchestra · 9 electric pianos · 10 pads, ambience · 11 soft organs, winds, voices · 12 drums · 13 pipes, wood, metal.</div></div>'
       % table('44px 120px minmax(0, 1.25fr) minmax(0, 1fr)', ['#', 'Sound', 'Texture · timbre', 'Blend · character'],
               [[a, '<b>%s</b>' % b, c, d] for a, b, c, d in sounds], size=13))

lights2 = ('<div style="display: flex; flex-direction: column; gap: 8px"><div class="h2">Lights</div>'
           '<div style="display: flex; flex-direction: column; gap: 7px; font-size: 13px; line-height: 18px">'
           '<div style="display: flex; align-items: center; gap: 10px"><div style="display: flex; gap: 5px; flex: none">%s</div><span><b>Orange</b> = your lane (here 2)</span></div>'
           '<div style="display: flex; align-items: center; gap: 10px"><div style="display: flex; gap: 5px; flex: none">%s</div><span>Each lane\'s light <b>flashes green</b> when it plays</span></div>'
           '</div><div class="box" style="font-size: 13px; line-height: 18px; padding: 9px 14px"><b>Short, punchy notes:</b> turn RELEASE left of 11:30 (0.3 s). The lane plays stabs, whatever GATE says. For the finest control, turn it fully left first, LOAD held.</div></div>'
           % (leds([None, O, None, None]), leds([GREEN, O, None, GREEN])))
factory = ('<div style="display: flex; flex-direction: column; gap: 6px"><div class="h2">The lanes of preset 1</div>%s</div>'
           % table('20px minmax(0, 1fr) 34px 34px', ['', 'Sound', 'Reg.', 'Rate'],
                   [['1', 'DX7 piano (VIC RHODES)', 'C3', '×1'], ['2', 'DX7 vibraphone (VIBE 1)', 'C4', '×2'],
                    ['3', 'Choir, 1.4 s attack', 'C2', '÷4'], ['4', 'FM, glassy', 'C5', '×1']], size=12))

p2 = frame('Rain %s · orange screens' % VER, 2,
           heading('Lanes', 'Tap LOAD. The orange light is the lane, 1 to 4; tap LOAD again for the next. Hold LOAD and turn a knob for its second job.',
                   leds([O, None, None, None], 14))
           + lane_box + rate_block + snd + two(lights2, factory), gap=13)
pages['Lanes.dc.html'] = ('2 · Lanes', page('Rain manual: lanes', p2))

# ---------------------------------------------------------------- 3 DX7 voices
# Sounds 5-13, 32 voices each, in TEXTURE order: the names stored in the banks
# the firmware is built from (voices.json, written by voices.py).
VOICES = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'voices.json')))
BANK_TITLES = ['Bass, synth', 'Keys, bells', 'Organ, pads', 'Orchestra', 'Electric piano', 'Pads, ambience', 'Soft', 'Drums', 'Pipes, metal']

def voice_block(banks):
    cols = []
    for b in banks:
        idx = b + 5
        head = ('<div style="display: flex; align-items: center; gap: 6px; border-bottom: 1px solid #1c1b19; padding-bottom: 3px; margin-bottom: 2px">'
                '<b style="font-size: 15px; line-height: 18px">%d</b><span style="font-size: 11px; line-height: 14px; font-weight: 600; white-space: nowrap">%s</span></div>' % (idx, BANK_TITLES[b]))
        rows = []
        for v, name in enumerate(VOICES[b]):
            bg = '#F6E3CF' if (v // 8) % 2 == 0 else 'transparent'
            rows.append('<div style="display: flex; gap: 5px; background: %s; padding: 0 4px"><span style="width: 13px; text-align: right; color: #5d5a55">%d</span><span style="white-space: nowrap">%s</span></div>' % (bg, v + 1, html.escape(name)))
        cols.append('<div style="font-size: 11px; line-height: 13px">%s%s</div>' % (head, ''.join(rows)))
    return '<div style="display: grid; grid-template-columns: repeat(%d, minmax(0, 1fr)); gap: 10px">%s</div>' % (len(banks), ''.join(cols))

p3v = frame('Rain %s · orange screens' % VER, 3,
            heading('All the voices', 'On a lane, hold LOAD and turn BLEND for the sound, 5 to 13. Then let go of LOAD and turn TEXTURE for one of its 32 voices.')
            + '<div class="s">Each shaded or plain block is a quarter of TEXTURE\'s turn: fully left to 9:30, to noon, to 2:30, to fully right.</div>'
            + voice_block([0, 1, 2, 3, 4]) + voice_block([5, 6, 7, 8]), gap=10)
pages['Voices.dc.html'] = ('3 · DX7 voices', page('Rain manual: DX7 voices', p3v))

# ---------------------------------------------------------------- 4 generator
R = RED
gen_box = panel_box(R, [
    knob(56, KRED, 'Position', 'Scale', 'scales: page 5 · chords: 15', 'Tempo / clock ratio', R),
    knob(56, KTEAL, 'Size', 'Lock', 'random · locked · shuffled', 'Dynamics', R),
    PITCH()], [
    knob(38, KRED, 'In gain', None, 'Audio input level'),
    knob(38, KRED, 'Density', 'Steps', 'thins the scale', 'Gate', R),
    knob(38, KTEAL, 'Texture', 'Loop length', '1 to 16 steps', 'Scatter', R),
    knob(38, '#ffffff', 'Blend', 'Jitter', 'notes late, up to 45%', 'Filter env.', R)])

dial = [('7:00', 'All new'), ('9:00', '≈ half from the loop'), ('11:00', 'Mostly the loop'), ('Noon', 'Locked loop'),
        ('1:00', 'Locked, a few swapped'), ('3:00', 'Half shuffled'), ('5:00', 'Shuffled')]
dial_html = ''.join('<div class="chip"%s>%s<br><b style="font-size: 13px">%s</b></div>' % (
    ' style="background: %s; color: #ffffff; border-color: %s"' % (R, R) if t == 'Noon' else '', t, w) for t, w in dial)
lock_block = ('<div style="display: flex; flex-direction: column; gap: 6px"><div class="n">Lock dial (SIZE): what each lane plays next</div>'
              '<div style="display: grid; grid-template-columns: repeat(7, minmax(0, 1fr)); gap: 4px">%s</div>'
              '<div class="s">Like Marbles\' DÉJÀ VU. Left of noon, new draws replace old ones in the loop; past noon, the locked notes come back in a new order. SIZE CV adds to the knob. Preset 1: 10 o\'clock, so phrases come and go.</div></div>' % dial_html)

lengths = ['1', '2', '3', '4', '5', '6', '7', '8', '10', '12', '14', '16']
len_block = ('<div style="display: flex; flex-direction: column; gap: 6px"><div class="n">Loop length (TEXTURE): steps each lane remembers</div>%s</div>'
             % step_row(lengths, highlight=11, accent=R))

clock = ('<b>Clock.</b> Patch a clock into <b>TRIG</b>: each pulse is a tick. Rain starts with it and stops with it. <b>MODE + LOAD</b> together: play / stop by hand, at Rain\'s own tempo when there is no clock. '
         '<b>LOAD + POSITION</b> sets the ratio to the clock, ÷4 ÷3 ÷2 <b>×1</b> ×2 ×3 ×4, or with no clock the tempo, 30–180 BPM in 8th notes.')
hold = ('<b>Hold.</b> Tap <b>FREEZE</b>: every lane repeats its loop as it is, whatever LOCK says (FREEZE light on). Tap again to let new notes in.<br>'
        '<b>Second jobs.</b> Dynamics: random loudness per note. Gate: note length, as part of the step. Scatter: random stereo place per note. Filter env.: each note opens its lane\'s filter.')

note_flow = ('<div style="display: flex; flex-direction: column; gap: 8px"><div class="n">How a note is made</div>%s</div>' % flow([
    ('Tick: TRIG or tempo', '#E9E7E1'), ('Lane rate', TINT[O]), ('Density: play or rest', TINT[O]),
    ('Lock: new or from the loop', TINT[R]), ('Range around the register', TINT[O]), ('Snap to the scale', TINT[R]),
    ('Jitter · gate · dynamics · scatter', TINT[R])]))

lights3 = ('<div style="display: flex; align-items: center; gap: 12px; font-size: 13px; line-height: 18px">'
           '<div style="display: flex; gap: 5px; flex: none">%s</div><span>On this screen the four lights glow <b>dim red</b> and <b>flash red</b> as each lane plays. '
           'A stepped knob (scale, length, ratio) shows its step for a moment instead.</span></div>' % leds([(R, 'dim'), R, (R, 'dim'), R]))

p3 = frame('Rain %s · red screen' % VER, 4,
           heading('The generator', 'Tap MODE from a lane. These knobs make the music for all four lanes: which notes, how often they repeat, and when they land.',
                   leds([(R, 'dim'), R, (R, 'dim'), (R, 'dim')], 14))
           + gen_box + lock_block + len_block + two('<div class="box" style="font-size: 13px; line-height: 19px">%s</div>' % clock,
                                                   '<div class="box" style="font-size: 13px; line-height: 19px">%s</div>' % hold)
           + note_flow + lights3, gap=13)
pages['Generator.dc.html'] = ('4 · The generator', page('Rain manual: the generator', p3))

# ---------------------------------------------------------------- 4 scales
NOTE_NAMES = {0: 'C', 1: 'D♭', 2: 'D', 3: 'E♭', 4: 'E', 5: 'F', 6: 'F♯', 7: 'G', 8: 'A♭', 9: 'A', 10: 'B♭', 11: 'B'}
SCALES = [
    ('Major', [0, 7, 4, 2, 9, 11, 5], {}, 'Bright and settled'),
    ('Dorian', [0, 7, 3, 10, 2, 9, 5], {}, 'Minor, raised sixth'),
    ('Phrygian', [0, 7, 3, 1, 10, 8, 5], {}, 'Minor, flat second: dark'),
    ('Lydian', [0, 7, 4, 6, 11, 2, 9], {}, 'Major, raised fourth: floating · preset 1'),
    ('Mixolydian', [0, 7, 4, 10, 2, 9, 5], {}, 'Major, flat seventh'),
    ('Minor', [0, 7, 3, 10, 5, 8, 2], {}, 'Natural minor (Aeolian)'),
    ('Harmonic minor', [0, 7, 3, 11, 8, 2, 5], {}, 'Minor, raised seventh'),
    ('Major pentatonic', [0, 7, 4, 2, 9], {}, 'Five notes, no half steps'),
    ('Minor pentatonic', [0, 7, 3, 10, 5], {}, 'Five notes, minor'),
    ('Hijaz', [0, 7, 4, 1, 8, 10, 5], {}, 'Phrygian dominant'),
    ('In-sen', [0, 7, 5, 1, 10], {}, 'Japanese five-note scale'),
    ('Whole tone', [0, 4, 8, 2, 6, 10], {8: 'G♯', 10: 'A♯'}, 'Six whole steps, no pull'),
]
BLACK = {1, 3, 6, 8, 10}
rows = []
for k, (name, notes, spell, desc) in enumerate(SCALES):
    rank = {n: i for i, n in enumerate(notes)}
    cells = []
    for pc in range(12):
        nm = spell.get(pc, NOTE_NAMES[pc])
        if pc == 6 and name in ('Hijaz',):
            nm = 'G♭'
        if pc in rank:
            r = rank[pc]
            if r == 0:
                st = 'background: #1c1b19; color: #ffffff; border: 1px solid #1c1b19'
            elif r <= 2:
                st = 'background: %s; color: #ffffff; border: 1px solid %s' % ('#B23A3A', '#B23A3A')
            else:
                st = 'background: #F4CFCB; color: #1c1b19; border: 1px solid #E2A8A2'
            cells.append('<div style="height: 26px; border-radius: 4px; %s; font-size: 11px; font-weight: 700; display: flex; align-items: center; justify-content: center">%s</div>' % (st, nm))
        else:
            bg = '#E4E1DA' if pc in BLACK else '#ffffff'
            cells.append('<div style="height: 26px; border-radius: 4px; background: %s; border: 1px solid #dcd8cf"></div>' % bg)
    order = ' '.join(spell.get(n, NOTE_NAMES[n]) for n in notes)
    rows.append(
        '<div style="display: grid; grid-template-columns: 36px 196px 300px minmax(0, 1fr); gap: 10px; align-items: center; padding: 5px 0; border-bottom: 1px solid #e2dfd8">'
        '<div style="display: flex; flex-direction: column; align-items: center; gap: 3px"><div style="font-size: 15px; font-weight: 700">%d</div>%s</div>'
        '<div><div style="font-size: 14px; line-height: 18px; font-weight: 700">%s</div><div class="s">%s</div></div>'
        '<div style="display: grid; grid-template-columns: repeat(12, minmax(0, 1fr)); gap: 2px">%s</div>'
        '<div style="font-size: 12px; line-height: 16px; color: #3b3935">%s</div></div>'
        % (k + 1, step_leds(k, 6), name, desc, ''.join(cells), order))

scale_head = ('<div style="display: grid; grid-template-columns: 36px 196px 300px minmax(0, 1fr); gap: 10px; border-bottom: 1px solid #1c1b19; padding-bottom: 5px">'
              '<div class="n">Step</div><div class="n">Scale</div><div class="n">Notes from C (C to B)</div><div class="n">Strong → weak</div></div>')
legend = ('<div style="display: flex; gap: 16px; align-items: center; flex-wrap: wrap; font-size: 12px; line-height: 16px; color: #3b3935">'
          '<span style="display: inline-flex; align-items: center; gap: 6px"><span style="width: 14px; height: 14px; border-radius: 3px; background: #1c1b19; display: inline-block"></span>Root</span>'
          '<span style="display: inline-flex; align-items: center; gap: 6px"><span style="width: 14px; height: 14px; border-radius: 3px; background: #B23A3A; display: inline-block"></span>Strong: fifth and third (kept longest by STEPS)</span>'
          '<span style="display: inline-flex; align-items: center; gap: 6px"><span style="width: 14px; height: 14px; border-radius: 3px; background: #F4CFCB; border: 1px solid #E2A8A2; box-sizing: border-box; display: inline-block"></span>Colour notes</span></div>')

steps_chips = [('7:00–9:00', '7 notes', 'C D E♭ F G A B♭'), ('10:00', '6', 'no F'), ('11:00', '5', 'no A'),
               ('Noon–1:00', '4', 'C E♭ G B♭'), ('2:00', '3', 'C E♭ G'), ('3:00', '2', 'C G'), ('4:00–5:00', '1', 'C')]
steps_html = ''.join('<div class="chip">%s<br><b style="font-size: 14px">%s</b><div style="font-weight: 500; font-size: 11px">%s</div></div>' % c for c in steps_chips)
steps_block = ('<div style="display: flex; flex-direction: column; gap: 6px"><div class="n">Steps (DENSITY on the red screen), Dorian from C</div>'
               '<div style="display: grid; grid-template-columns: repeat(7, minmax(0, 1fr)); gap: 4px">%s</div>'
               '<div class="s">STEPS drops the weakest notes first, from the right of the last column, down to the root alone. Example: at 10 o\'clock, Dorian plays without its F.</div></div>' % steps_html)

key_boxes = boxes('<b>The key.</b> PITCH moves the root in semitones, ±2 octaves, C at noon. Hold MODE + FREEZE 1.5 s and it moves in octaves (two green blinks on, two red off). V/OCT adds on top, so a sequencer can walk the key.',
                  '<b>Playing with others.</b> Give a quantizer, Rings\' sequencer or a keyboard the same scale and root, and send the same transpose CV to Rain\'s V/OCT, so everything changes key together.')

p4 = frame('Rain %s · red screen' % VER, 5,
           heading('Scales', 'On the red screen, POSITION picks one of 12 scales. The lights show the step as you turn: green 1–4, orange 5–8, red 9–12. Steps 13–16, one green light among red ones, are moving chords: page 15.')
           + '<div style="display: flex; flex-direction: column; gap: 0">%s%s</div>' % (scale_head, ''.join(rows))
           + legend + steps_block + key_boxes, gap=12)
pages['Scales.dc.html'] = ('5 · Scales', page('Rain manual: scales', p4))

# ---------------------------------------------------------------- 5 presets
def pcard(n, title, body, extra=''):
    return ('<div style="background: #ffffff; border: 1px solid #d8d4cb; border-radius: 12px; padding: 11px 14px; display: flex; flex-direction: column; gap: 6px">'
            '<div style="display: flex; align-items: center; gap: 10px"><div style="flex: none; width: 22px; height: 22px; border-radius: 50%%; background: #1c1b19; color: #ffffff; font-size: 12px; font-weight: 700; display: flex; align-items: center; justify-content: center">%s</div>'
            '<div class="h2" style="font-size: 18px; line-height: 24px">%s</div></div>'
            '<div style="font-size: 13px; line-height: 19px">%s</div>%s</div>' % (n, title, body, extra))
slot_row = ('<div style="display: flex; flex-direction: column; gap: 5px"><div class="n">The light while FREEZE is held: presets 1 to 8</div>%s</div>'
            % step_row([str(i + 1) for i in range(8)], highlight=None, cols=8, accent=GREEN, big=True))
fill = '<div style="display: flex; gap: 4px; align-items: center">%s<span style="color: #8a867d; margin: 0 4px">›</span>%s</div>' % (
    leds([RED, RED, None, None], 11), leds([RED, RED, RED, RED], 11))
how = ('<div style="display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 10px">%s</div>' % ''.join([
    pcard(1, 'Choose', 'Hold <b>FREEZE</b>: its light shows the preset you are on. Turn <b>POSITION</b> and the light follows. POSITION\'s own setting stays where it was.'),
    pcard(2, 'Play it', 'Let go of <b>FREEZE</b>. The sound fades and the preset starts clean, with its own opening phrase. Turned back to where you started? Nothing changes.'),
    pcard(3, 'Save', 'Press <b>FREEZE + LOAD</b> and let go: your sound goes into the preset on the light (the one you turned to, or the one you are on). Four orange blinks. Rain powers on with the preset you last saved.'),
    pcard(4, 'Back to factory', 'Hold <b>FREEZE + LOAD</b> 3 s: after a second the lights fill red, and at 3 s that preset is back to how it came, and plays.', fill),
]))
preset_rows = [
    ['1', 'Glass Cathedral', 'Lydian · 68', 'Electric piano and vibraphone over a low choir, glassy FM far above', 'Long echoes on the keys; ensemble chorus on all; a 12 s reverb'],
    ['2', 'Tresor 3AM', 'Phrygian · 124', 'A low synth bass, an analog pluck, a saw-string pad, FM bells', 'The bass fully dry; the filter envelope; a short plate'],
    ['3', 'Midnight Bhairav', 'Whole tone · 82', 'A string drone, a cello, a sitar, a soft FM line', 'A wavering echo on sitar and FM; almost no chorus'],
    ['4', 'Kyoto Rain', 'In-sen · 76', 'A koto over a bowed bass, a slow bell, high pipes', 'Long notes; chorus on the pipes only; a phrase that mostly repeats'],
    ['5', 'Dorian Drift', 'Dorian · 102', 'A dry bass, a soft electric piano, marimba (3 against 2), glockenspiel', 'The echo fully on the marimba; the bass kept out of every effect'],
    ['6', 'Kingston Dub', 'Minor pent. · 74', 'An electric bass, an organ, a Wurlitzer-style piano, a high choir', 'The most echoes (about 9 repeats); a shuffled loop; a short reverb'],
    ['7', 'Hyperion Arps', 'Minor · 110', 'A synth bass, a wide slow pad, a harpsichord arpeggio, an airy pad', 'Echo on the arpeggio; chorus I + II on the pads'],
    ['8', 'Solar Chamber', 'Mixolydian · 96', 'A contrabass, an acoustic guitar, a marimba, French horns', 'Long notes; the echo on marimba and guitar; a natural hall'],
]
ptable = table('22px 118px 116px minmax(0, 1.2fr) minmax(0, 1fr)', ['#', 'Preset', 'Scale · BPM', 'You hear', 'It shows'],
               [[a, '<b>%s</b>' % b, c, d, e] for a, b, c, d, e in preset_rows], size=12)
pnote = ('<div class="s" style="font-size: 12px; line-height: 17px">All eight are in C with PITCH at noon (PITCH and V/OCT move them like anything else) and play at about the same loudness. '
         'A preset is the whole sound: the four lanes, the generator and every effect page; the screen you are on stays. Saves from betas 1 to 3 are not carried over.</div>')
p5p = frame('Rain %s · presets' % VER, 6,
            heading('Presets', 'Eight complete sounds, ready to play and to make your own. Hold FREEZE and turn POSITION to pick one; let go to play it.',
                    leds([GREEN, None, None, None], 14))
            + how + slot_row + ptable + pnote, gap=13)
pages['Presets.dc.html'] = ('6 · Presets', page('Rain manual: presets', p5p))

# ---------------------------------------------------------------- 6 delay + chorus
G = GREEN
def fx_box(cells_top, cells_bottom, extra=''):
    return panel_box(G, cells_top, cells_bottom, extra)

def fx_title(n, name):
    spec = [None] * 4
    spec[n - 1] = G
    return ('<div style="display: flex; align-items: center; gap: 12px"><div style="display: flex; gap: 6px">%s</div>'
            '<h1 style="margin: 0; font-family: \'Space Grotesk\', Inter, sans-serif; font-size: 30px; line-height: 36px; font-weight: 700">Page %d · %s</h1></div>' % (leds(spec, 13), n, name))

delay_box = fx_box([
    knob(46, KRED, 'Position', 'Time', '¼ to 6 ticks, always in time'),
    knob(46, KTEAL, 'Size', 'Feedback', 'repeats: see the dial'),
    knob(46, '#ffffff', 'Pitch', 'Key', 'always', muted=True)], [
    knob(34, KRED, 'Density', 'Tone', 'bass ↔ treble · noon flat'),
    knob(34, KTEAL, 'Texture', 'Wow &amp; flutter', 'left clean · wow · flutter'),
    knob(34, '#ffffff', 'Blend', 'Echo level', 'how loud the echoes return'),
    '<div class="cell"><div class="ld" style="border-color: %s; margin-top: 6px"><b>LOAD</b>+ knob: send</div><div class="s">the 4 knobs left of it: lanes 1–4 · BLEND: input</div></div>' % G])
dtimes = ['¼', '⅓', '½', '⅔', '¾', '1', '1⅓', '1½', '2', '3', '4', '6']
dtime_block = ('<div style="display: flex; flex-direction: column; gap: 5px"><div class="n">Delay time in ticks (POSITION)</div>%s'
               '<div class="s">A tick = a TRIG pulse after the clock ratio, or an 8th note of the internal tempo. Over 1 s: halved until it fits. With a clock, ticks under 220 ms are doubled.</div></div>'
               % step_row(dtimes, highlight=7, accent=G, big=True))
fb = [('7:00', '0'), ('8:00', '1'), ('9:00', '2'), ('10:00', '3'), ('11:00', '4'), ('Noon', '6'), ('1:00', '11'), ('2:00', '∞')]
fb_html = ''.join('<div class="chip"%s>%s<br><b style="font-size: 15px">%s</b></div>' % (
    ' style="background: %s; color: #ffffff; border-color: %s"' % (G, G) if v == '∞' else '', t, v) for t, v in fb)
fb_block = ('<div style="display: flex; flex-direction: column; gap: 5px"><div class="n">Feedback dial: repeats you hear</div>'
            '<div style="display: grid; grid-template-columns: repeat(8, minmax(0, 1fr)); gap: 4px">%s</div></div>' % fb_html)
sends = ('<div class="box" style="font-size: 13px; line-height: 19px; display: flex; gap: 12px; align-items: flex-start"><div style="display: flex; gap: 5px; flex: none; padding-top: 3px">%s</div>'
         '<div><b>Sends</b> (pages 1–3). Hold LOAD: the lights show each lane\'s send, green (brighter = more) or dim red (out). Preset 1: lanes 1, 2 and the input. More on page 8.</div></div>'
         % leds([G, G, (R, 'dim'), (R, 'dim')], 12))
rev = ('<div class="box" style="font-size: 13px; line-height: 19px"><b>Reverse.</b> Hold FREEZE 1 s and let go (two green blinks on, two red off). '
       '<b>FREEZE jack:</b> holds delay and reverb while high.</div>')

chorus_box = fx_box([
    knob(46, KRED, 'Position', 'Rate', 'speed of the sweep'),
    knob(46, KTEAL, 'Size', 'Depth', 'how wide it swirls'),
    knob(46, '#ffffff', 'Pitch', 'Key', 'always', muted=True)], [
    knob(34, KRED, 'Density', 'Tone', 'dark ↔ bright · noon flat'),
    knob(34, KTEAL, 'Texture', 'Mode', '4 steps, below'),
    knob(34, '#ffffff', 'Blend', 'Chorus level', 'how much chorus is added'),
    '<div class="cell"><div class="ld" style="border-color: %s; margin-top: 6px"><b>LOAD</b>+ knob: send</div><div class="s">as on the delay page</div></div>' % G])
modes = ('<div style="display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 8px">%s</div>' % ''.join(
    '<div style="background: #ffffff; border: 1px solid #b9d9c5; border-radius: 8px; padding: 6px 10px; font-size: 12px; line-height: 16px"><b style="font-size: 13px">%s</b><br>%s</div>' % m
    for m in [('I', 'Slow and wide: the classic Juno pad sound.'), ('II', 'Faster and deeper. More movement.'),
              ('I + II', 'Fast and shallow: a shimmering vibrato.'), ('Ensemble', 'Three voices. Richest, string-machine wide.')]))

p5 = frame('Rain %s · green screens' % VER, 7,
           fx_title(1, 'Delay') + delay_box + dtime_block + fb_block + two(sends, rev, gap=12)
           + '<div style="border-top: 1px solid #cfcbc2"></div>'
           + fx_title(2, 'Chorus') + chorus_box + modes
           + '<div class="s">Echoes get chorus as much as the lanes that made them. Preset 1: every lane and the input in, a little chorus.</div>', gap=11)
pages['Effects1.dc.html'] = ('7 · Delay and chorus', page('Rain manual: delay and chorus', p5))

# ---------------------------------------------------------------- 6 reverb + master
rev_box = fx_box([
    knob(52, KRED, 'Position', 'Pre-delay', '0 → 120 ms · noon 42 ms'),
    knob(52, KTEAL, 'Size', 'Decay', '0.8 s → 20 s · noon 4 s'),
    knob(52, '#ffffff', 'Pitch', 'Key', 'always', muted=True)], [
    knob(34, KRED, 'Density', 'Tone', 'dark ↔ thin · noon natural'),
    knob(34, KTEAL, 'Texture', 'Modulation', 'still → gently moving tail'),
    knob(34, '#ffffff', 'Blend', 'Reverb level', 'how loud the reverb returns'),
    '<div class="cell"><div class="ld" style="border-color: %s; margin-top: 6px"><b>LOAD</b>+ knob: send</div><div class="s">as on the delay page</div></div>' % G])
tone = ('<div style="display: flex; flex-direction: column; gap: 5px"><div class="n">Tone knob</div>'
        '<div style="display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 8px">%s</div>'
        '<div class="s">A Lexicon-style plate. The FREEZE jack holds its tail while the gate is high. Preset 1: every lane in, 12 s long.</div></div>' % ''.join(
            '<div style="background: #ffffff; border: 1px solid #b9d9c5; border-radius: 8px; padding: 6px 10px; font-size: 12px; line-height: 16px"><b>%s</b><br>%s</div>' % t
            for t in [('Left · dark', 'highs rolled off, down to 1.2 kHz'), ('Noon · natural', 'soft top at 8 kHz'),
                      ('Right · thin and airy', 'open top, bass cut up to 600 Hz')]))
duck = boxes('<b>Notes stay in front.</b> While the lanes play, the reverb steps back by up to 8 dB; when they pause, it returns in about a fifth of a second. The audio input does not push it down.',
              '<b>Bass stays clean.</b> The deep bass does not go into the effects: below about 180 Hz for the reverb, 120 Hz for the delay and chorus. The lanes themselves keep all of it.', small=True)

def send_cell(name, what, color, size=34):
    return ('<div class="cell"><div style="width: %dpx; height: %dpx; border-radius: 50%%; background: %s; border: 5px solid #2b2a28; box-sizing: border-box"></div>'
            '<div class="n">%s</div><div class="f">%s</div></div>' % (size, size, color, name, what))
send_map = ('<div style="background: %s; border: 2px solid %s; border-radius: 16px; padding: 12px 20px; display: flex; flex-direction: column; gap: 10px">'
            '<div style="display: flex; align-items: center; gap: 8px; font-size: 13px; line-height: 18px"><div class="ld" style="border-color: %s"><b>LOAD</b>held</div>'
            '<span>on the delay, chorus or reverb page: how much goes into <b>that</b> effect</span></div>'
            '<div style="display: grid; grid-template-columns: repeat(5, minmax(0, 1fr)); gap: 12px">%s</div></div>'
            % (TINT[G], G, G, send_cell('Position', 'Lane 1', KRED) + send_cell('Size', 'Lane 2', KTEAL) + send_cell('Density', 'Lane 3', KRED)
               + send_cell('Texture', 'Lane 4', KTEAL) + send_cell('Blend', 'Audio input', '#ffffff')))
send_lights = ('<div style="display: flex; align-items: center; gap: 12px; font-size: 13px; line-height: 18px"><div style="display: flex; gap: 5px; flex: none">%s</div>'
               '<span>While LOAD is held, each light is a lane\'s send: green = sent, dim red = not.</span></div>' % leds([G, G, (R, 'dim'), (R, 'dim')]))
send_notes = boxes('<b>Two controls per effect.</b> The send is how much of a lane goes in. The page\'s BLEND is how loud the effect comes back. With either one fully left you hear nothing of it.',
                   '<b>The dry sound stays.</b> A lane with no sends is completely dry. Echoes go on into the chorus and reverb as much as the lanes that made them.', small=True)
no_echo = ('<div style="background: #ffffff; border: 1px solid #d8d4cb; border-radius: 12px; padding: 12px 16px; display: flex; flex-direction: column; gap: 4px; font-size: 13px; line-height: 19px">'
           '<div class="h2" style="font-size: 18px; line-height: 24px">Hearing no echoes</div>%s</div>' % ''.join('<div><b>%d.</b> %s</div>' % (i + 1, t) for i, t in enumerate([
               'Try preset 6, Kingston Dub: it has the most echoes.',
               'Delay page: turn BLEND fully left, then right. Do the same with a lane\'s send, LOAD held.',
               'Long, dense notes cover their own echoes. Turn GATE down (red screen, LOAD + DENSITY).',
               'Patch both outputs: the first echo is in OUT L only, the second in OUT R (page 9).'])))
p6 = frame('Rain %s · green screens' % VER, 8,
           fx_title(3, 'Reverb') + rev_box + tone + duck + '<div style="border-top: 1px solid #cfcbc2"></div>'
           + '<div class="h2">Sends: who goes into which effect</div>' + send_map + send_lights + send_notes + no_echo, gap=12)
pages['Effects2.dc.html'] = ('8 · Reverb and sends', page('Rain manual: reverb and sends', p6))

# ---------------------------------------------------------------- 9 master and outputs
master_box = fx_box([
    knob(52, KRED, 'Position', 'Lane 1 volume', 'noon as it is', 'Master volume', G),
    knob(52, KTEAL, 'Size', 'Lane 2 volume', 'noon as it is', 'Width', G),
    knob(52, '#ffffff', 'Pitch', 'Key', 'always', muted=True)], [
    knob(34, KRED, 'Density', 'Lane 3 volume', 'noon as it is', 'DJ filter', G),
    knob(34, KTEAL, 'Texture', 'Lane 4 volume', 'noon as it is', 'Tape', G),
    knob(34, '#ffffff', 'Blend', 'Global dry / wet', 'fully left: no effects', 'Outputs', G),
    '<div class="cell"><div style="display: flex; gap: 5px; margin-top: 8px">%s</div><div class="s">the four lane volumes, live on the lights</div></div>' % leds([G, O, G, (R, 'dim')], 12)])
def vcard(spec, title, body):
    return ('<div style="background: #ffffff; border: 1px solid #b9d9c5; border-radius: 8px; padding: 7px 10px; font-size: 12px; line-height: 16px; display: flex; flex-direction: column; gap: 4px">'
            '<div style="display: flex; gap: 5px">%s</div><div><b style="font-size: 13px">%s</b><br>%s</div></div>' % (spec, title, body))
vol_scale = ('<div style="display: flex; flex-direction: column; gap: 5px"><div class="n">A lane\'s volume and its light</div>'
             '<div style="display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 8px">%s</div>'
             '<div class="s">A lane\'s effects follow its volume. Volumes are saved with the preset; factory presets have all four at noon.</div></div>' % ''.join([
                 vcard(led((R), 13, True), 'Fully left', 'silent'), vcard(led(G, 13, True), 'Left of noon', 'softer · dimmer'),
                 vcard(led(G, 13), 'Noon', 'as the lane is'), vcard(led(O, 13), 'Right of noon', 'louder, up to +6 dB')]))
load_jobs = ('<div style="display: flex; flex-direction: column; gap: 5px"><div style="display: flex; align-items: center; gap: 8px"><div class="ld" style="border-color: %s"><b>LOAD</b>held</div>'
             '<div style="display: flex; gap: 5px">%s</div><span class="s">light 4 on, the others glow: the knobs are the master</span></div>'
             '<div style="display: grid; grid-template-columns: repeat(5, minmax(0, 1fr)); gap: 6px">%s</div></div>' % (
                 G, leds([(G, 'dim'), (G, 'dim'), (G, 'dim'), G], 12), ''.join(
                 '<div style="background: #ffffff; border: 1px solid #b9d9c5; border-radius: 8px; padding: 6px 10px; font-size: 12px; line-height: 16px"><div class="n">%s</div><b style="font-size: 13px">%s</b><br>%s</div>' % t
                 for t in [('Position', 'Volume', 'Noon normal, +6 dB fully right.'),
                           ('Size', 'Width', 'Left mono, noon as it is, right wider.'),
                           ('Density', 'DJ filter', 'Left low-pass, noon off, right high-pass.'),
                           ('Texture', 'Tape', 'Left half warm, right half saturates.'),
                           ('Blend', 'Outputs', 'Left half stereo, right half split (page 10).')])))
wet_note = ('<div class="s"><b>BLEND, global dry / wet:</b> fully left = no effects, a one-knob bypass; fully right = all of them. A limiter at the very end catches peaks.</div>')

def out_bar(l, r_, text):
    def bar(x, side):
        return ('<div style="height: 12px; background: #E4E1DA; border-radius: 4px; display: flex; justify-content: %s"><div style="width: %d%%; height: 12px; border-radius: 4px; background: %s"></div></div>'
                % ('flex-end' if side == 'l' else 'flex-start', x, G))
    return ('<div style="display: grid; grid-template-columns: 150px 120px 120px minmax(0, 1fr); gap: 8px; align-items: center; padding: 3px 0; border-bottom: 1px solid #e2dfd8; font-size: 13px; line-height: 17px">'
            '<div style="font-weight: 700">%s</div>%s%s<div>%s</div></div>' % (text[0], bar(l, 'l'), bar(r_, 'r'), text[1]))
# Bars: the amplitude of each lane in each output at its home place, from the
# firmware's equal-power pan (kLanePan -0.35, 0.35, -0.15, 0.2).
outs = ('<div style="display: flex; flex-direction: column"><div style="display: grid; grid-template-columns: 150px 120px 120px minmax(0, 1fr); gap: 8px; border-bottom: 1px solid #1c1b19; padding-bottom: 4px">'
        '<div class="n">What</div><div class="n" style="text-align: right">Out L</div><div class="n">Out R</div><div class="n">Where you hear it</div></div>%s</div>' % ''.join([
            out_bar(87, 49, ('Lane 1', 'In both, more to the left')), out_bar(49, 87, ('Lane 2', 'In both, more to the right')),
            out_bar(79, 62, ('Lane 3', 'Near the middle, a little left')), out_bar(59, 81, ('Lane 4', 'Near the middle, a little right')),
            out_bar(100, 0, ('Echo 1, 3, 5…', 'OUT L only, whichever lane made it')), out_bar(0, 100, ('Echo 2, 4, 6…', 'OUT R only: the echoes bounce')),
            out_bar(80, 80, ('Chorus, reverb', 'Spread over both sides')),
            out_bar(100, 100, ('Audio input', 'IN L to OUT L, IN R to OUT R, plus its sends'))]))
out_boxes = boxes('<b>SCATTER</b> (red screen, LOAD + TEXTURE) puts each note at a random place around its lane\'s own. Fully left: lanes keep their place. <b>WIDTH</b> narrows or widens all of it.',
                  '<b>Only one cable?</b> One output alone misses every other echo. Turn WIDTH fully left (LOAD + SIZE): then each output carries the whole mix, in mono.', small=True)
p9m = frame('Rain %s · green screens' % VER, 9,
            fx_title(4, 'Master').replace('</h1></div>', '</h1><div class="s" style="margin-left: auto">Hold <b>MODE</b> 1.5 s: here from any screen</div></div>') + master_box + vol_scale + load_jobs + wet_note
            + '<div style="border-top: 1px solid #cfcbc2"></div>'
            + '<div><div class="h2">What each output carries</div><div style="font-size: 13px; line-height: 19px">Normally OUT L and OUT R are the two sides of one stereo mix, as below. They can also be split into dry and effects: page 10.</div></div>'
            + outs + out_boxes, gap=10)
pages['Master.dc.html'] = ('9 · Master and outputs', page('Rain manual: master and outputs', p9m))

# ---------------------------------------------------------------- 10 split outputs
def fstep(n, text, spec=None, bad=False):
    dot = '#D64545' if bad else '#1c1b19'
    right = '<div style="display: flex; gap: 4px; flex: none">%s</div>' % leds(spec, 12) if spec else ''
    return ('<div style="display: flex; align-items: center; gap: 12px; padding: 7px 0; border-bottom: 1px solid #e2dfd8; font-size: 13px; line-height: 18px">'
            '<div style="flex: none; width: 22px; height: 22px; border-radius: 50%%; background: %s; color: #ffffff; font-size: 12px; font-weight: 700; display: flex; align-items: center; justify-content: center">%s</div>'
            '<div style="flex: 1">%s</div>%s</div>' % (dot, n, text, right))
def half_knob(right):
    # BLEND with the half that selects this mode shaded.
    side = 'right: 0; border-radius: 0 23px 23px 0' if right else 'left: 0; border-radius: 23px 0 0 23px'
    return ('<div style="position: relative; flex: none; width: 46px; height: 46px; border-radius: 50%%; border: 4px solid #2b2a28; background: #ffffff; box-sizing: border-box; overflow: hidden">'
            '<div style="position: absolute; top: 0; %s; width: 50%%; height: 100%%; background: %s"></div></div>' % (side, O if right else G))
def mode_card(right, spec, title, l, r_, text):
    def out(name, what, col):
        return ('<div style="display: flex; align-items: center; gap: 8px"><div style="flex: none; width: 18px; height: 18px; border-radius: 50%%; background: #ffffff; border: 4px solid #1c1b19; box-sizing: border-box"></div>'
                '<div class="n" style="width: 42px">%s</div><div style="flex: 1; background: %s; border-radius: 8px; padding: 5px 10px; font-size: 13px; line-height: 17px; font-weight: 700">%s</div></div>' % (name, col, what))
    return ('<div style="background: #ffffff; border: 2px solid %s; border-radius: 14px; padding: 12px 16px; display: flex; flex-direction: column; gap: 9px">'
            '<div style="display: flex; align-items: center; gap: 12px">%s<div style="display: flex; flex-direction: column; gap: 5px"><div class="h2">%s</div><div style="display: flex; gap: 5px">%s</div></div></div>'
            '%s%s<div style="font-size: 13px; line-height: 18px">%s</div></div>' % (O if right else G, half_knob(right), title, leds(spec, 12),
            out('Out L', l, TINT[G] if not right else '#F1EFE9'), out('Out R', r_, TINT[G] if not right else TINT[O]), text))
GLOW = (G, 'dim')
modes = two(
    mode_card(False, [GLOW, GLOW, GLOW, G], 'Stereo', 'Left side of the whole mix', 'Right side of the whole mix',
              'BLEND in the left half. Every factory preset, and every sound saved before beta 18, is stereo.'),
    mode_card(True, [O, O, GLOW, G], 'Split', 'Dry: the four lanes, mono', 'Effects: echoes, chorus, reverb, mono',
              'BLEND in the right half. The lights are what you see while LOAD is held: 1 and 2 are the two outputs.'), 12)
split_steps = ('<div style="display: flex; flex-direction: column"><div style="border-bottom: 1px solid #1c1b19; padding-bottom: 4px" class="h2">The first time</div>%s</div>' % ''.join([
    fstep(1, 'Patch <b>OUT L</b> and <b>OUT R</b> into two mixer channels. Same level, both panned to the middle.'),
    fstep(2, 'Press <b>MODE + LOAD</b> together to play. Preset 1 is a good start.'),
    fstep(3, 'Hold <b>MODE</b> until the lights show the four lane volumes: 1.5 s, from any screen.', [G, G, G, G]),
    fstep(4, 'Hold <b>LOAD</b>. Light 4 is bright, the others glow green: the outputs are in stereo.', [GLOW, GLOW, GLOW, G]),
    fstep(5, 'Still holding LOAD, turn <b>BLEND</b> to its right half. If it is there already, a small turn is enough. Lights 1 and 2 turn orange: split. Let go of LOAD.', [O, O, GLOW, G]),
    fstep(6, 'Mute OUT R at the mixer: you hear only the notes. Mute OUT L instead: only their echoes, chorus and reverb.'),
    fstep(7, 'Turn <b>BLEND</b> alone: it sets how loud the effects are at OUT R. OUT L does not change.'),
    fstep(8, 'To keep it, press <b>FREEZE + LOAD</b> briefly: the split is saved with this preset. Other presets keep their own setting.', [O, O, O, O]),
    fstep('‹', 'Back to stereo: on the same page, hold LOAD and turn BLEND to its left half.', [GLOW, GLOW, GLOW, G]),
])).replace('padding: 7px 0', 'padding: 5px 0')
split_table = table('150px 1fr 1fr', ['While split', 'OUT L · dry', 'OUT R · effects'], [
    ['BLEND', 'Stays as it is', 'The level of all the effects'],
    ['Lane volumes', 'Each lane\'s level', 'Its effects follow'],
    ['Volume, DJ filter, tape', 'Work here', 'And here, the same'],
    ['Width', 'Off', 'Off'],
    ['Audio input', 'IN L + IN R, dry', 'Its sends'],
])
split_ideas = boxes(
    '<b>Things to try.</b> EQ the lows out of OUT R for a cleaner bass. Run OUT R through another delay. Fade OUT R up for a break, and back down.',
    '<b>OUT R silent?</b> Turn BLEND up. Then check the effect\'s own BLEND (green pages 1–3) and its sends (page 8). <b>Only one cable?</b> Stay in stereo: page 9.', small=True)
p10o = frame('Rain %s · green screens' % VER, 10,
             heading('Split outputs', 'Rain can send its notes out of one jack and their effects out of the other, so you can mix, filter or process each one on its own.')
             + modes + split_steps + split_table + split_ideas, gap=10)
pages['Outputs.dc.html'] = ('10 · Split outputs', page('Rain manual: split outputs', p10o))

# ---------------------------------------------------------------- 7-8 every control
def ctl_table(color, title, leds_html, rows, pad=7):
    """rows: (knob, function, what it does, is_load)."""
    head = ('<div style="display: flex; align-items: center; gap: 10px; background: %s; border-radius: 10px; padding: 6px 12px">'
            '<div style="display: flex; gap: 5px">%s</div><div class="h2" style="font-size: 18px; line-height: 24px">%s</div></div>' % (TINT[color], leds_html, title))
    out = ['<div style="display: grid; grid-template-columns: 76px 134px minmax(0, 1fr); font-size: 13px; line-height: 18px">']
    for knob_name, func, desc, is_load in rows:
        badge = ('<b style="background: #1c1b19; color: #ffffff; border-radius: 3px; padding: 0 4px; font-size: 10px; '
                 'letter-spacing: .06em; margin-right: 6px">LOAD</b>' if is_load else '')
        bg = '; background: #F1EFEA' if is_load else ''
        cell = 'padding: %dpx 8px;' % pad + ' border-bottom: 1px solid #e2dfd8'
        out.append('<div class="n" style="%s; display: flex; align-items: center%s">%s</div>' % (cell, bg, knob_name))
        out.append('<div style="%s; font-weight: 700; display: flex; align-items: center%s">%s%s</div>' % (cell, bg, badge, func))
        out.append('<div style="%s%s">%s</div>' % (cell, bg, desc))
    out.append('</div>')
    return '<div style="display: flex; flex-direction: column; gap: 4px">%s%s</div>' % (head, ''.join(out))

always = ('<div class="box" style="font-size: 13px; line-height: 19px"><b>On every screen:</b> PITCH = the key, root of every lane (C at noon; V/OCT adds to it). '
          'IN GAIN = input level. <b>Grey rows:</b> hold LOAD and turn the knob.</div>')
lanes_rows = [
    ('Position', 'Density', 'How often the lane plays. Fully left, the lane is silent.', False),
    ('Position', 'Rate', 'Steps per clock tick: one every 16 ticks, up to 6 per tick.', True),
    ('Size', 'Range', 'How far notes wander from the register: one note to ±2 octaves.', False),
    ('Size', 'Register', 'The octave the lane plays around: C2 to C6.', True),
    ('Density', 'Filter', 'The lane\'s low-pass filter: left dark, right fully open.', False),
    ('Density', 'Attack', 'How slowly each note fades in: 1 ms to 8 s.', True),
    ('Texture', 'Timbre', 'The sound\'s main colour (page 2). DX7: which of the 32 voices (page 3).', False),
    ('Texture', 'Release', 'How long a note rings on: 30 ms to 12 s. Left of 11:30: short, punchy stabs.', True),
    ('Blend', 'Character', 'A second colour for the sound (page 2). DX7: brightness.', False),
    ('Blend', 'Sound', 'Which of the 13 sounds this lane plays.', True),
]
gen_rows = [
    ('Position', 'Scale', 'One of 12 scales (page 5). The last four steps: moving chords (page 15).', False),
    ('Position', 'Tempo', 'No clock: 30–180 BPM. With a clock at TRIG: ÷4 to ×4 of it.', True),
    ('Size', 'Lock', 'Left: always new notes. Noon: the loop repeats. Right: shuffled.', False),
    ('Size', 'Dynamics', 'How much loudness varies from note to note. Left: all equal.', True),
    ('Density', 'Steps', 'Thins the scale to its strongest notes. Fully right: the root alone.', False),
    ('Density', 'Gate', 'How long notes are held: short = plucked, long = smooth (legato).', True),
    ('Texture', 'Loop length', 'How many steps each lane remembers and repeats: 1 to 16.', False),
    ('Texture', 'Scatter', 'A random stereo place for each note. Left: lanes keep their place.', True),
    ('Blend', 'Jitter', 'Notes land a little late at random, for a looser feel. Left: on time.', False),
    ('Blend', 'Filter env.', 'Each note opens its lane\'s filter, closing as it fades. Left: off.', True),
]
p7c = frame('Rain %s · every control' % VER, 11,
            heading('Every control, in one line', 'What each knob does. Gate decides when a note lets go; Release (on a lane) how it fades after that.')
            + always
            + ctl_table(O, 'Orange screens: the lanes (each lane its own)', leds([O, None, None, None], 11), lanes_rows)
            + ctl_table(R, 'Red screen: the generator (all lanes)', leds([(R, 'dim'), R, (R, 'dim'), (R, 'dim')], 11), gen_rows),
            gap=12)
pages['Controls1.dc.html'] = ('11 · Every control: lanes, generator', page('Rain manual: every control, lanes and generator', p7c))

def page_leds(n):
    spec = [None] * 4
    spec[n] = G
    return leds(spec, 11)
delay_rows = [
    ('Position', 'Time', 'The space between echoes: ¼ to 6 clock ticks, always in time.', False),
    ('Size', 'Feedback', 'How many times the echoes repeat: none, up to endless.', False),
    ('Density', 'Tone', 'Darker or brighter echoes. Noon: unchanged.', False),
    ('Texture', 'Wow &amp; flutter', 'A tape-style wobble on the echoes. Left: clean.', False),
    ('Blend', 'Echo level', 'How loud the echoes come back.', False),
]
chorus_rows = [
    ('Position', 'Rate', 'How fast the chorus sweeps.', False),
    ('Size', 'Depth', 'How strong the sweep is.', False),
    ('Density', 'Tone', 'Darker or brighter chorus. Noon: unchanged.', False),
    ('Texture', 'Mode', 'Four kinds of chorus: I, II, I + II, Ensemble (page 7).', False),
    ('Blend', 'Chorus level', 'How much chorus is added.', False),
]
reverb_rows = [
    ('Position', 'Pre-delay', 'A short gap before the reverb starts (0–120 ms), so notes stay clear.', False),
    ('Size', 'Decay', 'How long the reverb lasts: 0.8 s to 20 s.', False),
    ('Density', 'Tone', 'Left dark, noon natural, right thin and airy.', False),
    ('Texture', 'Modulation', 'A slow movement in the tail. Left: still.', False),
    ('Blend', 'Reverb level', 'How loud the reverb comes back.', False),
]
master_rows = [
    ('4 knobs', 'Lane volumes', 'POSITION to TEXTURE = lanes 1–4. Noon: as it is; left: silent; right: +6 dB.', False),
    ('Blend', 'Global dry / wet', 'How much of all the effects you hear. Left: the dry lanes only.', False),
    ('Position', 'Volume', 'The output level. Noon: normal; right: up to +6 dB.', True),
    ('Size', 'Width', 'Stereo width. Left: mono; noon: as is; right: wider.', True),
    ('Density', 'DJ filter', 'Left: low-pass; right: high-pass; noon: off.', True),
    ('Texture', 'Tape', 'Left half: warmth. From noon, loud peaks saturate more and more.', True),
    ('Blend', 'Outputs', 'Left half: stereo. Right half: dry on OUT L, effects on OUT R (page 10).', True),
]
sends_note = ('<div class="box" style="font-size: 13px; line-height: 19px"><b>LOAD on pages 1–3 = sends.</b> Hold LOAD and turn POSITION, SIZE, DENSITY or TEXTURE: '
              'how much of lane 1, 2, 3 or 4 goes into that effect. LOAD + BLEND: the same for the audio input. <b>On the master page</b> LOAD gives the master controls: grey rows below. '
              '<b>FREEZE held 1 s, let go</b>: reverse delay. <b>FREEZE jack</b>: holds the delay and reverb.</div>')
p8c = frame('Rain %s · every control' % VER, 12,
            heading('Every control: effects', 'Tap MODE until the lights turn green; tap again for the next of the four pages.')
            + sends_note
            + ctl_table(G, 'Page 1 · Delay', page_leds(0), delay_rows, pad=4)
            + ctl_table(G, 'Page 2 · Chorus', page_leds(1), chorus_rows, pad=4)
            + ctl_table(G, 'Page 3 · Reverb', page_leds(2), reverb_rows, pad=4)
            + ctl_table(G, 'Page 4 · Master', leds([G, G, G, G], 11), master_rows, pad=4),
            gap=12)
pages['Controls2.dc.html'] = ('12 · Every control: effects', page('Rain manual: every control, effects', p8c))

# ---------------------------------------------------------------- 7 reference
btn = table('118px minmax(0, 1fr) minmax(0, 1fr)', ['Button', 'Tap', 'Hold'], [
    ['LOAD<div style="font-weight: 400; color: #5d5a55; font-size: 12px">pencil button</div>', 'Lanes; tap again for the next lane', '+ turn a knob: its second job (effect pages: sends; master page: master controls)'],
    ['MODE<div style="font-weight: 400; color: #5d5a55; font-size: 12px">left button</div>', 'Lanes → generator → effects 1, 2, 3, 4 → generator', '1.5 s: the master page, from any screen'],
    ['FREEZE', 'Hold the loops on / off', '+ turn POSITION: presets (page 6) · 1 s, let go: reverse delay'],
    ['MODE + LOAD', 'Play / stop (fades out over 2 s)', 'Stopped by hand, a clock does not start it'],
    ['MODE + FREEZE', 'Nothing extra', '1.5 s: PITCH in octaves on / off'],
    ['FREEZE + LOAD', 'Save into the preset on the lights', '3 s: back to the factory preset'],
    ['At power-on', 'Hold LOAD: V/OCT calibration (page 14)', 'Hold MODE: level meter'],
])
jacks = table('86px minmax(0, 1fr) 86px minmax(0, 1fr)', ['Jack', 'Does', 'Jack', 'Does'], [
    ['TRIG', 'Clock in: each pulse is a tick', 'V/OCT', 'Moves the key (adds to PITCH)'],
    ['FREEZE', 'Holds delay and reverb while high', 'SIZE', 'Lock (adds to LOCK)'],
    ['TEXTURE', 'Density of every lane', 'BLEND', 'Range of every lane'],
    ['POS, DENS', 'Add to their knob, whatever its job', 'IN L / R', 'Audio through the effects'],
])
def lcard(spec, text, border='#d8d4cb'):
    return ('<div style="background: #ffffff; border: 1px solid %s; border-radius: 12px; padding: 9px 12px; display: flex; flex-direction: column; gap: 6px; font-size: 13px; line-height: 18px">'
            '<div style="display: flex; gap: 5px">%s</div><div>%s</div></div>' % (border, spec, text))
light_cards = ('<div style="display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 8px">%s</div>' % ''.join([
    lcard(leds([GREEN, O, None, GREEN]), '<b>Lane screen.</b> Orange = your lane; green flashes = notes playing.'),
    lcard(leds([(R, 'dim'), R, (R, 'dim'), R]), '<b>Generator.</b> Dim red, flashing red with each lane\'s notes.'),
    lcard(leds([None, G, None, None]), '<b>Effects 1–3.</b> One steady green light = the page (here 2, chorus).'),
    lcard(leds([G, O, G, (R, 'dim')]), '<b>Master page.</b> Lane volumes: green up to noon, orange above, dim red = silent. LOAD: 1–2 orange = split.'),
    lcard(leds([G, G, (R, 'dim'), (R, 'dim')]), '<b>Sends,</b> with LOAD held on effect pages 1–3: green = sent, dim red = out.'),
    lcard(leds([None, None, O, None]), '<b>A step</b> while a stepped knob turns, or <b>a preset</b> while FREEZE is held: light 3 orange = 7.'),
    lcard(leds([O, O, O, O]), '<b>Saved.</b> Four orange blinks after FREEZE + LOAD.'),
    lcard(leds([G, G, G, G]), '<b>On</b> (play, octaves, reverse): two green blinks. <b>Off:</b> two red. <b>Breathing:</b> stopped.'),
    lcard('<div style="width: 12px; height: 12px; border-radius: 50%; border: 2px solid #1c1b19; box-sizing: border-box"></div><span class="n" style="margin-left: 4px">Freeze light</span>',
          '<b>On</b> = the loops are held, or the FREEZE jack is high.'),
]))
boot = ('<div style="display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 10px">%s</div>' % ''.join([
    lcard(leds([R, R, R, R]) + '<span style="color: #8a867d; margin: 0 2px">›</span>' + leds([G, G, G, G]), '<b>Red fill, green flashes.</b> Rain is running (Overcast\'s fill is green).', G),
    lcard(leds([O, O, O, O]), '<b>Orange flashes.</b> No V/OCT calibration found: running on defaults.', O),
    lcard(leds([R, R, R, R]), '<b>Red blinking, 3 s.</b> The firmware failed its check: flash the WAV again.', R),
]))
p7 = frame('Rain %s · reference' % VER, 13,
           heading('Buttons, jacks and lights') + btn
           + '<div class="s">Turning a knob while holding LOAD or MODE cancels that button\'s tap (not MODE\'s 1.5 s hold). While LOAD is down, all four lights glow, except where they show the sends.</div>'
           + '<div class="h2">Jacks</div>' + jacks
           + '<div class="h2">What the lights mean</div>' + light_cards
           + '<div class="h2">At power-on</div>' + boot, gap=4)
pages['Reference.dc.html'] = ('13 · Buttons, jacks and lights', page('Rain manual: buttons, jacks and lights', p7))

# ---------------------------------------------------------------- 8 flashing
flash = ('<div style="display: flex; flex-direction: column"><div style="border-bottom: 1px solid #1c1b19; padding-bottom: 4px" class="h2">Flashing the WAV</div>%s</div>' % ''.join([
    fstep(1, 'Cable from a phone or computer to <b>IN L</b>; no Bluetooth, no EQ, notifications off. Play the WAV file itself, not a copy from a chat app.'),
    fstep(2, '<b>Set the level:</b> hold <b>MODE</b> at power-on and play the WAV. Turn the volume for <b>green, green, orange</b>, no red. Power off.', [G, G, O, None]),
    fstep(3, 'Hold <b>FREEZE</b> at power-on. The FREEZE light blinks: waiting (no level shown until data arrives).'),
    fstep(4, 'Play <b>Rain v0.1-beta20 firmware.wav</b> (2½ min) from the start, same volume.', [G, G, O, None]),
    fstep(5, 'The module restarts by itself: a <b>red fill, then green flashes</b> = Rain is in.', [G, G, G, G]),
    fstep('!', 'Four <b>red</b> blinks = a packet was lost (level, noise or a glitch). Press FREEZE, check the level, play again from the start.', [R, R, R, R], bad=True),
]))
after = ('<div class="s" style="font-size: 13px; line-height: 19px">Rain keeps your V/OCT calibration (shared with Clouds and Overcast). It starts with its eight factory presets; its first save (FREEZE + LOAD) replaces Overcast\'s saved sounds.</div>')
def card(title, body):
    return ('<div style="background: #ffffff; border: 1px solid #d8d4cb; border-radius: 12px; padding: 12px 16px; display: flex; flex-direction: column; gap: 6px">'
            '<div class="h2" style="font-size: 18px; line-height: 24px">%s</div><div style="font-size: 13px; line-height: 19px; display: flex; flex-direction: column; gap: 4px">%s</div></div>' % (title, body))
first = card('First five minutes', ''.join('<div><b>%d.</b> %s</div>' % (i + 1, t) for i, t in enumerate([
    'Patch OUT L and OUT R. Rain waits, its light breathing. <b>MODE + LOAD</b> together plays preset 1; again stops it.',
    'Patch a clock into <b>TRIG</b>. Rain starts, stops and keeps time with it.',
    'Tap <b>MODE</b> (red screen). Turn POSITION for a scale, SIZE to noon to lock a phrase. Tap FREEZE to hold it.',
    'Tap <b>LOAD</b> for the lanes. Hold LOAD and turn BLEND to change a lane\'s sound.',
    'Hold <b>MODE</b> 1.5 s for the master page: the knobs are the lane volumes. LOAD + BLEND there splits the outputs: page 10.',
    'Hold <b>FREEZE</b> and turn POSITION for the other presets; let go to play one. <b>FREEZE + LOAD</b> saves.'])))
cal = card('V/OCT calibration', ''.join('<div><b>%d.</b> %s</div>' % (i + 1, t) for i, t in enumerate([
    'Unpatch all but V/OCT.', 'Hold <b>LOAD</b> at power-on: lights 1–2 blink orange.',
    'Send <b>1 V</b>, tap LOAD. All four blink orange.', 'Send <b>3 V</b>, tap LOAD. Green = saved; red = nothing changed.'])))
back = card('Going back', '<div>Flash Overcast\'s WAV, or the official Clouds one, the same way.</div>')
rings = card('Playing with other modules', ''.join('<div>%s</div>' % t for t in [
    '<b>Rain into Rings:</b> Rain\'s OUT into Rings\' IN. Rain\'s notes make Rings\' strings ring along; tune Rings to Rain\'s key.',
    '<b>Rings into Rain:</b> into IN L/R, through Rain\'s chorus and reverb. Hold LOAD and turn BLEND on effect pages 1–3 to set how much goes into each effect.',
    '<b>Same clock</b> into TRIG and your sequencer, and the <b>same transpose CV</b> into V/OCT on both. Clouds has no CV outputs, so Rain can\'t send its notes as CV.']))
cpu = ('<div style="display: flex; gap: 14px; align-items: center; background: #ffffff; border: 1px solid #d8d4cb; border-radius: 12px; padding: 10px 16px; font-size: 13px; line-height: 19px">'
       '<div style="display: flex; gap: 4px; flex: none">%s</div><div><b>Level meter.</b> Hold MODE at power-on: the lights show the level at IN as the update measures it. '
       'LOAD: CPU meter (past 85%% the quietest lane fades). MODE: play.</div></div>' % leds([G, G, O, None], 12))
p8 = frame('Rain %s · getting started' % VER, 14,
           heading('Flashing and first steps') + flash + after + two(first, '<div style="display: flex; flex-direction: column; gap: 12px">%s%s</div>' % (cal, back)) + rings + cpu, gap=9)
pages['Flashing.dc.html'] = ('14 · Flashing and first steps', page('Rain manual: flashing and first steps', p8))

# ---------------------------------------------------------------- 15 moving chords
def chord_leds(i):
    return '<div style="display: flex; gap: 3px; padding-top: 3px">%s</div>' % leds([G if k == i else R for k in range(4)], 11)
prog = table('44px 78px 96px minmax(0, 1fr)', ['Step', 'Lights', 'Name', 'Chords, from C, two bars each'], [
    ['13', chord_leds(0), '<b>Verse</b>', 'C+D · Em+D · Am+G · Bm+D'],
    ['14', chord_leds(1), '<b>Chorus</b>', 'Am+G · C+D · G+D · Em+Bm'],
    ['15', chord_leds(2), '<b>Song</b>', '64 bars: verse, verse, chorus, verse, climax, verse, chorus, coda. The climax is a tone up (Bm+A · D+E · A+E) and comes home on Bm+D. The coda is C+D · Am+G · G+D · C+G.'],
    ['16', chord_leds(3), '<b>Machine</b>', 'One chord a bar. A loop of 7 triads runs under a loop of 11, so the pairs only repeat after 77 bars. The bass answers an 8th note after each chord.'],
])
parts = table('74px 210px minmax(0, 1fr)', ['Part', 'Which lane', 'What it plays'], [
    ['Bass', 'Lane 1', 'The root of the lower triad, every time the chord changes. RANGE adds its fifth and octave.'],
    ['Arp', 'The fastest of lanes 2–4', 'The six notes of both triads, from the top down, top note loudest. Six notes against 16 steps, so it pulls against the beat. DENSITY fills in the notes under the top one; RANGE sets how many there are, all six from noon.'],
    ['Lead', 'The one in between', 'One of the top three notes of the arp, an octave down, with steps in between off the beat. RANGE left: only the top note.'],
    ['Pad', 'The slowest', 'Slow notes from the whole chord. RANGE: how far they wander.'],
])
mc_first = ''.join('<div><b>%d.</b> %s</div>' % (i + 1, t) for i, t in enumerate([
    'Hold <b>FREEZE</b>, turn POSITION to preset 7, let go. Any preset works.',
    'Tap <b>MODE</b> for the red screen and turn <b>POSITION</b> fully right (Machine), then back one step (Song).',
    'Press <b>MODE + LOAD</b> to stop, and again to start the song from its first bar.',
    'For a fuller arp, turn up POSITION (density) on its lane. To keep a melody, set LOCK to noon.']))
mc_notes = boxes('<b>The bar.</b> A bar is 8 ticks. Without a clock a tick is an 8th note. With a clock at TRIG, send 8th notes, or send 16ths and set the ratio (LOAD + POSITION) to ÷2.',
                 '<b>Still yours.</b> PITCH and V/OCT move all the chords. STEPS past noon leaves only the lower triad. LOCK, FREEZE, jitter, dynamics and gate work as on the scales. No note is held into the next chord.')
p15 = frame('Rain %s · red screen' % VER, 15,
            heading('Moving chords', 'The last four steps of the SCALE knob are not scales. They move through chords, two triads at a time, and give each lane a part. The notes come from the Lydian scale.')
            + prog + '<div class="h2">The parts</div>' + parts
            + '<div class="s">The parts follow the lanes\' rates (LOAD + POSITION on a lane), so changing a rate can swap them. With equal rates, the lower lane counts as the faster one.</div>'
            + '<div class="h2">Try it</div><div class="box" style="font-size: 13px; line-height: 19px; display: flex; flex-direction: column; gap: 4px">%s</div>' % mc_first
            + mc_notes, gap=14)
pages['Chords.dc.html'] = ('15 · Moving chords', page('Rain manual: moving chords', p15))

# ---------------------------------------------------------------- canvas.json
order = ['Cover.dc.html', 'Main.dc.html', 'Lanes.dc.html', 'Voices.dc.html', 'Generator.dc.html', 'Scales.dc.html',
         'Presets.dc.html', 'Effects1.dc.html', 'Effects2.dc.html', 'Master.dc.html', 'Outputs.dc.html', 'Controls1.dc.html', 'Controls2.dc.html',
         'Reference.dc.html', 'Flashing.dc.html', 'Chords.dc.html']
# The cover to the left, then four pages to a row.
pos = {n: (-874, 0) if i == 0 else (874 * ((i - 1) % 4), 1243 * ((i - 1) // 4)) for i, n in enumerate(order)}
index_path = os.path.join(OUT, 'canvas.json')
if os.path.exists(index_path):
    canvas = json.load(open(index_path))
else:
    canvas = {'v': 3, 'createdOnFiles': {'v': 1, 'at': datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')},
              'title': 'Rain for Clouds user manual', 'launch': {'view': 'canvas'}, 'pages': [], 'boards': {},
              'notes': {}, 'designSystems': []}
for name in order:
    x, y = pos[name]
    entry = canvas['boards'].get(name, {})
    entry.update({'x': x, 'y': y, 'w': 794, 'h': 1123, 'title': pages[name][0], 'paper': 'a4'})
    canvas['boards'][name] = entry
canvas['order'] = order
json.dump(canvas, open(index_path, 'w'), ensure_ascii=False)
for name in order:
    open(os.path.join(OUT, name), 'w').write(pages[name][1])
print('wrote', len(order), 'artboards')
