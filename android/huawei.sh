#!/bin/sh
set -e
cd "$(dirname "$0")"
export TZ=UTC LC_ALL=C
SDK="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
BT="$SDK/build-tools/36.0.0"
JAR="$SDK/platforms/android-36/android.jar"
REPO=https://developer.huawei.com/repo
CACHE="${HMS_CACHE:-$HOME/.baresudoku/hms}"
ENV_FILE="$HOME/.baresudoku/huawei.env"
OUT=build/huawei
if [ -f "$HOME/.baresudoku/release.jks" ]; then
  KS="$HOME/.baresudoku/release.jks"
  ALIAS=baresudoku
  PW=$(cat "$HOME/.baresudoku/password")
elif [ -f "$HOME/.android/debug.keystore" ]; then
  KS="$HOME/.android/debug.keystore"
  ALIAS=androiddebugkey
  PW=android
fi
HMS_APP_ID=
HMS_IAP_KEY=
if [ -f "$ENV_FILE" ]; then
  HMS_APP_ID=$(sed -n 's/^HMS_APP_ID=//p' "$ENV_FILE" | tr -d "\"' \r")
  HMS_IAP_KEY=$(sed -n 's/^HMS_IAP_KEY=//p' "$ENV_FILE" | tr -d "\"' \r")
fi
if [ -n "$HMS_APP_ID" ] && [ -z "$HMS_IAP_KEY" ]; then
  echo "HMS_IAP_KEY yok ($ENV_FILE): AppGallery Connect > Earn > In-App Purchases > Settings'teki ortak anahtarı ekle" >&2
  exit 1
