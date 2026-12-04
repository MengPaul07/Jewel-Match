# Jewel Match

数据结构综合实训：用 Qt 实现宝石消消乐。目前已配置构建环境和启动窗口，游戏逻辑待实现。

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

## 代码结构

目前程序已接入 `Game` 窗口，可显示空棋盘、选格和重开。交换、宝石生成及消除规则待分工实现。

```text
src/
├── main.cpp     # 程序入口，创建 QApplication 和游戏窗口
├── game.h       # Game 类声明，包含棋盘和游戏状态
├── game.cpp     # 界面交互、匹配、消除、下落、计分和撤销
├── queue.h      # 手写队列，保存本轮待消除的坐标
└── stack.h      # 手写栈，保存交换前的状态，用于撤销
```

棋盘使用原生二维数组，队列和栈自行实现，不使用 STL 或 Qt 的容器替代。模板的声明和实现都放在对应头文件中。新增源文件时更新 `CMakeLists.txt`。

## 游戏流程

1. 选择两个上下或左右相邻的宝石并交换。
2. 按行、按列扫描连续三个及以上同色宝石；没有匹配则还原交换。
3. 匹配坐标去重后入队，逐个消除并计分。
4. 上方宝石下落，顶部补充；再次扫描，直到没有匹配。

这些步骤放在 `Game` 的几个成员函数中即可，例如 `findMatches()`、`removeMatches()`、`dropAndFill()`。横纵三连直接扫描即可；若扩展为同色连通块消除，再使用 BFS。

撤销栈保存一次有效交换前的完整状态，包括棋盘和分数等；撤销时恢复整个回合，而不是只恢复最后一轮消除。消除和动画过程中暂不接受新操作。

## 分工

| 方向 | 负责内容 |
| --- | --- |
| 棋盘与规则 | 实现 `findMatches`、`removeMatches`、`dropAndFill` 和初始棋盘生成。遍历 `rows_`、`cols_`，用 `0` 表示空格，匹配坐标去重后放入 `Queue<Cell, MaxQueueCapacity>`。 |
| 回合与撤销 | 实现 `trySwap`，接通交换验证、计分、级联和撤销栈。无效交换还原，有效交换只压栈一次，满栈行为与组员对齐。结算结束后恢复输入。 |
| 界面 | 负责棋盘与分数的显示、选中反馈和宝石素材，主要修改窗口构造和 `refreshBoard`，先联调无动画的完整回合。 |
| 测试与集成 | 验证无效交换、十字去重、边界、连续级联和整步撤销，保留可复现的棋盘和操作记录。三人组可由界面负责人兼任。 |

几项工作共用 `Game`，按表中的函数分开修改。合并前先约定宝石编号、计分和撤销规则，初始棋盘生成由规则组实现，再接到 `newGame`。
