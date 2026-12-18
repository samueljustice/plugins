#!/usr/bin/env python3
"""Turns one plug-in manual (a README in Markdown) into an A4 PDF reference manual.

    python3 .github/pages/reference_pdf.py <manual.md> <out.pdf> --name "Roarschach" --version 1.3.3 \
        [--drop "The database"]...

The PDF has a title page (the name, "Reference manual", the version it describes, Samuel Justice and
sammyjplugins.com), a contents list with page numbers, then the manual. Plain black on white, for reading on
screen and for printing.

What it leaves out: the chapters for developers (Building, Releasing, Releases, Changes, Changelog, Version
History, and any named with --drop), badges, the contents list at the top of a README, and links that would go
stale (to releases, and to files in the repository); the words of such a link stay. Animated GIFs print as one
still frame.

Pictures are read from disk, never the network: a path in the manual is taken from the manual's own folder,
or, for a manual kept in <plug-in>/docs/ (reference-manual.md), from the plug-in's folder, as the README wrote
them. Large pictures are scaled down for the PDF (sips, macOS); GIF stills need ffmpeg.

The Markdown is rendered by GitHub (gh api markdown), as the manual pages are, and the PDF is printed by
headless Chrome (no window, a throwaway profile, no debugging port), twice: once to learn the page each
heading falls on, then again with those numbers in the contents list. Needs poppler's pdftotext.
"""
import argparse
import html
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

DROP = {"building", "releasing", "releases", "changes", "changelog", "version history"}
CHROME_PATHS = [
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    "/Applications/Chromium.app/Contents/MacOS/Chromium",
    "google-chrome", "chromium", "chromium-browser",
]
CONTENT_WIDTH_PX = 657   # A4 less 18 mm margins, in CSS pixels
README_COLUMN_PX = 900   # about how wide the README's own widths assume the page is
MAX_PICTURE_PX = 1800    # longest side of a picture in the PDF


def chrome() -> str:
    for c in [os.environ.get("CHROME", "")] + CHROME_PATHS:
        if c and (os.path.exists(c) or shutil.which(c)):
            return c
    sys.exit("reference_pdf.py: no Chrome found (set CHROME to its path)")


def drop_chapters(md: str, drop: set) -> str:
    """Leaves out each '## ' chapter whose title is in drop, up to the next '## ' (code fences respected)."""
    out, skipping, fence = [], False, False
    for line in md.splitlines(keepends=True):
        if line.lstrip().startswith("```"):
            fence = not fence
        if not fence and re.match(r"^##\s", line):
            skipping = line[3:].strip().lower() in drop
        if not skipping:
            out.append(line)
    return "".join(out)


def tidy_markdown(md: str) -> str:
    md = re.sub(r"\A<!--.*?-->\s*", "", md, flags=re.S)      # the frozen copy's note on its first line
    # Badges, linked or not.
    md = re.sub(r"\[!\[[^\]]*\]\(https://img\.shields\.io/[^)]*\)\]\([^)]*\)\s*", "", md)
    md = re.sub(r"!\[[^\]]*\]\(https://img\.shields\.io/[^)]*\)\s*", "", md)
    # A sentence that only points at the releases list or the changelog.
    md = re.sub(r"(?<![^\s])[^.\n]*\[[^\]]*\]\(https://github\.com/[^)]*/releases\?[^)]*\)[^.\n]*\.[ \t]*", "", md)
    md = re.sub(r"(?m)^[^\n]*\[[^\]]*\]\((?:\.\./)*CHANGELOG\.md\)[^\n]*\n?", "", md)
    return md


def render(md: str, work: pathlib.Path) -> str:
    req = work / "render.json"
    req.write_text(json.dumps({"text": md, "mode": "markdown"}), encoding="utf-8")
    return subprocess.run(["gh", "api", "markdown", "--input", str(req)], check=True,
                          capture_output=True, text=True).stdout


