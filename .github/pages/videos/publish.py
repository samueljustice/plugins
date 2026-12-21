#!/usr/bin/env python3
"""Puts a plug-in's overview video on the streaming host, ready for an entry in videos.json.

    VIDEO_BUCKET=<the streaming bucket> .github/pages/videos/publish.py <plug-in id> <video file> [name] [poster second]

    name            the stream's file name without an extension (default: overview)
    poster second   which moment of the video becomes the poster picture (default: 3)

It makes a poster (.jpg) and an H.264 copy (.mp4, for browsers that cannot play the stream) with ffmpeg, shows
what it is about to upload and start, and waits for "yes". Then it uploads the three files, starts a
MediaConvert job from the existing job template, waits for it and checks that the stream answers.

The AWS command line must be signed in to the account that holds the bucket. Nothing about the account is kept
in this repository: the bucket comes from VIDEO_BUCKET and the role is looked up.

    VIDEO_BUCKET     the streaming bucket (required)
    VIDEO_REGION     its region, where MediaConvert runs too (default eu-north-1)
    VIDEO_TEMPLATE   the MediaConvert job template (default 260630_StereoOnly: one stereo track)
    VIDEO_ROLE_NAME  the IAM role MediaConvert runs as (default MediaConvert_Default_Role)

The job costs money and what it makes is public. docs/VIDEOS.md has the whole procedure.
"""
import json
import os
import pathlib
import subprocess
import sys
import tempfile
import time
import urllib.request

HERE = pathlib.Path(__file__).resolve().parent
PREFIX = "mediaconvert/public"   # everything under this is public on the streaming host
SITE = "sammyjplugins"           # this site's folder under it


def run(*cmd: str) -> str:
    return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout


def aws(*args: str):
    out = run("aws", *args, "--output", "json")
    return json.loads(out) if out.strip() else None


