#!/bin/sh
# Erzeugt verkabelung.svg, .png und .jpg (macOS: Chrome headless + sips).
set -e
cd "$(dirname "$0")"
python3 verkabelung.py
CHROME="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
"$CHROME" --headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=1 \
  --window-size=3200,1860 --screenshot="$PWD/verkabelung.png" "file://$PWD/verkabelung.svg" 2>/dev/null
sips -s format jpeg -s formatOptions 92 verkabelung.png --out verkabelung.jpg >/dev/null
echo "verkabelung.png und verkabelung.jpg erzeugt"
