#!/usr/bin/env bash
# 交叉/原生构建 Windows 端游并打包（需要 MinGW-w64 或 MSYS2）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DIST="$ROOT/../dist/windows"
PKG="$DIST/DoomsdaySurvivor-v2-win64"

if [ ! -f "$ROOT/third_party/raylib/libraylib-win.a" ]; then
  echo "缺少 third_party/raylib/libraylib-win.a，请先构建 raylib Windows 静态库（见 docs/打包说明.md）"
  exit 1
fi

cmake -S "$ROOT" -B "$ROOT/build-win" \
  -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/mingw-w64-toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-win" -j"$(nproc)"

rm -rf "$PKG"
mkdir -p "$PKG"
cp "$ROOT/build/DoomsdaySurvivor-v2.exe" "$PKG/"
cp -r "$ROOT/assets" "$PKG/assets"
cat > "$PKG/README.txt" <<'EOF'
末日生存者 v2.0.0（C++ 端游 · Windows x86_64）
运行：双击 DoomsdaySurvivor-v2.exe
存档：saves/ 目录，JSON 格式与手机端互通。
EOF
mkdir -p "$DIST"
(cd "$DIST" && rm -f DoomsdaySurvivor-v2.0.0-win64.zip && zip -qr DoomsdaySurvivor-v2.0.0-win64.zip "DoomsdaySurvivor-v2-win64")
echo "打包完成: $DIST/DoomsdaySurvivor-v2.0.0-win64.zip"
