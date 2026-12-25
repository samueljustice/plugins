#!/usr/bin/env python3
"""Builds a manual page for each plug-in (sammyjplugins.com/<id>/) from its own README.

    manuals.py <out dir> <owner/repo>

Each plug-in's README stays the only place its manual lives. This has GitHub render it (the markdown API,
with GH_TOKEN when there is one), then wraps it in a page dressed like that plug-in's window: its colours,
its typefaces and the way it marks its panel headings. The plug-ins come from bundle/plugins.txt; one with no
look of its own in THEMES gets the plain one. Pictures stay in the repository and are linked from there.

MANUAL_CACHE=<dir> keeps GitHub's rendering of each README between runs (for working on the looks locally).

What every page does with the README, so that it reads in order (none of it needs anything in the README
that GitHub would show differently):
  - a "Start here" or "Quick start" chapter is set in a box; when it isn't one of the first two chapters, a
    link to it goes above the first one;
  - the first paragraph of a chapter (or of a part of one) is its lead, set a little larger;
  - a long chapter ends with a link to the next one;
  - the build chapters ("Building", "Building from source", "Build") leave the page's run and go, folded,
    into one closed "For developers" box at the end.

A numbered picture: <folder>/docs/manual-map.json turns one of the README's pictures into the window with a
mark on each part. Pointing at, focusing or tapping a mark shows a card with that part's name and the first
sentence of its chapter, and lights its line in the list under the picture; the mark and the line go to the
chapter. Without the script it is the picture with its marks and the list. The file:
    {"picture": "docs/window.png",          the README's picture, as the README writes its path (first one)
     "spots": [{"mark": "1", "label": "Header bar", "anchor": "header-bar", "x": 0.12, "y": 0.04,
                "lead": "..."}, ...]}       x, y: fractions of the picture's width and height; lead: optional,
                                            in place of the chapter's first sentence
A list straight after the picture in the README whose links all go to the spots' anchors (the same parts, for
GitHub's readers) is left out of the page: the page's own list replaces it.

One manual on its own, for a plug-in whose source isn't in this repository (a private one's tester manual):

    manuals.py --single <manual .md> <out dir> --id <id> --name <name> [--home <url> --home-label <text>]
               [--get <url> --get-label <text>] [--note <text>] [--noindex] [--inline-pictures]
               [--maker <name> --brand-home <url> --brand-label <text>]

It writes <out dir>/index.html. Pictures keep their relative paths (copy them next to the page); links to
other files of that repository are left as plain text, since the page can't reach them. With
--inline-pictures each picture is read from beside the .md instead and put into the page itself, so the page
is one file (for a page that is encrypted, where a picture beside it would be readable by anyone).
"""
import base64
import hashlib
import mimetypes
import html
import json
import os
import pathlib
import re
import shutil
import sys
import urllib.request

import covers
import releases
import shop

SINGLE = None
if len(sys.argv) > 1 and sys.argv[1] == "--single":
    import argparse
    ap = argparse.ArgumentParser(prog="manuals.py --single")
    ap.add_argument("markdown"); ap.add_argument("out")
    ap.add_argument("--id", required=True); ap.add_argument("--name", required=True)
    ap.add_argument("--home", default="https://sammyjplugins.com/")
    ap.add_argument("--home-label", default="Sammy J's Plugins")
    ap.add_argument("--get", default=""); ap.add_argument("--get-label", default="Download")
    ap.add_argument("--note", default=""); ap.add_argument("--noindex", action="store_true")
    ap.add_argument("--maker", default="Samuel Justice")
    ap.add_argument("--brand-home", default="https://sammyjplugins.com/")
    ap.add_argument("--brand-label", default="Sammy J's Plugins")
    ap.add_argument("--inline-pictures", action="store_true")
    SINGLE = ap.parse_args(sys.argv[2:])
    out, repo = SINGLE.out, "samueljustice/plugins"
else:
    out, repo = sys.argv[1:3]
root = pathlib.Path(__file__).resolve().parents[2]
RAW = f"https://raw.githubusercontent.com/{repo}/main/"
BLOB = f"https://github.com/{repo}/blob/main/"
TREE = f"https://github.com/{repo}/tree/main/"

plugins = []  # (id, display name, folder)
for line in (root / "bundle/plugins.txt").read_text(encoding="utf-8").splitlines():
    if line.strip() and not line.startswith("#"):
        fields = line.split("|")
        plugins.append((fields[0].strip(), fields[2].strip(), fields[0].strip()))
# The toys (toys/<id>), from the landing page's Toys list: each gets a page too, with its own installers.
TOYS = {pid for pid, _, _ in releases.toys()}
plugins += releases.toys()
pages = {folder: pid for pid, _, folder in plugins}   # a folder in the repository -> its manual page

# The version of each plug-in in the installer, from the landing page's "every plug-in: A 1.2.3 · B ..." line.
versions = {}
m = re.search(r"every plug-in: (.*?)\.\s*<br", (root / "README.md").read_text(encoding="utf-8"))
if m:
    for item in m.group(1).split("·"):
        v = re.match(r"\s*(.+?)\s+(\d+(?:\.\d+)+)\s*$", item)
        if v:
            versions[v.group(1)] = v.group(2)


def render(markdown: str) -> str:
    cache = os.environ.get("MANUAL_CACHE")
    key = pathlib.Path(cache) / (hashlib.sha1(markdown.encode()).hexdigest() + ".html") if cache else None
    if key and key.exists():
        return key.read_text(encoding="utf-8")
    headers = {"Accept": "application/vnd.github+json", "Content-Type": "application/json"}
    if os.environ.get("GH_TOKEN"):
        headers["Authorization"] = "Bearer " + os.environ["GH_TOKEN"]
    req = urllib.request.Request("https://api.github.com/markdown", headers=headers,
                                 data=json.dumps({"text": markdown, "mode": "markdown"}).encode())
    text = urllib.request.urlopen(req, timeout=60).read().decode("utf-8")
    if key:
        key.parent.mkdir(parents=True, exist_ok=True)
        key.write_text(text, encoding="utf-8")
    return text


def text_of(fragment: str) -> str:
    return html.unescape(re.sub(r"<[^>]+>", "", fragment)).strip()


def resolve(folder: str, url: str) -> str:
    """A path written in <folder>/README.md, as a path from the repository's root ('' if it climbs out of it)."""
    parts = folder.split("/")
    for part in url.split("/"):
        if part == "..":
            if not parts:
                return ""
            parts.pop()
        elif part not in ("", "."):
            parts.append(part)
    return "/".join(parts)


def link(folder: str, url: str) -> str:
    """Where a link in <folder>/README.md goes from its manual page."""
    url = html.unescape(url)
    if url.startswith("#"):
        return url
    if SINGLE:   # a manual on its own: web addresses as they are, its own pictures, nothing else
        if re.match(r"^(?:https?:|mailto:)", url):
            return url
        return url if re.match(r"^(?:\./)?[\w.-]+/[\w./-]+\.(?:gif|png|jpe?g|webp|svg|mp4)$", url, re.I) else ""
    if re.match(rf"https://github\.com/{re.escape(repo)}/releases/latest/?$", url):
        return "../#get"                     # "It comes in Sammy J's Plugins": the download buttons
    m = re.match(rf"https://github\.com/{re.escape(repo)}/(?:blob|tree)/main/(.*)$", url)
    if m:
        url, folder = m.group(1), ""
    elif re.match(r"^(?:[a-z][a-z0-9+.-]*:|//)", url):
        return url
    path, _, frag = url.partition("#")
    path = resolve(folder, path) if folder else path.strip("/")
    frag = "#" + frag if frag else ""
    m = re.match(r"^(.+)/docs/([^/]+\.pdf)$", path, re.I)
    if m and m.group(1) in pages and (root / path).is_file():
        return f"../{pages[m.group(1)]}/{m.group(2)}{frag}"   # a PDF in a plug-in's docs: copied beside its page
    if path in ("", "README.md"):
        return "../" + frag                   # the landing page
    m = re.match(r"^(.+?)(?:/README\.md)?$", path)
    if m and m.group(1) in pages:
        return f"../{pages[m.group(1)]}/{frag}"   # another plug-in's manual
    return (BLOB if "." in path.rsplit("/", 1)[-1] else TREE) + path + frag


def picture(folder: str, url: str) -> str:
    url = html.unescape(url)
    if re.match(r"^(?:[a-z][a-z0-9+.-]*:|//|data:)", url):
        return url
    if SINGLE and SINGLE.inline_pictures:
        base = pathlib.Path(SINGLE.markdown).resolve().parent
        file = (base / url).resolve()
        if base not in file.parents or not file.is_file():
            sys.exit(f"manuals.py: picture not found beside {SINGLE.markdown}: {url}")
        kind = mimetypes.guess_type(file.name)[0] or "application/octet-stream"
        return f"data:{kind};base64," + base64.b64encode(file.read_bytes()).decode("ascii")
    if SINGLE:
        return url
    return RAW + resolve(folder, url)


