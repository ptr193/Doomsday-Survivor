#!/usr/bin/env bash
# 构建 Android APK（Kotlin 手游独立工程）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DIST="$ROOT/../dist/android"
APK="$ROOT/app/build/outputs/apk/debug/app-debug.apk"

: "${ANDROID_HOME:=/opt/android-sdk}"
export ANDROID_HOME
if [ -d "$HOME/.local/share/mise/installs/java/17.0.20+101" ]; then
  export JAVA_HOME="$HOME/.local/share/mise/installs/java/17.0.20+101"
fi

cd "$ROOT"
gradle :core:test :app:assembleDebug --no-daemon --console=plain

mkdir -p "$DIST"
cp "$APK" "$DIST/DoomsdaySurvivor-v2.0.0-android.apk"
echo "打包完成: $DIST/DoomsdaySurvivor-v2.0.0-android.apk"
