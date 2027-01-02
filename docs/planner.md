# 双刀毕业配装 / Dual Blades planner · v2.9-Relink

[操作说明 / Controls](../曙光毕业配装-使用说明.txt)

本地开发预览。沿用 rise-db v3.7-Relink 和 sunbreak-core 的连接，村内道具箱选择装备时按 X。由 RM 接收输入、加载七张本地图集并绘制页面，底部按键提示、排版、文字、颜色、斩味条和部分底色由代码绘制。GU 人物模型不变。退出页面交还原生菜单。回村切回 GU 风格或换武器后停止接管。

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
- `+0x17885c` AROUND 20 在本机物理会心链处理弱点特效、超会心、钢魂与痛恨。临时会心仅在仍为本次写入值时还原。GU 继续处理消耗和后续伤害计算。Local physical critical rolls handle Weakness Exploit, Critical Boost, Daora and Brutal. Restore only our own temporary adjustment. GU handles base costs and subsequent calculations.

## 条件技能与百龙珠 / Conditional skills and Rampage jewels

精神抖擞与钢魂只在本机物理会心判定时加入一次。任务页会心率包含这两项，不含弱点加成。GU 原页仍使用自身缓存。每次查询从出发快照重算。状态只存在于本次任务。GU 装备技能继续走位图查询隔离，鬼人激化、连击与奋斗仍由双刀处理一次。没有新增 Hook、接口或存档字段。受击后不同数值可能分帧刷新。

Maximum Might and Daora Soul apply to individual physical rolls. The quest panel includes both before hitzone bonuses. GU retains its own cached display. Each query starts from the frozen set. Local timers are transient. GU equipment skills are filtered at the existing query. Dual Blades retains Hellion, Burst and Strife. No new hooks, services or save fields. Individual GU stats can refresh on different frames.

