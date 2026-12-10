#!/bin/sh
set -e
cd "$(dirname "$0")"
SDK="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
mkdir -p build
perl -0pe '
s/(<manifest\b[^>]*?)>/$1\n    android:installLocation="auto">/;
s/android:minSdkVersion="\d+"/android:minSdkVersion="29"/;
s/android:versionCode="(\d+)"/"android:versionCode=\"".($1+1000)."\""/e;
s/(\n\s*<application\b)/\n    <uses-feature android:name="android.hardware.vr.headtracking" android:required="false" android:version="1"\/>$1/;
s/(<application\b[^>]*>)/$1\n        <meta-data android:name="com.oculus.supportedDevices" android:value="quest2|questpro|quest3|quest3s"\/>/;
s/(android:name="\.MainActivity")/$1\n            android:excludeFromRecents="true"/;
s/(\n\s*<intent-filter>)/\n            <layout android:defaultWidth="1024dp" android:defaultHeight="576dp" android:minWidth="640dp" android:minHeight="480dp"\/>$1/;
' AndroidManifest.xml > build/quest-manifest.xml
MANIFEST=build/quest-manifest.xml MINAPI=29 OUT=build/quest sh build.sh
"$SDK/build-tools/36.0.0/apksigner" verify build/quest/baresudoku.apk
printf 'Quest APK: %s\n' "$(pwd)/build/quest/baresudoku.apk"
