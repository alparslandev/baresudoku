#!/bin/sh
set -e
cd "$(dirname "$0")/.."
WEB="${WEB:-../baresudoku-web}"
N="${1:-1000}"
OUT=build/parity
rm -rf "$OUT"
mkdir -p "$OUT/java"
javac -encoding UTF-8 -d "$OUT/java" android/src/com/baresudoku/Sudoku.java android/src/com/baresudoku/Variant.java android/test/Trace.java android/test/VariantTrace.java android/src/com/baresudoku/Explain.java android/src/com/baresudoku/ExplainTexts.java android/test/ExplainTrace.java
clang -std=c11 -Wall -Wextra -O2 -o "$OUT/trace" ios/Sudoku.c ios/test/trace.c
clang -std=c11 -Wall -Wextra -O2 -o "$OUT/variant" ios/Variant.c ios/test/variant_trace.c
clang -std=c11 -Wall -Wextra -O2 -o "$OUT/explain" ios/Sudoku.c ios/Explain.c ios/test/explain_trace.c -lz
VN=$(( N / 50 + 4 ))
java -cp "$OUT/java" com.baresudoku.VariantTrace "$VN" > "$OUT/vjava.txt"
"$OUT/variant" "$VN" > "$OUT/vc.txt"
if cmp -s "$OUT/vjava.txt" "$OUT/vc.txt"; then
  echo "PARITY: $(wc -l < "$OUT/vjava.txt" | tr -d ' ') varyant bulmacasi (kafesler ve ipucu yolu dahil), Java C ayni"
else
  echo "PARITY HATA: varyant, $OUT/vjava.txt vc.txt farkli"
  diff "$OUT/vjava.txt" "$OUT/vc.txt" | head -5
  exit 1
fi
CHAINS=27,28,29,30,31,32,33,34,35,36
for OFF in "" 37 37,38 "$CHAINS,37,38,39" "$CHAINS,37,38,39,40" "14,15,16,17,18,19,20,21,22,24,25,26,42,43,44,$CHAINS"; do
  bun scripts/parity.js "$WEB/src/engine.js" "$N" "$OUT/puzzles.txt" "$OFF" > "$OUT/js.txt"
  java -cp "$OUT/java" com.baresudoku.Trace "$OUT/puzzles.txt" "$OFF" > "$OUT/java.txt"
  "$OUT/trace" "$OUT/puzzles.txt" "$OFF" > "$OUT/c.txt"
  if cmp -s "$OUT/js.txt" "$OUT/java.txt" && cmp -s "$OUT/js.txt" "$OUT/c.txt"; then
    echo "PARITY: $(wc -l < "$OUT/puzzles.txt" | tr -d ' ') bulmaca, kapali teknikler [${OFF:-yok}], JS Java C ayni"
  else
    echo "PARITY HATA: kapali teknikler [${OFF:-yok}], $OUT/js.txt java.txt c.txt farkli"
    diff "$OUT/js.txt" "$OUT/java.txt" | head -5
    diff "$OUT/js.txt" "$OUT/c.txt" | head -5
    exit 1
  fi
done
RARE=2,3,4,5,6,7,8,9,10,13,14,15,17,19,20,22,24,25,26,27,28,29,30,31,33,34,36,37,38,39
explain_check() {
  bun scripts/explain-parity.js "$WEB" "$1" "$2" "$3" 150 > "$OUT/ejs.txt"
  java -cp "$OUT/java" com.baresudoku.ExplainTrace "$1" "$2" "$3" > "$OUT/ejava.txt"
  "$OUT/explain" "$1" "$2" "$3" > "$OUT/ec.txt"
  if cmp -s "$OUT/ejs.txt" "$OUT/ejava.txt" && cmp -s "$OUT/ejs.txt" "$OUT/ec.txt"; then
    echo "PARITY: aciklama, $(wc -l < "$1" | tr -d ' ') durum, $(grep -c '^S' "$OUT/ejs.txt") bolum, kapali teknikler [${2:-yok}], diller $4, JS Java C ayni"
  else
    echo "PARITY HATA: aciklama, kapali teknikler [${2:-yok}], $OUT/ejs.txt ejava.txt ec.txt farkli"
    diff "$OUT/ejs.txt" "$OUT/ejava.txt" | head -5
    diff "$OUT/ejs.txt" "$OUT/ec.txt" | head -5
    exit 1
  fi
}
bun scripts/explain-parity.js "$WEB" "$OUT/states.txt" "" en 150 > /dev/null
for OFF in "" 37 37,38 "$RARE"; do
  explain_check "$OUT/states.txt" "$OFF" en,tr en,tr
done
head -n 120 "$OUT/states.txt" > "$OUT/states120.txt"
ALL=$(bun -e "console.log(Object.keys(require('$(cd "$WEB" && pwd)/i18n/explain.json').languages).join(','))")
explain_check "$OUT/states120.txt" "" "$ALL" "$(echo "$ALL" | tr ',' '\n' | wc -l | tr -d ' ')"