# ---- the looks ------------------------------------------------------------------------------------------
# Each: Google Fonts families, the plug-in's strapline, its colours and typefaces as CSS variables, and CSS
# of its own for what makes the window look like itself. --k is the colour of a heading's mark; headings are
# given k1..k6 in turn so a theme can colour them as the plug-in colours its panels.
INTER = "Inter:wght@400;500;600"
THEMES = {
    "swooshbuckler": {
        "fonts": ["Pirata+One", "IBM+Plex+Sans:ital,wght@0,400;0,500;0,600;1,400"],
        "strap": "A whoosh-making rig",
        "vars": "--bg:#0a1b24; --panel:#0f2a35; --ink:#fff1d6; --dim:#8fa9b0; --line:#1f4654; --a1:#f2b63d; --a2:#3fcab1; --a3:#e8455c; --a4:#ffb169; --link:#f2b63d;"
                " --display:'Pirata One', 'IBM Plex Sans', serif; --body:'IBM Plex Sans', system-ui, sans-serif; --mono:ui-monospace, Menlo, Consolas, monospace; --radius:3px; --size:18px;",
        "css": """
  body { background: radial-gradient(1200px 500px at 70% -80px, #123746 0, transparent 70%), var(--bg); }
  .bar { border-bottom: 2px dashed var(--a1); }
  .mark, .title h1 { font-family: var(--display); font-weight: 400; letter-spacing: .02em; }
  .title h1 { font-size: clamp(54px, 9vw, 104px); color: var(--ink); }
  .title .strap { color: var(--a1); }
  .doc h2 { font: 400 clamp(34px, 4.2vw, 46px)/1 var(--display); letter-spacing: .02em; padding-top: 30px; border-top: 2px dashed var(--a1); }
  .doc h2::before { content: ""; display: inline-block; width: .62em; height: .62em; margin-right: .35em; border-radius: 3px; background: var(--k); }
  /* The blackletter is for the title and chapter names only: smaller headings in it are hard to read. */
  .doc h3 { font: 600 22px/1.25 var(--body); color: var(--a1); }
  .doc p, .doc li { line-height: 1.65; }
  .doc td, .doc th { font-size: 16px; line-height: 1.5; }
  .doc h4 { font: 600 15px/1.3 var(--body); letter-spacing: .08em; text-transform: uppercase; color: var(--a2); }
  .k1 { --k: var(--a2); } .k2 { --k: var(--a1); } .k3 { --k: var(--a3); } .k4 { --k: var(--a4); } .k5 { --k: var(--a2); } .k6 { --k: var(--a3); }
  .doc th { color: var(--a1); }
  .toc a.on { color: var(--a1); border-color: var(--a1); }
  .button { background: var(--a1); color: #1a1405; border-color: var(--a1); }
""",
    },
    "soundadvice": {
        "fonts": ["Cormorant+Garamond:ital,wght@0,500;0,600;1,500"],
        "strap": "A page of advice",
        "vars": "--bg:#efe8da; --panel:#f6f1e6; --ink:#2b2622; --dim:#7b7166; --line:#cdc3b0; --a1:#9a4a35; --a2:#9a4a35; --a3:#9a4a35; --a4:#9a4a35; --link:#9a4a35;"
                " --display:'Cormorant Garamond', Georgia, serif; --body:'Cormorant Garamond', Georgia, serif; --mono:ui-monospace, Menlo, Consolas, monospace; --radius:0px; --size:21px;",
        "dark": "--bg:#19181b; --panel:#201f23; --ink:#ebe4d5; --dim:#958c80; --line:#3a3736; --a1:#dba55e; --a2:#dba55e; --a3:#dba55e; --a4:#dba55e; --link:#dba55e;",
        "css": """
  body { font-weight: 500; }
  .bar, .toc, .title .strap, .title .version, .doc h3, .doc th, .foot { letter-spacing: .22em; text-transform: uppercase; font-size: 13px; font-weight: 600; }
  .shell { outline: 1px solid var(--line); outline-offset: -14px; }
  .mark { letter-spacing: .28em; text-transform: uppercase; font-size: 13px; }
  .title { text-align: center; }
  .title .version { justify-content: center; }
  .title h1 { font: 500 clamp(52px, 8vw, 92px)/1 var(--display); }
  .title .strap { color: var(--a1); }
  .doc h2 { font: 600 15px/1.4 var(--display); letter-spacing: .3em; text-transform: uppercase; color: var(--a1); text-align: center; padding-top: 12px; }
  .doc h2::after { content: "\\25C7"; display: block; margin: 8px auto 0; width: 120px; font-size: 11px; letter-spacing: 0; line-height: 1;
    background: linear-gradient(var(--a1), var(--a1)) left center / 46px 1px no-repeat, linear-gradient(var(--a1), var(--a1)) right center / 46px 1px no-repeat; }
  .doc h3 { color: var(--ink); }
  .doc em, .doc blockquote { font-style: italic; }
  .doc strong { font-weight: 600; }
  .doc code { font-size: .72em; }
  .doc img { border: 0; box-shadow: 0 12px 40px rgba(60, 40, 20, .18); }
""",
    },
    "subbertone": {
        "fonts": ["Azeret+Mono:wght@400;500;700", INTER],
        "strap": "SammyJs / Subharmonic generator",
        "vars": "--bg:#080b11; --panel:#0f131b; --ink:#dfe6f0; --dim:#7e899b; --line:#1d2531; --a1:#5fd6e8; --a2:#f0688f; --a3:#a68cf5; --a4:#f2aa3d; --a5:#40c2b0; --link:#5fd6e8;"
                " --display:'Azeret Mono', ui-monospace, Menlo, monospace; --body:'Inter', system-ui, sans-serif; --mono:'Azeret Mono', ui-monospace, Menlo, monospace; --radius:8px; --size:17px;",
        "css": """
  .bar, .toc, .title .strap, .title .version, .foot { font-family: var(--display); letter-spacing: .14em; text-transform: uppercase; font-size: 11px; }
  .mark { font: 700 14px/1 var(--display); letter-spacing: .18em; text-transform: uppercase; }
  .title h1 { font: 700 clamp(34px, 6vw, 68px)/1 var(--display); letter-spacing: .14em; text-transform: uppercase; }
  .title::after { content: ""; display: block; height: 34px; margin-top: 26px; opacity: .9;
    background: repeating-linear-gradient(90deg, var(--a5) 0 34px, transparent 34px 40px, var(--a4) 40px 74px, transparent 74px 80px);
    -webkit-mask: linear-gradient(90deg, #000, transparent 85%); mask: linear-gradient(90deg, #000, transparent 85%); border-radius: 4px; max-width: 520px; }
  .doc h2 { font: 700 15px/1.4 var(--display); letter-spacing: .2em; text-transform: uppercase; padding: 14px 16px; background: var(--panel); border: 1px solid var(--line); border-radius: var(--radius); }
  .doc h2::before, .doc h3::before { content: ""; display: inline-block; width: 7px; height: 7px; border-radius: 50%; background: var(--k); margin-right: 12px; vertical-align: middle; position: relative; top: -1px; }
  .doc h3 { font: 500 13px/1.4 var(--display); letter-spacing: .18em; text-transform: uppercase; }
  .doc h3::before { background: var(--dim); }
  .doc h4 { font: 500 12px/1.4 var(--display); letter-spacing: .16em; text-transform: uppercase; color: var(--dim); }
  .k1 { --k: var(--a1); } .k2 { --k: var(--a2); } .k3 { --k: var(--a3); } .k4 { --k: var(--a5); } .k5 { --k: var(--a4); } .k6 { --k: var(--ink); }
  .doc th { font: 500 11px/1.4 var(--display); letter-spacing: .14em; text-transform: uppercase; color: var(--dim); }
  .button { background: #1d4b55; border-color: #2f7684; color: var(--ink); border-radius: 999px; }
""",
    },
    "pitchflattener": {
        "fonts": ["Silkscreen:wght@400;700", "Azeret+Mono:ital,wght@0,400;0,500;0,700;1,500;1,700", INTER],
        "strap": "SammyJs",
        "vars": "--bg:#070d18; --panel:#0d1727; --ink:#e1e9f5; --dim:#8090a8; --line:#22324a; --a1:#ff8a1f; --a2:#c6f03a; --a3:#29d0f2; --a4:#ff8a1f; --link:#29d0f2;"
                " --display:'Silkscreen', 'Azeret Mono', monospace; --body:'Inter', system-ui, sans-serif; --mono:'Azeret Mono', ui-monospace, Menlo, monospace; --radius:0px; --size:17px;",
        "css": """
  body { background: linear-gradient(rgba(41, 208, 242, .045) 1px, transparent 1px) 0 0 / 100% 28px, linear-gradient(90deg, rgba(41, 208, 242, .045) 1px, transparent 1px) 0 0 / 28px 100%, var(--bg); }
  .bar, .toc, .title .strap, .title .version, .foot { font: italic 500 11px/1.5 var(--mono); letter-spacing: .16em; text-transform: uppercase; }
  .mark { font: 400 15px/1 var(--display); letter-spacing: .12em; text-transform: uppercase; transform: skewX(-10deg); }
  .title h1 { font: 400 clamp(30px, 6.4vw, 72px)/1 var(--display); letter-spacing: .1em; text-transform: uppercase; transform: skewX(-10deg); transform-origin: left bottom; }
  .title h1::after { content: ""; display: block; height: 5px; margin-top: 14px; max-width: 560px; background: linear-gradient(90deg, var(--a3) 0 42%, var(--a2) 42%); }
  .doc h2 { font: 400 20px/1.3 var(--display); letter-spacing: .12em; text-transform: uppercase; color: var(--a1); padding: 14px 18px; background: var(--panel);
    border: 1.5px solid var(--a1); clip-path: polygon(0 0, 100% 0, 100% calc(100% - 12px), calc(100% - 12px) 100%, 0 100%); }
  .doc h2::before { content: "///"; margin-right: 12px; letter-spacing: -.12em; font-style: italic; }
  .doc h2.k2, .doc h2.k5 { color: var(--a2); border-color: var(--a2); }
  .doc h2.k3, .doc h2.k6 { color: var(--a3); border-color: var(--a3); }
  .doc h3 { font: italic 700 14px/1.4 var(--mono); letter-spacing: .16em; text-transform: uppercase; color: var(--a2); }
  .doc h3::before { content: ">> "; color: var(--dim); }
  .doc h4 { font: italic 500 12px/1.4 var(--mono); letter-spacing: .16em; text-transform: uppercase; color: var(--a3); }
  .doc strong { color: #fff; }
  .doc th { font: italic 500 11px/1.4 var(--mono); letter-spacing: .14em; text-transform: uppercase; color: var(--a1); }
  .toc a.on { color: var(--a1); border-color: var(--a1); }
  .button { background: var(--a1); border-color: var(--a1); color: #150a00; font: italic 700 13px/1 var(--mono); letter-spacing: .12em; text-transform: uppercase;
    clip-path: polygon(0 0, 100% 0, 100% calc(100% - 9px), calc(100% - 9px) 100%, 0 100%); }
""",
    },
    "reversinator": {
        "fonts": ["Azeret+Mono:wght@400;500;700", INTER],
        "strap": "SammyJs / Real-time reverser",
        "vars": "--bg:#151412; --panel:#22211f; --ink:#ece7dd; --dim:#918b80; --line:#0b0b0a; --a1:#3b9df2; --a2:#62d9a6; --a3:#d9a441; --a4:#dc6450; --a5:#f0609a; --a6:#b79cf0; --link:#3b9df2;"
                " --display:'Azeret Mono', ui-monospace, Menlo, monospace; --body:'Inter', system-ui, sans-serif; --mono:'Azeret Mono', ui-monospace, Menlo, monospace; --radius:3px; --size:17px;",
        "css": """
  .bar, .toc, .title .strap, .title .version, .foot { font-family: var(--display); letter-spacing: .14em; text-transform: uppercase; font-size: 11px; }
  .mark { font: 700 15px/1 var(--display); letter-spacing: .2em; text-transform: uppercase; }
  .title h1 { font: 700 clamp(30px, 6vw, 68px)/1 var(--display); letter-spacing: .14em; text-transform: uppercase; }
  .title h1::before { content: "\\2190"; color: var(--a1); margin-right: .3em; letter-spacing: 0; }
  .doc h2 { font: 700 15px/1.4 var(--display); letter-spacing: .2em; text-transform: uppercase; padding: 16px 34px; border: 1px solid var(--line); border-radius: var(--radius);
    background: radial-gradient(circle at 12px 12px, #6d6a64 0 3px, #111 3.5px 4.5px, transparent 5px), radial-gradient(circle at calc(100% - 12px) 12px, #6d6a64 0 3px, #111 3.5px 4.5px, transparent 5px),
      linear-gradient(#2a2927, #1f1e1c); box-shadow: inset 0 1px 0 rgba(255, 255, 255, .06), 0 2px 6px rgba(0, 0, 0, .5); }
  .doc h2::before { content: ""; display: inline-block; width: 9px; height: 9px; background: var(--k); margin-right: 14px; }
  .doc h3 { font: 700 13px/1.4 var(--display); letter-spacing: .18em; text-transform: uppercase; }
  .doc h4 { font: 500 12px/1.4 var(--display); letter-spacing: .16em; text-transform: uppercase; color: var(--dim); }
  .k1 { --k: var(--a2); } .k2 { --k: var(--a1); } .k3 { --k: var(--a3); } .k4 { --k: var(--a4); } .k5 { --k: var(--a5); } .k6 { --k: var(--a6); }
  .doc th { font: 500 11px/1.4 var(--display); letter-spacing: .14em; text-transform: uppercase; color: var(--dim); }
  .doc td code, .doc p code, .doc li code { background: #0c0c0b; color: var(--a3); }
  .button { background: linear-gradient(#4aa9f7, #2f8be0); border-color: #0b0b0a; color: #06121f; font: 700 12px/1 var(--display); letter-spacing: .14em; text-transform: uppercase; }
""",
    },
    "roarschach": {
        "fonts": ["Marcellus", "Source+Sans+3:ital,wght@0,400;0,600;1,400"],
        "strap": "Sammy J / Modular voice processor",
        "vars": "--bg:#e2d2c9; --panel:#eee3dc; --ink:#1b1514; --dim:#6c5c57; --line:#c5b1a6; --a1:#8e2424; --a2:#8e2424; --a3:#8e2424; --a4:#8e2424; --link:#8e2424;"
                " --display:'Marcellus', Georgia, serif; --body:'Source Sans 3', system-ui, sans-serif; --mono:ui-monospace, Menlo, Consolas, monospace; --radius:4px; --size:18px;",
        "css": """
  body { background: radial-gradient(900px 420px at 18% 40px, rgba(226, 122, 100, .38) 0, transparent 70%), radial-gradient(700px 360px at 78% 120px, rgba(222, 240, 246, .7) 0, transparent 70%), var(--bg); background-repeat: no-repeat; }
  .bar, .toc, .title .strap, .title .version, .foot { letter-spacing: .14em; text-transform: uppercase; font-size: 12px; font-weight: 600; }
  .mark { font: 400 17px/1 var(--display); letter-spacing: .12em; text-transform: uppercase; }
  .title h1 { font: 400 clamp(40px, 7.6vw, 92px)/1 var(--display); letter-spacing: .08em; text-transform: uppercase; }
  .doc { counter-reset: part; }
  .doc h2 { counter-increment: part; font: 400 24px/1.2 var(--display); letter-spacing: .1em; text-transform: uppercase; padding-bottom: 10px; border-bottom: 1px solid var(--ink); }
  .doc h2::before { content: counter(part, decimal-leading-zero); color: var(--a1); margin-right: 14px; padding-left: 20px;
    background: radial-gradient(circle at 6px 50%, var(--a1) 0 5px, transparent 5.5px) no-repeat; }
  .doc h3 { font: 400 17px/1.3 var(--display); letter-spacing: .12em; text-transform: uppercase; }
  .doc h4 { font: 600 13px/1.4 var(--body); letter-spacing: .12em; text-transform: uppercase; color: var(--dim); }
  .doc th { font: 600 12px/1.4 var(--body); letter-spacing: .12em; text-transform: uppercase; }
  .doc img { border-color: var(--line); }
  .button { background: var(--ink); border-color: var(--ink); color: var(--panel); font: 600 13px/1 var(--body); letter-spacing: .14em; text-transform: uppercase; }
""",
    },
    "tonalrecall": {
        "fonts": ["Space+Mono:wght@400;700", "Space+Grotesk:wght@400;500;700"],
        "strap": "SammyJs / Pitch matcher",
        "vars": "--bg:#0a1315; --panel:#0f1c1f; --ink:#d9e6e4; --dim:#70908f; --line:#1e3437; --a1:#45d3c5; --a2:#f2a73d; --a3:#45d3c5; --a4:#f2a73d; --link:#45d3c5;"
                " --display:'Space Mono', ui-monospace, Menlo, monospace; --body:'Space Grotesk', system-ui, sans-serif; --mono:'Space Mono', ui-monospace, Menlo, monospace; --radius:0px; --size:17px;",
        "css": """
  body { background: linear-gradient(rgba(69, 211, 197, .03) 1px, transparent 1px) 0 0 / 100% 4px, var(--bg); }
  .bar, .toc, .title .strap, .title .version, .foot { font-family: var(--display); letter-spacing: .2em; text-transform: uppercase; font-size: 11px; }
  .mark { font: 700 15px/1 var(--display); letter-spacing: .22em; text-transform: uppercase; }
  .title h1 { font: 700 clamp(30px, 6vw, 66px)/1 var(--display); letter-spacing: .14em; text-transform: uppercase; }
  .title h1::after { content: ""; display: block; height: 3px; width: 108px; margin-top: 16px; background: linear-gradient(90deg, var(--a1) 0 48px, transparent 48px 60px, var(--a2) 60px); }
  .doc { counter-reset: part; }
  .doc h2 { counter-increment: part; font: 700 16px/1.4 var(--display); letter-spacing: .2em; text-transform: uppercase; color: var(--k); padding: 16px 20px; border: 1px solid var(--k);
    background: linear-gradient(var(--k), var(--k)) 0 0 / 14px 3px no-repeat, linear-gradient(var(--k), var(--k)) 0 0 / 3px 14px no-repeat,
      linear-gradient(var(--k), var(--k)) 100% 100% / 14px 3px no-repeat, linear-gradient(var(--k), var(--k)) 100% 100% / 3px 14px no-repeat, var(--panel); }
  .doc h2::before { content: counter(part, decimal-leading-zero) "  "; white-space: pre; }
  .k1, .k3, .k5 { --k: var(--a1); } .k2, .k4, .k6 { --k: var(--a2); }
  .doc h3 { font: 700 13px/1.4 var(--display); letter-spacing: .2em; text-transform: uppercase; }
  .doc h4 { font: 400 12px/1.4 var(--display); letter-spacing: .2em; text-transform: uppercase; color: var(--dim); }
  .doc th { font: 400 11px/1.4 var(--display); letter-spacing: .18em; text-transform: uppercase; color: var(--dim); }
  .button { background: var(--a1); border-color: var(--a1); color: #04201d; font: 700 12px/1 var(--display); letter-spacing: .2em; text-transform: uppercase;
    clip-path: polygon(0 0, 100% 0, 100% calc(100% - 9px), calc(100% - 9px) 100%, 0 100%); }
""",
    },
    "justex": {
        "fonts": ["Archivo+Black", "IBM+Plex+Sans+Condensed:ital,wght@0,400;0,500;0,600;1,400"],
        "strap": "Sammy J / SJ-2 field memory limiter",
        "vars": "--bg:#161617; --panel:#222224; --ink:#e9e6dc; --dim:#9c9c98; --line:#3c3c40; --a1:#f26a2b; --a2:#f4aa34; --a3:#f26a2b; --a4:#f4aa34; --link:#f4aa34;"
                " --display:'Archivo Black', 'IBM Plex Sans Condensed', sans-serif; --body:'IBM Plex Sans Condensed', system-ui, sans-serif; --mono:ui-monospace, Menlo, Consolas, monospace; --radius:3px; --size:18px;",
        "css": """
  .bar, .toc, .title .strap, .title .version, .foot { letter-spacing: .14em; text-transform: uppercase; font-size: 12px; font-weight: 600; }
  .mark, .title h1 { font-family: var(--display); font-weight: 400; color: var(--a1); }
  .title h1 { font-size: clamp(48px, 8vw, 96px); letter-spacing: -.01em; }
  .doc h2 { font: 600 17px/1.3 var(--body); letter-spacing: .14em; text-transform: uppercase; padding: 0 0 10px; border-bottom: 1px solid var(--line); }
  .doc h2::before { content: ""; display: inline-block; width: 8px; height: 8px; margin-right: 12px; border-radius: 50%; background: var(--k); box-shadow: 0 0 8px var(--k); vertical-align: 2px; }
  .k1, .k3, .k5 { --k: var(--a2); } .k2, .k4, .k6 { --k: var(--a1); }
  .doc h3 { font: 600 14px/1.3 var(--body); letter-spacing: .14em; text-transform: uppercase; color: var(--a2); }
  .doc th { font: 600 12px/1.4 var(--body); letter-spacing: .12em; text-transform: uppercase; color: var(--dim); }
  .button { background: linear-gradient(90deg, #f4aa34, #dc8e1a); border-color: #dc8e1a; color: #140800; font: 600 13px/1 var(--body); letter-spacing: .14em; text-transform: uppercase; }
""",
    },
    "doomeq": {
        "fonts": ["Pixelify+Sans:wght@500;700", "IBM+Plex+Mono:wght@400;600", INTER],
        "strap": "Six bands. One demon-infested display.",
        "vars": "--bg:#100e0c; --panel:#1a1613; --ink:#e8dcc0; --dim:#a89870; --line:#2e2822; --a1:#e8b84a; --a2:#d22a1c; --a3:#f4d442; --a4:#e8503c; --link:#f4d442;"
                " --bl:#a49c8a; --bd:#0a0908; --display:'Pixelify Sans', 'IBM Plex Mono', monospace; --body:'Inter', system-ui, sans-serif; --mono:'IBM Plex Mono', ui-monospace, Menlo, monospace; --radius:0px; --size:17px;",
        "css": """
  body { background:
      radial-gradient(1100px 380px at 50% -120px, rgba(210, 42, 28, .28) 0, transparent 70%),
      repeating-linear-gradient(0deg, rgba(255, 255, 255, .018) 0 2px, transparent 2px 4px),
      repeating-linear-gradient(90deg, rgba(0, 0, 0, .25) 0 1px, transparent 1px 64px),
      repeating-linear-gradient(0deg, rgba(0, 0, 0, .25) 0 1px, transparent 1px 64px), var(--bg); }
  .bar, .toc, .title .strap, .title .version, .foot { font: 600 11px/1.5 var(--mono); letter-spacing: .14em; text-transform: uppercase; }
  .bar { border-bottom: 2px solid var(--bd); box-shadow: 0 1px 0 #3a332b; }
  .mark { font: 700 16px/1 var(--display); letter-spacing: .08em; text-transform: uppercase; color: var(--a1) !important; }
  .title h1 { font: 700 clamp(46px, 9vw, 108px)/.95 var(--display); letter-spacing: .02em; text-transform: uppercase;
    background: linear-gradient(180deg, #f4d442 0%, #e8b84a 38%, #d22a1c 72%, #7a120a 100%); -webkit-background-clip: text; background-clip: text; color: transparent;
    filter: drop-shadow(3px 3px 0 #000); }
  .title::after { content: ""; display: block; height: 8px; max-width: 420px; margin-top: 22px;
    background: linear-gradient(90deg, #e8503c 0 16.66%, #f09030 0 33.33%, #eed040 0 50%, #70cc58 0 66.66%, #4cb4e0 0 83.33%, #b078e8 0); box-shadow: 2px 2px 0 #000; }
  .title .strap { color: var(--a2); }
  .doc h2 { font: 700 22px/1.25 var(--display); letter-spacing: .06em; text-transform: uppercase; color: var(--a1); text-shadow: 2px 2px 0 #000;
    padding: 14px 40px; position: relative; border: 3px solid; border-color: var(--bl) var(--bd) var(--bd) var(--bl);
    background: radial-gradient(circle at 14px 50%, #c8bfa8 0 3px, #3a332b 3.5px 4.5px, transparent 5px),
      radial-gradient(circle at calc(100% - 14px) 50%, #c8bfa8 0 3px, #3a332b 3.5px 4.5px, transparent 5px),
      repeating-linear-gradient(45deg, rgba(255, 255, 255, .025) 0 3px, transparent 3px 7px), linear-gradient(#3b3229, #241e19); }
  .doc h2.k2, .doc h2.k5 { color: var(--a3); }
  .doc h2.k3, .doc h2.k6 { color: #e8503c; }
  .doc h3 { font: 700 17px/1.3 var(--display); letter-spacing: .06em; text-transform: uppercase; color: var(--a3); }
  .doc h3::before { content: "\\25B6  "; color: var(--a2); font-size: .8em; white-space: pre; }
  .doc h4 { font: 600 12px/1.4 var(--mono); letter-spacing: .14em; text-transform: uppercase; color: var(--dim); }
  .doc strong { color: #fff3d6; }
  .doc code, .doc kbd { color: var(--a3); background: var(--bd); border-color: #3a332b; }
  .doc img { border: 3px solid; border-color: var(--bl) var(--bd) var(--bd) var(--bl); border-radius: 0; }
  .doc th { font: 600 11px/1.4 var(--mono); letter-spacing: .14em; text-transform: uppercase; color: var(--a1); }
  .doc li::marker { color: var(--a2); }
  .toc a.on { color: var(--a3); border-color: var(--a2); }
  .button { font: 700 13px/1 var(--display); letter-spacing: .08em; text-transform: uppercase; color: #1a0a04; padding: 13px 18px;
    background: linear-gradient(#f4d442, #e8b84a 55%, #c8902a); border: 3px solid; border-color: #fff0a8 #6a4a10 #6a4a10 #fff0a8; border-radius: 0; }
  .button.get-win { background: linear-gradient(#e8503c, #d22a1c 55%, #8a160c); color: #fff3d6; border-color: #ff9a80 #4a0804 #4a0804 #ff9a80; }
""",
    },
    # An internal app's manual, built with --single from its private repository's README and published only
    # encrypted, on the password-protected Sweet Justice tools site (built from samueljustice/sweetjusticetools-src).
    # The app's window: a dark console, the system font for words and
    # Azeret Mono for numbers and keys, amber pins over a blue waveform on a bar grid.
    "tempotantrum": {
        "fonts": ["Azeret+Mono:wght@400;500;700"],
        "strap": "Sweet Justice Sound / Tempo maps for Pro Tools",
        "vars": "--bg:#141a23; --panel:#1b232f; --ink:#e6ecf3; --dim:#8a98a9; --line:#2c3746; --a1:#f2b441; --a2:#5f86b3; --a3:#f2b441; --a4:#5f86b3; --link:#f2b441;"
                " --wave:#5f86b3; --warn:#e2607a;"
                " --display:-apple-system, BlinkMacSystemFont, 'Segoe UI', system-ui, sans-serif; --body:-apple-system, BlinkMacSystemFont, 'Segoe UI', system-ui, sans-serif;"
                " --mono:'Azeret Mono', ui-monospace, Menlo, Consolas, monospace; --radius:6px; --size:17px;",
        "css": """
  .bar, .toc, .title .strap, .title .version, .foot { font: 500 11px/1.5 var(--mono); letter-spacing: .14em; text-transform: uppercase; }
  .bar { background: color-mix(in srgb, var(--panel) 92%, transparent); }
  .title .version { font: 400 14px/1.5 var(--body); letter-spacing: 0; text-transform: none; }
  .mark { font: 700 17px/1 var(--body); letter-spacing: 0; text-transform: none; color: var(--ink) !important; }
  .title h1 { font: 700 clamp(40px, 7vw, 80px)/1 var(--body); letter-spacing: -.01em; }
  .title::after { content: ""; display: block; height: 56px; margin-top: 28px; max-width: 640px; border-top: 1px solid var(--line); border-bottom: 1px solid var(--line);
    background: linear-gradient(var(--a1), var(--a1)) 0 0 / 2px 100% no-repeat, linear-gradient(var(--a1), var(--a1)) 50% 0 / 2px 100% no-repeat,
      repeating-linear-gradient(90deg, rgba(95, 134, 179, .85) 0 2px, transparent 2px 10px) 0 50% / 100% 46% no-repeat,
      repeating-linear-gradient(90deg, var(--line) 0 1px, transparent 1px 40px), var(--panel);
    -webkit-mask: linear-gradient(90deg, #000 70%, transparent); mask: linear-gradient(90deg, #000 70%, transparent); }
  .doc h2 { font: 700 26px/1.2 var(--body); padding-top: 22px; border-top: 1px solid var(--line); position: relative; }
  .doc h2::before { content: ""; position: absolute; top: -1px; left: 0; width: 0; height: 0; border-left: 7px solid transparent; border-right: 7px solid transparent; border-top: 10px solid var(--k); }
  .doc h2::after { content: ""; position: absolute; top: -1px; left: 6px; width: 2px; height: 22px; background: var(--k); }
  .k1, .k3, .k5 { --k: var(--a1); } .k2, .k4, .k6 { --k: var(--wave); }
  .doc h3 { font: 500 13px/1.4 var(--mono); letter-spacing: .14em; text-transform: uppercase; color: var(--ink); }
  .doc h4 { font: 500 12px/1.4 var(--mono); letter-spacing: .14em; text-transform: uppercase; color: var(--dim); }
  .doc strong { color: #fff; font-weight: 600; }
  .doc code, .doc kbd { font-size: .8em; color: var(--ink); }
  .doc th { font: 500 11px/1.4 var(--mono); letter-spacing: .14em; text-transform: uppercase; color: var(--dim); }
  .doc td:first-child { font-family: var(--mono); font-size: .9em; white-space: nowrap; }
  .doc li::marker { color: var(--a1); }
  .doc img { border-color: var(--line); }
  .toc a.on { color: var(--a1); border-color: var(--a1); }
  .button { background: var(--a1); border-color: var(--a1); color: #1a1405; font: 700 15px/1 var(--body); border-radius: var(--radius); padding: 13px 20px; }
  @media (max-width: 600px) { .doc td:first-child { white-space: normal; } }
""",
    },
    # A tester manual built with --single from the private body-language repository (its MANUAL.md).
    "body-language": {
        "fonts": ["Fraunces:opsz,wght@9..144,400;9..144,600", INTER],
        "strap": "Sweet Justice Sound / Dialogue movement",
        "vars": "--bg:#0d241e; --panel:#12302a; --ink:#efe9da; --dim:#b4bfb2; --line:#24453c; --a1:#cdae70; --a2:#ec6a45; --a3:#cdae70; --a4:#ec6a45; --link:#cdae70;"
                " --display:'Fraunces', Georgia, serif; --body:'Inter', system-ui, sans-serif; --mono:ui-monospace, Menlo, Consolas, monospace; --radius:6px; --size:17px;",
        "css": """
  body { background: radial-gradient(1000px 420px at 70% -60px, rgba(205, 174, 112, .10) 0, transparent 70%), var(--bg); }
  .bar, .toc, .title .strap, .title .version, .foot { letter-spacing: .16em; text-transform: uppercase; font-size: 11px; font-weight: 500; }
  .mark { font: 600 17px/1 var(--display); letter-spacing: .02em; color: var(--a1) !important; }
  .title h1 { font: 600 clamp(44px, 8vw, 96px)/1 var(--display); letter-spacing: -.01em; }
  .title h1::after { content: ""; display: block; width: 120px; height: 2px; margin-top: 22px; background: linear-gradient(90deg, var(--a1) 0 70%, var(--a2) 70%); }
  .title .strap { color: var(--a1); }
  .doc h2 { font: 600 30px/1.15 var(--display); padding-top: 26px; border-top: 1px solid var(--line); }
  .doc h2::before { content: ""; display: inline-block; width: 9px; height: 9px; border-radius: 50%; margin-right: 14px; vertical-align: middle;
    position: relative; top: -3px; border: 1.5px solid var(--a1); background: var(--k); }
  .k1, .k3, .k5 { --k: transparent; } .k2, .k4, .k6 { --k: var(--a1); }
  .doc h3 { font: 600 21px/1.3 var(--display); color: var(--a1); }
  .doc h4 { font: 500 12px/1.4 var(--body); letter-spacing: .16em; text-transform: uppercase; color: var(--dim); }
  .doc strong { color: #fffaf0; }
  .doc th { font: 500 11px/1.4 var(--body); letter-spacing: .14em; text-transform: uppercase; color: var(--a1); }
  .doc blockquote { border-color: var(--a2); }
  .doc img { border-color: var(--line); background: var(--panel); }
  .toc a.on { color: var(--a1); border-color: var(--a1); }
  .button { background: var(--a1); border-color: var(--a1); color: #10231d; font: 600 12px/1 var(--body); letter-spacing: .14em; text-transform: uppercase; border-radius: 999px; padding: 13px 20px; }
""",
    },
    # The app's window: near-black panels, off-white text, the system font, small caps labels, one red accent.
    "sweej-db-downloader": {
        "fonts": [],
        "strap": "Sweet Justice Sound / Database downloads",
        "vars": "--bg:#111110; --panel:#1a1917; --ink:#f4f1ea; --dim:#a39d92; --line:#2e2c29; --a1:#c8102e; --a2:#e0243f; --a3:#c8102e; --a4:#e0243f; --link:#f4f1ea;"
                " --display:-apple-system, BlinkMacSystemFont, 'Segoe UI', 'Helvetica Neue', Arial, sans-serif;"
                " --body:-apple-system, BlinkMacSystemFont, 'Segoe UI', 'Helvetica Neue', Arial, sans-serif;"
                " --mono:ui-monospace, 'SF Mono', Menlo, Consolas, monospace; --radius:6px; --size:16px;",
        "css": """
  .bar, .toc, .title .strap, .title .version, .foot { font-weight: 600; letter-spacing: .12em; text-transform: uppercase; font-size: 11px; }
  .bar { background: color-mix(in srgb, var(--bg) 92%, transparent); border-bottom: 1px solid var(--line); }
  .mark { font: 700 15px/1 var(--body); letter-spacing: 0; text-transform: none; color: var(--ink) !important; }
  .title h1 { font: 700 clamp(38px, 6vw, 68px)/1.05 var(--display); letter-spacing: -.015em; }
  .title h1::after { content: ""; display: block; width: 48px; height: 3px; margin-top: 20px; background: var(--a1); }
  .title .strap { color: var(--dim); }
  .doc h2 { font: 700 24px/1.2 var(--display); padding-top: 24px; border-top: 1px solid var(--line); }
  .doc h3 { font: 600 18px/1.3 var(--display); }
  .doc h4 { font: 600 11px/1.4 var(--body); letter-spacing: .12em; text-transform: uppercase; color: var(--dim); }
  .doc a { text-decoration-color: var(--line); } .doc a:hover { color: var(--a2); text-decoration-color: var(--a2); }
  .doc code, .doc kbd { background: #232220; border-color: #3d3a36; }
  .doc th { font: 600 11px/1.4 var(--body); letter-spacing: .12em; text-transform: uppercase; color: var(--dim); }
  .doc img { border: 1px solid #3d3a36; border-radius: 8px; background: var(--panel); }
  .doc blockquote { border-color: var(--a1); }
  .toc a.on { color: var(--ink); border-color: var(--a1); }
  .button { background: var(--a1); border-color: var(--a1); color: #fff; font: 600 12px/1 var(--body); letter-spacing: .12em; text-transform: uppercase; border-radius: 6px; padding: 12px 18px; }
  .button:hover { background: var(--a2); border-color: var(--a2); }
""",
    },
}
# Sweej Recipes (tools site; formerly Plugin Tracker) wears the Sweej DB Downloader look, which its window shares.
THEMES["sweej-recipes"] = dict(THEMES["sweej-db-downloader"], strap="Sweet Justice Sound / Plug-in recipes")
PLAIN = {
    "fonts": [INTER],
    "strap": "",
    "vars": "--bg:#0f0e0c; --panel:#191815; --ink:#ece7dc; --dim:#9a9488; --line:#2e2b26; --a1:#e0183f; --a2:#e0183f; --a3:#e0183f; --a4:#e0183f; --link:#ece7dc;"
            " --display:'Inter', system-ui, sans-serif; --body:'Inter', system-ui, sans-serif; --mono:ui-monospace, Menlo, Consolas, monospace; --radius:2px; --size:17px;",
    "css": "",
}

