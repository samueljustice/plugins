"""The overview videos on the landing page, one per plug-in that has one.

build.py asks this for each plug-in's player (block) and the files the players run from (write). Which plug-ins
have a video, and where it streams from, is in videos/videos.json: adding a video is one entry there and no new
code (docs/VIDEOS.md says how the files get to the streaming host). A plug-in with no entry shows nothing.

The player wears its plug-in's manual theme, as the explainers do. The stream is HLS; Safari plays it itself and
other browsers through hls.js (videos/hls.min.js, loaded only when somebody presses play). Where the stream
cannot be played, the player falls back to a plain .mp4.

VIDEO_DRAFTS=1 in the environment also shows entries marked "draft", for looking at before their files exist.
VIDEOS_JSON names another file to read instead of videos/videos.json, for trying a player against a test stream.
"""
import hashlib
import html
import json
import os
import pathlib

import explainers

HERE = pathlib.Path(__file__).resolve().parent
DIR = HERE / "videos"

_data = json.loads(pathlib.Path(os.environ.get("VIDEOS_JSON") or DIR / "videos.json").read_text(encoding="utf-8"))
BASE = _data.get("base", "")
DRAFTS = os.environ.get("VIDEO_DRAFTS") == "1"
VIDEOS = {pid: v for pid, v in _data.get("videos", {}).items() if DRAFTS or not v.get("draft")}

_ICONS = {
    "play": '<svg class="vp-i-play" viewBox="0 0 16 16" aria-hidden="true"><path d="M4 2.5v11l9.5-5.5z"/></svg>'
            '<svg class="vp-i-pause" viewBox="0 0 16 16" aria-hidden="true"><path d="M3.5 2.5h3.2v11H3.5zM9.3 2.5h3.2v11H9.3z"/></svg>',
    "mute": '<svg class="vp-i-sound" viewBox="0 0 16 16" aria-hidden="true"><path d="M2 6h2.6L8 3v10L4.6 10H2z"/><path class="vp-wave" d="M10.2 5.2a4 4 0 0 1 0 5.6M12 3.4a6.5 6.5 0 0 1 0 9.2" fill="none" stroke="currentColor" stroke-width="1.4" stroke-linecap="round"/><path class="vp-x" d="M10.4 6l3.6 4M14 6l-3.6 4" fill="none" stroke="currentColor" stroke-width="1.4" stroke-linecap="round"/></svg>',
    "full": '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M2.5 6V2.5H6M10 2.5h3.5V6M13.5 10v3.5H10M6 13.5H2.5V10" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="square"/></svg>',
}


def _url(value: str) -> str:
    return value if value.startswith(("https://", "http://", "/")) else BASE + value


def _hls_tag() -> str:
    return hashlib.sha1((DIR / "hls.min.js").read_bytes()).hexdigest()[:10]


def block(name: str) -> str:
    """The player for the plug-in with this display name ('' if it has no video)."""
    pid = explainers.IDS.get(name, "")
    v = VIDEOS.get(pid)
    if not v:
        return ""
    vid = v.get("id", "")
    stream = _url(v.get("stream") or vid + ".m3u8")
    poster = _url(v.get("poster") or vid + "_poster.jpg")
    fallback = _url(v.get("fallback") or vid + "_h264.mp4")
    title = v.get("title") or "Overview"
    label = f"{name}: {title}" if name.lower() not in title.lower() else title
    aspect = str(v.get("aspect", "16/9")).replace(" ", "")
    look = explainers.THEMES.get(pid, {}).get("vars", "")
    captions = v.get("captions") or []
    tracks = "".join(
        f'<track kind="captions" src="{html.escape(_url(c["src"]))}" srclang="{html.escape(c.get("lang", "en"))}" label="{html.escape(c.get("label", "English"))}">'
        for c in captions)
    # Captions come from another site, so the video has to ask for them (and itself) with CORS.
    cors = ' crossorigin="anonymous"' if captions else ""
    e = html.escape
    return f"""
    <figure class="vp vp-{pid}" data-vp data-stream="{e(stream)}" data-fallback="{e(fallback)}" data-hls="videos/hls.min.js?v={_hls_tag()}" style="{e(look)} --vp-aspect:{e(aspect)};">
      <figcaption class="vp-head"><span>{e(title)}</span></figcaption>
      <div class="vp-stage">
        <video controls playsinline preload="none" poster="{e(poster)}"{cors} aria-label="{e(label)}">
          <source src="{e(fallback)}" type="video/mp4">{tracks}
          <a href="{e(fallback)}">Download the video</a>
        </video>
        <button type="button" class="vp-big" aria-label="Play {e(label)}" hidden>{_ICONS['play']}</button>
        <p class="vp-note" role="status" hidden></p>
      </div>
      <div class="vp-deck" hidden>
        <button type="button" class="vp-key vp-play" aria-label="Play">{_ICONS['play']}</button>
        <span class="vp-led" aria-hidden="true"></span>
        <span class="vp-time" aria-hidden="true">0:00 / 0:00</span>
        <input class="vp-seek" type="range" min="0" max="1000" step="1" value="0" aria-label="Position" disabled>
        <button type="button" class="vp-key vp-cc" aria-label="Captions" aria-pressed="false"{'' if captions else ' hidden'}>CC</button>
        <button type="button" class="vp-key vp-mute" aria-label="Mute" aria-pressed="false">{_ICONS['mute']}</button>
        <input class="vp-vol" type="range" min="0" max="100" step="1" value="100" aria-label="Volume">
        <button type="button" class="vp-key vp-full" aria-label="Full screen">{_ICONS['full']}</button>
      </div>
    </figure>"""


def write(outdir: pathlib.Path) -> str:
    """Writes the players' files into the site and returns the tags that load them ('' when no plug-in has a video)."""
    if not VIDEOS:
        return ""
    css = (DIR / "video.css").read_text(encoding="utf-8")
    js = (DIR / "video.js").read_text(encoding="utf-8")
    dest = outdir / "videos"
    dest.mkdir(parents=True, exist_ok=True)
    (dest / "video.css").write_text(css, encoding="utf-8")
    (dest / "video.js").write_text(js, encoding="utf-8")
    for extra in ("hls.min.js", "hls.LICENSE.txt"):
        (dest / extra).write_bytes((DIR / extra).read_bytes())
    v = hashlib.sha1((css + js).encode()).hexdigest()[:10]   # a new address when they change, so no stale copy is used
    return f'<link rel="stylesheet" href="videos/video.css?v={v}">\n<script defer src="videos/video.js?v={v}"></script>\n'
