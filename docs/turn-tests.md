# 回合模块测试记录

以下保留回合开发阶段的 8 项和 9 项结果。界面合入后的 10 项结果见 [v1.0 集成复测](https://github.com/MengPaul07/Jewel-Match/blob/44d7098/docs/testing.md)，最新报告见[当前复测](testing.md)。

2026-12-18，提交 20bf88c。Windows、Qt 6.12.0、MinGW 13.1.0、CMake 3.30.5、Ninja 1.12.1。

|构建|CTest 通过数|运行耗时|JewelMatch --smoke-test 退出码|
|---|---|---|---|
|Debug|8/8|0.31 秒|0|
|Release|8/8|0.29 秒|0|

## 复现方式

在配置好 Qt 与匹配编译器的开发终端中执行。复测 Release 时同时替换构建目录和构建类型。

```powershell
cmake -S . -B build/turn-Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DJEWEL_TURN_TESTS=ON
cmake --build build/turn-Debug
ctest --test-dir build/turn-Debug --output-on-failure --output-junit results.xml
./build/turn-Debug/JewelMatch.exe --smoke-test
```

## 逐项结果

两种构建均通过下列断言。TurnTest 使用真实 game.cpp、gameview.cpp 和 stack.h，测试替身按脚本返回匹配标记和消除数量。正式程序仍链接 board.cpp。

|CTest 用例|输入与实测结果|
|---|---|
|turn_stack|容量 3，连续写至 20 后弹出 20，再写 21，弹出 21、19、18。容量 1 仅保留最后值|
|turn_bounds|16×7 盘四角向内共 8 次，第二格匹配均得 40 分且能还原。非法坐标、同色等未进入扫描|
|turn_rollback|已有一步历史时，未匹配、无关匹配以及数量 -1、0、1、2、10（3×3 盘）均逐格复原，保留原来一步|
|turn_cascade|消除 3、4 格后共 110 分，扫描 3 次、补齐 2 次、仅压栈一次。跨过 32 位有符号上限后可撤销|
|turn_limit|100 轮每轮 4 格共 202000 分。再发起需 101 轮的交换，执行 100 轮后恢复原分和历史|
|turn_shuffle|模拟洗牌失败后还原。成功时一并撤销洗牌和本次得分|
|turn_history|33 步共 1320 分，追加无效及超限操作后仍能撤销 32 步，剩 40 分，重开归零|
|turn_input|通过 Qt 按钮选择相邻两格，结算至 110 分，点击撤销后原盘恢复且撤销按钮禁用|

结算替身还会尝试重开、撤销和再次交换，检查状态锁。以上不验证真实匹配算法、交叉去重、补齐盘面或洗牌质量。真实棋盘合入后按[集成验收](testing.md)单独记录。

## 接入棋盘后的复测

合入 PR #17 的棋盘代码后，新增 turn_board。Debug 9/9（0.38 秒），Release 9/9（0.36 秒），正式程序启动自检均返回 0。Release 单独重复 turn_board 30 次全部通过。

[联调用例](../tests/turn_board.cpp)直接链接正式 board.cpp。每次检查 20 个随机初盘、固定盘四边无效交换、死局洗牌前后的宝石数量、十字交点只移除一次和下落补满。另用以下初盘从 200 分开始，通过按钮执行 20 次交换和整步撤销。

```text
12345123
23451234
34512345
45123451
51234512
34512345
21345212
12133434
```

以 0 为起点，点击 (6,1) 和 (7,1)。底行左侧形成 111，消除后原 (6,2) 的 3 落到底行，与右侧两个 3 形成第二轮。至少获得 30 + 60 分，额外的随机连消可能继续加分。结算后检查无空格、无残留匹配、存在合法步、历史仅一条。点击 Undo 后逐格比对并验证分数恢复至 200。精确倍率由固定消除数量的 turn_cascade 单独核对。