# What every manual page shares: the layout and the plain dress of each element, all in the theme's variables.
BASE = """
  * { box-sizing: border-box; }
  html { scroll-behavior: smooth; scroll-padding-top: 76px; }
  body { margin: 0; background: var(--bg); color: var(--ink); font: 400 var(--size)/1.6 var(--body); -webkit-font-smoothing: antialiased; }
  a { color: var(--link); text-underline-offset: 3px; text-decoration-thickness: 1px; }
  .bar { position: sticky; top: 0; z-index: 5; display: flex; align-items: center; gap: 12px 24px; flex-wrap: wrap; padding: 14px max(20px, calc((100vw - 1240px) / 2));
    background: color-mix(in srgb, var(--bg) 90%, transparent); backdrop-filter: blur(8px); border-bottom: 1px solid var(--line); color: var(--dim); font-size: 13px; }
  .bar a { color: var(--dim); text-decoration: none; }
  .bar a:hover { color: var(--ink); }
  .bar .mark { color: var(--ink); margin-right: auto; }
  .shell { max-width: 1240px; margin: 0 auto; padding: 0 20px 80px; display: grid; grid-template-columns: 230px minmax(0, 1fr); gap: 0 56px; }
  .title { grid-column: 1 / -1; padding: 64px 0 44px; }
  .title h1 { margin: 0; font: 700 clamp(40px, 7vw, 84px)/1 var(--display); overflow-wrap: anywhere; }
  .title .strap { margin: 0 0 16px; color: var(--dim); font-size: 13px; }
  .title .version { margin: 20px 0 0; color: var(--dim); font-size: 13px; display: flex; flex-wrap: wrap; align-items: center; gap: 12px 20px; }
  .title { text-wrap: balance; }
  .button { display: inline-block; padding: 12px 18px; border: 1px solid var(--ink); border-radius: var(--radius); background: var(--ink); color: var(--bg); text-decoration: none; font-weight: 600; letter-spacing: inherit; }
  .button:hover { filter: brightness(1.12); }
  .title .get { display: inline-flex; flex-wrap: wrap; gap: 10px; }
  .toc { position: sticky; top: 76px; align-self: start; max-height: calc(100vh - 96px); overflow: auto; font-size: 13px; padding-bottom: 20px; scrollbar-width: thin; scrollbar-color: var(--line) transparent; }
  .toc ol { list-style: none; margin: 0; padding: 0; display: flex; flex-direction: column; gap: 2px; }
  .toc a { display: block; padding: 5px 0 5px 12px; color: var(--dim); text-decoration: none; border-left: 2px solid var(--line); line-height: 1.35; }
  .toc a:hover { color: var(--ink); }
  .toc a.on { color: var(--ink); border-color: var(--a1); }
  .toc .ref { margin: 14px 0 0; }
  .doc { min-width: 0; max-width: 46rem; }
  .doc > :first-child { margin-top: 0; }
  .doc p, .doc ul, .doc ol, .doc table, .doc pre, .doc blockquote, .doc details { margin: 0 0 1.05em; }
  .doc h2 { margin: 64px 0 22px; font: 700 28px/1.2 var(--display); text-wrap: balance; }
  .doc h3 { margin: 40px 0 12px; font: 700 20px/1.3 var(--display); text-wrap: balance; }
  .doc h4 { margin: 28px 0 8px; font: 700 16px/1.3 var(--display); }
  .doc ul, .doc ol { padding-left: 1.3em; }
  .doc li { margin: .3em 0; }
  .doc li::marker { color: var(--dim); }
  .doc img { max-width: 100%; height: auto; display: block; border: 1px solid var(--line); border-radius: var(--radius); }
  .doc p > a > img, .doc p > img { margin: 6px 0; }
  .doc p[align="center"] img { margin-inline: auto; }
  .doc td img { display: inline-block; }
  .doc img[src*="img.shields.io"] { display: inline-block; border: 0; border-radius: 0; }
  .doc code, .doc kbd { font: 400 .84em/1.4 var(--mono); background: var(--panel); border: 1px solid var(--line); border-radius: 3px; padding: .1em .35em; }
  .doc pre { background: var(--panel); border: 1px solid var(--line); border-radius: var(--radius); padding: 14px 16px; overflow: auto; }
  .doc :not(pre) > code { overflow-wrap: anywhere; }
  .doc pre code { background: none; border: 0; padding: 0; font-size: 14px; overflow-wrap: normal; }
  .doc .scroll { overflow-x: auto; margin: 0 0 1.05em; border: 1px solid var(--line); border-radius: var(--radius); background: var(--panel); }
  .doc table { border-collapse: collapse; width: 100%; margin: 0; font-size: .92em; }
  .doc th, .doc td { text-align: left; vertical-align: top; padding: 9px 14px; border-bottom: 1px solid var(--line); }
  .doc tr:last-child td { border-bottom: 0; }
  .doc blockquote { margin-left: 0; padding: 2px 0 2px 18px; border-left: 2px solid var(--a1); color: var(--dim); }
  .doc hr { border: 0; border-top: 1px solid var(--line); margin: 40px 0; }
  .doc details { border: 1px solid var(--line); border-radius: var(--radius); padding: 10px 14px; background: var(--panel); }
  .doc summary { cursor: pointer; }
  .foot { max-width: 1240px; margin: 0 auto; padding: 22px 20px 40px; border-top: 1px solid var(--line); color: var(--dim); font-size: 13px; display: flex; flex-wrap: wrap; gap: 8px 24px; }
  .foot a { color: inherit; }
  @media (max-width: 900px) {
    .shell { grid-template-columns: minmax(0, 1fr); }
    .title { padding: 40px 0 28px; }
    .toc { position: static; max-height: none; margin-bottom: 36px; padding: 0; }
    .toc ol { flex-direction: row; flex-wrap: wrap; gap: 6px 8px; }
    .toc a { border: 1px solid var(--line); border-radius: var(--radius); padding: 5px 9px; }
  }
  @media (prefers-reduced-motion: reduce) { html { scroll-behavior: auto; } }
  .doc a.shot { cursor: zoom-in; }
  .viewer { position: fixed; inset: 0; z-index: 20; display: none; background: color-mix(in srgb, var(--bg) 94%, transparent); backdrop-filter: blur(4px); }
  .viewer.open { display: grid; grid-template-rows: 1fr auto; }
  .viewer figure { margin: 0; min-height: 0; display: grid; place-items: center; padding: 56px 72px 12px; }
  .viewer img { max-width: 100%; max-height: 100%; object-fit: contain; border: 1px solid var(--line); border-radius: var(--radius); background: var(--panel); }
  .viewer .vbar { display: flex; justify-content: space-between; gap: 24px; padding: 14px 28px 22px; font: 400 13px/1.5 var(--body); color: var(--dim); }
  .viewer .vbar .caption { color: var(--ink); max-width: 60em; }
  .viewer .vbar .count { font-family: var(--mono); white-space: nowrap; }
  .viewer button { position: absolute; background: none; border: 0; color: var(--ink); font: 400 30px/1 var(--body); cursor: pointer; padding: 18px; opacity: .75; }
  .viewer button:hover { opacity: 1; color: var(--a1); }
  .viewer .close { top: 6px; right: 12px; }
  .viewer .prev, .viewer .next { top: 50%; transform: translateY(-50%); }
  .viewer .prev { left: 8px; }
  .viewer .next { right: 8px; }
  .viewer.single .prev, .viewer.single .next { display: none; }
  @media (max-width: 900px) {
    .viewer figure { padding: 52px 12px 8px; }
    .viewer .prev, .viewer .next { top: auto; bottom: 58px; transform: none; }
  }
  .doc p.lead { font-size: 1.1em; line-height: 1.55; color: var(--ink); }
  .doc .start { margin: 0 0 1.05em; padding: 2px 24px 8px; background: var(--panel); border: 1px solid var(--line); border-left: 3px solid var(--a1); border-radius: var(--radius); }
  .doc .start > h2:first-child { margin-top: 22px; }
  .doc p.start-link a { display: block; padding: 12px 16px; background: var(--panel); border: 1px solid var(--line); border-left: 3px solid var(--a1); border-radius: var(--radius);
    color: var(--ink); text-decoration: none; font-weight: 600; }
  .doc p.start-link a:hover { color: var(--link); }
  .doc p.next { margin: 30px 0 0; text-align: right; font-size: .9em; }
  .doc p.next a { color: var(--dim); text-decoration: none; }
  .doc p.next a:hover { color: var(--link); text-decoration: underline; }
  .doc details.dev { margin-top: 64px; }
  .doc details.dev > summary { font-weight: 600; }
  .doc details.dev h3:first-of-type { margin-top: 20px; }
  .doc .map { margin: 6px 0 1.6em; }
  .doc .map-pic { position: relative; }
  .doc .map-pic img { width: 100%; margin: 0; }
  .doc a.spot { position: absolute; z-index: 1; transform: translate(-50%, -50%); min-width: 22px; height: 22px; padding: 0 5px; border-radius: 11px; display: flex;
    align-items: center; justify-content: center; background: var(--a1); color: var(--bg); font: 700 11px/1 var(--body); letter-spacing: 0; text-transform: none;
    text-decoration: none; box-shadow: 0 0 0 2px var(--bg), 0 1px 5px rgba(0, 0, 0, .35); }
  .doc a.spot::after { content: ""; position: absolute; inset: -6px; }
  .doc a.spot:hover, .doc a.spot.on, .doc a.spot:focus-visible { background: var(--ink); color: var(--bg); outline: none; box-shadow: 0 0 0 2px var(--bg), 0 0 0 4px var(--a1); z-index: 2; }
  .doc .map-card { position: absolute; z-index: 3; top: 0; left: 0; width: min(310px, calc(100% - 8px)); padding: 11px 14px 12px; background: var(--panel); color: var(--ink);
    border: 1px solid var(--line); border-top: 3px solid var(--a1); border-radius: var(--radius); box-shadow: 0 10px 30px rgba(0, 0, 0, .3); font-size: 15px; line-height: 1.45; }
  .doc .map-card[hidden] { display: none; }
  .doc .map-card b { display: block; margin-bottom: 3px; font-family: var(--display); }
  .doc .map-card a { display: inline-block; margin-top: 6px; font-size: 14px; }
  .doc ol.map-key { list-style: none; margin: 14px 0 0; padding: 0; display: grid; grid-template-columns: repeat(auto-fill, minmax(min(100%, 320px), 1fr)); gap: 2px 16px;
    font-size: 14.5px; line-height: 1.4; }
  .doc ol.map-key li { margin: 0; padding: 6px 8px; border-radius: var(--radius); display: grid; grid-template-columns: 34px minmax(0, 1fr); gap: 1px 10px; align-items: start; align-content: start; }
  .doc ol.map-key li.on { background: var(--panel); box-shadow: inset 3px 0 0 var(--a1); }
  .doc ol.map-key .mk { grid-row: span 2; justify-self: start; min-width: 26px; height: 22px; padding: 0 5px; border-radius: 11px; display: flex; align-items: center; justify-content: center;
    background: var(--a1); color: var(--bg); font: 700 11px/1 var(--body); letter-spacing: 0; text-transform: none; margin-top: 1px; }
  .doc ol.map-key a { font-weight: 600; }
  .doc ol.map-key .ld { color: var(--dim); }
  @media (max-width: 600px) {
    .doc a.spot { min-width: 19px; height: 19px; padding: 0 3px; font-size: 9.5px; box-shadow: 0 0 0 1.5px var(--bg), 0 1px 3px rgba(0, 0, 0, .35); }
    .doc a.spot::after { inset: -3px; }
  }
"""

