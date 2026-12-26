"""The brand's own parts of the site: the wave, the scrolling strip, the strip that opens every plug-in, and the foot.
Their looks are in brand/home.css and the wave's movement in brand/wave.js. build.py lays them out."""
import html
import math
import pathlib
import re

HERE = pathlib.Path(__file__).resolve().parent / "brand"
W, H = 1200, 96
NUMBERS = "No One Two Three Four Five Six Seven Eight Nine Ten Eleven Twelve".split()


def count_word(n: int) -> str:
    return NUMBERS[n] if n < len(NUMBERS) else str(n)


def _y(x: float) -> float:
    u = x / W
    return H / 2 - 40 * math.sin(u * math.pi * 18) * (0.22 + 0.78 * math.sin(u * math.pi * 1.9 + 0.5) ** 2)


def wave(name: str) -> str:
    """A smooth line that turns into samples. name keeps its mask apart from another wave's on the same page."""
    line = " ".join(f"{x},{_y(x):.1f}" for x in range(0, W + 1, 4))
    dots = ""
    for x in range(372, W - 4, 12):
        g = min(1.0, (x - 372) / 220)
        dots += (f'<line x1="{x}" y1="{H // 2}" x2="{x}" y2="{_y(x):.1f}" opacity="{0.25 + 0.75 * g:.2f}"/>'
                 f'<circle cx="{x}" cy="{_y(x):.1f}" r="{1.4 + 2.2 * g:.2f}"/>')
    return (f'<svg class="wave u2" viewBox="0 0 {W} {H}" aria-hidden="true"><defs><linearGradient id="{name}-f" x1="0" x2="1">'
            '<stop offset=".3" stop-color="#fff"/><stop offset=".62" stop-color="#fff" stop-opacity="0"/></linearGradient>'
            f'<mask id="{name}-m"><rect width="{W}" height="{H}" fill="url(#{name}-f)"/></mask></defs>'
            f'<line class="zero" x1="0" y1="{H // 2}" x2="{W}" y2="{H // 2}"/><polyline mask="url(#{name}-m)" points="{line}"/><g class="st">{dots}</g></svg>')


def ticker(plugins: int) -> str:
    """The strip along the top. The same words over and over, so it can scroll by half its length and start again."""
    words = f"Free forever ★ {count_word(plugins)} plug-ins ★ One installer ★ VST3 · AU · AAX ★ Mac + Windows ★ "
    return f'<div class="sx-tick" aria-hidden="true"><span>{words * 8}</span></div>'


def plate(plugins: int) -> str:
    kinds = "".join(f"<span>{k}</span>" for k in ("VST3", "AU", "AAX", "macOS", "Windows", "Free"))
    return f'<div class="ad-corner"><div class="ad-plate">{kinds}</div><small>{count_word(plugins)} plug-ins · one installer</small></div>'


def strip(number: int, name: str, formats: str, version: str) -> str:
    """Opens a plug-in's section: its number, name, formats and version. version is its HTML, or ""."""
    kinds = "".join(f'<span class="f">{k}</span>' for k in ("App", "VST3", "AU", "AAX") if re.search(rf"\b{k}\b", formats, re.I))
    return f'<div class="tg"><div class="in"><span class="num">{number:02d}</span><b class="nm">{html.escape(name)}</b>{kinds}{version}</div></div>'


def sticker(href: str) -> str:
    """The round sticker in the space right of the downloads counter: the way to give something back."""
    return (f'<div class="stk-at"><a class="stk" href="{html.escape(href)}" target="_blank" rel="noopener" aria-label="Toss a coin in the jar, on PayPal">'
            '<svg viewBox="0 0 200 200" aria-hidden="true"><defs><path id="stk-ring" d="M100 100m-80 0a80 80 0 1 1 160 0a80 80 0 1 1 -160 0"/></defs>'
            '<circle cx="100" cy="100" r="98"/><circle class="in" cx="100" cy="100" r="66"/>'
            '<text class="ring"><textPath href="#stk-ring" textLength="496">Getting some use out of these? ★ Chip in on PayPal ★ </textPath></text>'
            '<g class="mid"><text x="100" y="83">Toss</text><text x="100" y="110">a coin in</text><text x="100" y="137">the jar</text></g></svg></a></div>')


def foot(words: str, links: str) -> str:
    return (f'<div class="sx-foot"><div class="wrap"><footer><h3>Made by<br>Samuel Justice</h3>'
            f'<div>{words}<p class="small">{links}</p></div></footer></div></div>')


def head() -> str:
    return f'<style>\n{(HERE / "home.css").read_text(encoding="utf-8")}</style>'


def script() -> str:
    return f'<script>\n{(HERE / "wave.js").read_text(encoding="utf-8")}</script>'
