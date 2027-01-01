# 双刀毕业配装 / Dual Blades planner · v0.6-Relink

[操作说明 / Controls](../曙光毕业配装-使用说明.txt)

本地开发预览。沿用 rise-db v2.4-Relink 和 sunbreak-core 的连接，村内道具箱选择装备时按 X。由 RM 接收输入、加载七张本地图集并绘制页面，底部按键提示、排版、文字、颜色、斩味条和部分底色由代码绘制。GU 人物模型不变。关闭风格、换武器或退出页面后交还 GU。出发时不把模拟装备或旧版核心加成送入战斗。

Local development preview. The existing rise-db client gates access by weapon and style. X opens the planner in the village equipment selector. RM loads seven local sheets and handles input and drawing. Layout, labels, tints, meters and some fills are custom. The GU model stays visible. Departure uses standalone weapon behavior. No simulated combat effects.

| 16.0.1 本地数据 / Local data | 数量 / Count | 筛选 / Filter |
|---|---:|---|
| 双刀 / Dual Blades | 66 | RARE 10, positive attack |
| 防具 / Armor | 127 | RARE 10, upgrade cap, no mixing sex-restricted variants |
| 护石 / Charms | 110 | Pattern 10 first skill maximum, fixed 2-1 slots |
| 花链 / Petalaces | 2 | RARE 7 |
| 装饰品 / Decorations | 244 | Standard slots 1–4 |
| 百龙珠 / Rampage | 34 | 25 eligible before slot size filter |
| 技能 / Skills | 147 | Level caps, separate from item count |

护石是单技能模板。无完整炼金、怪异炼化、制作或素材消耗。面板支持技能来源、上限、风雷合一的防具等级加成和部分常驻数值，不模拟全部触发条件、百龙效果、花粉收集或任务伤害。百龙珠按实际 ID 和双刀标记筛选，不能以 GU 武器序号查曙光表。

Charms are single-skill templates. No melding simulation, augments, crafting or inventory costs. Skill sources, caps, Stormsoul armor rank bonuses and a subset of passive stats are shown. Conditional effects, rampage effects, bird buffs and quest damage are outside the preview.

每个 GU 角色槽独立使用核心 data/plan_N_a.bin 和 plan_N_b.bin，交替保存当前配装和八个组合。索引依赖目录版本。发现不同版本、读取失败或无有效副本时进入只读。回退前保留 data，旧核心的 SB03 不参与预览。

The two private RM data files per character slot store current selections plus eight presets. Indexes are catalog-specific. Unknown versions, read failures or no valid surviving copy of existing data trigger read-only mode. Preserve data when rolling back. The preview does not import SB03.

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
