#!/bin/sh
set -e
cd "$(dirname "$0")"
export TZ=UTC LC_ALL=C
SDK="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
BT="$SDK/build-tools/36.0.0"
JAR="$SDK/platforms/android-36/android.jar"
if [ -f "$HOME/.baresudoku/release.jks" ]; then
  KS="$HOME/.baresudoku/release.jks"
  ALIAS=baresudoku
  PW=$(cat "$HOME/.baresudoku/password")
elif [ -f "$HOME/.android/debug.keystore" ]; then
  KS="$HOME/.android/debug.keystore"
  ALIAS=androiddebugkey
  PW=android
fi
MANIFEST="${MANIFEST:-AndroidManifest.xml}"
MINAPI="${MINAPI:-26}"
OUT="${OUT:-build}"
rm -rf "$OUT"
mkdir -p "$OUT/classes" "$OUT/dex"
"$BT/aapt2" compile --dir res -o "$OUT/res.zip"
"$BT/aapt2" link -o "$OUT/linked.apk" -A assets -I "$JAR" --manifest "$MANIFEST" --proguard "$OUT/aapt.pro" "$OUT/res.zip"
"$BT/aapt2" optimize -o "$OUT/optimized.apk" --shorten-resource-paths --collapse-resource-names "$OUT/linked.apk"
javac -encoding UTF-8 -source 8 -target 8 -Xlint:-options -bootclasspath "$JAR" -d "$OUT/classes" $(find src -name '*.java' | sort)
java -cp "$BT/lib/d8.jar" com.android.tools.r8.R8 --release --min-api "$MINAPI" --lib "$JAR" --pg-conf proguard.pro --pg-conf "$OUT/aapt.pro" --output "$OUT/dex" $(find "$OUT/classes" -name '*.class' | sort)
cp "$OUT/optimized.apk" "$OUT/unaligned.apk"
python3 - "$OUT/unaligned.apk" "$OUT/dex/classes.dex" <<'PY'
import sys, zipfile
apk, dex = sys.argv[1:]
entry = zipfile.ZipInfo("classes.dex", (1981, 1, 1, 0, 0, 0))
entry.compress_type = zipfile.ZIP_DEFLATED
entry.external_attr = 0o100644 << 16
with zipfile.ZipFile(apk, "a") as archive, open(dex, "rb") as source:
    archive.writestr(entry, source.read(), compresslevel=9)
PY
"$BT/zipalign" -f -p 4 "$OUT/unaligned.apk" "$OUT/aligned.apk"
if [ -z "$KS" ]; then
  printf 'İmzasız APK: %s bayt\n' "$(wc -c < "$OUT/aligned.apk" | tr -d ' ')"
  exit 0
fi
"$BT/apksigner" sign --alignment-preserved --ks "$KS" --ks-pass "pass:$PW" --ks-key-alias "$ALIAS" --key-pass "pass:$PW" \
  --v1-signing-enabled false --v2-signing-enabled true --v3-signing-enabled false --v4-signing-enabled false \
  --out "$OUT/baresudoku.apk" "$OUT/aligned.apk"
printf 'APK: %s bayt\n' "$(wc -c < "$OUT/baresudoku.apk" | tr -d ' ')"
