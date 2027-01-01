# MHGUXX Sunbreak · 曙光系统

**[v0.7-Relink 双刀配装与任务结算 / Dual Blades combat](docs/planner.md)** · 使用本地数据构建 `--planner`。曙光风格出发时使用已保存配装，回村可切回 GU。Build with local data. Saved sets apply on departure in Sunbreak style. Switch back to GU in town.

## v0.4-Relink · 默认构建与历史验证 / Default build and previous tests

[操作说明 / Player guide](曙光系统核心-使用说明.txt) · [构建 / Build](BUILD.md) · [接入设计](docs/integration.zh-CN.md) · [Integration](docs/integration.en.md) · [验证 / Verification](docs/pilot.md) · [English](#english)

**v0.4-Relink 双刀试点** · MHGU 1.4.0 · [Relink Runtime Mods](https://github.com/MHRelink/MHGUXX-Relink) · 单人离线

保留自己在 GU 收集的双刀、防具、护石和外观。在村里选用「曙光风格」后，可以用曙光式菜单预览这些装备的技能等级、孔位和能力值，选配少量新护石和装饰品。选回 GU 风格或换掉双刀，原来的规则恢复。一个[曙光双刀 v2.4-Relink](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db)即可单装或联动。

1. 启用 `rise-db` 及其资源和 `sunbreak-core`。装备 GU 双刀，在风格列表选「曙光风格」。核心只跟随武器开关。
2. 从 **道具箱 → 更改·出售装备 → 选择装备** 按 **X**。浏览 GU 实物，试配护石、珠子和朱苍书，最多保存 8 套组合。真正换装由 GU 二次确认，外观和幻化沿用原有来源。
3. 在加工店首行「生产武器」按 **X**。持有对应原珠可制作 5 款固定护石、10 种普通珠和 1 种百龙珠。原珠只核验、不扣除。首次提供翔虫使护石、翔虫珠、连击珠和合气珠。
4. 出发锁定本次配装。任务内「能力值」「装备详情」只读，按 **Y** 看 GU 原页。回村再更换风格或调整组合。

| 技能路径 | 当前目录 | 用途 |
| --- | ---: | --- |
| 核心结算 | 17 | 攻击、看破、防御、五属性攻击、五耐性和四个条件效果 |
| 双刀执行 | 10 | 包括翔虫使、连击、合气、狂化和鬼人激化 |
| GU 对应效果 | 28 | 达到指定等级才启用对应 GU 档位，按 GU 机制执行 |
| 仅计算等级 | 33 | 显示来源与等级，未接入战斗效果 |

这是代码中定义的效果分类。实际装备能提供的词条取决于 GU 原装备和当前配饰。未逐项实机验证全部效果。GU 技能点与孔位换算、固定护石组合是本 MOD 的设计。原生技能查询在接管期间会被替换，其他 MOD 修改相同技能的情况仍需逐项测试。

核心通过 RM 绘制原创界面，参考曙光的分栏、页签和操作。没有移入曙光武器、防具或游戏图像。记录独立保存在 `runtime_mods/sunbreak-core/data/`，更新时保留。测试构建的一键解锁只影响内存中的核心配装。

## English

**v0.4-Relink Dual Blades pilot** for MHGU 1.4.0, offline solo. Keep your GU equipment and appearance. Sunbreak Core follows the weapon's own style choice. The same rise-db v2.4-Relink package also works alone.

1. Enable both modules and the weapon resources. Equip GU Dual Blades. Pick Sunbreak Style in the village.
2. Press **X** on the first command in **Item Box → Change/Sell Equipment**. Compare items from your actual GU box, set accessories and scrolls, and register eight loadouts. GU handles the final equipment confirmation and appearance.
3. Press **X** on the first smithy command. Keep the required jewel in the item box to forge accessories without consuming it. The catalog contains five fixed talismans, ten normal decorations and one rampage decoration. Start with a Wirebug Talisman and Wirebug, Chain and Redirection Jewels.
4. Departure freezes your build. Status and Equipment Info are read-only during a quest. **Y** opens the GU page. Choose a GU style or another weapon back in town to return to GU rules.

The catalog defines 17 core effects, 10 weapon effects, 28 level thresholds linked to GU equivalents and 33 level previews. Availability depends on your pieces. Individual effects still need live testing. Native skill queries are replaced while the core owns the local hunt. Overlapping skill mods need separate checks.

Original RM panels follow Sunbreak's layout and controls. No game artwork, Sunbreak weapons or armor are included. GU conversions and fixed talisman combinations are mod designs. Keep `runtime_mods/sunbreak-core/data/` on upgrade. Trial unlocks are temporary.
