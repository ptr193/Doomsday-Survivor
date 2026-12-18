#!/usr/bin/env bash
# iOS 打包说明：
# 当前 Android 端为 Kotlin + Android Canvas 独立实现；iOS 版本需要在 macOS + Xcode 环境下
# 以 Kotlin/Native（KMP）共享 core 行为层，并用 Swift/UIKit 或 Kotlin/Native 重写触屏表现层。
# 由于 iOS 目标无法在 Linux 上交叉编译，本脚本仅提供构建入口与检查。
set -euo pipefail
if [ "$(uname -s)" != "Darwin" ]; then
  echo "iOS 打包需要在 macOS + Xcode 上执行（当前系统: $(uname -s)）。"
  echo "核心行为层位于 mobile/core（纯 Kotlin，可扩展为 KMP iosMain），UI 层需按 iOS 触屏规范实现。"
  exit 1
fi
echo "请在 Xcode 中打开 iOS 工程并配置 Kotlin/Native framework 后 archive 导出 .ipa。"