SCRIPT = """
// Clicking a picture opens it here, with every picture in the manual to step through.
(function () {
  var viewer = document.getElementById('viewer'), img = viewer.querySelector('img');
  var caption = viewer.querySelector('.caption'), count = viewer.querySelector('.count');
  var shots = [], at = 0, opener = null;
  function show(i) {
    at = (i + shots.length) % shots.length;
    img.src = shots[at].getAttribute('href') === '#' ? shots[at].querySelector('img').src : shots[at].href;
    img.alt = shots[at].dataset.caption || '';
    caption.textContent = shots[at].dataset.caption || '';
    count.textContent = shots.length > 1 ? (at + 1) + ' / ' + shots.length : '';
  }
  function close() {
    viewer.classList.remove('open');
    document.documentElement.style.overflow = '';
    img.removeAttribute('src');
    if (opener) opener.focus();
  }
  document.addEventListener('click', function (e) {
    var link = e.target.closest && e.target.closest('a.shot');
    if (!link || e.metaKey || e.ctrlKey || e.shiftKey || e.button) return;   // modified clicks still open the file
    e.preventDefault();
    opener = link;
    shots = Array.prototype.slice.call(document.querySelectorAll('a.shot'));
    viewer.classList.toggle('single', shots.length < 2);
    viewer.classList.add('open');
    document.documentElement.style.overflow = 'hidden';
    show(shots.indexOf(link));
    viewer.querySelector('.close').focus();
  });
  viewer.querySelector('.close').addEventListener('click', close);
  viewer.querySelector('.prev').addEventListener('click', function () { show(at - 1); });
  viewer.querySelector('.next').addEventListener('click', function () { show(at + 1); });
  viewer.addEventListener('click', function (e) { if (e.target === viewer || e.target.tagName === 'FIGURE') close(); });
  document.addEventListener('keydown', function (e) {
    if (!viewer.classList.contains('open')) return;
    if (e.key === 'Escape') close();
    else if (e.key === 'ArrowLeft') show(at - 1);
    else if (e.key === 'ArrowRight') show(at + 1);
  });
  var x0 = null;
  viewer.addEventListener('touchstart', function (e) { x0 = e.touches[0].clientX; }, { passive: true });
  viewer.addEventListener('touchend', function (e) {
    if (x0 === null) return;
    var dx = e.changedTouches[0].clientX - x0; x0 = null;
    if (Math.abs(dx) > 50) show(at + (dx < 0 ? 1 : -1));
  });
})();
// A link to a chapter lands on the chapter. Pictures further up the page load as the page scrolls past them and
// push the chapter down, so after the jump the place is held until the page stops moving or the reader scrolls.
(function () {
  var stop = null;
  function go(id) {
    var el = document.getElementById(id);
    if (!el) return false;
    if (stop) stop();
    var calm = matchMedia('(prefers-reduced-motion: reduce)').matches;
    el.scrollIntoView({ behavior: calm ? 'auto' : 'smooth', block: 'start' });
    var until = Date.now() + 6000, last = null, still = 0;
    var timer = setInterval(function () {
      var y = el.getBoundingClientRect().top;
      if (last !== null && Math.abs(y - last) < 1) {
        // The page has stopped: put the chapter where the browser itself would, and see whether that moved it.
        el.scrollIntoView({ behavior: 'instant', block: 'start' });
        var now = el.getBoundingClientRect().top;
        still = Math.abs(now - y) < 1 ? still + 1 : 0;
        y = now;
      } else still = 0;
      last = y;
      if (Date.now() > until || still > 12) end();
    }, 100);
    var events = ['wheel', 'touchstart', 'keydown'];
    function end() { clearInterval(timer); events.forEach(function (n) { removeEventListener(n, end); }); stop = null; }
    events.forEach(function (n) { addEventListener(n, end, { passive: true }); });
    stop = end;
    return true;
  }
  document.addEventListener('click', function (e) {
    if (e.defaultPrevented || e.metaKey || e.ctrlKey || e.shiftKey || e.altKey || e.button) return;
    var a = e.target.closest && e.target.closest('a[href^="#"]');
    if (!a || a.hash.length < 2) return;
    var id = decodeURIComponent(a.hash.slice(1));
    if (go(id)) { e.preventDefault(); if (location.hash !== a.hash) history.pushState(null, '', a.hash); }
  });
  addEventListener('popstate', function () { if (location.hash.length > 1) go(decodeURIComponent(location.hash.slice(1))); });
  if (location.hash.length > 1) addEventListener('load', function () { go(decodeURIComponent(location.hash.slice(1))); });
})();
// Marks, in the contents list, the part of the manual you are reading.
(function () {
  var links = Array.prototype.slice.call(document.querySelectorAll('.toc a[href^="#"]'));
  if (!links.length || !('IntersectionObserver' in window)) return;
  var heads = links.map(function (a) { return document.getElementById(decodeURIComponent(a.hash.slice(1))); });
  function mark() {
    var at = 0;
    heads.forEach(function (h, i) { if (h && h.getBoundingClientRect().top < 140) at = i; });
    links.forEach(function (a, i) { a.classList.toggle('on', i === at); });
  }
  var waiting = false;
  addEventListener('scroll', function () { if (!waiting) { waiting = true; requestAnimationFrame(function () { waiting = false; mark(); }); } }, { passive: true });
  mark();
})();
// The numbered picture: pointing at, focusing or tapping a mark shows its card and lights its line in the list.
// A mouse click or a second tap follows the mark to its chapter; Escape or a tap elsewhere closes the card.
(function () {
  Array.prototype.forEach.call(document.querySelectorAll('.map'), function (map) {
    var pic = map.querySelector('.map-pic'), card = map.querySelector('.map-card');
    var name = card.querySelector('b'), lead = card.querySelector('span'), more = card.querySelector('a');
    var spots = Array.prototype.slice.call(map.querySelectorAll('.spot'));
    var rows = Array.prototype.slice.call(map.querySelectorAll('.map-key li'));
    var at = -1, how = '', touch = false, timer = 0;
    // The card goes beside its mark (below, above, right, left) where it covers no other mark and stays in the
    // picture; failing that (a narrow screen), just under the picture.
    function place() {
      var w = pic.clientWidth, h = pic.clientHeight, box = pic.getBoundingClientRect();
      var marks = spots.map(function (o) { var r = o.getBoundingClientRect(); return { l: r.left - box.left - 4, t: r.top - box.top - 4, r: r.right - box.left + 4, b: r.bottom - box.top + 4 }; });
      var me = marks[at], x = (me.l + me.r) / 2, y = (me.t + me.b) / 2, cw = card.offsetWidth, ch = card.offsetHeight, gap = 18;
      function across(l) { return Math.max(4, Math.min(w - cw - 4, l)); }
      function down(t) { return Math.max(4, Math.min(h - ch - 4, t)); }
      var tries = [[across(x - cw / 2), me.b + gap - 4], [across(x - cw / 2), me.t - gap + 4 - ch], [me.r + gap - 4, down(y - ch / 2)], [me.l - gap + 4 - cw, down(y - ch / 2)]];
      var spot = [across(x - cw / 2), h + 8];
      for (var i = 0; i < tries.length; i++) {
        var l = tries[i][0], t = tries[i][1];
        if (l < 0 || t < 0 || l + cw > w || t + ch > h) continue;
        if (marks.some(function (m) { return m.l < l + cw && m.r > l && m.t < t + ch && m.b > t; })) continue;
        spot = tries[i]; break;
      }
      card.style.left = spot[0] + 'px';
      card.style.top = spot[1] + 'px';
    }
    function close() {
      clearTimeout(timer);
      if (at < 0) return;
      spots[at].classList.remove('on'); rows[at].classList.remove('on');
      spots[at].removeAttribute('aria-describedby');
      card.hidden = true; at = -1; how = '';
    }
    function open(i, why) {
      clearTimeout(timer);
      if (at === i) { if (why !== 'hover') how = why; return; }
      close();
      var s = spots[i];
      at = i; how = why;
      name.textContent = s.dataset.title;
      lead.textContent = s.dataset.lead;
      more.href = s.getAttribute('href');
      more.textContent = 'Read the chapter \u2192';
      s.classList.add('on'); rows[i].classList.add('on');
      s.setAttribute('aria-describedby', card.id);
      card.hidden = false;
      place();
    }
    function later() { if (how === 'hover') timer = setTimeout(close, 250); }
    spots.forEach(function (s, i) {
      s.addEventListener('pointerdown', function (e) { touch = e.pointerType !== 'mouse'; });
      s.addEventListener('mouseenter', function () { if (!touch) open(i, 'hover'); });
      s.addEventListener('mouseleave', later);
      s.addEventListener('focus', function () { if (!touch) open(i, 'focus'); });
      s.addEventListener('blur', function (e) { if (how === 'focus' && !card.contains(e.relatedTarget)) close(); });
      s.addEventListener('click', function (e) {
        if (touch && at !== i) { e.preventDefault(); open(i, 'tap'); }
        touch = false;
      });
    });
    rows.forEach(function (r, i) {
      r.addEventListener('mouseenter', function () { spots[i].classList.add('on'); });
      r.addEventListener('mouseleave', function () { if (at !== i) spots[i].classList.remove('on'); });
    });
    card.addEventListener('mouseenter', function () { clearTimeout(timer); });
    card.addEventListener('mouseleave', later);
    card.addEventListener('focusout', function (e) { if (how === 'focus' && !card.contains(e.relatedTarget) && e.relatedTarget !== spots[at]) close(); });
    document.addEventListener('keydown', function (e) { if (e.key === 'Escape' && at >= 0) close(); });
    document.addEventListener('pointerdown', function (e) { if (at >= 0 && !card.contains(e.target) && spots.indexOf(e.target.closest && e.target.closest('.spot')) < 0) close(); });
    addEventListener('resize', function () { if (at >= 0) place(); });
  });
})();
"""


