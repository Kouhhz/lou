#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SDK=${ANDROID_HOME:-"$ROOT/build/android-sdk"}
TOOLS="$SDK/build-tools/35.0.0"
[[ -x "$TOOLS/aapt2" ]] || TOOLS="$SDK/build-tools/android-15"
PLATFORM="$SDK/platforms/android-35/android.jar"
[[ -x "$TOOLS/aapt2" && -f "$PLATFORM" ]] || { echo "Faltan Android SDK Platform 35 y Build Tools 35." >&2; exit 1; }
if [[ -z "${JAVA_HOME:-}" && -d "$HOME/.gradle/jdks/eclipse_adoptium-21-amd64-linux.2" ]]; then
  export JAVA_HOME="$HOME/.gradle/jdks/eclipse_adoptium-21-amd64-linux.2"
  export PATH="$JAVA_HOME/bin:$PATH"
fi
OUT="$ROOT/build/android-apk"
mkdir -p "$OUT"
rm -rf "$OUT/classes" "$OUT/dex"
mkdir -p "$OUT/classes" "$OUT/dex"
python3 - "$ROOT/apps/android/AndroidManifest.xml" "$OUT/AndroidManifest.xml" <<'PY'
import sys
from pathlib import Path
text=Path(sys.argv[1]).read_text().replace('<manifest ', '<manifest package="app.lou.music" ', 1)
Path(sys.argv[2]).write_text(text)
PY
"$TOOLS/aapt2" compile --dir "$ROOT/apps/android/res" -o "$OUT/resources.zip"
"$TOOLS/aapt2" link -I "$PLATFORM" --manifest "$OUT/AndroidManifest.xml" --min-sdk-version 26 --target-sdk-version 35 --version-code 1 --version-name 0.1.0 -o "$OUT/base.apk" "$OUT/resources.zip"
find "$ROOT/apps/android/src" -name '*.java' -print > "$OUT/sources.txt"
javac -source 8 -target 8 -bootclasspath "$PLATFORM:$TOOLS/core-lambda-stubs.jar" -d "$OUT/classes" @"$OUT/sources.txt"
jar cf "$OUT/classes.jar" -C "$OUT/classes" .
"$TOOLS/d8" --lib "$PLATFORM" --min-api 26 --output "$OUT/dex" "$OUT/classes.jar"
cp "$OUT/base.apk" "$OUT/unsigned.apk"
(cd "$OUT/dex" && zip -q "$OUT/unsigned.apk" classes.dex)
"$TOOLS/zipalign" -f 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"
KEY="$ROOT/build/lou-debug.keystore"
if [[ ! -f "$KEY" ]]; then
  keytool -genkeypair -keystore "$KEY" -storepass android -keypass android -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Lou Debug" >/dev/null 2>&1
fi
"$TOOLS/apksigner" sign --ks "$KEY" --ks-key-alias androiddebugkey --ks-pass pass:android --key-pass pass:android --out "$ROOT/build/lou-android-debug.apk" "$OUT/aligned.apk"
"$TOOLS/apksigner" verify "$ROOT/build/lou-android-debug.apk"
echo "$ROOT/build/lou-android-debug.apk"