def main() -> int:
    if len(sys.argv) < 3 or sys.argv[1] in ("-h", "--help"):
        print(__doc__)
        return 2
    pid, source = sys.argv[1], pathlib.Path(sys.argv[2]).expanduser()
    name = sys.argv[3] if len(sys.argv) > 3 else "overview"
    poster_at = sys.argv[4] if len(sys.argv) > 4 else "3"
    bucket = os.environ.get("VIDEO_BUCKET")
    region = os.environ.get("VIDEO_REGION", "eu-north-1")
    template = os.environ.get("VIDEO_TEMPLATE", "260630_StereoOnly")
    role_name = os.environ.get("VIDEO_ROLE_NAME", "MediaConvert_Default_Role")
    if not bucket:
        print("Set VIDEO_BUCKET to the streaming bucket.", file=sys.stderr)
        return 2
    if not source.is_file():
        print(f"No such file: {source}", file=sys.stderr)
        return 2
    if not all(c.isalnum() or c in "-_" for c in pid + name):
        print("The plug-in id and the name may hold letters, digits, - and _ only.", file=sys.stderr)
        return 2

    base = json.loads((HERE / "videos.json").read_text(encoding="utf-8"))["base"]
    folder = f"{PREFIX}/{SITE}/{pid}"
    original = f"{PREFIX}/original/{SITE}/{pid}/{name}{source.suffix.lower()}"
    destination = f"s3://{bucket}/{folder}/{name}"

    probe = json.loads(run("ffprobe", "-v", "error", "-show_entries", "format=duration:stream=codec_type,codec_name,width,height,channels",
                           "-of", "json", str(source)))
    kinds = {s["codec_type"]: s for s in probe["streams"]}
    if "video" not in kinds or "audio" not in kinds:
        print("The file needs one video and one audio stream (the job template expects sound).", file=sys.stderr)
        return 2
    seconds = float(probe["format"]["duration"])

    work = pathlib.Path(tempfile.mkdtemp(prefix="video-"))
    poster, h264 = work / f"{name}_poster.jpg", work / f"{name}_h264.mp4"
    print("Making the poster and the H.264 copy...")
    run("ffmpeg", "-nostdin", "-v", "error", "-y", "-ss", poster_at, "-i", str(source), "-frames:v", "1",
        "-vf", "scale='min(1920,iw)':-2", "-q:v", "3", str(poster))
    run("ffmpeg", "-nostdin", "-v", "error", "-y", "-i", str(source), "-vf", "scale='min(1920,iw)':-2", "-c:v", "libx264", "-preset", "slow", "-crf", "22",
        "-pix_fmt", "yuv420p", "-profile:v", "high", "-c:a", "aac", "-b:a", "160k", "-ac", "2", "-movflags", "+faststart", str(h264))

    v = kinds["video"]
    print(f"""
Source      {source}  ({v['width']}x{v['height']} {v['codec_name']}, {seconds:.0f} s, {source.stat().st_size / 1e6:.0f} MB)
Uploads     s3://{bucket}/{original}
            s3://{bucket}/{folder}/{poster.name}  ({poster.stat().st_size / 1e3:.0f} KB; look at it first: {poster})
            s3://{bucket}/{folder}/{h264.name}  ({h264.stat().st_size / 1e6:.0f} MB)
Job         MediaConvert in {region}, template {template}, writing {destination}.m3u8 and its parts
Public at   {base}{pid}/{name}.m3u8

The job is charged for, and everything above becomes public. When the job finishes, the streaming account's
own automation also copies the folder to the other regions and makes a short preview clip.""")
    if input('Type "yes" to upload and start the job: ').strip().lower() != "yes":
        print(f"Nothing uploaded. The poster and the H.264 copy are in {work}")
        return 1

    run("aws", "s3", "cp", str(source), f"s3://{bucket}/{original}", "--region", region)
    run("aws", "s3", "cp", str(poster), f"s3://{bucket}/{folder}/{poster.name}", "--region", region, "--content-type", "image/jpeg")
    run("aws", "s3", "cp", str(h264), f"s3://{bucket}/{folder}/{h264.name}", "--region", region, "--content-type", "video/mp4")
    print("Uploaded.")

    # As the MediaConvert console does it: the template's own settings, with the input and the destination filled in.
    settings = aws("mediaconvert", "get-job-template", "--region", region, "--name", template)["JobTemplate"]["Settings"]
    settings["Inputs"][0]["FileInput"] = f"s3://{bucket}/{original}"
    group = settings["OutputGroups"][0]["OutputGroupSettings"]
    kind = next(k for k in group if k.endswith("GroupSettings"))
    group[kind]["Destination"] = destination
    role = aws("iam", "get-role", "--role-name", role_name)["Role"]["Arn"]
    job = aws("mediaconvert", "create-job", "--region", region, "--job-template", template, "--role", role,
              "--settings", json.dumps(settings), "--user-metadata", json.dumps({"site": SITE, "plugin": pid}))["Job"]
    print(f"Job {job['Id']} started.")
    while True:
        time.sleep(15)
        state = aws("mediaconvert", "get-job", "--region", region, "--id", job["Id"])["Job"]
        print(f"  {state['Status']} {state.get('JobPercentComplete', '')}")
        if state["Status"] in ("COMPLETE", "ERROR", "CANCELED"):
            break
    if state["Status"] != "COMPLETE":
        print(f"The job did not finish: {state.get('ErrorMessage', state['Status'])}", file=sys.stderr)
        return 1

    for path in (f"{name}.m3u8", poster.name, h264.name):
        url = f"{base}{pid}/{path}"
        try:
            with urllib.request.urlopen(urllib.request.Request(url, method="HEAD"), timeout=30) as r:
                print(f"  {r.status} {url}")
        except Exception as e:   # the copies to other regions can take a minute
            print(f"  not answering yet ({e}): {url}")
    print(f"""
Done. Job {job['Id']}. The entry for videos.json ("videos"):

    "{pid}": {{ "id": "{pid}/{name}", "title": "Overview" }}
""")
    return 0


if __name__ == "__main__":
    sys.exit(main())
