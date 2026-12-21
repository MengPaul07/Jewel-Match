# Jewel Match 测试记录

## v1.1.0

Windows x64、Qt 6.12.0、MinGW 13.1.0。Debug 18/18（3.09 秒），Release 18/18（2.50 秒）。Release 的 game_view 另连续通过 5 次，Windows 平台截图见[连消回放](replay.png)。

- [界面用例](../tests/ui.cpp)新增 5×5 固定盘 41434 / 14313 / 11322 / 33124 / 14411。9 种合法交换，首个仅得 30 分。选中从零计数的 (2,2) 与 (3,2)，首轮得 60 分。提示后盘面、分数和历史不变。
- 用原 8×8 连消盘逐一验证 0.5×、1×、2× 回放，检查第二轮开始时分数 230、倍率公式、播放期间输入锁、终盘与栈深不变以及撤销清除回放。

## v1.0.1

Release 18/18（2.51 秒）。在原 10 项上增加 8 个固定盘场景，详见[测试与验收报告](gameplay-tests.md)。确定性补充仅在 GameplayTest 启用。下方命令可在对应版本复测，建议各版本使用独立构建目录。

## v1.0 历史记录

2026-12-18 · Windows x64 · 组长集成复测

[v1.0 标签](https://github.com/MengPaul07/Jewel-Match/tree/v1.0) 指向 d47d190，与界面合并提交 ff8884a 的文件内容一致。复测提交 108a9fb 将 CMake 工程版本从 0.1.0 修正为 1.0.0，并加强棋盘断言。游戏源码 src/ 未变。历史标签保留原工程版本字段。

## 构建与执行

Qt 6.12.0、MinGW 13.1.0、CMake 3.30.5、Ninja 1.12.1。两次全新构建的 CMAKE_PROJECT_VERSION 均为 1.0.0。

|配置|CTest 结果|总耗时|窗口启动自检退出码|
|---|---|---|---|
|Debug|10/10|1.73 秒|0|
|Release|10/10|1.61 秒|0|

在配置好 Qt 和 MinGW 的开发终端中执行。Qt6_ROOT 指向 Qt 桌面套件根目录。复测 Release 时把第一行改为 Release。

```powershell
$mode = "Debug"
$b = "build/review10-$mode"
cmake -S . -B $b -G Ninja "-DCMAKE_PREFIX_PATH=$env:Qt6_ROOT" "-DCMAKE_BUILD_TYPE=$mode" -DJEWEL_TURN_TESTS=ON
cmake --build $b
ctest --test-dir $b --output-on-failure --output-junit results.xml
& "$b/JewelMatch.exe" --smoke-test
```

## 十项自动化测试

两种构建均通过。前两项使用正式棋盘，后八项使用可控的棋盘替身或直接检查数据结构。坐标从 0 开始。

|用例|输入与验收条件|实测结果|
|---|---|---|
|[turn_board](../tests/turn_board.cpp)|生成 20 盘，检查四边无效交换、死局、洗牌、十字消除和连续下落|开局稳定可走，死局检测不改盘，洗牌保留数量。交点去重后消除 5 格，各列原有宝石顺序不变，补齐后全为 1～5|
|[game_view](../tests/ui.cpp)|选中、取消、提示、无效回弹、逐轮动画与播放期间重复操作|固定盘提示 (6,1) 和 (7,1)，动画中输入无效，结算后仅一条历史，撤销恢复 200 分。覆盖 3×3、8×8、16×16|
|turn_stack|容量 1 和 3，满栈覆盖及反复绕回|淘汰最早元素，弹出顺序正确|
|turn_bounds|16×7 四角分别向内交换，另测越界、对角与同色|8 次有效试换均可恢复，非法输入不触发扫描|
|turn_rollback|无匹配、无关位置匹配及消除数量异常|盘面、分数和原有栈深不变|
|turn_cascade|按顺序返回 3 格、4 格|30 + 80 = 110 分，仅一份快照，64 位计分通过|
|turn_limit|每轮 4 格，分别要求 100、101 轮|100 轮累计 202000 分，超限整步回滚|
|turn_shuffle|分别模拟洗牌成功和失败|成功随回合撤销，失败还原原盘|
|turn_history|33 个有效回合后连续撤销并重开|只能撤销 32 步，余 40 分，重开清零|
|turn_input|用 Qt 按钮触发交换和撤销|累计 110 分，撤销后恢复原盘，按钮禁用|

## 课程最低验收与复现边界

- 无效交换和边界操作使用循环盘，格值为 1 + (行 + 列) % 5。首末行互换第 0、1 列，首末列互换第 0、1 行，逐格比较原盘。
- 十字去重在循环盘上将 (3,3) 和四邻改为 2。实际移除 5 格，按首轮规则应计 50 分。此用例直接调用移除接口，未单独断言界面显示 50 分。
- [固定连消盘与操作](turn-tests.md)从 200 分开始，真实随机补充至少两轮，最终不低于 290 分，无空格，撤销后逐格还原。固定 3、4 格的精确倍率另由 [turn_cascade](../tests/turn.cpp) 验证。
- [界面演示](ui.md)记录交互步骤。独立固定盘记录、缺陷复现与团队复验继续在 #11、#14 跟踪。

## Windows 发布包

从 [v1.0](https://github.com/MengPaul07/Jewel-Match/releases/tag/v1.0) 下载 JewelMatch-v1.0-Windows-x64.zip，SHA-256 与远端一致。

```text
828002e5bf09f22da1d3d64f56d757c44ca62e0e5366a7bc6660b14f58c3b19e
```

解压到含中文和空格的目录，进程 PATH 仅保留 Windows 系统目录，从临时目录启动。启动自检返回 0，正常启动时进程响应，Qt 6.9.3、MinGW 运行库和 qwindows.dll 均从解压目录加载。此项检查覆盖部署与启动，未在第二台电脑上复测。
