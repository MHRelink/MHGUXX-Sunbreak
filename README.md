# MHGUXX Sunbreak · 曙光毕业配装与战斗系统

[中文接入说明](docs/integration.zh-CN.md) · [English](#english) · [开发 PR / Development](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/1) · [兼容登记 / Registration](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/30)

**v0.9-Relink 开发测试版 · MHGU 1.4.0 · 单人离线**
使用 [MHGUXX-Relink](https://github.com/MHRelink/MHGUXX-Relink) 的 RM API，为团队的[曙光双刀](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db)提供独立配装与任务结算。当前只接入双刀。双刀可以单装，无需核心。

| 场景 | 玩家会看到什么 |
| --- | --- |
| 村内选择曙光双刀风格 | 道具箱 → 更改·出售装备 → 选择装备，按 X 打开配装。选择毕业双刀、防具、护石、花链和珠子，可登记八套组合。 |
| 携带已确认的配装出发 | 锁定本次配装，替换本机基础数值，隔离 GU 装备技能查询。保留 GU 模型、斩味机制和道具增益。 |
| 任务中查看能力值或装备详情 | 对照配装值与任务数值，查看装饰品和技能。Y 查看 GU 原页。任务中只能查看。 |
| 回村切回 GU、换武器或没有有效方案 | 核心停止接管。配装按角色槽单独保存，不写入 GU 存档。 |

**范围**　使用本地曙光数据，收录 66 把双刀和 127 件防具。护石使用模板，技能按条目标注支持程度。25 种可选百龙珠中已有 7 种接入战斗。未覆盖全部条件技能、炼化或联机。公开仓库不附带游戏素材、转储或安装包。

[当前实现与测试源码](https://github.com/MHRelink/MHGUXX-Sunbreak/tree/0e139e04cda71e5d8a4e6b399dbffe6c6f87baa4) · [配装数据与构建参数](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/0e139e04cda71e5d8a4e6b399dbffe6c6f87baa4/docs/planner.md) · [操作说明](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/0e139e04cda71e5d8a4e6b399dbffe6c6f87baa4/曙光毕业配装-使用说明.txt)

构建当前试点请使用 `--planner` 并提供本地数据。省略该参数会构建历史版 v0.4。

## English

**v0.9-Relink development build · MHGU 1.4.0 · offline solo**
An optional endgame loadout and combat module for the team's Sunbreak Dual Blades. It uses only the Relink RM API. Dual Blades works independently. Other weapons are outside this pilot.

Select Sunbreak Dual Blades in town and press X in the equipment selector. Save up to eight sets per character. Departure locks the confirmed set and replaces local base stats and native equipment skill queries. GU models, sharpness handling and item bonuses remain. Inspect stats, jewels and skills in Status or Equipment Info during a hunt. Y opens the GU page. Return to town and switch to GU to restore normal behavior. The module stores loadouts separately from GU saves.

The local catalog includes 66 blades and 127 armor pieces. Charms use templates. Seven of the 25 eligible Rampage jewels have runtime effects. Conditional skills, augments and multiplayer are not fully supported. Game assets, dumps and packages are excluded. Use `--planner` with local inputs for this pilot. The default build is historical v0.4.

[Integration](docs/integration.en.md) · [Source](https://github.com/MHRelink/MHGUXX-Sunbreak/tree/0e139e04cda71e5d8a4e6b399dbffe6c6f87baa4) · [Catalog and build instructions](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/0e139e04cda71e5d8a4e6b399dbffe6c6f87baa4/docs/planner.md) · [Controls](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/0e139e04cda71e5d8a4e6b399dbffe6c6f87baa4/曙光毕业配装-使用说明.txt)