def picture_file(src: str, base: pathlib.Path, work: pathlib.Path, cache: dict) -> str:
    """The file:// address of a picture ready for print: a still for a GIF, scaled down if large."""
    if src in cache:
        return cache[src]
    path = (base / html.unescape(src)).resolve()
    if not path.is_file():
        sys.exit(f"reference_pdf.py: picture not found: {src} (looked in {base})")
    out = work / "pictures" / (re.sub(r"[^\w.-]", "_", src))
    out.parent.mkdir(exist_ok=True)
    if path.suffix.lower() == ".gif":
        out = out.with_suffix(".png")
        # The middle frame: animations here start and end quiet, the middle shows what they are about.
        frames = subprocess.run(["ffprobe", "-v", "error", "-count_packets", "-select_streams", "v:0", "-show_entries",
                                 "stream=nb_read_packets", "-of", "csv=p=0", str(path)],
                                capture_output=True, text=True).stdout.strip()
        middle = max(0, int(frames or "1") // 2)
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(path), "-vf", f"select=eq(n\\,{middle})",
                        "-frames:v", "1", str(out)], check=True)
    else:
        shutil.copyfile(path, out)
    dims = subprocess.run(["sips", "-g", "pixelWidth", "-g", "pixelHeight", str(out)], capture_output=True, text=True).stdout
    w, h = (int(x) for x in re.findall(r"pixel(?:Width|Height): (\d+)", dims)[:2])
    if max(w, h) > MAX_PICTURE_PX:
        subprocess.run(["sips", "-Z", str(MAX_PICTURE_PX), str(out)], check=True, capture_output=True)
    cache[src] = out.as_uri()
    return cache[src]


