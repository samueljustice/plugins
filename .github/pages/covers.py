"""The covers of the plug-ins' manuals: each one a page of its own design, drawn here, that opens that plug-in's manual.
manuals.py puts cover(id, ...) above the contents in place of the plain title. A plug-in without one keeps the plain title."""
import html
import math
import random


def _swooshbuckler(title: str, get: str) -> str:
    """A sea chart: the course of a whoosh, plotted across it."""
    cx, cy = 1105, 205
    rays = "".join(f'<line x1="{cx}" y1="{cy}" x2="{cx + 1600 * math.cos(a):.0f}" y2="{cy + 1600 * math.sin(a):.0f}"/>'
                   for a in (i * math.pi / 16 for i in range(32)))
    rose = ""
    for i in range(16):
        a = i * math.pi / 8 - math.pi / 2
        r = 118 if i % 4 == 0 else 84 if i % 2 == 0 else 52
        for side, cls in ((-1, "lt"), (1, "dk")):
            b = a + side * math.pi / 16
            q = 24 if i % 2 == 0 else 34
            rose += (f'<path class="{cls}" d="M{cx} {cy}L{cx + r * math.cos(a):.1f} {cy + r * math.sin(a):.1f}'
                     f'L{cx + q * math.cos(b):.1f} {cy + q * math.sin(b):.1f}Z"/>')
    rnd = random.Random(7)
    depths = "".join(f'<text x="{rnd.randint(30, 1250)}" y="{rnd.randint(330, 650)}">{rnd.randint(3, 48)}</text>' for _ in range(46))
    swell = "".join('<path d="M-20 %d %s"/>' % (y, " ".join(f"q 20 -{h} 40 0 t 40 0" for _ in range(17))) for y, h in ((590, 7), (612, 10), (636, 13), (662, 16)))
    course = "M90 560 C 210 330, 330 330, 440 470 S 700 640, 820 480 S 1010 400, 1130 505"
    return f'''<header class="cv cv-chart"><svg viewBox="0 0 1280 680" preserveAspectRatio="xMidYMid slice" aria-hidden="true">
<g class="rays">{rays}</g><g class="depths">{depths}</g><g class="swell">{swell}</g>
<circle class="ring" cx="{cx}" cy="{cy}" r="132"/><circle class="ring" cx="{cx}" cy="{cy}" r="140"/><g class="rose">{rose}</g><text class="n" x="{cx}" y="{cy - 150}">N</text>
<path class="course" d="{course}"/><g class="ports"><circle cx="90" cy="560" r="8"/><circle cx="440" cy="470" r="8"/><circle cx="820" cy="480" r="8"/></g>
<path class="cross" d="M1110 485L1150 525M1150 485L1110 525"/></svg>
<div class="cv-in"><p class="over">The captain's manual</p><h1>{html.escape(title)}</h1><p class="sub">A whoosh-making rig</p><p class="version">{get}</p></div></header>'''


def _subbertone(title: str, get: str) -> str:
    """A workshop manual: a rev counter that reads harmonics."""
    cx, cy, R = 330, 330, 290
    def at(k, r):
        a = math.radians(140 + 260 * k / 16)
        return cx + r * math.cos(a), cy + r * math.sin(a)
    ticks = ""
    for i in range(0, 81):
        k = i / 5
        big = i % 5 == 0
        (x1, y1), (x2, y2) = at(k, R - 14), at(k, R - (52 if big else 32))
        ticks += f'<line class="{"big" if big else ""}{" red" if k >= 13 else ""}" x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}"/>'
    nums = ""
    for k in range(0, 17, 2):
        x, y = at(k, R - 84)
        nums += f'<text x="{x:.1f}" y="{y + 12:.1f}">{k}</text>'
    (a1, b1), (a2, b2) = at(13, R - 6), at(16, R - 6)
    bars = "".join(f'<rect x="{236 + i * 24}" y="{500 - h}" width="16" height="{h}"/>' for i, h in enumerate((70, 52, 60, 34, 42, 22, 28, 14)))
    return f'''<header class="cv cv-garage"><div class="cv-in"><div class="words"><p class="over"><span>Workshop manual</span><span>Subharmonic generator</span></p>
<h1><span>Subber</span><span>tone</span></h1><p class="sub">Cars, engines, voices, basses and drones</p><p class="version">{get}</p></div>
<svg viewBox="30 30 600 600" aria-hidden="true"><circle class="rim" cx="{cx}" cy="{cy}" r="{R}"/><circle class="face" cx="{cx}" cy="{cy}" r="{R - 10}"/>
<path class="redline" d="M{a1:.1f} {b1:.1f}A{R - 6} {R - 6} 0 0 1 {a2:.1f} {b2:.1f}"/><g class="ticks">{ticks}</g><g class="nums">{nums}</g><g class="bars">{bars}</g>
<text class="lab" x="{cx}" y="{cy - 74}">HARMONICS</text><g class="needle"><path d="M{cx - 9} {cy + 40}L{cx} {cy - 214}L{cx + 9} {cy + 40}Z"/></g><circle class="hub" cx="{cx}" cy="{cy}" r="30"/></svg></div></header>'''


