#!/bin/sh
set -e
cd "$(dirname "$0")"
OUT="${OUT:-build}"
CC=x86_64-w64-mingw32-gcc
CXX=x86_64-w64-mingw32-g++
UI="main prefs language theme canvas icons layout format daily stats save store timer board why menu input play selftest"
mkdir -p "$OUT"
git show "${TEXTS_REV:-HEAD}:ios/BoardView.h" > "$OUT/BoardView.h"
git show "${TEXTS_REV:-HEAD}:ios/Language.m" > "$OUT/Language.m"
git show "${TEXTS_REV:-HEAD}:ios/Theme.m" > "$OUT/Theme.m"
git show "${TEXTS_REV:-HEAD}:ios/Menu.m" > "$OUT/Menu.m"
{
  awk '/^enum \{ THEMES/,/S_LEADERBOARD \};/' "$OUT/BoardView.h"
  awk '/^static const uint32_t PALETTE_LIGHT/,/^static const float ENTERED_SHADE/' "$OUT/Theme.m"
  grep '^static const int VARIANT_ORDER' "$OUT/Menu.m"
  awk '/^static NSString \*const EN\[\]/,/^enum \{ TEXT_TOTAL/' "$OUT/Language.m" | sed -e 's/static NSString \*const/static const wchar_t *const/' -e 's/@"/L"/g'
  awk '/^static const unsigned char TEXT_SLOTS/,/\};$/' "$OUT/Language.m"
  git show "${TEXTS_REV:-HEAD}:ios/Texts.h"
} > "$OUT/win_texts.h"
for size in 16 20 24 32 40 48 64 256; do
  rsvg-convert -w $size -h $size ../ios/icon.svg -o "$OUT/icon-$size.png"
done
python3 -I icon.py "$OUT/app.ico" "$OUT"/icon-16.png "$OUT"/icon-20.png "$OUT"/icon-24.png "$OUT"/icon-32.png "$OUT"/icon-40.png "$OUT"/icon-48.png "$OUT"/icon-64.png "$OUT"/icon-256.png
cp app.manifest "$OUT/app.manifest"
cp app.rc "$OUT/app.rc"
x86_64-w64-mingw32-windres -I "$OUT" "$OUT/app.rc" -O coff -o "$OUT/app.res"
FLAGS="-Os -ffunction-sections -fno-asynchronous-unwind-tables -fno-unwind-tables -Wall -Wno-unused-parameter -I../ios -I$OUT $EXTRA"
for f in Sudoku Game Variant Explain; do
  $CC -std=c11 -D__USE_MINGW_ANSI_STDIO=1 -Wno-builtin-declaration-mismatch -include compat.h $FLAGS -c ../ios/$f.c -o "$OUT/$f.o"
done
$CC -std=c11 $FLAGS -c compat.c -o "$OUT/compat.o"
$CC -std=c11 $FLAGS -c inflate.c -o "$OUT/inflate.o"
$CC -std=c11 $FLAGS -c awake.c -o "$OUT/awake.o"
set --
for f in $UI; do
  $CXX -std=c++17 -municode -fno-exceptions -fno-rtti -flto=auto $FLAGS -c $f.cpp -o "$OUT/$f.o" &
  set -- "$@" "$!"
done
for job in "$@"; do wait "$job"; done
set --
for f in $UI; do set -- "$@" "$OUT/$f.o"; done
$CXX -municode -mwindows -static -s -Os -fno-asynchronous-unwind-tables -fno-unwind-tables -flto=auto $EXTRA -Wl,--gc-sections -o "$OUT/BareSudoku.exe" "$@" "$OUT/Sudoku.o" "$OUT/Game.o" "$OUT/Variant.o" "$OUT/Explain.o" "$OUT/compat.o" "$OUT/inflate.o" "$OUT/awake.o" "$OUT/app.res" \
  -lgdiplus -ldwrite -lwindowscodecs -ldwmapi -lshell32 -lole32 -luuid -lbcrypt -ladvapi32 -luser32 -lgdi32
printf 'exe: %s bayt\n' "$(wc -c < "$OUT/BareSudoku.exe" | tr -d ' ')"
