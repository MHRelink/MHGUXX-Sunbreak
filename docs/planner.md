# 双刀毕业配装 / Dual Blades planner · v0.8-Relink

[操作说明 / Controls](../曙光毕业配装-使用说明.txt)

本地开发预览。沿用 rise-db v2.4-Relink 和 sunbreak-core 的连接，村内道具箱选择装备时按 X。由 RM 接收输入、加载七张本地图集并绘制页面，底部按键提示、排版、文字、颜色、斩味条和部分底色由代码绘制。GU 人物模型不变。退出页面交还原生菜单。回村切回 GU 风格或换武器后停止接管。

Local development preview. The existing rise-db client gates access by weapon and style. X opens the planner in the village equipment selector. RM loads seven local sheets and handles input and drawing. Layout, labels, tints, meters and some fills are custom. The GU model stays visible. Switch to GU or change weapons in town to stop participation.

| 16.0.1 本地数据 / Local data | 数量 / Count | 筛选 / Filter |
|---|---:|---|
| 双刀 / Dual Blades | 66 | RARE 10, positive attack |
| 防具 / Armor | 127 | RARE 10, upgrade cap, no mixing sex-restricted variants |
| 护石 / Charms | 110 | Pattern 10 first skill maximum, fixed 2-1 slots |
| 花链 / Petalaces | 2 | RARE 7 |
| 装饰品 / Decorations | 244 | Standard slots 1–4 |
| 百龙珠 / Rampage | 34 | 25 eligible before slot size filter |
| 技能 / Skills | 147 | Level caps, separate from item count |

护石是单技能模板。无完整炼金、怪异炼化、制作或素材消耗。面板支持技能来源、上限、风雷合一的防具等级加成和部分常驻数值，未接入所有条件技能、花粉收集和完整百龙效果。百龙珠按实际 ID 和双刀标记筛选，不能以 GU 武器序号查曙光表。

Charms are single-skill templates. No melding simulation, augments, crafting or inventory costs. Skill sources, caps, Stormsoul armor rank bonuses and a subset of passive stats are shown. Conditional skills and rampage effects are partial. Bird buffs are outside this build.

每个 GU 角色槽独立使用核心 data/plan_N_a.bin 和 plan_N_b.bin，交替保存当前配装和八个组合。索引依赖目录版本。发现不同版本、读取失败或无有效副本时进入只读。回退前保留 data，旧核心的 SB03 不参与预览。

The two private RM data files per character slot store current selections plus eight presets. Indexes are catalog-specific. Unknown versions, read failures or no valid surviving copy of existing data trigger read-only mode. Preserve data when rolling back. The preview does not import SB03.

## 任务结算 / Hunt behavior

选公会双刀并启用团队曙光风格。每次确认部位或珠子后立即保存。出发时读取对应角色槽最后确认的配装，包括已有 v0.5 / v0.6 记录。请检查防具是否完整。空位不继承 GU 数值。未保存、记录不可用、槽位或武器不符时放行。只有在双刀报告本机所有权后才改查询结果。回村释放快照，包括切回 GU 时的首次村庄请求。

The existing rise-db client owns style selection. Confirmed selections are saved immediately. Departure reads the current character’s latest valid set, including v0.5/v0.6 data. Empty armor slots give no defense. Missing or unusable records fall back to standalone. Only a matching local Guild DB owner activates stat hooks. Returning to town discards the snapshot before resolving the next style.

- `sunbreak.rules` ABI 1 提供十项双刀能力，零级也覆盖个人设定。替换技沿用双刀配置。核心不发布第二套绝对数值。Ten DB levels replace private talent choices for this hunt including zeros. Local scrolls stay intact. No absolute-stat equipment service.
- `+0xe0b54` AFTER 40 替换未被其他模块修改的基础攻击、会心、双属性类型和数值、防御、五耐性。GU 保留携带物、猫饭等后续结算。Only untouched base answers change. GU applies subsequent item and food effects.
- `+0xe0da0` AFTER 40 屏蔽角色位图中已发动的 GU 装备技能。仅为已达标的曙光技能映射对应档位。保留没有原生位的其他模块虚拟结果。同一原生位的第三方来源无法完全区分。Suppress native equipment bits on query and supply eligible mapped tiers. Peer results without native bits survive. Other mods sharing the same bit cannot always be distinguished.
- `+0x17885c` AROUND 20 仅处理本机弱点特效和超会心。GU 原版装备名、斩味及伤害公式保留。百龙珠仅鬼人激化接入。Local Weakness Exploit and Critical Boost use the existing hit chain. GU retains equipment labels, sharpness and damage formulas. Hellion is the only wired Rampage effect.

