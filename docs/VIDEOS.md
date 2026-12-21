# Overview videos on the site

A plug-in's section on the landing page (https://sammyjplugins.com/) can carry an overview video. It sits directly under the plug-in's picture and walkthrough, in a player that wears the plug-in's manual theme (the `THEMES` entry in `.github/pages/manuals.py`), so it needs no styling of its own.

Adding one is three steps: make the files, put them on the streaming host, add one entry. No code changes.

## What the player needs

For a video with the id `<plug-in id>/<name>` (for example `justex/overview`) the player expects three addresses under the `base` in `.github/pages/videos/videos.json`:

| File | What it is |
| --- | --- |
| `<name>.m3u8` | the HLS stream (with its parts beside it), made by MediaConvert |
| `<name>_poster.jpg` | the picture shown before play is pressed |
| `<name>_h264.mp4` | a plain H.264 copy, played where the stream cannot be |

The streams are H.265, which not every browser plays (Chrome on Linux and older Firefox do not). The player tries the stream first and moves to the `.mp4` by itself if it fails, so always upload the `.mp4`.

## 1. Export the video

One video stream and one stereo audio stream, `.mp4` or `.mov`, 1080p or larger. Captions, if any, as a WebVTT file (`.vtt`).

## 2. Upload it and make the stream

`.github/pages/videos/publish.py` does this in one go. It needs `ffmpeg` and the AWS command line signed in to the account that holds the streaming bucket. The bucket's name is not kept in this repository; Sam has it.

```bash
VIDEO_BUCKET=<the streaming bucket> .github/pages/videos/publish.py justex ~/Desktop/justex-overview.mp4
```

It makes the poster and the H.264 copy, lists what it will upload and where, and waits for `yes`. Then it:

1. uploads the source to `mediaconvert/public/original/sammyjplugins/<id>/<name>.mp4`,
2. uploads the poster and the H.264 copy to `mediaconvert/public/sammyjplugins/<id>/`,
3. starts a MediaConvert job from the job template `260630_StereoOnly` (the one the existing videos with sound use), writing the stream to the same folder,
4. waits for the job and checks that the three addresses answer.

Things to know before saying yes:

- The job is charged for, and everything under `mediaconvert/public/` is public as soon as it is uploaded.
- When any job finishes, the streaming account's own automation copies the whole output folder to the other regions' buckets, makes a 5 second `<name>_preview.mp4`, adds a row to its spreadsheet and sends Sam a message. That is why each plug-in has a folder of its own, and why the poster and the `.mp4` go up before the job starts.
- Optional arguments: a name other than `overview`, and the second of the video to use as the poster (default 3). Look at the poster it prints the path of before saying yes.
- To replace a video, run it again with the same name. The CDN may serve the old files for a while.

To do it by hand instead: upload the three kinds of file to the same places, and in the MediaConvert console start a job from the template with the source as input and `s3://<bucket>/mediaconvert/public/sammyjplugins/<id>/<name>` as the destination.

Captions: upload the `.vtt` beside the stream by hand (`aws s3 cp captions.vtt s3://<bucket>/mediaconvert/public/sammyjplugins/<id>/<name>_en.vtt --content-type text/vtt`) before the job starts, so it is copied to the other regions with the rest.

## 3. Add the entry

In `.github/pages/videos/videos.json`, under `"videos"`, keyed by the plug-in's id (the first field of its line in `bundle/plugins.txt`):

```json
"justex": { "id": "justex/overview", "title": "Overview" }
```

Optional fields:

- `"captions": [{ "src": "justex/overview_en.vtt", "lang": "en", "label": "English" }]` adds a CC key.
- `"aspect": "16/9"` if the video is another shape.
- `"stream"`, `"poster"`, `"fallback"` name those addresses outright when they do not follow the pattern.
- `"draft": true` keeps the video off the published site (for an entry whose files are not uploaded yet).

A plug-in with no entry shows nothing.

## Look at it before it is published

```bash
VIDEO_DRAFTS=1 .github/pages/preview.sh 8791
```

builds the site with draft entries shown and serves it at http://localhost:8791. Press play, drag the position, try a phone width. `VIDEOS_JSON=<file>` reads another file in place of `videos.json`, for trying the player against a stream that already exists.

## How it is built

- `.github/pages/videos.py` writes the player's markup (`block`) and copies its files into the site (`write`); `build.py` calls both.
- `.github/pages/videos/video.css` and `video.js` are the player. Nothing is fetched until play is pressed, and it never starts by itself.
- Safari plays HLS itself. Other browsers use hls.js (`videos/hls.min.js`, version 1.7.1, Apache 2.0 licence in `hls.LICENSE.txt`), loaded on the first press of play.
- With JavaScript off, the browser's own controls show and play the `.mp4`.