# Only the build chapters: "Developer" in some READMEs is the maker's credit (and a trademark notice), so it stays.
DEV = re.compile(r"^(?:Building|Building from source|Build|For developers)$", re.I)
START = re.compile(r"^(?:Start here|Quick start)$", re.I)


def first_sentence(text: str) -> str:
    return re.split(r"(?<=[.!?])\s+(?=[A-Z0-9(\"“])", text.strip(), maxsplit=1)[0]


def chapter_lead(doc: str, anchor: str) -> str:
    """The first sentence of the chapter (any heading level) with this anchor."""
    m = re.search(rf'<h([2-6]) id="{re.escape(anchor)}"[^>]*>.*?</h\1>', doc, re.S)
    if not m:
        sys.exit(f"manuals.py: manual-map.json names #{anchor}, which isn't a heading in the README")
    body = doc[m.end():]
    nxt = re.search(r"<h[1-6]\b", body)
    body = body[:nxt.start()] if nxt else body
    for p in re.findall(r"<p\b[^>]*>(.*?)</p>", body, re.S):
        t = re.sub(r"\s+", " ", text_of(re.sub(r"<img\b[^>]*>", "", p)))
        if t:
            return first_sentence(t)
    return ""


def numbered_picture(doc: str, folder: str, spec: dict) -> str:
    """The README's picture spec["picture"], as the picture with a mark on each part and a list of the parts."""
    src = RAW + resolve(folder, spec["picture"])
    m = re.search(rf'<p>\s*<a class="shot" href="{re.escape(html.escape(src))}"[^>]*>\s*(<img\b[^>]*>)\s*</a>\s*</p>', doc)
    if not m:
        sys.exit(f"manuals.py: manual-map.json's picture {spec['picture']} isn't a picture of its own in {folder}/README.md")
    spots = spec["spots"]
    anchors = {s["anchor"] for s in spots}
    end = m.end()
    after = re.match(r"\s*<ul>((?:(?!</?ul>).)*)</ul>", doc[end:], re.S)
    if after:   # GitHub's list of the same parts: the page's own list replaces it
        hrefs = re.findall(r'href="([^"]*)"', after.group(1))
        if hrefs and all(h.startswith("#") and h[1:] in anchors for h in hrefs):
            end += after.end()
    img = re.sub(r'\sloading="lazy"', "", m.group(1))
    n = numbered_picture.count = getattr(numbered_picture, "count", 0) + 1
    marks, rows = [], []
    for s in spots:
        lead = s.get("lead") or chapter_lead(doc, s["anchor"])
        label, mark, href = html.escape(s["label"]), html.escape(s["mark"]), "#" + html.escape(s["anchor"])
        marks.append(f'<a class="spot" href="{href}" style="left:{100 * s["x"]:.2f}%;top:{100 * s["y"]:.2f}%" '
                     f'data-title="{label}" data-lead="{html.escape(lead)}" aria-label="{mark}: {label}">{mark}</a>')
        rows.append(f'<li><span class="mk" aria-hidden="true">{mark}</span><a href="{href}">{label}</a><span class="ld">{html.escape(lead)}</span></li>')
    alt = re.search(r'\balt="([^"]*)"', img)
    figure = (f'<figure class="map">\n<div class="map-pic">\n<a class="shot" href="{html.escape(src)}" target="_blank" rel="noopener" '
              f'data-caption="{alt.group(1) if alt else ""}">{img}</a>\n' + "\n".join(marks)
              + f'\n<div class="map-card" id="map-card-{n}" role="tooltip" hidden><b></b><span></span><br><a href="#"></a></div>\n</div>\n'
              f'<ol class="map-key">\n' + "\n".join(rows) + "\n</ol>\n</figure>")
    return doc[:m.start()] + figure + doc[end:]


