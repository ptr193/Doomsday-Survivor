# 末日生存者 v2.0.0

俯视角 2D 末日生存游戏，按「引擎层 / 资源层 / 行为层」三层架构组织。**电脑端使用 C++，手机端使用 Kotlin，两端是两套独立代码库**，不共享代码文件；两端共用同一份游戏内容数据与同一套 JSON 存档格式（存档互通）。

手游为横屏触屏游戏，操作与开放世界设计参考《阿瑞斯病毒》《地球末日生存》《死城》《Revenant Dusk》等同类型俯视角生存动作游戏：左虚拟摇杆、右下攻击/互动/恢复/换武器/闪避按钮、顶部 HUD、底部功能栏、抽屉式面板。

## 目录结构

```
末日生存者_v2/
├── docs/                     # 架构、打包、内容移植、素材、更新日志
├── shared/                   # 两端共用的内容数据（JSON/故事文本/MOD/互通存档样例）
│   ├── data/                 # 原版 v1.9.1 全量数据（物品/敌人/任务/配方/NPC/地形/作物/野生动物/地点/行动）
│   ├── mods/                 # MOD 数据包
│   └── fixtures/             # 跨端存档互通样例（C++ 导出 / Kotlin 导出）
├── pc/                       # 端游（C++17 + Raylib，CMake）
│   ├── src/engine/           # ① 引擎层
│   ├── src/resources/        # ② 资源层
│   ├── src/behavior/         # ③ 行为层（可独立测试）
│   ├── src/ui/               # 表现层：HUD/面板/对话
│   ├── tests/                # 行为层测试
│   ├── assets/               # 图片、字体、数据、故事、MOD
│   ├── scripts/              # Linux/Windows/macOS 构建打包脚本
│   ├── cmake/                # MinGW 交叉编译工具链
│   └── packaging/            # macOS Info.plist
├── mobile/                   # 手游（Kotlin，Android 横屏工程）
│   ├── core/                 # 纯 Kotlin 核心：引擎层/资源层/行为层（JVM 单元测试）
│   ├── app/                  # Android 表现层：横屏 Canvas + 触控 + HUD/面板
│   ├── scripts/              # Android/iOS 构建脚本
│   └── ...
└── dist/                     # 已构建的可分发产物
    ├── linux/                # Linux 可执行包 tar.gz
    ├── windows/              # Windows EXE 包 zip
    └── android/              # Android APK
```

## 已构建产物

- Linux：`dist/linux/DoomsdaySurvivor-v2.0.0-linux-x86_64.tar.gz`
- Windows：`dist/windows/DoomsdaySurvivor-v2.0.0-win64.zip`（含 `DoomsdaySurvivor-v2.exe`）
- Android：`dist/android/DoomsdaySurvivor-v2.0.0-android.apk`
- macOS / iOS：构建脚本已提供（`pc/scripts/build_macos.sh`、`mobile/scripts/build_ios.sh`），需在 macOS + Xcode 环境执行

## 运行

### PC（Linux / Windows）

```bash
# Linux（在解压目录中）
./bin/DoomsdaySurvivor-v2

# 或从源码构建
cd pc
bash scripts/build_linux.sh     # 生成 dist/linux
bash scripts/build_windows.sh   # 生成 dist/windows（需 MinGW-w64）
```

操作：`WASD/方向键` 移动，`Shift` 冲刺，鼠标左键点击行走，鼠标右键/空格攻击，`E` 互动，`F` 快捷恢复，`Tab/I` 背包，`C` 制作，`Q` 任务，`B` 故事书，`M` 地图，`Esc` 菜单。

### 手机（Android 横屏）

```bash
# 安装 dist/android/DoomsdaySurvivor-v2.0.0-android.apk 到 Android 设备
# 或重新构建
cd mobile
bash scripts/build_android.sh
```

操作：左下虚拟摇杆移动（推到底冲刺），点击地面行走，右下「攻击」自动朝向最近敌人、「互动」采集/交谈/探索/休息、「恢复」快捷使用物品，底部栏打开背包/制作/任务/故事/地图/农田/菜单。

## 测试

```bash
# C++ 行为层测试（147+ 项断言）
cd pc && cmake -S . -B build-cmake && cmake --build build-cmake && ./build/ds_tests

# Kotlin 核心测试（10 项测试）
cd mobile && gradle :core:test --no-daemon
```

跨端存档互通测试：C++ 测试导出 `shared/fixtures/save_from_cpp.json`，Kotlin 测试读取并再导出 `shared/fixtures/save_from_kotlin.json`，C++ 测试读取校验，双向均通过。

## 已实现内容

- **原版内容全量移植**：90 件物品（+3 个合成产物/奖励补全 +3 种弹药）、22 种敌人（含 4 个 BOSS）、30 个原版配方（+4 个弹药配方）、13 个任务、15 个 NPC、9 种地形、11 种作物、11 种野生动物、19 个地点、16 篇官方故事、16 个行动
- **俯视角 2D 世界**：种子 + 柏林噪音生成地形/天气/温度/季节/资源点，地标与探索，昼夜光照，天气粒子
- **即时动作战斗（阿瑞斯病毒式）**：摇杆/键鼠移动 + 攻击键/鼠标瞄准实时挥击；近战弧形判定、远程武器（手枪/霰弹枪/突击步枪/弓）自动索敌与弹药消耗、按住连续攻击；敌人攻击前摇提示、范围技能红圈预警、冲锋/闪现/咆哮/回血/闪避技能、硬直、击退、受击无敌帧、BOSS 分阶段与顶部血条、屏幕震动、粒子与弹道特效
- **场景化交互**：农田地块直接显示在世界中，走到地块旁即可种植/浇水/除草/收获；营地内可见工作台（互动打开制作）与告示板（互动打开任务）；NPC 按地点分散站位并带任务标记；敌人/野生动物死亡掉落世界拾取物（靠近自动拾取），探索地点会掉落补给与故事残页并可能触发敌人伏击；资源点、动物、敌人、地点均在俯视角世界内实时呈现
- **操作与开放世界**：翻滚闪避（消耗体力、带无敌帧）、换武器键（背包武器循环/收起空手）、自动瞄准目标锁定框、随目标变化的互动键（交谈/采集/探索/休息/农田/设施/搜索）、世界补给箱（每个地点 2 个，可搜索出物资/弹药/故事残页，按天刷新）、任务指引信标与方向箭头、1-4 快捷物品栏、手持武器绘制、脚步尘土；电脑端面板打开时暂停世界
- **参考操作**：电脑端 WASD + 鼠标瞄准/攻击 + E 互动 + Ctrl 闪避 + R 换武器 + F 恢复 + 1-4 快捷物品；手机端左摇杆 + 右攻击（按住连击）/互动（随场景变化）/恢复/换武器/闪避 + 底部功能栏
- **玩法**：采集、制作、战斗、任务、NPC 对话/服务/交易、农业、狩猎、故事书、剧情生成器、玩家投稿、MOD、存档
- **三层架构**：两端独立实现引擎层、资源层、行为层
- **存档互通**：C++ 与 Kotlin 共用 JSON 结构，可互相读取
- **素材**：图片由 Seedream 生成；动画由 Canvas / Raylib 程序化绘制

详细说明见 [docs/架构设计.md](docs/架构设计.md)、[docs/打包说明.md](docs/打包说明.md)、[docs/内容移植清单.md](docs/内容移植清单.md)。
