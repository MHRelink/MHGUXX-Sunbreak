# MHGUXX Sunbreak · 曙光系统

[使用说明 / Player guide](曙光系统核心-使用说明.txt) · [构建 / Build](BUILD.md) · [接口与验证 / API and tests](docs/pilot.md) · [English](#english)

为 [MHGUXX-Relink](https://github.com/MHRelink/MHGUXX-Relink) 提供按角色保存的可选战斗规则。首个接入是 [曙光双刀](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db)。双刀单装和联动使用同一份代码、同一个包。核心只选择规则，动作、命中、翔虫、疾替和技能结算仍由双刀执行。

**开发预览**　`sunbreak-core` v0.1-Relink 搭配 `rise-db` v2.3-Relink，限离线单人。需要支持原生接口查询的 Relink。两者都只使用 Runtime Mods API。已发布的旧双刀没有联动接口。此仓库不含游戏素材。

## 在村里选择

启用两个模块并进入角色，打开 Relink 设置中的「曙光系统 / Sunbreak」。选择公会双刀体验曙光动作。一次出发沿用同一份规则，回村才能改。

| 选择 | 双刀动作 | 技能来源 |
| --- | --- | --- |
| 独立管理，默认 | 双刀自己的开关 | 个人双刀设置 |
| GU 经典 | 保留 GU 风格、狩技和 SP | 停用接入的双刀专属效果 |
| 曙光 | 启用曙光动作 | 核心保存的十项试用等级 |
| 自由搭配 | 分开选动作和等级来源 | 沿用个人技能，或指定十项等级，零级也生效 |

切回独立管理即可恢复个人选择。GU 经典只控制已接入的功能，不停用其他 MOD。预览版保留 GU 装备与原生技能，尚无曙光装备箱、配方或通用技能结算。其他武器和非公会风格照常放行。

[中文长期设计](docs/integration.zh-CN.md) 说明后续的装备和多武器方案。[Monster-Ports](https://github.com/MHRelink/MHGUXX-Monster-Ports) 管理移植内容与预留，[Mod-Compatibility](https://github.com/MHRelink/MHGUXX-Mod-Compatibility) 管理团队登记与双刀源码。

## English

Optional, per-hunter combat rules for [MHGUXX-Relink](https://github.com/MHRelink/MHGUXX-Relink). **Development preview** for offline solo play with `sunbreak-core` v0.1-Relink and `rise-db` v2.3-Relink. Both use the Runtime Mods API. Integration requires native interface queries and the updated Dual Blades module. The same weapon build runs by itself and handles all moves, hits, Wirebugs, scrolls and effects in both modes.

In town, equip Guild Dual Blades and open **Sunbreak** in Relink settings. A quest keeps its starting rules until you return to town.

| Choice | Moves | Skill source |
| --- | --- | --- |
| Standalone, default | Personal toggle | Personal Dual Blades settings |
| GU Classic | Keep GU style, Hunter Arts and SP | Disable integrated weapon effects |
| Sunbreak | Enable Sunbreak moves | Ten trial levels saved in the core |
| Custom | Choose moves and level source separately | Personal settings or explicit levels including zero |

Returning to Standalone restores personal choices. Classic only affects integrated features. Other mods, weapons, non-Guild styles, GU gear and native skills remain in place. Sunbreak equipment, recipes and general skill processing are future work. See the [long-term design](docs/integration.en.md). Port reservations remain in [Monster-Ports](https://github.com/MHRelink/MHGUXX-Monster-Ports) and the weapon source and compatibility records in [Mod-Compatibility](https://github.com/MHRelink/MHGUXX-Mod-Compatibility).
