# MHGUXX Sunbreak · 曙光毕业配装与战斗系统

[中文接入说明](docs/integration.zh-CN.md) · [English](#english) · [开发 PR / Development](https://github.com/MHRelink/MHGUXX-Sunbreak/pulls) · [兼容登记 / Registration](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/main/sources/rise-db/relink/PILOT.md)

**v2.9-Relink 开发测试版 · MHGU 1.4.0 · 单人离线**

在村内配装部位页按 Y，再按右进入「原初双刀 · 推荐配装」。上下预览，ZR 查看技能，按 A 两次替换当前配装，B 取消。推荐页只读，不占八个个人组合。要保留现有配装，先在个人组合页选空格按 Y 登记。

使用 [MHGUXX-Relink](https://github.com/MHRelink/MHGUXX-Relink) 的 RM API，为团队的[曙光双刀](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/main/sources/rise-db)提供独立配装与任务结算。当前只接入双刀。双刀可以单装，无需核心。

毒、麻痹、睡眠和爆破强化按左右手分别计算。「累积时攻击强化」只提高有异常累积的那一击的物理伤害。攻势和状态异常必定累积需要曙光双刀 v2.5。攻势按当前大型怪物的中毒或麻痹状态判定，精准回避后有 5、8、12 秒的必定累积时间。霞皮的恩惠 Lv3 起延长本机双刀施毒时间，沿用 GU 每跳伤害。

| 场景 | 玩家会看到什么 |
| --- | --- |
| 村内选择曙光双刀风格 | 道具箱 → 更改·出售装备 → 选择装备，按 X 打开配装。选择毕业双刀、防具、护石、花链和珠子，可登记八套组合。 |
| 携带已确认的配装出发 | 锁定本次配装，替换本机基础数值，隔离 GU 装备技能查询。保留 GU 模型和道具增益。斩味槽按曙光武器和匠等级计算，支持紫斩属性补正、砥石使用高速化、达人艺、利刃和刚刃打磨。 |
| 任务中查看能力值或装备详情 | 对照配装值与任务数值，查看装饰品和技能。Y 查看 GU 原页。任务中只能查看。 |
| 回村切回 GU、换武器或没有有效方案 | 核心停止接管。配装按角色槽单独保存，不写入 GU 存档。 |

**范围**　使用本地曙光数据，收录 66 把双刀和 127 件防具。护石使用模板，技能按条目标注支持程度。25 种可选百龙珠中已有 13 种接入战斗。未覆盖全部条件技能、炼化或联机。公开仓库不附带游戏素材、转储或安装包。

[当前实现](src) · [配装数据与构建参数](docs/planner.md) · [操作说明](曙光毕业配装-使用说明.txt)

构建当前试点请使用 `--planner` 并提供本地数据。省略该参数会构建历史版 v0.4。

## English

**v2.9-Relink development build · MHGU 1.4.0 · offline solo**

In the village planner, press Y and then Right to view Primordial DB builds. Preview with Up/Down, inspect skills with ZR, press A twice to replace current gear or B to cancel. The three read-only builds leave all eight personal slots intact. To keep your current gear, save it with Y in an empty personal slot first.

An optional endgame loadout and combat module for the team's Sunbreak Dual Blades. It uses only the Relink RM API. Dual Blades works independently. Other weapons are outside this pilot.

Select Sunbreak Dual Blades in town and press X in the equipment selector. Save up to eight sets per character. Departure locks the confirmed set and replaces local base stats and native equipment skill queries. GU retains models and item bonuses. The active blade and Handicraft determine the gauge. Purple elemental scaling and Speed Sharpening apply during the hunt. Master's Touch, Razor Sharp and Protective Polish use Sunbreak levels. Inspect stats, jewels and skills in Status or Equipment Info during a hunt. Y opens the GU page. Return to town and switch to GU to restore normal behavior. The module stores loadouts separately from GU saves.

Poison, Paralysis, Sleep and Blast Attack apply per blade. Buildup Boost increases raw damage only on contacts carrying status buildup. Foray and Status Trigger require Dual Blades v2.5. Poisoned or paralyzed large targets activate Foray. A successful evade guarantees eligible status buildup for 5, 8 or 12 seconds. Chameleos Blessing Lv3 extends local blade poison without changing tick damage.

The local catalog includes 66 blades and 127 armor pieces. Charms use templates. Thirteen of the 25 eligible Rampage jewels have runtime effects. Conditional skills, augments and multiplayer are not fully supported. Game assets, dumps and packages are excluded. Use `--planner` with local inputs for this pilot. The default build is historical v0.4.

[Integration](docs/integration.en.md) · [Source](src) · [Catalog and build instructions](docs/planner.md) · [Controls](曙光毕业配装-使用说明.txt)

曙光双刀 v3.7-Relink 接入配装时，狂化、奋斗沿用双刀已有判定。怨恨在苍书狂化或存在可恢复红血时每级增加 5 点攻击，两者重叠只计算一次。切回朱书后，剩余红血仍可触发怨恨。
混装时请配套使用秘传珠点数制免素材 v1.0-Relink（gu-levels 1.0.0）。曙光配装接管任务期间，秘传珠暂停双刀战斗加成，回村或失去接管后恢复。旧版 0.9.28 不识别接管标记，双龙倍率仍会叠加。只更新核心无法隔离旧版。单装双刀不需要这两个模块。
业铠【修罗】朱书加攻击并减防御，苍书加属性并减五耐。伏魔耗命每秒扣 1 点，最低留 1 点，狂化仍可致死。实际扣满 50、100 点分别升档，切书请求回复 50、100 点后重置，受体力上限和狂化治疗修正限制。朱书增加属性和异常积蓄，苍书增加攻击。动态修正随战斗结算，静态预览不含临时加成。没有独立的噬生虫模型，双刀未追加眩晕效果。

With rise-db v3.7-Relink, planned builds reuse the existing Berserk and Strife checks. Resentment adds 5 attack per rank while Berserk is active on blue or recoverable HP remains. Overlap grants the bonus once. On red, the bonus lasts only while recoverable HP remains.
Use gu-levels 1.0.0 (points edition, free crafting) for isolation. It yields Dual Blades combat bonuses to an active Sunbreak loadout and resumes on owner loss or town return. The old 0.9.28 build still adds the Dual Dragon multiplier. Standalone Dual Blades requires neither module.
 Mail of Hellfire trades defense for attack on Red and resistances for element on Blue. Dereliction drains 1 HP/s down to 1 HP. Berserk can still kill. At 50/100 actual HP drained, bonuses increase. Swapping resets the counter and requests 50/100 healing subject to the cap and Berserk. Red boosts element and status, Blue boosts attack. Static previews exclude transient changes. No Qurio models or extra stun on Dual Blades.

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

[破坏王、气血与气血觉醒 / Partbreaker and Blood Awakening](docs/planner.md)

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
