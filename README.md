# 宝石消消乐 v1.2.0 · 科幻播报版

在 v1.1.0 的最高分提示和三档回放基础上，加入星空棋盘、弧线拖动和机器人助手小星。小星用文字气泡与表情提示交换方向、得分和连消轮次，全程无声。

提示按首轮去重得分推荐交换，不预测随机补充。小星只用文字气泡和机器人表情播报。可用 0.5×、1×、2× 回放最近的有效操作，回放不重新计分。撤销或重开会清空回放。


数据结构综合实训：用 Qt 实现宝石消消乐。项目使用原生二维数组保存棋盘，用手写循环队列管理待消除坐标，用顺序栈保存撤销快照。

## 开发进度

棋盘用五种颜色和轮廓区分宝石。按住鼠标左键，将宝石拖到上、下、左、右相邻的一格，松开即可交换。拖回原格或按 Esc 可取消。也可以依次点击两颗相邻宝石，或用方向键移动焦点，按回车或空格选中。横向或纵向连成三颗即可消除。点击“提示”后，金色虚线框会标出一组可以交换的宝石。

无效交换自动回弹，连消按轮次计分。动画结束后，“撤销”可逐步恢复最近 32 个有效回合，“重新开始”生成新盘并清空分数与历史。详见[界面演示](docs/ui.md)和[回合测试记录](docs/turn-tests.md)。

各模块的开发和验收进度见 [任务列表](https://github.com/MengPaul07/Jewel-Match/issues)。

## 小星播报

棋盘下方的小星会在回合结束时显示得分和连消次数。点击“提示”后，小星会从左上角第 1 行第 1 列开始计数，告诉你从哪一格向哪个方向交换。撤销和重新开始时，气泡也会更新。

小星只使用文字气泡和机器人表情。提示时歪头，得分时微笑，连消时跃起并点亮星光。所有反馈均在本地绘制，不联网、不播放声音。

## 构建与测试

本版使用 C++17、Qt 6.9.3 MinGW 64 位、MinGW 13.1.0、CMake 和 Ninja。可以在 Qt Creator 打开本目录的 CMakeLists.txt，选择与 Qt 匹配的 MinGW 套件。Windows 运行包可直接启动 JewelMatch.exe。

命令行构建时，先在 Qt 开发终端配置好 Qt、MinGW、CMake 和 Ninja 的 PATH，将 Qt6_ROOT 指向本机 Qt 的 mingw_64 目录。进入 Source 目录后运行以下命令。

    cmake --preset release -DJEWEL_TURN_TESTS=ON -DCMAKE_PREFIX_PATH="$env:Qt6_ROOT"
    cmake --build --preset release
    ctest --test-dir build/release --output-on-failure
    ./build/release/JewelMatch.exe

## 模块分工


参见 [规范](CONTRIBUTING.md)、[接口](docs/design.md)、[需求](docs/requirements.md)、[测试](docs/testing.md)。

|成员|分支|职责|
|---|---|---|
|赵晨阳 bobemanek767-lgtm|feature/turn|game.cpp 回合撤销、集成及 game.h|
|刘腾俊 MengPaul07|feature/board|board.cpp 棋盘规则|
|严子宁 MrNucleus|feature/ui|gameview.cpp 界面|
|崔津硕 Amynos634|test/gameplay|tests/ 固定盘与测试|
