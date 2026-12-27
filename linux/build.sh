#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${OUT:-$here/build}
cc=${CC:-cc}
mkdir -p "$out/obj"
sh "$here/texts.sh" "$out/linux_texts.h"
flags="-std=gnu11 -O2 -Wall -Wno-unused-parameter ${CFLAGS:-}"
libs=$(pkg-config --cflags --libs libadwaita-1 gtk4)
for f in Sudoku Game Variant Explain; do
  $cc $flags -Wno-builtin-declaration-mismatch -c "$here/../ios/$f.c" -o "$out/obj/$f.o"
done
set --
for f in "$here"/src/*.c; do
  name=$(basename "$f" .c)
  $cc $flags -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -I"$here/../ios" -I"$out" $(pkg-config --cflags libadwaita-1 gtk4) -c "$f" -o "$out/obj/$name.o"
  set -- "$@" "$out/obj/$name.o"
done
$cc ${LDFLAGS:-} -o "$out/baresudoku" "$@" "$out/obj/Sudoku.o" "$out/obj/Game.o" "$out/obj/Variant.o" "$out/obj/Explain.o" $libs -lm
