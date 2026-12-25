"""The shop's part of the website: prices and Buy buttons for paid plug-ins, and the footer links to the
licence pages. Everything comes from .github/pages/shop.json:

    service       the licence service's address (the Licences page talks to it)
    open          false while nothing is for sale: the site then has no shop at all. true publishes the pages in
                  shop-pages/ (Licences, Terms, Refunds, Privacy, the shop) and links them from every footer
    paddle        environment ("sandbox" or "production") and the client-side token for Paddle.js
    products      one entry per paid plug-in, keyed by its id (its manual page's folder):
                  name (its homepage section heading), listed, priceId, discountId, price, introPrice,
                  introEnds (the last day of the launch price, YYYY-MM-DD), trialDays, seats

A product with "listed": false gets nothing on the homepage or its manual page (the shop's test page at
/shop/test/ still sells it). SHOP_CONFIG=<file> builds with another config (for trying a listing locally).
While the shop is not open, every page this adds to is built exactly as it was
without the shop. When it is, build.py copies shop.json to /shop/shop.json, where shop-pages/shop/shop.js and the
Licences page read it.
"""
import datetime
import html
import json
import os
import pathlib
import shutil

HERE = pathlib.Path(__file__).resolve().parent
CONFIG_FILE = pathlib.Path(os.environ.get("SHOP_CONFIG") or HERE / "shop.json")


def config() -> dict:
    try:
        return json.loads(CONFIG_FILE.read_text(encoding="utf-8"))
    except FileNotFoundError:
        return {}


CONFIG = config()
PRODUCTS = CONFIG.get("products", {})
OPEN = bool(CONFIG.get("open"))
LISTED = {pid: p for pid, p in PRODUCTS.items() if p.get("listed")} if OPEN else {}


def write(outdir: pathlib.Path) -> None:
    """The shop's pages and its config, when it is open."""
    if OPEN:
        shutil.copytree(HERE / "shop-pages", outdir, dirs_exist_ok=True)
        shutil.copyfile(CONFIG_FILE, outdir / "shop" / "shop.json")


def intro_applies(p: dict, today: datetime.date | None = None) -> bool:
    if not p.get("introPrice") or not p.get("introEnds"):
        return False
    today = today or datetime.datetime.now(datetime.timezone.utc).date()
    return today <= datetime.date.fromisoformat(p["introEnds"])


def long_date(iso: str) -> str:
    d = datetime.date.fromisoformat(iso)
    return f"{d.day} {d:%B %Y}"


def by_name(name: str) -> tuple[str, dict] | None:
    """A listed product by its homepage section heading."""
    for pid, p in LISTED.items():
        if p.get("name") == name:
            return pid, p
    return None


def buy(pid: str, p: dict) -> str:
    """The price, the Buy button, the launch price while it lasts and the trial. shop-pages/shop/shop.js makes
    the button work (it asks for the buyer's agreement, then opens Paddle's checkout)."""
    e = html.escape
    intro = (f'<p class="shop-intro" data-shop-intro data-ends="{e(p["introEnds"])}">Launch price {e(p["introPrice"])} '
             f'until {e(long_date(p["introEnds"]))}.</p>') if intro_applies(p) else ""
    trial = (f'<p class="shop-trial">{int(p["trialDays"])}-day free trial: download the installer and run it without a code.</p>'
             if p.get("trialDays") else "")
    return (f'<div class="shop-buy" data-shop-product="{e(pid)}">'
            f'<p class="shop-price"><span>{e(p.get("price", ""))}</span>'
            f'<button type="button" class="button shop-button" data-shop-buy>Buy</button></p>'
            f'{intro}{trial}<p class="shop-tax">Tax is added at checkout where it applies.</p></div>')


# The shop's look on the homepage (its own variables: --paper is the text colour) and on a manual page
# (--ink is the text colour, --bg the page). The panel is the agreement box shop.js opens under the button.
_PANEL = """
  .shop-buy { margin: 22px 0 0; }
  .shop-buy p { margin: 8px 0 0; color: var(--dim); }
  .shop-price { display: flex; align-items: center; flex-wrap: wrap; gap: 10px 16px; }
  .shop-price > span { font-weight: 700; font-size: 22px; color: var(--TEXT); }
  .shop-button { cursor: pointer; }
  .shop-panel { display: block; margin: 14px 0 0; padding: 14px 16px; border: 1px solid var(--RULE); max-width: 34em; color: var(--TEXT); }
  .shop-panel[hidden], .shop-buy [hidden] { display: none; }
  .shop-panel label { display: flex; gap: 10px; align-items: flex-start; font-size: 15px; line-height: 1.45; text-transform: none; letter-spacing: 0; }
  .shop-panel input { margin: 3px 0 0; width: 18px; height: 18px; flex: none; accent-color: var(--ACCENT); }
  .shop-panel .button { margin-top: 12px; cursor: pointer; }
  .shop-panel [role=status] { display: block; margin-top: 10px; font-size: 15px; line-height: 1.45; text-transform: none; letter-spacing: 0; }
  .shop-panel a { color: inherit; }
"""
HOME_CSS = """
  .shop-buy p { font: 400 12px/1.5 var(--mono); letter-spacing: .08em; text-transform: uppercase; }
  .shop-price > span { font-family: var(--display); }
  button.button { background: none; color: inherit; }
  .shop-buy .button { padding: 11px 20px; font-size: 16px; }
""" + _PANEL.replace("--TEXT", "--paper").replace("--RULE", "--rule").replace("--ACCENT", "--red")
MANUAL_CSS = """
  .shop-buy p { font-size: 13px; }
  button.button { font: inherit; font-weight: 600; }
""" + _PANEL.replace("--TEXT", "--ink").replace("--RULE", "--line").replace("--ACCENT", "--a1")


def head(prefix: str, css: str) -> str:
    """What a page's <head> gets when it sells something: the shop's CSS and script (prefix: the way to the site's root)."""
    return f'\n<style>{css}</style>\n<script src="{prefix}shop/shop.js" defer></script>'


def footer_links(prefix: str, sep: str = "") -> str:
    if not OPEN:
        return ""
    return "".join(f'{sep}<a href="{prefix}{path}/">{label}</a>'
                   for path, label in (("licences", "Licences"), ("terms", "Terms"), ("refunds", "Refunds"), ("privacy", "Privacy")))
