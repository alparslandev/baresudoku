#!/bin/sh
set -e
cd "$(dirname "$0")"
SDK="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
BT="$SDK/build-tools/36.0.0"
JAR="$SDK/platforms/android-36/android.jar"
BUNDLETOOL="$SDK/bundletool/bundletool.jar"
KS="$HOME/.baresudoku/release.jks"
ALIAS=baresudoku
PW=$(cat "$HOME/.baresudoku/password")
CACHE="${BILLING_CACHE:-$HOME/.baresudoku/billing}"
OUT=build/bundle
rm -rf "$OUT"
mkdir -p "$CACHE" "$OUT/aar" "$OUT/classes" "$OUT/gen" "$OUT/base/manifest" "$OUT/base/dex"
LIBS=
RULES=
OVERLAYS=
PACKAGES=
while read -r URL SUM; do
  [ -n "$URL" ] || continue
  FILE="$CACHE/$(basename "$URL")"
  if [ ! -f "$FILE" ]; then
    curl -fsSL -o "$FILE.part" "$URL"
    mv "$FILE.part" "$FILE"
  fi
  ACTUAL=$(shasum -a 256 "$FILE" | cut -d ' ' -f 1)
  if [ "$ACTUAL" != "$SUM" ]; then
    echo "SHA-256 tutmuyor: $URL ($FILE: $ACTUAL, kilitte $SUM)" >&2
    exit 1
  fi
  case "$FILE" in
    *.jar) LIBS="$LIBS $FILE" ;;
    *)
      DIR="$OUT/aar/$(basename "$FILE" .aar)"
      unzip -q -o "$FILE" -d "$DIR"
      LIBS="$LIBS $DIR/classes.jar"
      [ -f "$DIR/proguard.txt" ] && RULES="$RULES --pg-conf $DIR/proguard.txt"
      if cat play/games.lock play/review.lock | grep -qx "$URL $SUM" && [ -d "$DIR/res" ]; then
        "$BT/aapt2" compile --dir "$DIR/res" -o "$OUT/res-$(basename "$FILE" .aar).zip"
        OVERLAYS="$OVERLAYS -R $OUT/res-$(basename "$FILE" .aar).zip"
        PACKAGES="$PACKAGES:$(sed -n 's/.*package="\([^"]*\)".*/\1/p' "$DIR/AndroidManifest.xml" | head -n 1)"
      fi
      ;;
  esac
done <<EOF
$(cat play/billing.lock play/games.lock play/review.lock)
EOF
python3 -I manifest.py AndroidManifest.xml "$OUT/manifest.xml" "" "" play/AndroidManifest.xml
"$BT/aapt2" compile --dir res -o "$OUT/res.zip"
"$BT/aapt2" compile --dir play/res -o "$OUT/res-play.zip"
"$BT/aapt2" link --proto-format -o "$OUT/linked.zip" -A assets -I "$JAR" --manifest "$OUT/manifest.xml" --proguard "$OUT/aapt.pro" \
  --java "$OUT/gen" --extra-packages "${PACKAGES#:}" --auto-add-overlay "$OUT/res.zip" $OVERLAYS -R "$OUT/res-play.zip"
javac -encoding UTF-8 -source 8 -target 8 -Xlint:-options -bootclasspath "$JAR" -cp "$(echo $LIBS | tr ' ' ':')" -d "$OUT/classes" $(find src support/src play/src "$OUT/gen" -name '*.java' ! -path src/com/baresudoku/Flavor.java | sort)
if ! java -cp "$BT/lib/d8.jar" com.android.tools.r8.R8 --release --min-api 26 --lib "$JAR" --pg-conf proguard.pro --pg-conf play/proguard.pro $RULES --pg-conf "$OUT/aapt.pro" --output "$OUT/base/dex" $(find "$OUT/classes" -name '*.class' | sort) $LIBS > "$OUT/r8.log" 2>&1; then
  cat "$OUT/r8.log" >&2
  exit 1
fi
find "$OUT/base/dex" -mindepth 1 ! -name '*.dex' -prune -exec rm -rf {} +
unzip -q "$OUT/linked.zip" -d "$OUT/linked"
mv "$OUT/linked/AndroidManifest.xml" "$OUT/base/manifest/"
mv "$OUT/linked/resources.pb" "$OUT/linked/res" "$OUT/linked/assets" "$OUT/base/"
(cd "$OUT/base" && zip -q -r -D -X ../base.zip .)
java -jar "$BUNDLETOOL" build-bundle --modules="$OUT/base.zip" --config=BundleConfig.json --output="$OUT/baresudoku.aab"
jarsigner -keystore "$KS" -storepass "$PW" -keypass "$PW" -sigalg SHA256withRSA -digestalg SHA-256 "$OUT/baresudoku.aab" "$ALIAS" > /dev/null
java -jar "$BUNDLETOOL" build-apks --bundle="$OUT/baresudoku.aab" --output="$OUT/universal.apks" --mode=universal \
  --ks="$KS" --ks-pass="pass:$PW" --ks-key-alias="$ALIAS" --key-pass="pass:$PW"
unzip -q -o "$OUT/universal.apks" universal.apk -d "$OUT"
"$BT/apksigner" verify "$OUT/universal.apk"
printf 'AAB: %s bayt, evrensel APK: %s bayt\n' "$(wc -c < "$OUT/baresudoku.aab" | tr -d ' ')" "$(wc -c < "$OUT/universal.apk" | tr -d ' ')"