| 技能 / Skill | 生效范围 / Scope |
| --- | --- |
| 怨恨 / Resentment | GU 可恢复红血或苍书狂化，每级攻击 +5，重叠只算一次。Recoverable HP or blue-scroll Berserk grants +5 attack per rank once. |
| 死里逃生 / Resuscitate | 五属性异常、毒、裂伤、爆破或龙气活性，多个状态只加一次。Blights, poison, bleed, blast or Dragonheart, once even with multiple ailments. |
| [精神抖擞](https://gamewith.jp/mhrize/article/show/265107) / Maximum Might | 满耐力 3 秒发动，累计缺耐 1 秒解除。Three seconds full, one cumulative second below full to expire. |
| 火场怪力 / Heroics | 体力不超过 35%，分五档。Five tiers up to 35% HP. |
| 龙气活性 / Dragonheart | 按体力比例改攻、防具耐性与两手属性，仅保留龙属性。HP thresholds affect attack and resists. Only dragon survives on either blade. No GU ailment is written. |
| 因祸得福 / Coalescence | GU 五属性异常、毒、裂伤或爆破解除后 30 秒。30 seconds after a tracked GU condition clears. |

双刀可选 25 种百龙珠，13 种已有处理。其余 12 种仅预览。已接入效果的范围如下。Thirteen of 25 eligible jewels have runtime handling. The remaining 12 are preview only.

| 百龙珠 / Jewel | 结算 / Handling |
| --- | --- |
| [属痛 / Elembane](https://gamewith.jp/mhrize/article/show/376033) | 属性肉质 ≥25 时 ×1.15。Stacks with Element Exploit. |
| [破龙、破空、破流、破兽 / Species](https://games.nen5tare.com/mhrisesb-tokkou-kouka-hani-matome/) | 匹配 GU 编号时物理 ×1.05。Physical only, one matching jewel per weapon. |
| [破小 / Small Monster](https://gamewith.jp/mhrize/article/show/375629) | GU 小型怪物白名单物理 ×1.5。Excludes dummy actors. |
| 鬼激 / Raging | 交给双刀本体。Existing Hellion route. |
| [痛恨](https://gamewith.jp/mhrize/article/show/390499) / Brutal | 原始负会心倍率为 0.75 时独立抽取，25% 改为 1.5。Independent roll on the stock negative multiplier. |
| [钢魂](https://a-to-monhan.com/2022/08/21/hyakuryu-kouryu/) / Daora | 有效会心判定后为后续命中加会心，1 至 4 击 +5%，5 击起 +15%，3 秒刷新。Eligible rolls benefit subsequent hits. Three-second window. |
| [天魂](https://gamewith.jp/mhrize/article/show/376167) / Valstrax | 仅联动龙气活性，龙属性 +20%。Dragonheart only. |
| [风神](https://gamewith.jp/mhrize/article/show/390529) / Ibushi | 按鸣神真防具件数提升武器防御。Weapon defense from Narwa armor. |
| [雷神](https://gamewith.jp/mhrize/article/show/390554) / Narwa | 每件风卷真防具提升 5% 会心。5% affinity per Ibushi piece. |
| [钻研](https://gamewith.jp/mhrize/article/show/395888) / Growth | 用本机猎人活动步长近似任务时间，每五分钟升档，20 分钟封顶。Local active time approximates quest time. Four five-minute stages. |

单人离线。未逐一验证全部技能、绕过查询直接读取位图的效果、联机或所有第三方组合。Offline only. Individual skills, direct bitmap readers, network play and all peer combinations have not been exhaustively tested.

## 双刀命中 / Dual Blades contacts

`+0x178030` AROUND 40 标记本次本机近战消耗的来源，在原函数返回后调整物理或属性倍率输出。按实际手的属性位读取 GU 当前部位的火、水、冰、雷、龙肉质，跳过无属性、状态累积和属性不明的命中。弱点特效【属性】从 20 起按等级乘 1.10、1.125 或 1.15。属痛独立相乘。属性会心按等级乘 1.05、1.10 或 1.15。

The native helper resolves sharpness and the attacking hand first. The wrapper scales the resulting per-hit coefficients after the native call. Element Exploit starts at 20. Elembane stacks at 25. Critical Element uses the same signed affinity, seed, physical weakness and transient bonuses as the upcoming positive roll. GU consumes the element coefficient before resolving affinity. A mod changing the roll afterwards can cause disagreement. If GU skill 149 is still supplied by a peer, skip our critical element multiplier.

GU 在会心判定前读取属性倍率，因此属性会心使用同一会心值、抽值、肉质和临时加成预判。原生技能位 149 走既有隔离，若其他模块仍提供该效果，则跳过核心的属性会心。下游再次改写会心时，预判可能与判定不一致。怪物按 [GU 原种与变种编号](../src/hit_zones.h) 匹配，不按名称或任务编号判断。GU 独有怪物分类为本项目适配；未识别编号不生效。复用已登记编号的移植怪会沿用该编号分类。

Species use an explicit packed GU ID map. GU-exclusive targets use project classifications. Unknown IDs have no bonus. Ports reusing an existing ID inherit its classification. Categories may overlap, but only the equipped Rampage jewel can apply.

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

## 双刀斩味 / Sharpness

| 技能 / Skill | Lv1 | Lv2 | Lv3 | 条件 / When |
|---|---:|---:|---:|---|
| [达人艺 / Master's Touch](https://mhrise.kiranico.com/data/skills/422304422) | 20% | 40% | 80% | 正会心 / positive critical |
| [利刃 / Razor Sharp](https://mhrise.kiranico.com/data/skills/243411229) | 10% | 25% | 50% | 有实际成本的近战命中 / chargeable melee contact |
| [刚刃打磨 / Protective Polish](https://mhrise.kiranico.com/data/skills/138201299) | 30 s | 60 s | 90 s | GU 完成磨刀 / completed sharpening |

保留 GU 的基础消耗和磨刀使用条件。上述三项技能仅控制消耗。保护期间不抽签。其余情况达人艺与利刃各自判定，任一成功则这笔消耗归零。满级正会心合计 90%。达人艺沿用属性会心预判及其限制。免耗招式不抽签。鬼人激化仍由双刀按实际扣除额追加一次。磨刀中断、铁虫砥丝、回避回复均不启动保护。角色失去所有权、力尽、回村时清除保护。

RM AROUND 40 on `+0x2ad288` changes only the negative delta within local `+0x178030`. Outside that scope it observes sharpening completion inside `+0x2d6634` (AROUND -40, inside progressive-sharpen). Interrupted strokes and unrelated restores do not start the timer. The actor clock advances in 60 Hz units. No direct writes to the gauge, item stock, GU timers or equipment. GU skill queries 85 and 89 no longer mirror maxed planner skills. Native equipment bits remain filtered. A surviving peer Razor Sharp answer, including compound forms, takes precedence. Same-bit peer effects and later changes to affinity cannot always be distinguished.

### v1.2 武器斩味与磨刀 / Weapon gauge and sharpening

- 从本地转储读取七段基础长度和四段匠扩展。首个扩展值延长当前最高颜色，再按序进入更高颜色。[匠](https://mhrise.kiranico.com/data/skills)每级最多增加 10 点，受武器扩展值和 400 点上限限制。配装页和出发快照调用同一个计算函数。
- 仅在本机双刀确认归属后设置角色的任务斩味槽与颜色。保留已损耗点数。RM `+0x29cdfc` AFTER 40 返回本次配装对应的颜色，分段磨刀和斩味 HUD 仍走原有接口。失去归属时只还原同一角色仍匹配本模块的槽，并计入任务中的净消耗。角色已销毁或槽已被替换时停止写入。
- 按扣斩前的颜色计算。[紫斩物理 1.39、属性 1.25](https://wiggler.pet/other/guides/intermediate_damage_calculation)。GU 物理已为 1.39，属性只乘 1.25 / 1.20。其他颜色沿用 GU。匠、砥石使用高速化停用旧的 GU 档位映射。
- 砥石使用高速化在 GU 初始化后选择 3、2、1 段路线。已有更短路线时保留。分段磨刀 v0.4 本身会将普通砥石限制为三段，所以混装时 Lv1 可能与未装备相同。道具数量、动作完成与打断由原流程处理。

The village preview and the departure snapshot use the same base bands and weapon-specific extensions. The local actor's temporary gauge follows the equipped blade. The RM colour callback serves GU and the sharpness HUD. A contact that crosses the purple boundary keeps its starting colour. Only the elemental ratio changes. Speed Sharpening selects native 3/2/1 routes and preserves shorter routes. Progressive Sharpening v0.4 already caps a standard stone at three strokes, so rank 1 may be equivalent to the default in that combination.

### v1.3 异常累积 / Status buildup

- 毒、麻痹、睡眠、爆破强化（18–21）从所选武器每只手的原值独立计算。Lv1–3 分别乘 1.05、1.10、1.20，按面板整数规则舍去小数后加 1、2、5。零值不生成异常。随后计算炎鳞的恩惠等已有加成。加成和等级来自本机曙光技能说明，未独立校准极限叠加时的曙光上限。
- 沿用本机双刀的 RM 近战回调。GU 已决定本次是否累积，双刀已处理动作倍率与鬼人倍率。只有非零数值且异常位有效的命中才触发累积时攻击强化（136）。物理倍率按等级乘 1.10、1.15、1.20，与种类百龙珠合并写回一次。无异常位的追击、普通属性和减气不触发。毒跳伤、爆破追加伤害和怪物异常阈值仍由 GU 决定。
- Apply the matching status skill once per hand, truncating the scaled base before adding the flat bonus. The planner and departure snapshot share this calculation. Extreme stacked caps have not been calibrated against Sunbreak. Buildup Boost consumes the existing contact decision. It scales the raw coefficient once with any species bonus and leaves status points and proc damage alone. No new hooks, save fields or weapon dependency.

### v1.4 攻势、精准回避与毒 / Foray, evasion and poison

- 攻势和状态异常必定累积需要曙光双刀 v2.5。攻势按当前大型怪物的中毒或麻痹状态判定，精准回避后有 5、8、12 秒的必定累积时间。霞皮的恩惠 Lv3 起延长本机双刀施毒时间，沿用 GU 每跳伤害。
- 双刀在出发时按容量和标签读取可选的 SbStatusSnapshot。旧客户端仍只取得原有前缀。攻势 Lv1–3 仅在大型目标中毒或麻痹时给这次攻击增加 10、10、15 点攻击和 0、10、20 点会心。同一刀只算一次。GU 没有对应的怪物属性异常通道，暂不模拟。
- 双刀只在原有精准回避判定成功时刷新计时。生成攻击时仅补足未抽中的有效异常手，保留动作和鬼人倍率，排除无异常动作和追击。累积时攻击强化继续读取最终命中标记。
- 霞皮 Lv2 起使用 GU 高阶风压无效。未模拟鬼火鸟和独立龙风压档位。Lv3 起由核心在 +0xa2388 核对本机施毒量和阈值结果，在 +0xa2664 按原有间隔追加一轮完整的毒跳数。仅处理可核实归属且持续时间为间隔整数倍的毒。混合来源无法区分时放行。仅写怪物当前毒经过时间，不写 HP、抗性、原始表或 GU 存档。
- Foray and Status Trigger require Dual Blades v2.5. Poisoned or paralyzed large targets activate Foray. A successful evade guarantees eligible status buildup for 5, 8 or 12 seconds. Chameleos Blessing Lv3 extends local blade poison without changing tick damage. The tagged tail is optional and keeps the v1 prefix. No monster elemental blights, Spiribirds or distinct dragon wind tier. Native high wind resistance is used from Lv2. The poison timer repeats one set of whole intervals for attributable local procs. Ambiguous mixed batches retain vanilla behavior.

曙光双刀 v3.7-Relink 接入配装时，狂化、奋斗沿用双刀已有判定。业铠【修罗】朱书加攻击并减防御，苍书加属性并减五耐。伏魔耗命每秒扣 1 点，最低留 1 点，狂化仍可致死。实际扣满 50、100 点分别升档，切书请求回复 50、100 点后重置，受体力上限和狂化治疗修正限制。朱书增加属性和异常积蓄，苍书增加攻击。动态修正随战斗结算，静态预览不含临时加成。没有独立的噬生虫模型，双刀未追加眩晕效果。

With rise-db v3.7-Relink, planned builds reuse the existing Berserk and Strife checks. Mail of Hellfire trades defense for attack on Red and resistances for element on Blue. Dereliction drains 1 HP/s down to 1 HP. Berserk can still kill. At 50/100 actual HP drained, bonuses increase. Swapping resets the counter and requests 50/100 healing subject to the cap and Berserk. Red boosts element and status, Blue boosts attack. Static previews exclude transient changes. No Qurio models or extra stun on Dual Blades.

双刀配装的生存技能（核心 1.6、双刀 2.7）
钢壳的恩惠 3 级起每秒基础回复 1 点，普通红血、感染及伏魔期间暂停。回复速度只加快普通红血回复。体力回复量提升按 10%、20%、30% 修正，狂化再乘 75%，保留小数。气血（血气）按破坏部位实际失血的 3%、6%、10% 回复，间隔 0.2 秒。只认本机单次明确命中和已确认的破坏阶段，普通怯硬不触发。部分怪物的专用、延迟破坏标记及合并命中可能漏判。
狂龙症【蚀】以首次可归属的大型怪物命中模拟进入战斗。感染每秒扣 1 点，调整攻击、属性、异常、双刀耐力消耗及回避窗口。累计动作值 600 起，后续每次加 100，上限 1000。克服后回复红血，狂化时回满，触发因祸得福，获得 20/25/25 点会心，持续 60/60/90 秒。120 秒未克服会发病 90 秒，普通红血清零且受击不留红血，期间不能克服或重复感染。未额外放大伤害。钢壳 4 级通过 GU 耐暑（16）抵御环境暑热，不免疫火属性攻击。

Survival skills with core 1.6 and DB 2.7
Kushala Blessing 3+ heals 1 base HP/s outside ordinary red recovery, infection and Dereliction. Recovery Speed accelerates ordinary red only. Recovery Up adds 10/20/30% before Berserk’s 0.75 multiplier. Blood Rite heals 3/6/10% of confirmed local damage on broken parts with a 0.2s cooldown. Ambiguous bundles, plain staggers and unverified species-specific breaks give no credit.
Bloodlust starts on the first attributed large monster strike. Infection drains 1 HP/s and affects attack, element, status, DB stamina costs and dodge timing. Overcome at 600 cumulative motion value, rising by 100 per clear up to 1000. This restores red health, fills the Berserk pool, triggers Coalescence and grants 20/25/25 affinity for 60/60/90s. After 120s without overcoming Frenzy, ordinary red health is removed for 90s. No new infection or overcome bonus is possible during this period. No additional damage multiplier. Kushala 4 uses GU Heat Cancel (16) for environmental heat. It does not block fire attacks.

天衣无缝、风绕、粉尘绕与狂龙症【翔】（核心 1.7、双刀 2.8）
天衣无缝从首次确认命中大型怪物起算。保持近身，1 级约 30 秒、2 至 3 级约 15 秒启动。双刀动作耐力消耗减半，减免一次受击伤害，切书回复最多 50 点斩味。3 级免耐力与命中斩味消耗，切书清除五属性异常、毒、裂伤和爆破。因祸得福只在检测到异常解除时刷新 30 秒，不叠层。普通红血与钢壳回复切换时重新计时。远离目标或被击飞会失效。
风绕沿用双刀已有铁虫丝技计时与 20、40 次命中档位。粉尘绕按本机可归属的 75、56、38 次命中蓄满，橙粉 20 秒、蓝粉 10 秒。橙粉受击吹飞时、蓝粉下次命中时向 GU 提交一次伤害。以出发配装攻击力的 30% 或 125% 计算，仍受任务防御影响。多目标按最近命中的一只结算，不模拟范围爆炸或粒子。狂龙症【翔】须配合【蚀】，克服后新增独立第四格翔虫，持续 30、60、90 秒，连续收刀 1、3、3 秒后消失。

Heaven-Sent, Wind Mantle, Powder Mantle and Frenzied Bloodlust (core 1.7, DB 2.8)
Stay near the last confirmed large monster after landing a hit. Heaven-Sent activates in 30/15/15 seconds. It halves DB stamina costs and one incoming hit. Swapping restores up to 50 sharpness. Rank 3 prevents stamina and melee sharpness loss and clears elemental blights, poison, bleed and blast on swap. Coalescence refreshes a single 30s window on observed recovery. Red health and Kushala restart their timers on transition. Distance and knockback cancel it.
Wind Mantle reuses DB Silkbind recovery at 20/40 hits. Powder Mantle needs 75/56/38 attributed hits. Orange lasts 20 seconds and triggers on damaging knockback. Blue lasts 10 seconds and triggers on the next hit. One GU damage request uses 30% or 125% of departure attack before quest defense. Only the last target is considered. No area blast or particle effect. Overcoming Bloodlust opens a fourth independent Wirebug slot for 30/60/90 seconds with Frenzied Bloodlust. Sheathing for 1/3/3 seconds removes it.

## v1.9-Relink · 秘传珠隔离 / Jewel isolation

`gu-levels` 1.0.0 与核心通过 Relink 共享键 `sunbreak.db.owner.v1` 联动。仅本机双刀有效配装的 SB_REPORT 触发，角色失去归属、回村或关闭核心时清除，启动时清理上次异常退出的残留。标记只含一个字符，不存角色、装备或指针。秘传珠在下一次 frame 读取，战斗时让出技能回调。原 GU 技能仍走本机位图过滤。0.9.28 未实现此协议，保留双龙珠提示。使用单人离线模式，同时启动的实例需分开数据目录。共享目录写入失败时会提示，不应将该次任务计为隔离成功。

The local loadout owner publishes a one-byte marker using RM shared storage. Owner loss, town return, shutdown and startup clear it. The paired gu-levels 1.0.0 build checks it once per frame and yields combat effects. No equipment or save fields are edited. The old 0.9.28 client still requires the warning. Use separate data roots for concurrent instances. Isolation requires writable RM shared storage.

曙光毕业配装 v2.9-Relink 与曙光双刀 v3.7
有效配装接管时，力量解放从首次确认命中大型怪物后开始近距离计时。基础 165 秒，非鬼人化命中每次更新最多抵扣 0.25 秒。发动 120 秒，每级增加 10 点会心，双刀动作耐力消耗在 1 至 2 级降低 30%，3 至 5 级降低 50%。这是敌视时间与攻击动作的近似判定。
合气 1 级在疾替起手接住有效怪物攻击时保留三成伤害（向上取整），抵抗普通击退，不自动后撤或返虫。2 级沿用原后撤。眩晕和异常仍由游戏处理。独立使用双刀仍保留合气 2 级。

Sunbreak Combat Loadouts v2.9 and Dual Blades v3.7
Latent Power uses proximity after a confirmed large monster hit. Allow 165 seconds with a 0.25 second credit per update with hits outside Demon Mode. This approximates attention and attack time. For 120 seconds each rank adds 10 affinity, with 30% lower action stamina cost at ranks 1–2 and 50% at ranks 3–5.
Redirection 1 retains 30% of incoming damage rounded up and resists ordinary knockback on a timed swap. No automatic evade or refund. Stun and ailments use normal processing. Rank 2 and standalone DB retain the automatic evade.

龙气转换与激昂（核心 2.1、双刀 3.0）
龙气转换常驻全耐性 +3/5/10。苍书连续命中大型怪物 40 次再加 10/15/15，未蓄满时断开 10 秒重计。朱书将各项正耐性按单项上限 50 求和，按 15%/15%/25% 取整加到属性攻击，受击五耐性归零。再回苍书重新蓄积。仅作用于有属性的刀，不提高毒麻等异常。
激昂朱书防御 +10/20/30，全耐性 +5/10/20，先计入耐性再转换。以首次确认命中后的同区近距离时间近似交战，朱书约 100 秒蓄满，受击每次额外计 1 秒。切到苍书免耐力消耗 30/60/90 秒，提前切回朱书终止。未蓄满切书保留进度。换区、力尽或任务结束清除临时状态。静态面板不含这些动态修正。

Dragon Conversion and Furious (core 2.1, Dual Blades 3.0)
Conversion adds 3/5/10 to each resistance. Land 40 confirmed large monster hits on blue for another 10/15/15. A 10s gap resets unfinished chains. Red converts 15/15/25% of summed positive resistances (each capped at 50, round down after summing) to elemental attack and zeros defensive resistances. Returning to blue restarts the chain. Status buildup is unaffected.
Furious grants 10/20/30 defense and 5/10/20 to each resistance on red before conversion. Approximate combat by staying near the last confirmed large monster. Charge for 100s on red with one second of credit per damaging contact. Switch to blue at full charge for 30/60/90s of free stamina, ending on return to red. Earlier swaps preserve partial charge. Area changes, fainting and quest end reset counters. The static preview excludes these effects.

破坏王、气血与气血觉醒（核心 2.3、双刀 3.2）

破坏王使用 GU 的部位判定。1/2/3 级分别按 1.10/1.20/1.30 结算可破坏部位的积蓄，怪物体力伤害不变。前两级需要 Relink 的浮点返回值接口与可归属的命中，特殊怪物和合并命中未完整验证。原生破坏王只经过一次技能查询判定。接入时双刀自行处理体力回复量提升，原生回复强化关闭。
气血只算本机单次确认命中前已破坏的部位。对应部位的破坏表门槛、独立破坏阶段或同步确认的破坏标记可作为依据。普通硬直不算。按实际失血的 3/6/10% 回复，间隔 0.2 秒。先乘回复量提升的 1.1/1.2/1.3，再乘狂化苍书的 0.75。
气血觉醒累计上述修正后、体力上限截断前的吸血。满血也计入，钢壳、药物和普通回复不计，劫血来源见下文。累计 50 点后攻击和属性各加 5/5/15，累计 150 点后改为攻击加 10/20/40、属性加 10/20/30。各档持续 30 秒，升档重计，满档不续。仅元素攻击获得属性加成。任务结束清空。

Partbreaker, Blood Rite and Blood Awakening (core 2.3, DB 3.2)

Partbreaker uses GU's eligibility and a single skill answer. Eligible part damage scales by 1.10/1.20/1.30 without increasing HP damage. Ranks 1–2 need the RM float result API and attributable hits. Special monsters and aggregated hits have limited coverage. DB owns Recovery Up while linked.
Blood Rite requires a confirmed local hit on a previously broken part. Use species thresholds, independent stages or confirmed break flags, never a flinch alone. Recover 3/6/10% of HP lost every 0.2 s at most. Apply Recovery Up and then blue Berserk ×0.75.
Blood Awakening counts modified drain before the HP cap, even at full HP. Potions and passive healing do not count. At 50 HP gain 5/5/15 raw and element. At 150 replace with 10/20/40 raw and 10/20/30 element. Each stage lasts 30 s. Promotion restarts the timer, further drain at stage two does not. Elemental hands only for element. Reset at quest end.

## 原初双刀推荐配装 / Primordial Dual Blades builds

在村内配装部位页按 Y，再按右进入「原初双刀 · 推荐配装」。上下预览，ZR 查看技能，按 A 两次替换当前配装，B 取消。推荐页只读，不占八个个人组合。要保留现有配装，先在个人组合页选空格按 Y 登记。

In the village planner, press Y and then Right to view Primordial DB builds. Preview with Up/Down, inspect skills with ZR, press A twice to replace current gear or B to cancel. The three read-only builds leave all eight personal slots intact. To keep your current gear, save it with Y in an empty personal slot first.

| 路线 / Build | 相对原初五件的替换 / Changes from Primordial armor | 护石 / Charm | 技能与操作 / How to play |
|---|---|---|---|
| 气血觉醒 / Blood Awakening | 无 / None | 攻击 3 / Attack Boost 3 | 气血觉醒 3，先破坏再集中攻击，吸血达到 50、150 点升档。Focus broken parts to reach both stages. |
| 狂化奋斗 / Berserk + Strife | 美德铠甲、混茫护裙 / Virtue Mail, Chaotic Faulds | 狂化 2 / Berserk 2 | 苍书保持至少 60% 体力，钢壳 3 无法单独抵消流失。Stay above 60% on blue. Switch to red when healing falls behind. |
| 龙气转换 / Dragon Conversion | 赫耀头盔、铠甲、腰甲・历 / Valstrax Epoch head, chest, waist | 激昂 3 / Furious 3 | 苍书累计 40 击后切朱书。朱书防御耐性归零。Land 40 blue hits and swap to red. Red converts positive resistances and leaves zero defensive resists. |

三套共用刻银灭刃、绝香花链和属痛龙珠。龙属性攻击强化 5、超会心 3、弱点特效 3、属性会心 3、破坏王 3、气血 3、体力回复量提升 3、连击 3。两套混装的气血觉醒均为 2 级。部位、武器与装饰品按本地目录解析，缺失时拒绝应用，不会以空槽代替。

All three use Silver Slicers, Absolute Petalace and Elembane Jewel. Shared ranks include Dragon Attack 5, Critical Boost 3, Weakness Exploit 3, Critical Element 3, Partbreaker 3, Blood Rite 3, Recovery Up 3 and Burst 3. The mixed builds retain Blood Awakening 2. Missing catalog entries prevent applying a build.

狂化奋斗续航（核心 2.5、双刀 3.3）
钢壳的恩惠 3 级以上，喝下 GU 活力剂后，钢壳基础回复从每秒 1 点提升至 2 点。只在原生药效期间生效。体力回复量提升 3 级和苍书狂化修正后，平均每秒回复 1.95 点。狂化 2 级未受击时每秒消耗 2 点。受击会加快消耗，必要时切回朱书重置。活力剂不增加气血吸血量，也不为气血觉醒提供进度。
气血只接受本机可确认的单独结算。每次双刀读取前若有多次命中，只取首个命中已破坏部位的有效失血量。冷却 0.2 秒内的后续命中不会补发。无法拆分的合并结算跳过，狂龙症仍累计可归属的动作值。

Berserk and Strife sustain (core 2.5, DB 3.3)
With Kushala Blessing 3+, a GU Immunizer doubles passive recovery while its native timer is active. Recovery Up 3 and blue Berserk yield 1.95 HP/s against 2 HP/s base drain at Berserk 2. Swap back to red after taking damage to reset faster drain. Immunizer neither boosts Blood Rite nor charges Awakening.
Per DB poll, only the first confirmed local hit on a previously broken part supplies Blood Rite. Hits inside the 0.2 s cooldown are discarded. Ambiguous aggregates remain excluded. Frenzy retains all attributable motion values.

毅力与裂伤（配装模式）
毅力 Lv.1、2、3 分别要求当前体力至少 80、72、64。每条命首次符合条件的致命直击保留 1 点，切书不刷新。苍书狂化优先，持续掉血不能触发毅力。
裂伤初始累积 15，上限 60。双刀攻击动作加 1，回避加 5，持续奔跑每两秒加 1。下一次有效直击一并结算，随后从零继续累积。保留 GU 的异常解除流程，解除时清空余量并强化回复 60 秒。天衣无缝 Lv.3 切书解除也能触发因祸得福。暂未显示累积条。

Guts and bleeding in planner mode
Guts requires 80/72/64 current HP at levels 1/2/3. The first qualifying lethal hit leaves 1 HP per life. Swapping scrolls does not refresh it. Blue Berserk takes priority and drain cannot trigger Guts.
Bleeding starts at 15 and caps at 60. Add 1 per DB attack action, 5 per evade and 1 per two seconds of running. The next damaging contact consumes the total once. GU handles cures. Clearing removes any balance and boosts recovery for 60 seconds. A Heaven-Sent 3 swap can also trigger Coalescence. No buildup gauge yet.

攻击与属性结算（配装 2.7 和双刀 3.5）
鬼人化【兽】只放大武器攻击的倍率部分，固定攻击单独加入。鬼人化、鬼人强化、奋斗和苍书业铠按本次命中的属性计算，强化的固定值、连击、龙气转换和气血觉醒在倍率后加入。旧核心没有提供分项数据时保留旧算法。建议两包一起更新。

Attack and element (Loadouts 2.7 with Dual Blades 3.5)
Feral applies to the weapon component before flat attack. Demon and Archdemon modes, Strife and blue Mail apply before flat element, Burst, Dragon Conversion and Blood Awakening on the current hand. Older providers retain the previous calculation. Update both modules together.

### 冰狼龙劫血挑战（可选，默认关闭）

另装团队冰狼龙 sunbreak-lunagaron 后，在村内用曙光双刀风格打开道具箱的「选择装备」，按 X 进入配装，按 Y 打开组合，向右切到第 2 页，按 X 后用 A 确认。重复操作可关闭。开关按角色在本次运行中保留，不写入存档。这是用于体验劫血的自定义挑战，只在冰狼龙任务 12000133 生效，其他 GU 怪物不变。

冰狼龙的有效直接攻击施加 20 秒劫血，再次命中刷新。红血优先消耗，暂停自然回复与钢壳回复。已识别的饮药动作按普通药 65%、秘药及远古秘药 45.5% 计算。直接攻击回复按本机实际造成的扣血计算，有红血时吸收 18%（上限 40），否则 9%（上限 15），无需破坏部位。劫血和气血各自间隔 0.2 秒，刻银灭刃的两种吸血均提高 10%，均可累计气血觉醒。天衣无缝 3 有效切书按剩余时间缩短 20%（10 秒间隔，移植暂定值），劫血真正结束时才触发对应的因祸得福。

### Optional Lunagaron Bloodblight challenge (off by default)

Install the team's sunbreak-lunagaron separately. In town with Sunbreak DB style, open Select Equipment at the item box, press X for the planner, Y for sets, then Right for page 2. Press X and confirm with A. Repeat to disable. This custom challenge applies only to quest 12000133, for the current character and session. No save changes. Other GU monsters are unaffected.

Damaging direct hits apply or refresh a 20-second timer. Red health drains first. Passive and Kushala healing pause. Recognized drinking actions restore 65% for regular potions or 45.5% for Max and Ancient Potions. Local damage restores 18% with red health (cap 40) or 9% otherwise (cap 15), even on intact parts. Bloodblight and Blood Rite each have a separate 0.2 s cooldown. Silver Slicers boost both by 10%. Both count toward Blood Awakening. An eligible Heaven-Sent 3 swap shortens the remaining timer by 20% at most once every 10 seconds (provisional port tuning). Coalescence from Bloodblight waits for actual expiry.

## 双刀战斗验收 / Combat verification

适用配装 v2.9-Relink 和双刀 v3.7-Relink。用隔离存档离线验证。怪物扣血、部位耐久、猎人实际回血、气血觉醒计数分开记录。普通关卡与冰狼龙挑战共用同一份双刀实现。

For Loadouts v2.9-Relink and Dual Blades v3.7-Relink, use an isolated offline save. Track monster HP, part durability, actual healing and Blood Awakening credit separately. The optional challenge uses the same weapon code as a normal hunt.

| 场景 / Case | 通过条件 / Expected result |
| --- | --- |
| 睡眠与麻痹 / Sleep and paralysis | 双刀交给 GU 结算全体防御率和状态。以 RM 最终扣血为准。入睡动作与实际唤醒分开检查。GU applies defense and status once. Check the first waking strike separately from hits during the transition. |
| 尾刀与尸体 / Finisher and corpse | 剩 4 点时只按实际扣掉的 4 点算吸血，尸体不提供吸血。Use the final loss of 4 on a 4 HP target. A corpse gives zero. |
| 同帧连击 / Multiple hits | 每个来源只取首次符合条件的本机命中。忽略归属不清、合并或重复结算。Each source takes the first eligible local loss. Ignore ambiguous, aggregate and duplicate settlements. |
| 破坏部位 / Broken parts | 破坏前劫血可吸血。破坏后气血可独立触发。冷却内不补发。Bloodblight can drain on intact parts. Blood Rite can join after the break. Discard hits during each cooldown. |
| 饮药与疾替 / Items and scrolls | 对比原生回复技能开关，核对饮药瞬间的差值。天衣无缝 3 缩短劫血，结束前不因劫血触发因祸得福。Compare HP deltas at the item callback with native healing on and off. A qualifying swap shortens Bloodblight. Its Coalescence trigger waits for expiry. |
| 力尽与切回 / Faint and return | 分别用三套原初预设力尽、回营、再进场。回村改公会双刀，再次出发确认 GU 原生技能和原斩味。Faint and re-enter with each of the three Primordial presets. After returning, choose Guild DB and depart again. Verify native skills and the original sharpness. |

回退时先回村切为公会双刀。需要停用配装时保留个人文件，仅停用 `sunbreak-core`，双刀仍可独立使用。若需回退两包，恢复测试前备份的模块与各自资源，不替换存档、启用列表或其他 MOD。

To roll back, return to town and choose Guild DB. Disable `sunbreak-core` to keep standalone Dual Blades and personal settings. To revert both packages, restore the backed-up modules and their own resources. Preserve saves, enabled order and other mods.
