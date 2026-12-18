# 末日生存者

俯视角 2D 末日生存游戏。当前仓库结构：

| 目录 | 说明 |
|------|------|
| `archive/` | 旧版（v1.0–v1.9.1 文字冒险版）归档，仅作保留 |
| `末日生存者_v2/` | v2.0.0 全新重制工程：**电脑端 C++17 + Raylib，手机端 Kotlin（Android 横屏）**，两套独立代码库 |
| `末日生存者_v2/dist/` | 已构建产物：Linux tar.gz、Windows EXE zip、Android APK |

## 快速开始

- 说明文档：[末日生存者_v2/README.md](末日生存者_v2/README.md)
- 架构设计：[架构设计.md](末日生存者_v2/docs/架构设计.md)
- 打包说明：[打包说明.md](末日生存者_v2/docs/打包说明.md)
- 内容移植清单：[内容移植清单.md](末日生存者_v2/docs/内容移植清单.md)

```bash
# 电脑端（C++）
cd 末日生存者_v2/pc
bash scripts/build_linux.sh      # 或 scripts/build_windows.sh

# 手机端（Kotlin / Android）
cd 末日生存者_v2/mobile
bash scripts/build_android.sh

# 测试
cd 末日生存者_v2/pc && ./build/ds_tests
cd 末日生存者_v2/mobile && gradle :core:test --no-daemon
```

两端存档格式一致（JSON），可互相复制到 `saves/slot_N.json` 继续游戏。
