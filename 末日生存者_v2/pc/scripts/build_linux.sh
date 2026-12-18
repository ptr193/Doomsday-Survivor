#!/usr/bin/env bash
# 构建 Linux 端游并打包
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DIST="$ROOT/../dist/linux"
PKG="$DIST/DoomsdaySurvivor-v2-linux"

cmake -S "$ROOT" -B "$ROOT/build-cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-cmake" -j"$(nproc)"

rm -rf "$PKG"
mkdir -p "$PKG/bin"
cp "$ROOT/build/DoomsdaySurvivor-v2" "$PKG/bin/"
cp -r "$ROOT/assets" "$PKG/assets"
cat > "$PKG/README.txt" <<'EOF'
末日生存者 v2.0.0（C++ 端游 · Linux x86_64）
运行：cd 到本目录后执行 ./bin/DoomsdaySurvivor-v2
依赖：X11 / OpenGL（桌面 Linux 通常已具备）
存档：运行目录下 saves/ 目录，JSON 格式与手机端互通。
EOF
mkdir -p "$DIST"
tar -C "$DIST" -czf "$DIST/DoomsdaySurvivor-v2.0.0-linux-x86_64.tar.gz" "DoomsdaySurvivor-v2-linux"
echo "打包完成: $DIST/DoomsdaySurvivor-v2.0.0-linux-x86_64.tar.gz"