def build_html(doc: str, name: str, version: str, base: pathlib.Path, work: pathlib.Path,
               pages: dict | None) -> tuple[str, list]:
    # GitHub's headings: <div class="markdown-heading"><hN ...>text</hN><a id="user-content-slug" ...>...</a></div>
    def heading(m):
        return f'<h{m.group(1)} id="{m.group(3)}">{m.group(2)}</h{m.group(1)}>'
    doc = re.sub(r'<div class="markdown-heading"[^>]*>\s*<h([1-6])[^>]*>(.*?)</h\1>\s*<a id="user-content-([^"]*)"[^>]*>.*?</a>\s*</div>',
                 heading, doc, flags=re.S)
    doc = re.sub(r'\bid="user-content-', 'id="', doc)
    doc = re.sub(r"<h1[^>]*>.*?</h1>", "", doc, count=1, flags=re.S)   # the title page has the name
    doc = re.sub(r"</?markdown-accessiblity-table[^>]*>", "", doc)
    doc = doc.replace("<details>", "<details open>")

    # A contents list at the top of the README: the PDF has its own.
    first_h2 = doc.find("<h2")
    lead = doc if first_h2 < 0 else doc[:first_h2]
    for m in re.finditer(r"<ul>(?:(?!<ul>).|<ul>(?:(?!</ul>).)*</ul>)*?</ul>", lead, re.S):
        items, anchors = len(re.findall(r"<li>", m.group(0))), len(re.findall(r'<a href="#', m.group(0)))
        if items >= 3 and items == anchors:
            doc = doc.replace(m.group(0), "", 1)
            break

    # Pictures are not links in print.
    doc = re.sub(r'<a\b[^>]*>\s*(<img\b[^>]*>)\s*</a>', r"\1", doc)

    # Links: within the manual, and to other sites, stay; releases and files in the repository go stale.
    def link(m):
        href = html.unescape(m.group(2))
        if href.startswith("#") or (re.match(r"^(?:https?:|mailto:)", href)
                                    and not re.search(r"github\.com/samueljustice/plugins/(?:releases|blob|tree)", href)):
            return m.group(0)
        return m.group(3)
    doc = re.sub(r'<a\b([^>]*?)\bhref="([^"]*)"[^>]*>(.*?)</a>', link, doc, flags=re.S)

    cache = {}

    def picture(m):
        tag, src = m.group(0), html.unescape(m.group(1))
        if re.match(r"^(?:[a-z][a-z0-9+.-]*:|//)", src):
            return ""   # nothing from the network
        uri = picture_file(src, base, work, cache)
        width = re.search(r'\bwidth="(\d+)"', tag)
        style = ""
        if width:
            px = round(int(width.group(1)) * CONTENT_WIDTH_PX / README_COLUMN_PX)
            style = f' style="width:{min(px, CONTENT_WIDTH_PX)}px"'
        alt = re.search(r'\balt="([^"]*)"', tag)
        return f'<img src="{uri}" alt="{alt.group(1) if alt else ""}"{style}>'
    doc = re.sub(r'<img\b[^>]*?\bsrc="([^"]*)"[^>]*>', picture, doc)
    doc = re.sub(r"<p>\s*</p>", "", doc)

    # A paragraph that is only pictures is a figure: never split, never left behind its heading.
    doc = re.sub(r'<p( align="center")?>((?:\s*<img\b[^>]*>\s*)+)</p>', r'<p class="fig">\2</p>', doc)

    # A paragraph that is only bold words is a small heading.
    doc = re.sub(r"<p>(<strong>(?:(?!</?p>).)*?</strong>)</p>", r'<p class="bh">\1</p>', doc, flags=re.S)
    doc = re.sub(r'(<p class="bh">(?:(?!</p>).)*</p>)\s*(<p\b[^>]*>(?:(?!</p>).)*</p>)', r'<div class="keep">\1\2</div>', doc, flags=re.S)

    # A heading keeps the paragraph after it on its page.
    doc = re.sub(r"(<h([2-4]) id=\"[^\"]*\">(?:(?!</h[2-4]>).)*</h\2>)\s*(<p\b[^>]*>(?:(?!</p>).)*</p>)", r'<div class="keep">\1\3</div>', doc, flags=re.S)

    # Contents: chapters and their sections, with the page each starts on.
    heads = re.findall(r'<h([23]) id="([^"]*)">(.*?)</h\1>', doc, re.S)
    rows = []
    for n, (level, anchor, text) in enumerate(heads):
        label = html.escape(html.unescape(re.sub(r"<[^>]+>", "", text)).strip())
        page = str(pages.get(anchor, "")) if pages else "000"
        rows.append(f'<li class="l{level}"><a href="#{anchor}"><span class="t">{label}</span>'
                    f'<span class="p">{page}</span></a></li>')
    # The first pass marks each heading so its page can be found in the PDF's text.
    if pages is None:
        for n, (level, anchor, text) in enumerate(heads):
            doc = doc.replace(f'<h{level} id="{anchor}">', f'<h{level} id="{anchor}"><span class="mk">QQH{n}QQ</span>', 1)

    title = html.escape(name)
    page = f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>{title}: reference manual</title>
