# 版本迭代记录

## v1.5.6 · 星海流光

顺序表管理提示与回放，位集合记录冰层和五连落点，库存随快照按值保存。新增容器边界与深拷贝测试。


## v1.5.5 · 星海流光

修复通关或步数用完后透明结算窗口阻塞棋盘的问题。新增实机动画结束、确认结算、连续过关和第十关回到第一关的回归测试。


## v1.5.4 · 星海流光

步数用完时展示蓝宝石星轨动画、双目标进度和重试建议。只提示尚未达成的目标，重试保留本关奖励。


## v1.5.3 · 星海流光

连消艺术字采用弧形排字、逐字回弹和扫光。模式切换、重开和下一关增加渐变过渡，成就墙与通关窗口支持滑入淡出。


## v1.5.2 · 星海荣誉

通关界面换为星轨与金星动画，分开展示本关步数、得分、下一关奖励和新称号。第十关完成后可重新挑战第一关。


## v1.5.1 · 星海荣誉

闯关目标改为双进度条，分别显示宝石消除和破冰数量、百分比与达成状态。放大关卡、步数和模式入口文字，最后三步高亮提醒，闯关撤销按钮显示剩余次数。


## v1.5.0 · 星海荣誉

六枚常驻称号和成就墙。首次通关、十步内通关、单关使用三次道具、三轮连消、无道具通关和通过第十关均可获奖，按过关时的状态判定。仅本机保存。


## v1.4.0 · 冰域

自由模式与十关挑战可切换。每关基础 16 步，消除目标从 20 递增到 56，须清空冰层。通关随机增加下一关道具、3 步或一次撤销。自动保存下一关，重试保留奖励。


## v1.3.0 · 星芒

彩虹球清色增加流光轨迹，五消和连消触发渐变描边艺术字，精彩回合延长展示时间。


下表按发布时间倒序排列，日期为 2026 年北京时间。发布者负责生成 Release，开发分工见[项目管理记录](docs/team.md)。

|版本|日期|标签提交|更新|发布者|关联 PR|
|---|---|---|---|---|---|
|[v1.2.1](https://github.com/MengPaul07/Jewel-Match/releases/tag/v1.2.1)|12-21|[8095b37](https://github.com/MengPaul07/Jewel-Match/commit/8095b37)|五连生成彩虹球，加入四种道具，撤销同步恢复库存。|严子宁|[#23](https://github.com/MengPaul07/Jewel-Match/pull/23)|
|[v1.2.0](https://github.com/MengPaul07/Jewel-Match/releases/tag/v1.2.0)|12-21|[7d23771](https://github.com/MengPaul07/Jewel-Match/commit/7d23771)|星际场景、拖动交换、小星文字与表情反馈。|严子宁|[#23](https://github.com/MengPaul07/Jewel-Match/pull/23)|
|[v1.1.0](https://github.com/MengPaul07/Jewel-Match/releases/tag/v1.1.0)|12-21|[744f7cf](https://github.com/MengPaul07/Jewel-Match/commit/744f7cf)|枚举首轮收益、预览消除范围，增加连消飘字和三档回放。|赵晨阳|[#22](https://github.com/MengPaul07/Jewel-Match/pull/22)|
|[v1.0.1](https://github.com/MengPaul07/Jewel-Match/releases/tag/v1.0.1)|12-21|[a395ee4](https://github.com/MengPaul07/Jewel-Match/commit/a395ee4)|合入固定棋盘与可控补充序列，自动测试由 10 项增至 18 项。|赵晨阳|[#21](https://github.com/MengPaul07/Jewel-Match/pull/21)|
|[v1.0](https://github.com/MengPaul07/Jewel-Match/releases/tag/v1.0)|12-18|[d47d190](https://github.com/MengPaul07/Jewel-Match/commit/d47d190)|基础三消、级联计分、整步撤销、提示与动画。|严子宁|[#1](https://github.com/MengPaul07/Jewel-Match/pull/1)、[#17](https://github.com/MengPaul07/Jewel-Match/pull/17)、[#18](https://github.com/MengPaul07/Jewel-Match/pull/18)、[#19](https://github.com/MengPaul07/Jewel-Match/pull/19)|

## 版本与证据

- v1.2.0 和 v1.2.1 由两次提交构成，通过同一份 [PR #23](https://github.com/MengPaul07/Jewel-Match/pull/23) 合并。v1.2.1 与合并提交 a0c3c52 的文件树一致。可[对比这两版](https://github.com/MengPaul07/Jewel-Match/compare/v1.2.0...v1.2.1)。
- v1.0 标签保留早期工程版本字段，后续由 [PR #20](https://github.com/MengPaul07/Jewel-Match/pull/20) 校正。历史记录见[初版复测](https://github.com/MengPaul07/Jewel-Match/blob/44d7098/docs/testing.md)、[v1.1.0 汇总](https://github.com/MengPaul07/Jewel-Match/blob/v1.1.0/docs/testing.md)和[当前测试](docs/testing.md)。
- 每版发布页均有 Windows x64 压缩包。复现实验时请同时记录标签、编译套件与测试目标，避免混用不同版本的截图和成绩。
