# v1.5.6 集成测试与验收报告

## v1.5.6 容器与游戏回归

Windows x64 Release 实测 25/25 通过，耗时 9.19 秒。启用 JEWEL_TURN_TESTS 后运行 ctest。structure_containers 覆盖 256 到 512 扩容、表内元素追加、头尾及中间插删、嵌套帧深拷贝、移动与越界、位集合跨字边界。游戏用例另检查库存还原、回放、破冰和连续过关。

## 早期版本验收记录


[源代码](https://github.com/MengPaul07/Jewel-Match/tree/v1.2.1) · [固定盘设计](gameplay-tests.md) · [早期回合测试](turn-tests.md) · [历史版本](../CHANGELOG.md)

## 1　复测范围与结论

2026-12-22，基于 main 合并提交 a0c3c52，源码与 v1.2.1 标签一致。Windows x64、Qt 6.12.0、MinGW 13.1.0、CMake 3.30.5、Ninja。独立构建目录，CTest 并发度 4。两种构建均无失败或跳过，程序启动自检均返回 0。

|构建|通过|耗时|自检|
|---|---|---|---|
|Debug|18/18|6.96 秒|0|
|Release|18/18|7.89 秒|0|

下载官方发布包 JewelMatch-v1.2.1-Windows-x64.zip，SHA-256 与 GitHub 匹配。包内 Qt6Core.dll 为 6.9.3.0。解压到包含中文和空格的路径，将进程 PATH 限制为系统目录，从临时目录启动，--smoke-test 返回 0。此项仅验证本机解压启动，未在第二台电脑执行全量测试。

SHA-256：db398714de3370007257cf6d727d7f56707447cf8a5922310fe418d5dcb2397c

## 2　课程最低测试集

固定盘来自 tests/gameplay.cpp。代码采用零基坐标，小星提示的行列号分别加 1。集成目标使用 JEWEL_GAMEPLAY_TEST 注入指定补充序列，正式程序随机补充。下表各项均通过。

|场景|操作与检查|实际结果|
|---|---|---|
|无效交换|先完成一次有效操作，再选择不能消除的异色邻格试换|棋盘、分数和已有历史保持一致|
|交叉去重|T 形盘交换 (2,3) 和 (3,3)，依次补入 31245|横纵交点只计一次，共 5 格、50 分，逐格核对终盘|
|连续级联|交换 (6,1) 和 (7,1)，补入 4441234|第一轮 30 分，第二轮 80 分，共 110 分，无悬空，仅一份历史|
|边界|检查首末行列交换及非法坐标|预期回退或生效，未观察到越界异常|

## 3　复现数据

每行八个数字对应棋盘的一行。左列为交叉初盘，右列为两轮连消初盘。连消盘第一轮先在前三列补入 444，与原第四列顶部的 4 组成四连，随后补入 1234。两例均会逐格对照终盘并撤销还原。

|行号|T 形初盘|两轮初盘|
|---|---|---|
|0|12345123|12345123|
|1|23451234|23451234|
|2|34512345|34512345|
|3|45121451|45123451|
|4|51214512|51234512|
|5|12315123|34512345|
|6|23451234|21345212|
|7|34512345|12123434|

## 4　逐项成绩

单位为秒。数据取自本轮 CTest 的 JUnit XML。并发执行时各项耗时之和与墙钟总时间可能不同。

|测试目标|Debug|Release|结果|
|---|---|---|---|
|game_view|6.56592|7.15003|通过|
|gameplay_boundaries|0.0857376|0.585221|通过|
|gameplay_cascade|0.166269|0.0848011|通过|
|gameplay_intersection|0.172393|0.0886037|通过|
|gameplay_lines|0.17551|0.0929345|通过|
|gameplay_nonadjacent|0.0576266|0.580711|通过|
|gameplay_restart|0.0670502|0.571142|通过|
|gameplay_rollback|0.210025|0.638056|通过|
|gameplay_undo_capacity|0.0543185|0.044467|通过|
|turn_board|0.39357|0.185952|通过|
|turn_bounds|0.0560891|0.0432502|通过|
|turn_cascade|0.036813|0.0377742|通过|
|turn_history|0.0345344|0.0651051|通过|
|turn_input|0.0329121|0.0354791|通过|
|turn_limit|0.0370609|0.0372136|通过|
|turn_rollback|0.0423478|0.0422652|通过|
|turn_shuffle|0.0367922|0.038003|通过|
|turn_stack|0.172573|0.0923187|通过|

## 5　结果解释与复测步骤

turn 系列覆盖顺序栈、异常保护与回滚，turn_board 连接真实棋盘，gameplay 系列对照固定数据。game_view 运行窗口事件循环，覆盖拖动取消、道具预览和消耗、撤销及回放。窗口自检单独运行，不代替行为断言。

在仓库根目录的 Qt 开发终端执行。将 Qt6_ROOT 设为套件目录，将 Release 替换为 Debug 即可复测另一套配置。

    cmake -S . -B build/final-Release -G Ninja -DCMAKE_BUILD_TYPE=Release -DJEWEL_TURN_TESTS=ON -DCMAKE_PREFIX_PATH="$env:Qt6_ROOT"
    cmake --build build/final-Release
    ctest --test-dir build/final-Release -j 4 --output-on-failure --output-junit results.xml
    ./build/final-Release/JewelMatch.exe --smoke-test

## 6　历史测试索引

|阶段|证据|结果|
|---|---|---|
|v1.0|回合与界面接入|8 项隔离测试逐步扩展到 10 项|
|v1.0.1|固定盘与补充序列接入|Release 18/18|
|v1.1.0|策略推荐与三档回放|Debug、Release 各 18/18|
|v1.2.0|PR #23 的版本说明|记录为 18/18，未在本轮重新检出|
|v1.2.1|原始记录与本轮复测|Qt 6.9.3 与 6.12.0 分别留存|

## 附录　原始发布阶段记录


2026 年 12 月 21 日，在 Windows x64 使用 Qt 6.9.3、MinGW 13.1.0、CMake 3.30.5 和 Ninja 进行 Release 构建。18 项自动测试全部通过，另用 Windows 平台插件运行界面测试，退出码为 0。

### 复测重点

- 5×5 固定盘共有 9 个合法交换。按从 1 开始的行列编号，第 3 行第 3 列向下交换，首轮消除 6 颗，推荐分为 60。
- 8×8 固定盘从 200 分开始，第一轮消除 3 格得到 30 分。第二轮以 230 分开始，三档回放均校验得分公式、终盘与历史深度。
- 拖回原格、拖过边界和按 Esc 均取消交换。动画锁定输入，结束后可继续操作。
- 检查横竖五连、双向交换五种颜色、单格转换、道具余量与整步撤销。回放转换不会再次消耗道具。

### 测试明细

| 用例 | 结果 | 耗时（秒） |
| --- | --- | ---: |
| game_view | 通过 | 8.90 |
| gameplay_boundaries | 通过 | 0.06 |
| gameplay_cascade | 通过 | 0.06 |
| gameplay_intersection | 通过 | 0.07 |
| gameplay_lines | 通过 | 0.07 |
| gameplay_nonadjacent | 通过 | 0.07 |
| gameplay_restart | 通过 | 0.06 |
| gameplay_rollback | 通过 | 0.07 |
| gameplay_undo_capacity | 通过 | 0.06 |
| turn_board | 通过 | 0.07 |
| turn_bounds | 通过 | 0.07 |
| turn_cascade | 通过 | 0.06 |
| turn_history | 通过 | 0.06 |
| turn_input | 通过 | 0.06 |
| turn_limit | 通过 | 0.07 |
| turn_rollback | 通过 | 0.07 |
| turn_shuffle | 通过 | 0.07 |
| turn_stack | 通过 | 0.06 |

### 复现

按 [构建说明](../README.md) 执行构建和 CTest。要单独运行 Windows 界面用例，在仓库根目录运行以下命令。

    ./build/release/GameViewTest.exe -platform windows

[界面演示](ui.md) · [固定棋盘测试设计与历史记录](gameplay-tests.md)
