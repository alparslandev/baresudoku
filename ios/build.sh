#!/bin/sh
set -e
cd "$(dirname "$0")"
MODE="${1:-sim}"
OUT="build/$MODE"
APP="$OUT/BareSudoku.app"
rm -rf "$OUT"
mkdir -p "$APP" "$OUT/icon/A.xcassets/AppIcon.appiconset"
if [ "$MODE" = sim ]; then
  SDK=iphonesimulator
  PLATFORM=iphonesimulator
else
  SDK=iphoneos
  PLATFORM=iphoneos
fi
TARGET=arm64-apple-ios15.0
if [ "$MODE" = sim ]; then TARGET="$TARGET-simulator"; fi
for source in main.m Awake.m Leaderboard.m Save.m Daily.m Drawing.m Stats.m Support.m Language.m Theme.m Accessibility.m Input.m Timer.m Share.m BoardDrawing.m Settings.m Play.m Menu.m Selftest.m BoardView.m Sudoku.c Game.c Variant.c Explain.c Why.m; do
  objc=
  case "$source" in *.m) objc="-fobjc-arc -fno-objc-exceptions" ;; esac
  xcrun -sdk "$SDK" clang -target "$TARGET" -Oz $objc -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-exceptions \
    -Wall -Wno-unused-parameter $EXTRA -c "$source" -o "$OUT/$source.o"
done
xcrun -sdk "$SDK" swiftc -target "$TARGET" -Osize -parse-as-library -emit-executable SupporterTransactions.swift "$OUT"/*.o \
  -framework UIKit -framework Foundation -framework CoreGraphics -framework StoreKit -framework GameKit -Xlinker -dead_strip -Xlinker -no_data_const -Xlinker -no_function_starts \
  -o "$APP/BareSudoku"
strip "$APP/BareSudoku"
cp -R Assets.xcassets/cat.imageset Assets.xcassets/solitaire.imageset Assets.xcassets/meow.imageset "$OUT/icon/A.xcassets/"
rsvg-convert -w 1024 -h 1024 icon.svg -o "$OUT/icon/A.xcassets/AppIcon.appiconset/icon.png"
printf '{"info":{"version":1,"author":"xcode"}}' > "$OUT/icon/A.xcassets/Contents.json"
printf '{"images":[{"filename":"icon.png","idiom":"universal","platform":"ios","size":"1024x1024"}],"info":{"version":1,"author":"xcode"}}' > "$OUT/icon/A.xcassets/AppIcon.appiconset/Contents.json"
xcrun actool --app-icon AppIcon --output-partial-info-plist "$OUT/icon/partial.plist" --platform $PLATFORM --minimum-deployment-target 15.0 \
  --target-device iphone --optimization space --compress-pngs --compile "$APP" "$OUT/icon/A.xcassets" > "$OUT/actool.log" 2>&1
plutil -convert binary1 -o "$APP/Info.plist" Info.plist
/usr/libexec/PlistBuddy -c "Add :UIDeviceFamily array" -c "Add :UIDeviceFamily:0 integer 1" -c "Add :UIDeviceFamily:1 integer 2" "$APP/Info.plist"
printf 'APPL????' > "$APP/PkgInfo"
if [ "$MODE" = sim ]; then
  codesign -s - -f "$APP" > /dev/null 2>&1
fi
printf 'binary: %s bayt, Assets.car: %s bayt, bundle: %s bayt\n' "$(wc -c < "$APP/BareSudoku" | tr -d ' ')" "$(wc -c < "$APP/Assets.car" | tr -d ' ')" "$(du -sk "$APP" | cut -f1)K"
