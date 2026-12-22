# 项目管理记录

北京交通大学 · 数据结构综合实训 · 宝石消消乐 · v1.2.1

[代码仓库](https://github.com/MengPaul07/Jewel-Match) · [版本记录](../CHANGELOG.md) · [任务看板](https://github.com/MengPaul07/Jewel-Match/issues) · [合并记录](https://github.com/MengPaul07/Jewel-Match/pulls?q=is%3Apr+is%3Amerged)

## 分工与协作

|成员与账号|主要分支|实际工作与证据|
|---|---|---|
|赵晨阳 · bobemanek767-lgtm|feature/turn、feature/strategy-replay|组织拆分与集成，完成回合、计分、整步撤销、首轮收益推荐、连消飘字与倍速回放，发布 v1.0.1、v1.1.0。[#1](https://github.com/MengPaul07/Jewel-Match/pull/1)、[#16](https://github.com/MengPaul07/Jewel-Match/pull/16)、[#18](https://github.com/MengPaul07/Jewel-Match/pull/18)、[#20](https://github.com/MengPaul07/Jewel-Match/pull/20)、[#21](https://github.com/MengPaul07/Jewel-Match/pull/21)、[#22](https://github.com/MengPaul07/Jewel-Match/pull/22)|
|刘腾俊 · MengPaul07|feature/board|建立初始工程与容器框架，完成初盘、扫描去重、队列消除、重力补齐、合法步和死局洗牌。8fbc3f8、[#17](https://github.com/MengPaul07/Jewel-Match/pull/17)|
|严子宁 · MrNucleus|feature/ui|宝石绘制、交互、初版提示与逐轮动画。随后实现科幻场景、拖动、小星、彩虹球及道具，扩展快照和提示。[#19](https://github.com/MengPaul07/Jewel-Match/pull/19)、[#23](https://github.com/MengPaul07/Jewel-Match/pull/23)|
|崔津硕 · Amynos634|test/gameplay|固定棋盘与补充序列、8 个集成场景、终盘逐格校验及验收报告。c16e527，由 [#21](https://github.com/MengPaul07/Jewel-Match/pull/21) 集成|

## 变更与集成

按功能建分支，共享接口在 game.h 协调。组员提交功能代码后，由集成人核对改动与测试，再通过 PR 合入 main。构建目录和本机 Qt 路径留在本地。新增测试目标在 CMake 中登记，固定补充只在 GameplayTest 内启用。

- 基线阶段将 Game 的成员实现按文件拆开，减少多人同时修改 game.cpp 的冲突。先合入棋盘，再验证回合与窗口。初版窗口的提示和动画由严子宁实现。
- 验收阶段由崔津硕提供固定数据，赵晨阳集成测试并发布。v1.1.0 在原提示与动画上追加首轮收益比较、得分反馈、历史帧回放。
- 道具阶段由严子宁扩展交换、结算和撤销边界。测试增加库存恢复、转换不扣二次库存、拖动取消和多轮回放校验。两次迭代共用 PR #23。

## 任务与验收状态

2026-12-22 核对 GitHub，14 项中 11 项已关闭。#11 已有[独立报告](gameplay-tests.md)与合并记录，#14 已有[双配置复测](testing.md)，两项待线上确认。#15 仍在准备。以下任务号与 GitHub 一致。

|任务|负责人|关联文件|依赖|验收|
|---|---|---|---|---|
|[#2](https://github.com/MengPaul07/Jewel-Match/issues/2) 拆分 Game|赵晨阳|src、CMakeLists.txt|Game|原窗口启动自检通过|
|[#3](https://github.com/MengPaul07/Jewel-Match/issues/3) 生成初盘|刘腾俊|board.cpp|findMatches、hasValidMove|无三连且可走|
|[#4](https://github.com/MengPaul07/Jewel-Match/issues/4) 扫描并入队消除|刘腾俊|board.cpp、queue.h|marked、Queue|十字只出队五次|
|[#5](https://github.com/MengPaul07/Jewel-Match/issues/5) 按列下落补齐|刘腾俊|board.cpp|removeMatches|无零且原顺序不变|
|[#6](https://github.com/MengPaul07/Jewel-Match/issues/6) 校验交换并回退|赵晨阳|game.cpp|findMatches|无效盘分栈均不变|
|[#7](https://github.com/MengPaul07/Jewel-Match/issues/7) 调度级联计分|赵晨阳|game.cpp|dropAndFill|3、4 格累计 110|
|[#8](https://github.com/MengPaul07/Jewel-Match/issues/8) 整步撤销|赵晨阳|stack.h、game.cpp|Snapshot|33 步淘汰最早一步|
|[#9](https://github.com/MengPaul07/Jewel-Match/issues/9) 宝石与选中反馈|严子宁|gameview.cpp|refreshBoard|五类可区分、取消选中正确|
|[#10](https://github.com/MengPaul07/Jewel-Match/issues/10) 检测合法步|刘腾俊|board.cpp|findMatches|死盘返回假且不改盘|
|[#11](https://github.com/MengPaul07/Jewel-Match/issues/11) 固定盘验收|崔津硕|tests/、docs/testing.md|trySwap|四项最低测试附实测记录|
|[#12](https://github.com/MengPaul07/Jewel-Match/issues/12) 提示与洗牌|刘腾俊、严子宁|board.cpp、gameview.cpp|hasValidMove、shuffleBoard、首轮试换|提示可走且洗牌后稳定|
|[#13](https://github.com/MengPaul07/Jewel-Match/issues/13) 动画反馈|严子宁|gameview.cpp|State、playFrames|播放期间禁止重复操作|
|[#14](https://github.com/MengPaul07/Jewel-Match/issues/14) 集成回归|赵晨阳、崔津硕|src、tests/|各模块 PR|缺陷有复现步骤和复测结果|
|[#15](https://github.com/MengPaul07/Jewel-Match/issues/15) 答辩整理|赵晨阳统筹，全员核对|docs/|提交历史和测试记录|可复演且贡献与提交一致|

## 风险与复核

随机补充会改变连消结果。固定盘集成测试检查精确终盘，正式包试玩只验证规则和状态。回放读已记录的帧，撤销恢复快照，两者分开验证。若回归失败，记录版本、棋盘、操作、预期、实际与复测结果，保留上一个可运行发布包。
