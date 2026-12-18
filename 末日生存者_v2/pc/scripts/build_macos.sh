#!/usr/bin/env bash
# 在 macOS 上构建端游并打包为 .app（需要 macOS + Xcode Command Line Tools）
set -euo pipefail
if [ "$(uname -s)" != "Darwin" ]; then
  echo "macOS 打包需要在 macOS 上执行（当前系统: $(uname -s)）"
  exit 1
fi
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DIST="$ROOT/../dist/macos"
APP="$DIST/DoomsdaySurvivor-v2.app"

cmake -S "$ROOT" -B "$ROOT/build-macos" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-macos" -j"$(sysctl -n hw.ncpu)"

rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp "$ROOT/build/DoomsdaySurvivor-v2" "$APP/Contents/MacOS/"
cp -r "$ROOT/assets" "$APP/Contents/Resources/assets"
cp "$ROOT/packaging/macos/Info.plist" "$APP/Contents/Info.plist"
mkdir -p "$DIST"
(cd "$DIST" && rm -f DoomsdaySurvivor-v2.0.0-macos.zip && zip -qr DoomsdaySurvivor-v2.0.0-macos.zip "DoomsdaySurvivor-v2.app")
echo "打包完成: $DIST/DoomsdaySurvivor-v2.0.0-macos.zip"