fi
rm -rf "$OUT"
mkdir -p "$CACHE" "$OUT/aar" "$OUT/assets" "$OUT/classes" "$OUT/dex"
LIBS=
RULES=
MANIFESTS=
OVERLAYS=
while read -r COORD SUM; do
  [ -n "$COORD" ] || continue
  GROUP=${COORD%%:*}
  REST=${COORD#*:}
  ARTIFACT=${REST%%:*}
  REST=${REST#*:}
  VERSION=${REST%%:*}
  EXT=${REST#*:}
  FILE="$CACHE/$ARTIFACT-$VERSION.$EXT"
  if [ ! -f "$FILE" ]; then
    curl -fsSL -o "$FILE.part" "$REPO/$(echo "$GROUP" | tr . /)/$ARTIFACT/$VERSION/$ARTIFACT-$VERSION.$EXT"
    mv "$FILE.part" "$FILE"
  fi
  ACTUAL=$(shasum -a 256 "$FILE" | cut -d ' ' -f 1)
  if [ "$ACTUAL" != "$SUM" ]; then
    echo "SHA-256 tutmuyor: $COORD ($FILE: $ACTUAL, kilitte $SUM)" >&2
    exit 1
  fi
  if [ "$EXT" = jar ]; then
    LIBS="$LIBS $FILE"
    continue
  fi
  DIR="$OUT/aar/$ARTIFACT"
  unzip -q "$FILE" -d "$DIR"
  if [ -d "$DIR/jni" ]; then
    echo "$COORD yerel kütüphane içeriyor, huawei.sh bunu paketlemiyor" >&2
    exit 1
  fi
  LIBS="$LIBS $DIR/classes.jar"
  [ -d "$DIR/libs" ] && LIBS="$LIBS $(find "$DIR/libs" -name '*.jar' | sort | tr '\n' ' ')"
  [ -f "$DIR/proguard.txt" ] && RULES="$RULES --pg-conf $DIR/proguard.txt"
  MANIFESTS="$MANIFESTS $DIR/AndroidManifest.xml"
  if [ -d "$DIR/res" ]; then
    "$BT/aapt2" compile --dir "$DIR/res" -o "$OUT/res-$ARTIFACT.zip"
    OVERLAYS="-R $OUT/res-$ARTIFACT.zip $OVERLAYS"
  fi
  if [ -d "$DIR/assets" ]; then
    (cd "$DIR/assets" && find . -type f) | while read -r ASSET; do
      if [ -e "$OUT/assets/$ASSET" ]; then
        echo "İki AAR'da aynı asset: $ASSET" >&2
        exit 1
      fi
      mkdir -p "$(dirname "$OUT/assets/$ASSET")"
      cp "$DIR/assets/$ASSET" "$OUT/assets/$ASSET"
    done
  fi
done < huawei/hms.lock
python3 -I huawei/manifest.py AndroidManifest.xml "$OUT/manifest.xml" "$HMS_APP_ID" "$HMS_IAP_KEY" $MANIFESTS
MINAPI=$(sed -n 's/.*android:minSdkVersion="\([0-9]*\)".*/\1/p' "$OUT/manifest.xml")
V1=false
[ "$MINAPI" -lt 24 ] && V1=true
"$BT/aapt2" compile --dir res -o "$OUT/res.zip"
"$BT/aapt2" link -o "$OUT/linked.apk" -I "$JAR" --manifest "$OUT/manifest.xml" --proguard "$OUT/aapt.pro" --auto-add-overlay -A "$OUT/assets" $OVERLAYS -R "$OUT/res.zip"
"$BT/aapt2" optimize -o "$OUT/optimized.apk" --shorten-resource-paths "$OUT/linked.apk"
CLASSPATH_JARS=$(echo $LIBS | tr ' ' ':')
javac -encoding UTF-8 -source 8 -target 8 -Xlint:-options -bootclasspath "$JAR" -cp "$CLASSPATH_JARS" -d "$OUT/classes" $(find src huawei/src -name '*.java' ! -path src/com/baresudoku/Flavor.java | sort)
if ! java -cp "$BT/lib/d8.jar" com.android.tools.r8.R8 --release --min-api "$MINAPI" --lib "$JAR" --pg-conf huawei/proguard.pro --pg-conf "$OUT/aapt.pro" $RULES --output "$OUT/dex" $(find "$OUT/classes" -name '*.class' | sort) $LIBS > "$OUT/r8.log" 2>&1; then
  cat "$OUT/r8.log" >&2
  exit 1
fi
cp "$OUT/optimized.apk" "$OUT/unaligned.apk"
chmod 644 "$OUT"/dex/classes*.dex
touch -t 198101010000 "$OUT"/dex/classes*.dex
(cd "$OUT/dex" && zip -q -9 -X ../unaligned.apk classes*.dex)
"$BT/zipalign" -f -p 4 "$OUT/unaligned.apk" "$OUT/aligned.apk"
if [ -z "$KS" ]; then
  printf 'İmzasız Huawei APK: %s bayt\n' "$(wc -c < "$OUT/aligned.apk" | tr -d ' ')"
  exit 0
fi
"$BT/apksigner" sign --alignment-preserved --ks "$KS" --ks-pass "pass:$PW" --ks-key-alias "$ALIAS" --key-pass "pass:$PW" \
  --v1-signing-enabled "$V1" --v2-signing-enabled true --v3-signing-enabled false --v4-signing-enabled false \
  --out "$OUT/baresudoku.apk" "$OUT/aligned.apk"
"$BT/apksigner" verify "$OUT/baresudoku.apk"
if [ -z "$HMS_APP_ID" ]; then
  printf 'UYARI: %s içinde HMS_APP_ID yok; com.huawei.hms.client.appid yazılmadı, satın alma çalışmaz (AppGallery Connect uygulaması açılınca HMS_APP_ID ve HMS_IAP_KEY ekle)\n' "$ENV_FILE" >&2
fi
printf 'Huawei APK: %s bayt (%s)\n' "$(wc -c < "$OUT/baresudoku.apk" | tr -d ' ')" "$(pwd)/$OUT/baresudoku.apk"
