#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
web=${WEB_DIST:-$here/../../baresudoku-web/dist}
out=$here/build/site
[ -f "$web/index.html" ] || { echo "web dist yok: $web" >&2; exit 1; }
rm -rf "$out"
mkdir -p "$out/daily"
for f in index.html app.js weekly.json favicon.ico icon.svg icon-192.png icon-512.png; do cp "$web/$f" "$out/$f"; done
cp "$web/daily/index.html" "$out/daily/index.html"
count=1
for code in $(grep -oE '<option value="[^"]+"' "$web/index.html" | sed 's/.*="//;s/"//' | tr 'A-Z' 'a-z'); do
  [ "$code" = en ] && continue
  dir=$web/$code
  [ -f "$dir/index.html" ] && [ -f "$dir/daily/index.html" ] || { echo "$code eksik" >&2; exit 1; }
  mkdir -p "$out/$code/daily"
  cp "$dir/index.html" "$out/$code/index.html"
  cp "$dir/daily/index.html" "$out/$code/daily/index.html"
  count=$((count + 1))
done
echo "$count dil, $(du -sh "$out" | cut -f1)"
