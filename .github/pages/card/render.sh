#!/bin/sh
# Renders card.html to .github/pages/static/preview.png (1200 x 630), the picture shown when the site's link is
# shared. Needs Google Chrome; set CHROME to its path if it is somewhere else.
set -e
here="$(cd "$(dirname "$0")" && pwd)"
chrome="${CHROME:-/Applications/Google Chrome.app/Contents/MacOS/Google Chrome}"
mkdir -p "$here/../static"
"$chrome" --headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=1 --window-size=1200,630 \
  --virtual-time-budget=8000 --screenshot="$here/../static/preview.png" "file://$here/card.html"
