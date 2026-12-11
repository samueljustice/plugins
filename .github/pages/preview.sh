#!/bin/bash
# Builds the website into build/site, as the Pages workflow does, for looking at before it is published.
#
#   .github/pages/preview.sh          build it
#   .github/pages/preview.sh 8791     build it, then serve it at http://localhost:8791
#
# GitHub renders the READMEs (through gh), and the renderings are kept in build/pages-cache between runs.
set -euo pipefail
cd "$(dirname "$0")/../.."
repo=samueljustice/plugins
cache=build/pages-cache
mkdir -p "$cache" build/site
key=$(shasum README.md | cut -c1-12)
[ -s "$cache/readme-$key.html" ] || gh api markdown -f mode=markdown -f text="$(cat README.md)" > "$cache/readme-$key.html"
export GH_TOKEN="${GH_TOKEN:-$(gh auth token 2>/dev/null || true)}"
python3 .github/pages/build.py "$cache/readme-$key.html" build/site "$repo"
MANUAL_CACHE="$cache/manuals" python3 .github/pages/manuals.py build/site "$repo"
if [ -d .github/pages/static ]; then cp -R .github/pages/static/. build/site/; fi
if [ -n "${1:-}" ]; then exec python3 -m http.server "${PORT:-$1}" --bind 127.0.0.1 --directory build/site; fi
