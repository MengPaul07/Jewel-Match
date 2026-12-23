# 宝石消消乐 v1.5.3 · 星海流光版

**v1.5.3 · 星海流光**  连消艺术字采用弧形排字、逐字回弹和扫光。模式切换、重开和下一关增加渐变过渡，成就墙与通关窗口支持滑入淡出。

**v1.5.2 · 星海荣誉**  通关界面换为星轨与金星动画，分开展示本关步数、得分、下一关奖励和新称号。第十关完成后可重新挑战第一关。

**v1.5.1 · 星海荣誉**  闯关目标改为双进度条，分别显示宝石消除和破冰数量、百分比与达成状态。放大关卡、步数和模式入口文字，最后三步高亮提醒，闯关撤销按钮显示剩余次数。

**v1.5.0 · 星海荣誉**  六枚常驻称号和成就墙。首次通关、十步内通关、单关使用三次道具、三轮连消、无道具通关和通过第十关均可获奖，按过关时的状态判定。仅本机保存。

**v1.4.0 · 冰域**  自由模式与十关挑战可切换。每关基础 16 步，消除目标从 20 递增到 56，须清空冰层。通关随机增加下一关道具、3 步或一次撤销。自动保存下一关，重试保留奖励。

**v1.3.0 · 星芒**  彩虹球清色增加流光轨迹，五消和连消触发渐变描边艺术字，精彩回合延长展示时间。

[下载 Windows x64](https://github.com/MengPaul07/Jewel-Match/releases/tag/v1.5.3) · [版本记录](CHANGELOG.md) · [项目设计](docs/design.md) · [项目管理](docs/team.md) · [测试报告](docs/testing.md)

在 v1.2.0 的科幻界面与小星文字播报基础上，加入四种限量道具和棋盘彩虹球。五连得到的球直接出现在棋盘上，道具栏的彩虹球则可以改变任意一颗普通宝石。

提示按首轮去重得分推荐交换，不预测随机补充。同分优先五连。小星只用文字气泡和机器人表情播报。可用 0.5×、1×、2× 回放最近的有效操作，回放不重新计分。撤销或重开会清空回放。


数据结构综合实训：用 Qt 实现宝石消消乐。项目使用原生二维数组保存棋盘，用手写循环队列管理待消除坐标，用顺序栈保存撤销快照。

## 操作方式

棋盘用五种颜色和轮廓区分宝石。按住鼠标左键，将宝石拖到上、下、左、右相邻的一格，松开即可交换。拖回原格或按 Esc 可取消。也可以依次点击两颗相邻宝石，或用方向键移动焦点，按回车或空格选中。横向或纵向连成三颗即可消除。点击“提示”后，金色虚线框会标出一组可以交换的宝石。

无效交换自动回弹，连消按轮次计分。动画结束后，“撤销”可逐步恢复最近 32 个有效回合，“重新开始”生成新盘并清空分数与历史。详见[界面演示](docs/ui.md)和[回合测试记录](docs/turn-tests.md)。

各模块的开发和验收进度见 [任务列表](https://github.com/MengPaul07/Jewel-Match/issues)。

## 五连与道具

横向或纵向排成至少五颗同色宝石时，棋盘会在组成五连的交换落点生成一颗彩虹球。下落连消形成的五连会在连线中部生成彩虹球。新球在本回合内保持原位。提示比较首轮消除得分，同分时优先五连。

将彩虹球和上下左右任意一颗普通宝石交换，即可消耗这颗球并清除全盘同色宝石，无需凑成三连。反向拖动也有效。两颗彩虹球互换不会触发消除。

| 道具 | 每局初始数量 | 作用 |
| --- | ---: | --- |
| 星锤 | 3 | 移除选中的一颗宝石 |
| 爆破弹 | 2 | 清除以目标为中心的 3×3 区域，超出棋盘的部分忽略 |
| 十字炮 | 1 | 清除目标所在行和列，交点只计一次 |
| 彩虹球 | 1 | 将任选的一颗普通宝石原地变成彩虹球。转换不计分，点到已有的彩虹球不扣次数 |

点击道具，移动鼠标预览范围，点击目标使用。再点同一道具或按 Esc 取消。道具直接清除的宝石每颗得 10 分，后续连消继续按轮次计分。撤销会同时还原棋盘、得分和道具数量。重新开始会重置所有数量。

## 小星播报

棋盘下方的小星会在回合结束时显示得分和连消次数。点击“提示”后，小星会从左上角第 1 行第 1 列开始计数，告诉你从哪一格向哪个方向交换。撤销和重新开始时，气泡也会更新。

小星只使用文字气泡和机器人表情。提示时歪头，得分时微笑，连消时跃起并点亮星光。所有反馈均在本地绘制，不联网、不播放声音。

## 构建与测试

本版使用 C++17、Qt 6.9.3 MinGW 64 位、MinGW 13.1.0、CMake 和 Ninja。可以在 Qt Creator 打开本目录的 CMakeLists.txt，选择与 Qt 匹配的 MinGW 套件。Windows 运行包可直接启动 JewelMatch.exe。

命令行构建时，先在 Qt 开发终端配置好 Qt、MinGW、CMake 和 Ninja 的 PATH，将 Qt6_ROOT 指向本机 Qt 的 mingw_64 目录。进入仓库根目录后运行以下命令。

    cmake --preset release -DJEWEL_TURN_TESTS=ON -DCMAKE_PREFIX_PATH="$env:Qt6_ROOT"
    cmake --build --preset release
    ctest --test-dir build/release --output-on-failure
    ./build/release/JewelMatch.exe

## 模块分工与迭代贡献

|成员与账号|主要分支|实际工作与证据|
|---|---|---|
|赵晨阳 · bobemanek767-lgtm|feature/turn、feature/strategy-replay|组织拆分与集成，完成回合、计分、整步撤销、首轮收益推荐、连消飘字与倍速回放，发布 v1.0.1、v1.1.0。[#1](https://github.com/MengPaul07/Jewel-Match/pull/1)、[#16](https://github.com/MengPaul07/Jewel-Match/pull/16)、[#18](https://github.com/MengPaul07/Jewel-Match/pull/18)、[#20](https://github.com/MengPaul07/Jewel-Match/pull/20)、[#21](https://github.com/MengPaul07/Jewel-Match/pull/21)、[#22](https://github.com/MengPaul07/Jewel-Match/pull/22)|
|刘腾俊 · MengPaul07|feature/board|建立初始工程与容器框架，完成初盘、扫描去重、队列消除、重力补齐、合法步和死局洗牌。8fbc3f8、[#17](https://github.com/MengPaul07/Jewel-Match/pull/17)|
|严子宁 · MrNucleus|feature/ui|宝石绘制、交互、初版提示与逐轮动画。随后实现科幻场景、拖动、小星、彩虹球及道具，扩展快照和提示。[#19](https://github.com/MengPaul07/Jewel-Match/pull/19)、[#23](https://github.com/MengPaul07/Jewel-Match/pull/23)|
|崔津硕 · Amynos634|test/gameplay|固定棋盘与补充序列、8 个集成场景、终盘逐格校验及验收报告。c16e527，由 [#21](https://github.com/MengPaul07/Jewel-Match/pull/21) 集成|

[需求与规则](docs/requirements.md) · [协作规范](CONTRIBUTING.md) · [固定盘验收](docs/gameplay-tests.md)