单人离线。未逐一验证全部技能、绕过查询直接读取位图的效果、联机或所有第三方组合。Offline only. Individual skills, direct bitmap readers, network play and all peer combinations have not been exhaustively tested.

## 任务内只读菜单 / Read-only quest menus

仅当本机双刀持有已确认的出发配装时，复用能力值和装备详情入口。上下选择部位，X 在能力值与装饰品之间切换，A 查技能，B 返回，Y 打开对应的 GU 原页。左列配装值与任务中数值分开显示。原页可能仍列出 GU 装备和技能。任务页没有写入配装或切换组合的入口。

Status and Equipment Info use the departure snapshot only for the active local DB owner. Up/down selects a part, X switches stats and jewels, A inspects skills, B returns and Y hands control to GU. Compare loadout values with the live hunter. The original page may list GU equipment and skills. No edits or preset changes during a quest.

风雷合一增加雷、龙属性，风纹一致与雷纹一致增加相应耐性，钢壳与炎鳞的恩惠提供水冰和火爆破加成。只结算这些数值与已有的防具技能等级修正。未包含幸运、持续回血或异常免疫等附加效果。

Stormsoul boosts thunder and dragon. Wind and Thunder Alignment affect resistances. Kushala and Teostra Blessing boost water/ice and fire/blast respectively. Only these numeric effects and the existing armor skill ranks apply. Luck, regeneration and immunity effects are outside this test.

## 操作与存档 / Controls and data

技能明细按消息标识匹配 147 条说明、459 条等级效果及追加覆盖。上下切技能，左右预览等级，A 回到当前等级。来源表包含套装对防具技能的加成。Y 在装备候选中切换数值排序，在装饰品列表中循环筛选可装等级。组合覆盖与删除需要二次确认。当前目录的物品顺序和二进制记录与 v0.5 相同。

Skill details resolve 147 descriptions and 459 ranks by message ID with expansion overrides. Up/down selects a skill, left/right previews ranks and A restores the current rank. Y toggles equipment sorting or filters jewels by level. Overwrite and delete require confirmation. The v0.5 item order and file layout are preserved.

## 本地构建 / Local build

使用 [工具链环境 / toolchain variables](../BUILD.md)。另需 Pillow、REasy 源码及其 Python 依赖（测试版本 8c35b7c）。只在仓库外处理自己提供的 Switch 16.0.1 文件，输入目录直接包含 data 和 gui。不要上传生成物。

Use Pillow, REasy source and its Python dependencies. Provide a local Switch 16.0.1 directory with data and gui directly beneath it. Keep inputs, generated tables, textures, binaries and screenshots outside Git. Use fresh private output directories.

```bash
python -B tools/graduation.py "$WORK/catalog" --loose "$LOCAL_FILES" --reasy "$REASY/source"
python -B build.py "$WORK/stage" --sdk "$MHGU_RELINK_SDK" --planner "$WORK/catalog"
gcc -std=c11 -O2 -Wall -Wextra -Werror -I "$MHGU_RELINK_SDK/runtime" -I include -I "$WORK/catalog" tests/planner_test.c -lm -o "$WORK/planner-test"
"$WORK/planner-test"
```

Linux + Wine 的 Windows Relink 隔离测试包括双刀、核心和自由幻化正反序混装、保存、重新读取与返回 GU。Android ARM64 只验证构建和包结构。

Isolated Windows Relink under Wine tested both load orders with Dual Blades and free-transmog, persistence and return to GU. Android ARM64 is build and package checked only.
