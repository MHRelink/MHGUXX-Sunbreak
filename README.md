# MHGUXX Sunbreak · 曙光系统

[操作说明 / Player guide](曙光系统核心-使用说明.txt) · [构建 / Build](BUILD.md) · [接入设计](docs/integration.zh-CN.md) · [Integration](docs/integration.en.md) · [验证 / Verification](docs/pilot.md) · [English](#english)

**v0.2-Relink 开发验证版** · MHGU 1.4.0 · Relink Runtime Mods

在 GU 村里的道具箱换装、插珠、切换战斗风格，去加工店生产新装备。首把接入的武器是[曙光双刀](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db) v2.4-Relink。同一个双刀包可以独立使用。接入核心后，动作、伤害和资源仍由双刀执行。

## 从村里开始

1. 在 [Relink](https://github.com/MHRelink/MHGUXX-Relink) 中启用 `sunbreak-core` 和 `rise-db`。使用 GU 双刀，体验曙光动作时选公会风格。
2. 打开 **道具箱 → 更改·出售装备**，停在首行「选择装备」按 **X**。分别设置「装备系统」和「战斗风格」。首次选择曙光装备可领取炎火双刀、防具、护石、3 颗装饰品和 5 张工票。
3. 在「管理装备」保存最多 8 套组合。在「变更替换技」逐项选择朱书和苍书。在加工店主菜单选中首行「生产武器」按 **X**，用工票生产其他装备。曙光装备下使用双刀完成任务可获 3 张工票。
4. 出发后锁定配装。任务中在「能力值」或「装备详情」查看结果，按 **Y** 返回 GU 原页。回村后用「个人组合与预设 → 全部 GU」恢复 GU 规则，或选「恢复独立管理」交还双刀个人设置。

| 装备系统 | 战斗风格 | 出发后的双刀 |
| --- | --- | --- |
| GU | GU | GU 装备、动作与狩技 |
| GU | 曙光 | GU 装备，曙光动作，个人技能设置 |
| 曙光 | GU | 曙光攻防数值，GU 动作与狩技 |
| 曙光 | 曙光 | 按配装结算数值和已接入技能，应用朱书与苍书 |

另可让战斗风格跟随个人开关。换装和风格选择互不改写。未参与的模块保留各自的设置。

## 这一阶段覆盖什么

- 5 把双刀、25 件防具、5 个预设护石、17 种普通装饰品和 1 种百龙装饰品。技能按来源合计后封顶。攻击、看破与双刀支持的十项效果已接入。其余词条标明仅显示等级。
- 原生菜单进入，使用 RM HUD 绘制按曙光布局制作的双语面板、原创图标和可旋转的立体试穿模型。现场角色仍穿 GU 装备。花链、真实素材树和全武器联动留待后续。
- GU 原生技能、属性、异常和战斗斩味继续参与底层处理。其他 MOD 的同名效果可能叠加。混装结果只适用于[已列出的组合](docs/pilot.md)。
- 混用秘传珠 0.9.28 点数制允许免素材版时，Wine 实测需要 [Relink #118](https://github.com/MHRelink/MHGUXX-Relink/pull/118)。回村退出的修复另见 [Relink #126](https://github.com/MHRelink/MHGUXX-Relink/pull/126)。
- 每个角色槽的装备记录独立保存到 `runtime_mods/sunbreak-core/data/`。更新时保留该目录。核心不回写 GU 存档和双刀偏好。测试全解锁需要显式构建选项，试用期间不保存任何曙光改动。

## English

**v0.2-Relink development build** for MHGU 1.4.0. Enable `sunbreak-core` with `rise-db` v2.4-Relink. The same Dual Blades package also works alone. Choose Guild Dual Blades for the Sunbreak moveset.

Open **Item Box → Change/Sell Equipment** and press **X** on the first row in the village. Select gear and combat style independently. The first switch to Sunbreak gear grants a Kamura kit, a talisman, three jewels and five tickets. Save up to eight loadouts and configure both Switch Skill scrolls. Press **X** on the first row of the smithy menu to craft gear using tickets. Clear a quest with Sunbreak gear and Dual Blades for three tickets.

| Gear | Style | Result |
| --- | --- | --- |
| GU | GU | GU gear, moves and Hunter Arts |
| GU | Sunbreak | GU gear with Sunbreak moves and local skill settings |
| Sunbreak | GU | Sunbreak stats with GU moves and Hunter Arts |
| Sunbreak | Sunbreak | Loadout stats, integrated skills and scroll choices |

The **Personal** style follows the weapon toggle. The quest locks the selected rules at departure. View the results in Status and Equipment Info. **Y** returns to the GU page. Back in town, select **All GU** or **Standalone Mods** under **Loadouts & Presets**.

The pilot includes 53 catalog entries. Attack Boost, Critical Eye and ten Dual Blades effects are implemented. Additional skills show their levels for planning. GU skills, elements, ailments, in-combat sharpness and appearance remain in place. The interface uses native menu entry points and original RM HUD artwork, including a rotatable model. Equipment progress is stored per slot under `runtime_mods/sunbreak-core/data/`. Preserve that folder on upgrade. For the optional gu-levels 0.9.28 points build under Wine, see [Relink #118](https://github.com/MHRelink/MHGUXX-Relink/pull/118) and the separate [shutdown change](https://github.com/MHRelink/MHGUXX-Relink/pull/126). See the [player guide](曙光系统核心-使用说明.txt) for limitations and recovery.
