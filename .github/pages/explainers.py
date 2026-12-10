"""The step-by-step explainers on the landing page, one per plug-in.

build.py asks this for each plug-in's explainer (block), the fonts they need (fonts) and the two files they
run from (write). The words of every step are in explainers/explainers.json; the drawing of each
is explainers/<id>.js, on the small frame in explainers/core.js. Each explainer wears its plug-in's manual
theme, read from THEMES in manuals.py, so the two stay alike. A plug-in with no entry in the JSON, or no
scene file, simply has no explainer.
"""
import ast
import hashlib
import html
import json
import pathlib

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
DIR = HERE / "explainers"

DATA = json.loads((DIR / "explainers.json").read_text(encoding="utf-8"))


def _themes() -> dict:
    """THEMES from manuals.py, without running it (it is a script)."""
    tree = ast.parse((HERE / "manuals.py").read_text(encoding="utf-8"))
    env = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and len(node.targets) == 1 and getattr(node.targets[0], "id", "") in ("INTER", "THEMES"):
            exec(compile(ast.Module([node], []), "manuals.py", "exec"), env)
    return env.get("THEMES", {})


THEMES = _themes()

# Display name -> id, from the installer's list.
IDS = {}
for _line in (ROOT / "bundle/plugins.txt").read_text(encoding="utf-8").splitlines():
    if _line.strip() and not _line.startswith("#"):
        _f = _line.split("|")
        IDS[_f[2].strip()] = _f[0].strip()


def _has(pid: str) -> bool:
    return pid in DATA and (DIR / f"{pid}.js").exists()


def block(name: str) -> str:
    """The explainer for the plug-in with this display name ('' if it has none)."""
    pid = IDS.get(name, "")
    if not _has(pid):
        return ""
    theme = THEMES.get(pid, {})
    steps = DATA[pid]["steps"]
    items = "".join(f"<li><h3>{html.escape(title)}</h3><p>{html.escape(text)}</p></li>" for title, text in steps)
    dots = "".join(f'<button type="button" aria-label="Step {i + 1}: {html.escape(title)}"></button>' for i, (title, _t) in enumerate(steps))
    return f"""
    <div class="xp xp-{pid}" data-xp="{pid}" data-name="{html.escape(name)}" style="{html.escape(theme.get('vars', ''))}">
      <div class="xp-head">
        <span class="xp-where" aria-live="polite">Step 1 of {len(steps)}</span>
        <span class="xp-dots">{dots}</span>
        <span class="xp-nav"><button type="button" class="xp-b xp-prev">Back</button><button type="button" class="xp-b xp-next">Next</button></span>
      </div>
      <ol class="xp-steps">{items}</ol>
      <div class="xp-stage"></div>
      <div class="xp-foot">
        <div class="xp-controls"></div>
      </div>
    </div>"""


def fonts() -> list:
    """The Google Fonts families the explainers' themes use."""
    out = []
    for pid in DATA:
        if _has(pid):
            for f in THEMES.get(pid, {}).get("fonts", []):
                if f not in out:
                    out.append(f)
    return out


def write(outdir: pathlib.Path) -> str:
    """Writes explainers.css and explainers.js into the site and returns the tags that load them."""
    ids = [pid for pid in DATA if _has(pid)]
    if not ids:
        return ""
    css = (DIR / "explainers.css").read_text(encoding="utf-8")
    js = "\n".join((DIR / f).read_text(encoding="utf-8") for f in ["core.js"] + [f"{pid}.js" for pid in ids] + ["boot.js"])
    (outdir / "explainers.css").write_text(css, encoding="utf-8")
    (outdir / "explainers.js").write_text(js, encoding="utf-8")
    v = hashlib.sha1((css + js).encode()).hexdigest()[:10]   # a new address when they change, so no stale copy is used
    return f'<link rel="stylesheet" href="explainers.css?v={v}">\n<script defer src="explainers.js?v={v}"></script>'
