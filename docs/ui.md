# 宝石显示、提示与回合动画

严子宁（MrNucleus），分支 `feature/ui`。负责 [#9 宝石与选中反馈](https://github.com/MengPaul07/Jewel-Match/issues/9)、[#12 提示展示](https://github.com/MengPaul07/Jewel-Match/issues/12)和 [#13 动画反馈](https://github.com/MengPaul07/Jewel-Match/issues/13)。

## v1.1.0 新增交互

提示对每个可行交换统计去重标记数。按行优先，每格先右后下，同分保留最先发现的走法。金框给出交换点，青色覆盖预测消除位置。计算范围为首轮，不模拟随机补充。

连消时从相邻帧读取分差，在消除格的中心绘制上浮得分和粒子。保留最近一次有效交换的起止坐标与帧序列，额外空间 O(KN)，K 为级联轮数，N 为格数。回放读取这些帧，跳过匹配、随机补充及历史入栈。播放期间锁定操作，播放结束恢复最终分数。撤销和重新开始会清除回放。

## 用固定盘演示一次交换

下图来自 [界面测试](../tests/ui.cpp) 的 Windows 窗口。坐标从零开始，初始分数为 200，历史为空。普通启动会随机生成棋盘，提示位置随之变化。

<img src="ui-hint.png" width="440" alt="金色虚线标出第二列最下面两格，当前得分为 200，撤销次数为 0">

1. 点击同一格两次，实线框出现再消失。选择一格后点击对角格，实线框移到新格。方向键可以移动焦点，回车或空格可选中。
2. 点击“提示”，检查两处金色虚线框。此时分数、盘面和历史均不变。
3. 依次点击 (6, 1) 和 (7, 1)。蓝菱形落到底行，最左侧三颗蓝菱形消除，得到 30 分。下落后底行形成三个绿色方形，第二轮至少得 60 分。随机补充可能产生额外匹配，最终得分至少为 290。
4. 播放期间连续点击其他格、提示、撤销和重新开始，确认只产生一份历史记录。动画结束后点击一次“撤销”，所有格子回到原位，分数恢复 200，撤销按钮禁用。
5. 无效交换单独用循环排列的死盘验证。交换 (0, 0) 和 (0, 1)，两颗宝石回到原位，分数与历史不变。

## 界面如何使用数据结构

| 结构 | 用途 | 开销 |
| --- | --- | --- |
| 二维数组和坐标 | `board_[r][c]` 与 `buttons_[r][c]` 按相同行列下标对应。用行差、列差绝对值之和判断相邻。 | 单格定位和相邻判断 O(1)，整盘刷新 O(N) |
| 连续存储的画面序列 | `QVector<Frame>` 保存每阶段宝石编号和分数，以 `r * cols_ + c` 访问格子，时间轴按顺序读出。 | F 张画面占 O(FN) 空间，单次重绘 O(N) |
| 撤销栈 | 读取 `empty()` 和 `size()` 控制按钮及次数。只有回合模块管理快照。 | 查询 O(1) |

N 为格子数，最多 256。现有 `hasValidMove()` 只返回真假。[界面代码](../src/gameview.cpp) 在用户请求提示时向右、向下枚举相邻对，试换后调用 `findMatches()`，检查交换点并立即换回。不会调用计分、随机补充或入栈操作。最坏进行 O(N²) 次格子检查。后续若棋盘模块提供直接返回两个坐标的接口，可替换这段枚举。

## 动画与回合的边界

[回合模块](../src/game.cpp) 仍然同步完成一次交换。在每轮消除计分和下落补齐后各调用一次 `refreshBoard()`，记录真实中间盘面。回放时按列从下往上找非空格，得到每颗宝石的起点，负行号表示新宝石从顶部进入。如果洗牌改变了最终盘面，额外展示洗牌结果。若整步失败，抛弃中间画面，只播放回弹。

播放时禁用棋盘、四个操作按钮和倍速选择，并通过 `Swapping`、`Resolving` 阻止重入。最后一次 `finished` 恢复 `Ready`，清空临时画面并刷新。隐藏窗口保留同步路径，现有回合测试无须等待动画。

## 验证记录

Windows 64 位，Qt 6.9.3，MinGW 13.1.0，CMake 3.30.5，Ninja 1.12.1。基于主分支 `9b1e8f2`。在已配置 Qt 的终端中执行以下命令，先将 Qt6_ROOT 设为本机的 mingw_64 目录。若已配置 local-debug，可将前两条命令换成 cmake --preset local-debug 和 cmake --build --preset local-debug。

```powershell
cmake --preset debug -DJEWEL_TURN_TESTS=ON -DCMAKE_PREFIX_PATH="$env:Qt6_ROOT"
cmake --build --preset debug
.\build\debug\JewelMatch.exe --smoke-test
ctest --test-dir build/debug --output-on-failure
ctest --test-dir build/debug -R game_view --repeat until-fail:5 --output-on-failure
.\build\debug\GameViewTest.exe -platform windows
```

本机启动自检和 Windows 平台界面测试均返回 0，CTest 共 10 项通过。界面用例额外连续运行 5 次通过，覆盖 3×3、8×8、16×16 三种尺寸。若要保存窗口截图，可将环境变量 `JEWEL_CAPTURE` 设为已有的空目录，再运行最后一条命令。