def arrange(doc: str) -> str:
    """The chapters in reading order: the start box, leads, links to the next chapter, developers' matter last."""
    parts = re.split(r'(?=<h2 id=")', doc)
    head, chapters = parts[0], parts[1:]

    def title(ch):
        return text_of(re.match(r"<h2[^>]*>(.*?)</h2>", ch, re.S).group(1))

    def anchor(ch):
        return re.match(r'<h2 id="([^"]*)"', ch).group(1)

    dev = [c for c in chapters if DEV.match(title(c))]
    chapters = [c for c in chapters if not DEV.match(title(c))]
    for i, c in enumerate(chapters[:-1]):
        if len(text_of(c)) > 1200:
            nxt = chapters[i + 1]
            chapters[i] = c.rstrip() + f'\n<p class="next"><a href="#{anchor(nxt)}">Next: {html.escape(title(nxt))} &rarr;</a></p>\n'
    for i, c in enumerate(chapters):
        if START.match(title(c)):
            chapters[i] = f'<section class="start">\n{c.rstrip()}\n</section>\n'
            if i >= 2:
                head = head.rstrip() + f'\n<p class="start-link"><a href="#{anchor(c)}">New here? {html.escape(title(c))} &rarr;</a></p>\n'
            break
    folded = ""
    if dev:
        inner = re.sub(r"<(/?)h([2-5])\b", lambda m: f"<{m.group(1)}h{int(m.group(2)) + 1}", "".join(dev))
        folded = f'<details class="dev" id="for-developers">\n<summary>For developers</summary>\n{inner.rstrip()}\n</details>\n'
    doc = head + "".join(chapters) + folded

    # A chapter's lead: the paragraph straight under its heading (or a part's), when it is words, not a picture.
    def lead(m):
        return m.group(1) + ('<p class="lead">' if text_of(re.sub(r"<img\b[^>]*>", "", m.group(2))) else "<p>") + m.group(2)
    return re.sub(r"(</h[23]>\s*)<p>((?:(?!</p>).)*)", lead, doc, flags=re.S)


