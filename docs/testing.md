# 宝石消消乐 v1.2.1 · 道具版 · 测试记录

2026 年 12 月 21 日，在 Windows x64 使用 Qt 6.9.3、MinGW 13.1.0、CMake 3.30.5 和 Ninja 进行 Release 构建。18 项自动测试全部通过，另用 Windows 平台插件运行界面测试，退出码为 0。

## 复测重点

- 5×5 固定盘共有 9 个合法交换。按从 1 开始的行列编号，第 3 行第 3 列向下交换，首轮消除 6 颗，推荐分为 60。
- 8×8 固定盘从 200 分开始，第一轮消除 3 格得到 30 分。第二轮以 230 分开始，三档回放均校验得分公式、终盘与历史深度。
- 拖回原格、拖过边界和按 Esc 均取消交换。动画锁定输入，结束后可继续操作。
- 检查横竖五连、双向交换五种颜色、单格转换、道具余量与整步撤销。回放转换不会再次消耗道具。

## 测试明细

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

## 复现

按 [构建说明](../README.md) 执行构建和 CTest。要单独运行 Windows 界面用例，在 Source 目录运行以下命令。

    ./build/release/GameViewTest.exe -platform windows

[界面演示](ui.md) · [固定棋盘测试设计与历史记录](gameplay-tests.md)