def _roarschach(title: str, get: str) -> str:
    """An inkblot test card. Half a blot is drawn and folded over, as a real one is."""
    rnd = random.Random(23)
    blobs = ""
    for x0, y0, r0, n, spread in ((0, 250, 60, 16, 60), (92, 150, 44, 14, 52), (150, 90, 26, 10, 44), (120, 300, 46, 16, 60), (205, 250, 22, 10, 46), (64, 410, 30, 12, 40), (30, 90, 22, 8, 30)):
        for _ in range(n):
            a, d = rnd.uniform(0, 6.28), rnd.uniform(0, spread)
            blobs += f'<circle cx="{x0 + d * math.cos(a):.0f}" cy="{y0 + d * math.sin(a):.0f}" r="{r0 * rnd.uniform(.25, .8):.0f}"/>'
    specks = "".join(f'<circle cx="{rnd.uniform(40, 300):.0f}" cy="{rnd.uniform(30, 480):.0f}" r="{rnd.uniform(1, 5):.1f}"/>' for _ in range(34))
    half = f'<g filter="url(#ink)">{blobs}{specks}</g>'
    return f'''<header class="cv cv-blot"><div class="card"><p class="over"><span>Plate I</span><span>Modular voice processor</span></p>
<svg viewBox="-360 -10 720 510" aria-hidden="true"><defs><filter id="ink" x="-60" y="-40" width="460" height="600" filterUnits="userSpaceOnUse">
<feTurbulence type="fractalNoise" baseFrequency=".022" numOctaves="4" seed="8" result="n"/><feGaussianBlur in="SourceGraphic" stdDeviation="5" result="b"/><feDisplacementMap in="b" in2="n" scale="54" xChannelSelector="R" yChannelSelector="G" result="d"/>
<feColorMatrix in="d" type="matrix" values="1 0 0 0 0  0 1 0 0 0  0 0 1 0 0  0 0 0 16 -6"/></filter><clipPath id="fold"><rect x="-1" y="-60" width="420" height="640"/></clipPath>
<g id="half" clip-path="url(#fold)">{half}</g></defs><g class="blot"><use href="#half"/><use href="#half" transform="scale(-1 1)"/></g></svg>
<h1>{html.escape(title)}</h1><p class="version">{get}</p></div></header>'''