def build(pid: str, name: str, folder: str) -> str:
    theme = THEMES.get(pid, PLAIN)
    source = pathlib.Path(SINGLE.markdown) if SINGLE else root / folder / "README.md"
    doc = render(source.read_text(encoding="utf-8"))

    # GitHub's headings: <div class="markdown-heading"><hN ...>text</hN><a id="user-content-slug" ...>...</a></div>
    kinds = iter(range(10 ** 6))

    def heading(m: re.Match) -> str:
        level, inner, anchor = m.group(1), m.group(2), m.group(3)
        klass = f' class="k{next(kinds) % 6 + 1}"' if level == "2" else ""
        return f'<h{level} id="{anchor}"{klass}>{inner}</h{level}>'

    doc = re.sub(r'<div class="markdown-heading"[^>]*>\s*<h([1-6])[^>]*>(.*?)</h\1>\s*<a id="user-content-([^"]*)"[^>]*>.*?</a>\s*</div>', heading, doc, flags=re.S)
    doc = re.sub(r'\bid="user-content-', 'id="', doc)

    # The title is drawn by the page; a contents list at the top of the README is the page's own contents list.
    doc = re.sub(r"<h1[^>]*>.*?</h1>", "", doc, count=1, flags=re.S)
    first_h2 = doc.find("<h2")
    lead = doc if first_h2 < 0 else doc[:first_h2]
    for m in re.finditer(r"<ul>(?:(?!<ul>).|<ul>(?:(?!</ul>).)*</ul>)*?</ul>", lead, re.S):
        items = re.findall(r"<li>", m.group(0))
        anchors = re.findall(r'<a href="#', m.group(0))
        if len(items) >= 3 and len(items) == len(anchors) and not text_of(re.sub(r"<a [^>]*>.*?</a>", "", m.group(0), flags=re.S)):
            doc = doc.replace(m.group(0), "", 1)
            break

    doc = re.sub(r'(<a\b[^>]*?\bhref=)"([^"]*)"', lambda m: f'{m.group(1)}"{html.escape(link(folder, m.group(2)))}"', doc)
    # A link the page can't follow (a single manual's links into its private repository) becomes plain text.
    doc = re.sub(r'<a\b[^>]*?\bhref=""[^>]*>(.*?)</a>', r"\1", doc, flags=re.S)
    doc = re.sub(r'(<(?:img|source|video)\b[^>]*?\bsrc=)"([^"]*)"', lambda m: f'{m.group(1)}"{html.escape(picture(folder, m.group(2)))}"', doc)
    # A picture's own link is to the file in the repository: point it at the picture itself, and open it in
    # the page's picture viewer, which steps through every picture in the manual (badges aside).
    def shot(m: re.Match) -> str:
        img, src = m.group(1), m.group(2)
        if "img.shields.io" in src:
            return f'<a href="{src}" target="_blank" rel="noopener">{img}</a>'
        alt = re.search(r'\balt="([^"]*)"', img)
        if src.startswith("data:"):   # a picture in the page: the viewer takes it from the <img>, not a second copy
            return f'<a class="shot" href="#" data-caption="{alt.group(1) if alt else ""}">{img}</a>'
        return f'<a class="shot" href="{src}" target="_blank" rel="noopener" data-caption="{alt.group(1) if alt else ""}">{img}</a>'

    doc = re.sub(r'<a\b[^>]*?href="[^"]*"[^>]*>\s*(<img\b[^>]*?\bsrc="([^"]*)"[^>]*>)\s*</a>', shot, doc)
    doc = re.sub(r'(<img\b[^>]*?)\s*style="[^"]*"', r"\1", doc)
    seen = iter(range(10 ** 6))
    doc = re.sub(r"<img\b", lambda m: "<img" if next(seen) == 0 else '<img loading="lazy"', doc)
    doc = re.sub(r"<table\b.*?</table>", lambda m: f'<div class="scroll">{m.group(0)}</div>', doc, flags=re.S)
    plan = None if SINGLE else root / folder / "docs" / "manual-map.json"
    if plan and plan.exists():
        doc = numbered_picture(doc, folder, json.loads(plan.read_text(encoding="utf-8")))
    doc = arrange(doc)

    toc = "".join(f'<li><a href="#{a}">{html.escape(text_of(t))}</a></li>'
                  for a, t in re.findall(r'<h2 id="([^"]*)"[^>]*>(.*?)</h2>', doc, re.S))
    title = re.sub(r"^SammyJs\s+", "", name)
    # The in-depth reference manual, a PDF kept in the plug-in's docs (reference_pdf.py makes it): copied beside
    # the page by the loop at the end, and linked from the header and the foot of the contents list.
    ref = None if SINGLE else next(iter(sorted((root / folder / "docs").glob("*-Reference-Manual.pdf"))), None)
    ref_link = f'<a class="ref-pdf" href="{html.escape(ref.name)}">Reference manual (PDF)</a>' if ref else ""
    version = versions.get(name, "")
    fonts = "&".join("family=" + f for f in theme["fonts"])
    # A theme with no web fonts (the system's own) loads none.
    fonts_link = ('<link rel="preconnect" href="https://fonts.googleapis.com">\n<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>\n'
                  f'<link href="https://fonts.googleapis.com/css2?{fonts}&display=swap" rel="stylesheet">') if fonts else ""
    live = releases.LIVE_SCRIPT % {"repo": repo} if pid in TOYS else ""
    if SINGLE:
        get_it = ((f'<a class="button" href="{html.escape(SINGLE.get)}">{html.escape(SINGLE.get_label)}</a>' if SINGLE.get else "")
                  + (f"<span>{html.escape(SINGLE.note)}</span>" if SINGLE.note else "") + "<span>The manual</span>")
        get_link = SINGLE.get or SINGLE.home
    elif pid in TOYS:
        # A toy isn't in the installer: its own installers, from its newest release (the page checks again on load).
        prefix = prefixes.get(pid, pid + "-v")
        r = releases.newest(RELEASES, prefix)
        latest = f"https://github.com/{repo}/releases?q={pid}"
        ver = r.get("version", "")
        get_it = (f'<span class="get" id="download" data-release-prefix="{html.escape(prefix)}">'
                  f'<a class="button get-mac" href="{html.escape(r.get("mac") or latest)}">Download for macOS</a>'
                  f'<a class="button get-win" href="{html.escape(r.get("win") or latest)}">Download for Windows</a></span>'
                  f'<span>{"Test build" if r.get("test", True) else "Version"} <span class="ver">{html.escape(ver)}</span></span>'
                  f'<span>A toy: not in the installer</span>')
        get_link = "#download"
    else:
        get_it = (f'<a class="button" href="../#get">Get it in the installer</a>'
                  + (f"<span>Version {html.escape(version)} in the installer</span>" if version else "") + "<span>The manual</span>" + ref_link)
        get_link = "../#get"
    dark = theme.get("dark", "")
    # A paid plug-in listed in shop.json: its price and Buy button under the title (shop.py).
    sale = None if SINGLE else shop.LISTED.get(pid)
    first_p = re.search(r"<p>(.*?)</p>", doc, re.S)
    described = text_of(first_p.group(1)) if first_p else f"The manual for {title}."
    described = described if len(described) <= 300 else described[:297].rsplit(" ", 1)[0] + "..."

    buy = chr(10) + "    " + shop.buy(pid, sale) if sale else ""
    if not SINGLE and covers.has(pid):
        opening = covers.cover(pid, title, get_it) + buy + '\n<div class="shell">\n'
    else:
        strap = f'<p class="strap">{html.escape(theme["strap"])}</p>' if theme["strap"] else ""
        opening = f'''<div class="shell">
  <header class="title">
    {strap}
    <h1>{html.escape(title)}</h1>
    <p class="version">{get_it}</p>{buy}
  </header>
'''

    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{html.escape(title)}: the manual</title>
