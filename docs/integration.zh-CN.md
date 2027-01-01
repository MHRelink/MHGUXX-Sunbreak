# 双刀接入说明 · v0.9-Relink

[首页](../README.md) · [English](integration.en.md) · [接口声明](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/0e139e04cda71e5d8a4e6b399dbffe6c6f87baa4/include/sunbreak_api.h) · [构建与结算](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/0e139e04cda71e5d8a4e6b399dbffe6c6f87baa4/docs/planner.md)

`rise-db` v2.4-Relink 负责选择风格、动作、替换技和个人设置。可选模块 `sunbreak-core` 负责配装、任务快照和本机属性。双刀通过 Relink RM 的 `sunbreak.rules` ABI 1 请求能力。没有核心或没有有效方案时，双刀沿用自己的设置。

1. 在村里选择曙光风格并确认配装。每个角色槽在核心 data 目录中使用一对 plan 文件，包含当前方案和八套组合。
2. 出发时锁定已确认的配装。本机公会双刀上报所有权后，核心提供十项技能等级，包括零级。双刀继续使用自己的替换技。
3. 核心在基础值与技能查询时处理 GU 原生装备效果，保留后续道具增益。与第三方共享同一技能位时无法可靠区分来源。任务菜单只读，Y 交还 GU。
4. 回村释放快照。选回 GU 或换武器后不接管。无需重写装备、技能位图、GU 存档或双刀个人配置。

[兼容库登记](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/30)记录共享入口和已测组合。新增武器需要单独验证所有权、重复加成、独立运行和回村恢复。
