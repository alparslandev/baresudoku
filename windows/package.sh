#!/bin/sh
set -e
cd "$(dirname "$0")"
OUT="${OUT:-build}"
[ -f identity.env ] && . ./identity.env
NAME="${MSIX_NAME:-BareSudoku.Unreserved}"
PUBLISHER="${MSIX_PUBLISHER:-CN=Unreserved}"
PUBLISHER_NAME="${MSIX_PUBLISHER_NAME:-Bare Sudoku}"
SHORT="$(/usr/libexec/PlistBuddy -c 'Print CFBundleShortVersionString' ../ios/Info.plist)"
VERSION="$SHORT.${MSIX_BUILD:-0}.0"
LANGUAGES="en-us tr az-latn de fr es pt it nl pl cs sk hu ro el sv da nb fi ru uk bg sr-Latn hr ar fa he hi bn id ms vi th ja ko zh-Hans zh-Hant ur ta te fil ca sl lt lv ky-cyrl kk uz-latn tk-latn tt-cyrl ug-arab az-arab et"
OUT="$OUT" ./build.sh
STAGE="$OUT/msix"
rm -rf "$STAGE"
mkdir -p "$STAGE/Assets"
cp "$OUT/BareSudoku.exe" "$STAGE/BareSudoku.exe"
rsvg-convert -w 50 -h 50 ../ios/icon.svg -o "$STAGE/Assets/StoreLogo.png"
rsvg-convert -w 44 -h 44 ../ios/icon.svg -o "$STAGE/Assets/Square44x44Logo.png"
rsvg-convert -w 150 -h 150 ../ios/icon.svg -o "$STAGE/Assets/Square150x150Logo.png"
RESOURCES="$(for code in $LANGUAGES; do printf '    <Resource Language="%s"/>\\n' "$code"; done)"
sed -e "s|@NAME@|$NAME|" -e "s|@PUBLISHER@|$PUBLISHER|" -e "s|@PUBLISHER_NAME@|$PUBLISHER_NAME|" -e "s|@VERSION@|$VERSION|" \
  -e "s|@LANGUAGES@|$RESOURCES|" AppxManifest.xml > "$STAGE/AppxManifest.xml"
python3 -I msix.py "$STAGE" "$OUT/BareSudoku-$VERSION.msix"
printf 'paket: %s (%s, %s)\n' "$OUT/BareSudoku-$VERSION.msix" "$NAME" "$PUBLISHER"