<meta name="description" content="{html.escape(described)}">{chr(10) + '<meta name="robots" content="noindex, nofollow">' if SINGLE and SINGLE.noindex else ""}
{fonts_link}
<style>
  :root {{ {theme["vars"]} }}
  {f"@media (prefers-color-scheme: dark) {{ :root {{ {dark} }} }}" if dark else ""}
{BASE}
{theme["css"]}{"" if SINGLE else covers.css(pid)}
</style>{shop.head('../', shop.MANUAL_CSS) if sale else ''}
</head>
<body>
<div class="bar">
  <a href="{html.escape(SINGLE.home) if SINGLE else "../"}">&larr; {html.escape(SINGLE.home_label) if SINGLE else "Sammy J's Plugins"}</a>
  <span class="mark">{html.escape(title)}</span>
  <a href="{html.escape(get_link)}">Get it</a>
  {"" if SINGLE else f'<a href="{BLOB}{folder}/README.md">On GitHub</a>'}
</div>
{opening}  <nav class="toc" aria-label="Contents"><ol>{toc}</ol>{f'<p class="ref">{ref_link}</p>' if ref_link else ""}</nav>
  <main class="doc">
{doc}
  </main>
</div>
<div class="foot">
  <span>Made by {html.escape(SINGLE.maker) if SINGLE else "Samuel Justice"}</span>
  <a href="{html.escape(SINGLE.brand_home) if SINGLE else "../"}">{html.escape(SINGLE.brand_label) if SINGLE else "Sammy J's Plugins"}</a>
  <a href="https://www.sweetjusticesound.com" target="_blank" rel="noopener">www.sweetjusticesound.com</a>{'' if SINGLE else shop.footer_links('../', chr(10) + '  ')}
</div>
<div class="viewer" id="viewer" role="dialog" aria-modal="true" aria-label="Pictures">
  <button class="close" aria-label="Close">&times;</button>
  <button class="prev" aria-label="Previous picture">&larr;</button>
  <button class="next" aria-label="Next picture">&rarr;</button>
  <figure><img alt=""></figure>
  <div class="vbar"><span class="caption"></span><span class="count"></span></div>
</div>
<script>{SCRIPT}{live}</script>
</body>
</html>
"""


prefixes = releases.tag_prefixes()
outdir = pathlib.Path(out)
if SINGLE:
    page = build(SINGLE.id, SINGLE.name, "")
    outdir.mkdir(parents=True, exist_ok=True)
    (outdir / "index.html").write_text(page, encoding="utf-8")
    print(f"Wrote {outdir / 'index.html'} ({len(page) // 1024} KB)")
    sys.exit(0)
# Manuals made by hand as pages of their own, not built from the README: id -> the folder in this repository
# holding its index.html and pictures, copied to <out>/<id>/ as they are. The plug-in still has a THEMES entry:
# its section on the landing page and its walkthrough wear it.
HANDMADE = {"justex": "justex/manual"}
RELEASES = releases.all_releases(repo) if TOYS else None
for pid, name, folder in plugins:
    if pid in HANDMADE:
        src = root / HANDMADE[pid]
        if (src / "index.html").exists():
            shutil.copytree(src, outdir / pid, dirs_exist_ok=True)
            print(f"Copied {HANDMADE[pid]} to {outdir / pid} (made by hand)")
        continue
    if not (root / folder / "README.md").exists():
        continue
    page = build(pid, name, folder)
    (outdir / pid).mkdir(parents=True, exist_ok=True)
    for pdf in sorted((root / folder / "docs").glob("*.pdf")):   # the reference manual, and any PDF a README links
        shutil.copyfile(pdf, outdir / pid / pdf.name)
    (outdir / pid / "index.html").write_text(page, encoding="utf-8")
    print(f"Wrote {outdir / pid / 'index.html'} ({len(page) // 1024} KB)")