_CSS = {
    "swooshbuckler": """
  .cv-chart { position: relative; overflow: hidden; background: radial-gradient(120% 90% at 30% 20%, #fbeccb, #ecd29c 62%, #cfa965); color: #1c1407; border-bottom: 10px solid #0a1b24; box-shadow: 0 0 0 2px #f2b63d; }
  .cv-chart svg { position: absolute; inset: 0; width: 100%; height: 100%; }
  .cv-chart svg * { vector-effect: non-scaling-stroke; }
  .rays line { stroke: #7a5320; stroke-width: 1; opacity: .26; }
  .depths text { font: italic 15px Georgia, serif; fill: #7a5320; opacity: .5; }
  .swell path { fill: none; stroke: #14505c; stroke-width: 2; opacity: .55; }
  .ring { fill: none; stroke: #1c1407; stroke-width: 1.5; }
  .rose .dk { fill: #1c1407; } .rose .lt { fill: #fbeccb; stroke: #1c1407; stroke-width: 1; }
  .n { font: 400 34px 'Pirata One', serif; text-anchor: middle; fill: #1c1407; }
  .course { fill: none; stroke: #c22b3f; stroke-width: 5; stroke-dasharray: 16 13; stroke-linecap: round; animation: sail 3s linear infinite; }
  @keyframes sail { to { stroke-dashoffset: -58; } }
  .ports circle { fill: #fbeccb; stroke: #c22b3f; stroke-width: 4; } .cross { stroke: #c22b3f; stroke-width: 11; stroke-linecap: round; }
  .cv-chart .cv-in { position: relative; max-width: 1240px; margin: 0 auto; padding: 72px 20px 270px; }
  .cv-chart .over { margin: 0 0 10px; font: italic 400 21px Georgia, serif; }
  .cv-chart h1 { margin: 0; font: 400 clamp(64px, 11.5vw, 156px)/.86 'Pirata One', serif; color: #1c1407; }
  .cv-chart .sub { margin: 18px 0 22px; font: italic 400 24px Georgia, serif; }
  .cv-chart .version { color: #4a3414; } .cv-chart .version a:not(.button) { color: #a01f31; }
  .cv-chart .button { background: #1c1407; border-color: #1c1407; color: #fbeccb; }
  @media (max-width: 900px) { .cv-chart .cv-in { padding: 40px 20px 250px; } .cv-chart .rose, .cv-chart .ring, .cv-chart .n { display: none; } .cv-chart h1 { font-size: min(16vw, 120px); } .cv-chart .depths { opacity: .5; } }
""",
    "subbertone": """
  .cv-garage { background: #f2aa3d; color: #0b0d11; border-bottom: 14px solid #0b0d11; overflow: hidden;
    box-shadow: inset 0 -18px 0 #f2aa3d, inset 0 -34px 0 #0b0d11; }
  .cv-garage .cv-in { max-width: 1240px; margin: 0 auto; padding: 44px 20px 78px; display: grid; grid-template-columns: minmax(0, 1fr) minmax(0, 520px); gap: 40px; align-items: center; }
  .cv-garage .over { margin: 0 0 34px; display: flex; flex-wrap: wrap; gap: 8px; font: 700 12px/1 var(--display); letter-spacing: .14em; text-transform: uppercase; }
  .cv-garage .over span { padding: 9px 12px; border: 2px solid #0b0d11; } .cv-garage .over span:first-child { background: #0b0d11; color: #f2aa3d; }
  .cv-garage h1 { margin: 0; font: 700 clamp(56px, 9.6vw, 128px)/.84 var(--display); letter-spacing: -.07em; text-transform: uppercase; color: #0b0d11; }
  .cv-garage h1 span { display: block; }
  .cv-garage .sub { margin: 26px 0; font: 500 19px/1.4 var(--body); max-width: 24em; }
  .cv-garage .version { color: #3f2a06; } .cv-garage .version a:not(.button) { color: #0b0d11; }
  .cv-garage .button { background: #0b0d11; border-color: #0b0d11; color: #f2aa3d; border-radius: 0; }
  .cv-garage svg { width: 100%; height: auto; }
  .rim { fill: #0b0d11; } .face { fill: #12161f; stroke: #f2aa3d; stroke-width: 2; }
  .ticks line { stroke: #dfe6f0; stroke-width: 2.5; } .ticks .big { stroke-width: 6; } .ticks .red { stroke: #f0688f; } .redline { fill: none; stroke: #f0688f; stroke-width: 9; }
  .nums text { font: 700 34px var(--display); text-anchor: middle; fill: #dfe6f0; letter-spacing: -.06em; } .lab { font: 500 15px var(--display); letter-spacing: .22em; text-anchor: middle; fill: #7e899b; }
  .bars rect { fill: #5fd6e8; } .bars rect:nth-child(even) { fill: #40c2b0; } .hub { fill: #0b0d11; stroke: #f2aa3d; stroke-width: 4; }
  .needle { transform-origin: 330px 330px; transform: rotate(38deg); animation: rev 9s ease-in-out infinite; } .needle path { fill: #f2aa3d; }
  @keyframes rev { 0%, 100% { transform: rotate(-96deg); } 18% { transform: rotate(-84deg); } 52% { transform: rotate(74deg); } 60% { transform: rotate(66deg); } 66% { transform: rotate(72deg); } }
  .shell { padding-top: 44px; }
  .doc { counter-reset: ch; } .doc h2 { counter-increment: ch; font: 700 clamp(26px, 3.4vw, 38px)/1 var(--display); letter-spacing: -.05em; padding: 0 0 12px; background: none; border: 0; border-bottom: 4px solid #f2aa3d; border-radius: 0; }
  .doc h2::before { content: counter(ch, decimal-leading-zero); width: auto; height: auto; border-radius: 0; background: #f2aa3d; color: #0b0d11; padding: 5px 9px 4px; margin-right: 14px; top: 0; vertical-align: baseline; }
  .toc a.on { color: #f2aa3d; border-color: #f2aa3d; }
  @media (max-width: 900px) { .cv-garage .cv-in { grid-template-columns: 1fr; padding: 28px 20px 70px; } .cv-garage svg { max-width: 420px; justify-self: center; } }
""",
    "roarschach": """
  .cv-blot { padding: 48px 20px 8px; }
  .cv-blot .card { position: relative; max-width: 900px; margin: 0 auto; padding: 26px 34px 38px; background: #fbf8f3; color: #1b1514; text-align: center; box-shadow: 0 2px 0 #fff inset, 0 1px 3px rgba(60, 30, 20, .3), 0 34px 70px -24px rgba(90, 40, 28, .5); }
  .cv-blot .card::before { content: ""; position: absolute; left: 50%; top: 0; bottom: 0; width: 1px; background: linear-gradient(rgba(60, 30, 20, .16), rgba(60, 30, 20, .05)); }
  .cv-blot .over { display: flex; justify-content: space-between; margin: 0; font: 400 16px var(--display); letter-spacing: .12em; text-transform: uppercase; color: #6c5c57; }
  .cv-blot svg { position: relative; display: block; width: 100%; max-width: 700px; margin: 6px auto -4px; }
  .blot { fill: #17100f; animation: breathe 9s ease-in-out infinite; transform-origin: 0 250px; }
  @keyframes breathe { 50% { transform: scale(1.035, .98); } }
  .cv-blot h1 { position: relative; margin: 0 0 24px; font: 400 clamp(38px, 8.6vw, 92px)/1 var(--display); letter-spacing: .1em; margin-right: -.1em; text-transform: uppercase; background: #fbf8f3; }
  .cv-blot .version { position: relative; justify-content: center; }
  .shell { padding-top: 52px; }
  @media (max-width: 600px) { .cv-blot { padding: 18px 12px 0; } .cv-blot .card { padding: 18px 14px 26px; } .cv-blot .over { font-size: 11px; letter-spacing: .08em; white-space: nowrap; } .cv-blot h1 { letter-spacing: .04em; margin-right: 0; } }
""",
}
_ALL = """
  .cv .version { margin: 0; font-size: 13px; display: flex; flex-wrap: wrap; align-items: center; gap: 12px 20px; }
  .cv + .shell { padding-top: 52px; }
  @media (prefers-reduced-motion: reduce) { .cv * { animation: none !important; } }
"""
_DRAW = {"swooshbuckler": _swooshbuckler, "subbertone": _subbertone, "roarschach": _roarschach}


def has(pid: str) -> bool:
    return pid in _DRAW


def css(pid: str) -> str:
    return _ALL + _CSS[pid] if has(pid) else ""


def cover(pid: str, title: str, get: str) -> str:
    return _DRAW[pid](title, get)