<style>
  @page {{ size: A4; margin: 18mm 18mm 20mm;
    @bottom-left {{ content: "{title} reference manual"; font: 8pt/1 "Helvetica Neue", Helvetica, Arial, sans-serif; color: #666; }}
    @bottom-right {{ content: counter(page); font: 8pt/1 "Helvetica Neue", Helvetica, Arial, sans-serif; color: #666; }} }}
  @page :first {{ @bottom-left {{ content: none; }} @bottom-right {{ content: none; }} }}
  * {{ box-sizing: border-box; }}
  html {{ -webkit-print-color-adjust: exact; print-color-adjust: exact; }}
  body {{ margin: 0; color: #111; font: 10pt/1.5 Charter, "Iowan Old Style", Georgia, serif; }}
  h1, h2, h3, h4, h5, .cover, .contents, th {{ font-family: "Helvetica Neue", Helvetica, Arial, sans-serif; }}
  a {{ color: inherit; text-decoration: none; border-bottom: .5pt solid #999; }}
  .mk {{ font-size: 1px; color: #fff; }}

  .cover {{ height: 255mm; display: flex; flex-direction: column; justify-content: center; break-after: page; }}
  .cover h1 {{ margin: 0; font-size: 44pt; line-height: 1.05; font-weight: 700; letter-spacing: -.01em; }}
  .cover .kind {{ margin: 10pt 0 0; font-size: 18pt; font-weight: 300; }}
  .cover .ver {{ margin: 28pt 0 0; font-size: 11pt; color: #444; }}
  .cover .by {{ margin: auto 0 0; padding-top: 10pt; border-top: 1pt solid #111; font-size: 11pt; display: flex; justify-content: space-between; }}

  .contents {{ break-after: page; }}
  .contents h2 {{ break-before: auto; }}
  .contents ol {{ list-style: none; margin: 0; padding: 0; font-size: 9.5pt; }}
  .contents li.l2 {{ margin-top: 6pt; font-weight: 600; }}
  .contents li.l3 {{ margin-left: 14pt; font-weight: 400; }}
  .contents a {{ display: flex; border: 0; padding: 1.2pt 0; }}
  .contents .t {{ flex: 0 1 auto; }}
  .contents a::after {{ content: ""; order: 1; flex: 1 1 auto; margin: 0 4pt .3em; border-bottom: .5pt dotted #aaa; }}
  .contents .p {{ order: 2; flex: 0 0 auto; font-variant-numeric: tabular-nums; }}

  h2 {{ margin: 26pt 0 12pt; padding-bottom: 6pt; border-bottom: 1.2pt solid #111; font-size: 20pt; line-height: 1.15; }}
  h3 {{ margin: 18pt 0 6pt; font-size: 13pt; line-height: 1.25; }}
  h4 {{ margin: 14pt 0 4pt; font-size: 10.5pt; }}
  h2, h3, h4 {{ break-after: avoid; break-inside: avoid; }}
  h2::after {{ content: ""; display: block; height: 60mm; margin-bottom: -60mm; }}
  main > :first-child, main > .keep:first-child h2 {{ margin-top: 0; }}
  p.bh {{ margin: 10pt 0 4pt; break-after: avoid; break-inside: avoid; }}
  h3::after, h4::after, p.bh::after {{ content: ""; display: block; height: 30mm; margin-bottom: -30mm; }}
  .keep {{ break-inside: avoid; }}
  p, ul, ol, table, pre, blockquote {{ margin: 0 0 7pt; }}
  p, li {{ orphans: 3; widows: 3; }}
  ul, ol {{ padding-left: 16pt; }}
  li {{ margin: 2pt 0; }}
  code, kbd {{ font: 8.6pt/1.3 Menlo, Consolas, monospace; background: #f2f2f2; padding: 0 2pt; border-radius: 2pt; overflow-wrap: anywhere; }}
  pre {{ background: #f2f2f2; padding: 6pt 8pt; white-space: pre-wrap; break-inside: avoid; }}
  pre code {{ background: none; padding: 0; }}
  blockquote {{ margin-left: 0; padding-left: 10pt; border-left: 2pt solid #bbb; color: #333; }}
  hr {{ border: 0; border-top: .5pt solid #bbb; margin: 12pt 0; }}

  table {{ width: 100%; border-collapse: collapse; font-size: 8.6pt; line-height: 1.4; }}
  thead {{ display: table-header-group; }}
  tr {{ break-inside: avoid; }}
  th, td {{ text-align: left; vertical-align: top; padding: 3pt 6pt 3pt 0; border-bottom: .5pt solid #ccc; overflow-wrap: break-word; }}
  td code {{ overflow-wrap: break-word; }}
  th {{ border-bottom: 1pt solid #111; font-weight: 600; }}
  td:first-child {{ min-width: 22mm; }}

  img {{ max-width: 100%; height: auto; max-height: 200mm; object-fit: contain; object-position: left top;
        vertical-align: top; border: .5pt solid #ccc; break-inside: avoid; }}
  p.fig {{ break-inside: avoid; display: flex; flex-wrap: wrap; gap: 6pt; align-items: flex-start; margin: 4pt 0 10pt; }}
  p[align="center"] {{ text-align: left; }}
  td img {{ max-height: 40mm; }}
</style></head>
<body>
<section class="cover">
  <h1>{title}</h1>
  <p class="kind">Reference manual</p>
  <p class="ver">{f"Describes version {html.escape(version)}" if version else ""}</p>
  <p class="by"><span>Samuel Justice</span><span>sammyjplugins.com</span></p>
</section>
<section class="contents"><h2 id="contents">Contents</h2><ol>{"".join(rows)}</ol></section>
<main>
{doc}
</main>
</body></html>
"""
    return page, heads


def print_pdf(page_html: pathlib.Path, out: pathlib.Path) -> None:
    profile = tempfile.mkdtemp(prefix="reference-pdf-chrome-")
    try:
        subprocess.run([chrome(), "--headless", "--disable-gpu", "--no-first-run", "--no-default-browser-check",
                        "--disable-extensions", "--allow-file-access-from-files", f"--user-data-dir={profile}",
                        "--no-pdf-header-footer", "--generate-pdf-document-outline",
                        f"--print-to-pdf={out}", page_html.as_uri()],
                       check=True, capture_output=True, timeout=600)
    finally:
        shutil.rmtree(profile, ignore_errors=True)
    if not out.exists():
        sys.exit("reference_pdf.py: Chrome wrote no PDF")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("markdown"); ap.add_argument("out")
    ap.add_argument("--name", required=True); ap.add_argument("--version", default="")
    ap.add_argument("--drop", action="append", default=[], help="another chapter to leave out, by its title")
    ap.add_argument("--keep-html", help="also write the HTML printed, to this path (for checking)")
    a = ap.parse_args()

    src = pathlib.Path(a.markdown).resolve()
    base = src.parent.parent if src.parent.name == "docs" else src.parent
    out = pathlib.Path(a.out).resolve()
    work = pathlib.Path(tempfile.mkdtemp(prefix="reference-pdf-"))
    try:
        md = drop_chapters(src.read_text(encoding="utf-8"), DROP | {d.lower() for d in a.drop})
        doc = render(tidy_markdown(md), work)

        page, heads = build_html(doc, a.name, a.version, base, work, None)
        (work / "pass1.html").write_text(page, encoding="utf-8")
        print_pdf(work / "pass1.html", work / "pass1.pdf")
        text = subprocess.run(["pdftotext", str(work / "pass1.pdf"), "-"], check=True, capture_output=True, text=True).stdout
        pages = {}
        for number, sheet in enumerate(text.split("\f"), start=1):
            for n in re.findall(r"QQH(\d+)QQ", sheet):
                pages.setdefault(heads[int(n)][1], number)
        missing = [h[1] for h in heads if h[1] not in pages]
        if missing:
            print(f"reference_pdf.py: no page found for {missing}", file=sys.stderr)

        page, _ = build_html(doc, a.name, a.version, base, work, pages)
        (work / "pass2.html").write_text(page, encoding="utf-8")
        out.parent.mkdir(parents=True, exist_ok=True)
        print_pdf(work / "pass2.html", out)
        if a.keep_html:
            shutil.copyfile(work / "pass2.html", a.keep_html)
        info = subprocess.run(["pdfinfo", str(out)], capture_output=True, text=True).stdout
        count = re.search(r"Pages:\s+(\d+)", info)
        print(f"Wrote {out} ({count.group(1) if count else '?'} pages, {out.stat().st_size / 1e6:.1f} MB)")
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
