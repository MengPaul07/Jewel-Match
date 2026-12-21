# Jewel Match

数据结构综合实训：用 Qt 实现宝石消消乐。项目使用原生二维数组保存棋盘，用手写循环队列管理待消除坐标，用顺序栈保存撤销快照。

## v1.1.0 玩法

点击提示，按金色虚线框交换，青色高亮预览首轮消除位置。推荐比较所有合法交换的首轮去重得分，后续随机连消可能带来额外收益。

连消时，棋盘显示倍率和实际加分。选择 0.5×、1× 或 2× 后点击回放，可逐轮查看上一次有效交换的计分过程。无效试换保留回放，撤销或重开清空回放。详见[界面与算法说明](docs/ui.md)。

<img src="docs/replay.png" width="360" alt="第二轮消除三颗宝石，回放显示三乘十乘二等于六十分">

## 开发进度

[下载最新 Windows x64](https://github.com/MengPaul07/Jewel-Match/releases/latest) · [查看测试与复现步骤](docs/testing.md)

棋盘用五种颜色和轮廓区分宝石。依次点击两颗上下或左右相邻的宝石进行交换，形成三连即可消除。点击“提示”查看一组可交换的宝石，金色虚线框会标出这两个位置。也可以用方向键移动焦点，按回车或空格选中。

无效交换自动回弹，连消按轮次计分。动画结束后，“撤销”可逐步恢复最近 32 个有效回合，“重新开始”生成新盘并清空分数与历史。详见[界面演示](docs/ui.md)和[回合测试记录](docs/turn-tests.md)。

各模块的开发和验收进度见 [任务列表](https://github.com/MengPaul07/Jewel-Match/issues)。

## 环境与运行

- C++17、Qt 6.5+（Core、Gui、Widgets）、CMake 3.21+。
- 本机使用 Qt 6.9.3 + MinGW 64-bit。

### Windows 安装与配置

1. 下载 [Qt Online Installer](https://www.qt.io/download-qt-installer-oss)，登录 Qt 账号，选择自定义安装。已有 Qt 的同学可运行安装目录里的 `MaintenanceTool.exe` 添加组件。
2. 选择一个 **Qt 6.5 或更新版本的 MinGW 64-bit** 桌面套件，并安装与它匹配的 **MinGW、Qt Creator、CMake、Ninja**。本项目只需要基础模块 Core、Gui、Widgets。
3. 打开 Qt Creator，在“首选项 / 设置 → Kits（构建套件）”中确认有对应的 Desktop Qt MinGW 套件。Qt 版本、编译器和 CMake 应齐全，不能把 MinGW 版 Qt 与 MSVC 编译器混用。
4. 通过“文件 → 打开文件或项目”选择仓库根目录的 `CMakeLists.txt`，勾选该套件，配置项目后构建并运行 `JewelMatch`。

若没有自动识别套件，在设置中手动添加以下工具，再将它们选入同一个 Kit（路径以本机安装位置为例）：

| 配置项 | 路径 |
| --- | --- |
| Qt Versions | `D:/Qt/6.9.3/mingw_64/bin/qmake.exe` |
| C++ 编译器 | `D:/Qt/Tools/mingw1310_64/bin/g++.exe` |
| CMake | `D:/Qt/Tools/CMake_64/bin/cmake.exe` |
| Ninja（生成器选择 Ninja） | `D:/Qt/Tools/Ninja/ninja.exe` |

版本不同，目录名也可能不同。找不到 Qt6 时，将项目的 CMake 配置项 `CMAKE_PREFIX_PATH` 设为 `D:/Qt/6.9.3/mingw_64`（不是 `bin` 目录）；更换 Qt 或编译器后清除原构建目录并重新配置。

配置方法参考 [Qt Creator 官方说明](https://doc.qt.io/qtcreator/creator-configuring.html)。

### 命令行运行

命令行构建（在 Qt 开发终端执行，Qt 路径按实际安装位置修改）：

确保 Qt 的 `bin`、匹配的 MinGW `bin`、CMake `bin` 和 Ninja 目录已加入当前终端的 `PATH`。

```powershell
cmake --preset debug -DCMAKE_PREFIX_PATH="D:/Qt/6.9.3/mingw_64"
cmake --build --preset debug
./build/debug/JewelMatch.exe
```

### VS Code

用 VS Code 打开仓库根目录，安装推荐的 **C/C++** 和 **CMake Tools** 扩展。
按 `Ctrl+Shift+P`，运行 **CMake: Select Configure Preset**，选 `local-debug`，再执行 **CMake: Configure** 和 **CMake: Build**。通过 **CMake: Run Without Debugging** 启动程序。Qt 头文件路径由 CMake Tools 提供给 IntelliSense。

`local-debug` 来自本机的 `CMakeUserPresets.json`。其他电脑可在匹配的 Qt 开发终端中启动 VS Code，按各自的安装位置修改 `.vscode/settings.json` 中的 CMake 路径，选择 `debug` 并在工作区设置中用 `cmake.configureEnvironment` 设置 `Qt6_ROOT` 为 Qt 套件根目录。构建整个 CMake 项目，避免使用“运行当前 C++ 文件”单独编译 `main.cpp`。

## 模块分工

参见 [规范](CONTRIBUTING.md)、[接口](docs/design.md)、[需求](docs/requirements.md)、[测试](docs/testing.md)。

|成员|分支|职责|
|---|---|---|
|赵晨阳 bobemanek767-lgtm|feature/turn|game.cpp 回合撤销、集成及 game.h|
|刘腾俊 MengPaul07|feature/board|board.cpp 棋盘规则|
|严子宁 MrNucleus|feature/ui|gameview.cpp 界面|
|崔津硕 Amynos634|test/gameplay|tests/ 固定盘与测试|

## 开发流程

1. 首次开发前，切换到 `main` 并执行 `git pull --ff-only`。按上表创建自己的分支，已有分支直接切换即可。
2. 修改共享接口 `src/game.h` 前先和相关成员确认参数及返回值。新增源文件时同步更新 `CMakeLists.txt`。
3. 构建后运行 `./build/debug/JewelMatch.exe --smoke-test` 检查窗口能否正常启动和退出。涉及游戏规则的修改还需按[测试计划](docs/testing.md)记录初盘、操作和结果。
4. 推送个人分支，向 `main` 提交 Pull Request，附上关联任务和验证结果，审查通过后合并。
