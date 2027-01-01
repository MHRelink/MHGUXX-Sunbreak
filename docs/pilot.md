# 双刀接入与实测 / Dual Blades integration and verification

[协议 / Contract](../include/sunbreak_api.h) · [实现 / Implementation](../src/core.c) · [测试 / Tests](../tests/core_test.c) · [构建 / Build](../BUILD.md)

`sunbreak-core` 0.3.0 + `rise-db` 2.4.0 · MHGU 1.4.0 · Relink Native ABI 17 · 接口 ABI 1 / interface ABI 1

## 单装和联动如何共用一套实现

1. 在武器源码中固定一份[接口声明](../include/sunbreak_api.h)。武器拥有动作、技能效果、双书目录、个人设置和战斗 Hook。只在读规则时选择来源。缺少宿主导出、核心、匹配版本或可用菜单时走单装。主界面的模块开关与加载顺序保持不变。
2. 双刀在游戏线程通过 Relink 的 `rm_native_query_interface` 同步查询。提供者导出 `rmod_query_interface`。表和字符串只在本次调用有效，双方复制所需的值。核心不依赖武器文件。旧版武器只懂原始规则前缀，完整体验需 2.4。
3. `SB_TOWN` 传角色槽 0–2、模块 `rise-db`、W11、十项能力掩码 `0x3ff` 和实际装备标志。可选 `SbScrollRequest` 携带双语动作目录及本地朱苍书。目录由双刀原设置生成。每行的零值表示跟随本地选择。
4. `SB_DEPART` 为本场冻结规则、等级、装备和书页。重复调用返回同一个出发号。等级 **0 明确关闭**。配装掩码不完整或等级超界时，双刀退回 GU 动作。武器用 `SB_REPORT` 回报当前接管状态。再次进入 `SB_TOWN` 时释放本场。
5. `sunbreak.rules` 保留 32 字节请求与 40 字节结果前缀。只有按大小和标识验证扩展后才能读两本书的 5 个位置。只有明确选择曙光风格才返回自定义书页。`sunbreak.equipment` 是独立的可选接口。用同一角色槽、武器、修订号、出发号及模式核对快照。拒绝过期、越界、缺失的装备数据，保留 GU 数值。

| 模式 / Mode | 动作和专属技能 / Moves and weapon effects | 装备数值 / Gear stats |
| --- | --- | --- |
| `SB_LOCAL` | 双刀个人设置 / Personal toggle and skills | GU |
| `SB_GU` | GU 动作、狩技和 SP / GU moves, Arts and SP | GU 或曙光 / Either |
| `SB_STYLE` | 公会双刀，个人技能 / Guild Dual Blades, personal skills | GU |
| `SB_LOADOUT` | 公会双刀，全部十项配装等级 / Guild Dual Blades, all ten levels | 曙光或旧试配 / Sunbreak or legacy trial |

新装备配个人开关时，按开关选择 `SB_GU` 或 `SB_LOADOUT`。非公会双刀可以使用装备数值，保留原动作。其他武器不受影响。`SB01` 旧试配可继续使用原来保存的等级，首次更换装备系统、风格或规则预设后结束这一兼容路径。

## 数据、界面与结算

- [装备箱](../src/armory.h)包含 53 个私有编号。换装时释放不兼容的珠子，支持孔位、百龙槽、库存和 8 套引用。合计防具、护石和装饰品，再按技能上限结算。三、四、五件同系列防具额外增加各耐性 1、2、3。攻击与看破直接计入面板。双刀执行十项专属效果，合气需 2 级。其余条目标注仅计算等级。
- [存储](../src/storage.h)在 `runtime_mods/sunbreak-core/data/box_{slot}_{a,b}.bin` 交替保存 368 字节的 SB02。检查格式、角色槽、修订顺序、校验值与库存。有效旧副本可恢复，未知数据采用只读保护。没有新记录时才读取 `save_0/sunbreak_{slot}_{a,b}.bin`。按槽位隔离，复用槽位前请备份。测试解锁只改内存，退出试用或重启恢复。
- [加工店](../src/workshop.h)在同一条私有记录中扣票和发装备。领取初始套装一次给 5 张，曙光装备的双刀猎人完成任务后发 3 张。仅在本场经历狩猎和成功结算时发放一次。取消、失败、放弃或余额不足不扣票。没有 GU 物品、技能、装备或任务表注册。
- [原生入口](../src/village.h)仅针对 1.4.0。以下均为相对 `game_base` 的地址。五个 RM AROUND Hook 优先级 0，检查入口、对象和页面状态。原命令、条数和选中位置保留。进入曙光页面期间消费输入，B 关闭，原 GU 界面恢复。F1 仅诊断。
- 双刀复用原碰撞链。只在本机 W11 结算内按比率换算物理攻击、调整命中会心，暂存并替换防御与五耐。仅当值仍等于本次写入时恢复。GU 原生技能、属性、异常、实战斩味和外观仍保留。同类 MOD 仍可能叠加。

| 位置 / Offset | 职责 / Responsibility |
| --- | --- |
| `+718084` · `+5c1fa4` | 道具箱「选择装备」首行的 X 入口与提示 / X shortcut and label on the first equipment command |
| `+6f1ae8` | 加工店主菜单「生产武器」首行的 X 入口 / X shortcut on the first smithy command |
| `+672b98` · `+67443c` | 村内与任务的能力值、装备详情，只读 / Read-only status and equipment in town and on quest |
| `host.frame` · RM HUD | 观察任务阶段、清除失效页面、按窗口尺寸绘制 / Result observation, stale page cleanup and scaled rendering |

另一个 MOD 展示子菜单时，原选择器和行数可能保持不变。X 入口和提示要求当前光标为首行，帮助组件仍使用该行的原生资源类型、组和文字编号。自定义文字即使保留原编号也要放行。只在曙光页面已打开且控件和角色槽未变时，才延续已有输入归属。

布局以曙光的装备和状态画面为参照，按 1920×1080 逻辑坐标绘制。GUI 层级与分页经本地 36 份界面文件、803 个符号和 2,510 个节点核对，另用 PC 版校对操作。面板、图标和试穿模型为独立绘制。仓库不含原作纹理、模型、界面文件或玩家存档。

### v0.3 入口修正 / Shortcut fix

道具箱的帮助类型只占一个字节。v0.2 把相邻的字节一起比较，部分角色即使选中「选择装备」也看不到 X 提示。保留首行、类型、组和文字编号检查，忽略相邻字节。覆盖该字节全部 256 种取值和自定义文字。此修正不改存档或接口。下表保留了 v0.2 的分阶段结果。

The help type occupies one byte. In v0.2 an adjacent byte could hide the shortcut for a valid character. The fix checks the first row, type, group and text ID independently of that byte. The regression test covers all 256 values for both menus and rejects custom strings. Storage and service contracts are unchanged. The table below includes the earlier v0.2 runs.

v0.3 使用 Wine 下的 Windows 1.0-preview、29 个 RM 和隔离角色复测。开启退出确认时，原武器和公会双刀均能开关入口，双刀可领取并切换，正常退出。关闭退出确认直接关窗的三次测试均先报 0 再报 25，判失败。保留退出确认。使用带两项宿主修复的测试构建另测一次正常退出。Android 仅构建及静态检查。

On Windows 1.0-preview under Wine with 29 RMs and exit confirmation on, two runs opened the menu and exited normally. Guild Dual Blades also claimed the starter kit and changed both settings. With confirmation disabled, three direct closes logged 0 followed by 25 and failed. A separate run with the two host fixes below exited cleanly. Keep exit confirmation enabled. Android had build and static checks only.

## 验证边界 / Test scope

2027-01-01 · Linux/Wine · Windows x64 Relink · 60 FPS target · offline solo · isolated saves

| 路线 / Route | 证据 / Evidence |
| --- | --- |
| 核心单装 / Core alone | 在道具箱读取已有配置，切换风格并保存。 / Opened the item box, read a profile and saved a style change. |
| 仅核心和双刀 / Only Core and Dual Blades | 未改动的 1.0-preview 上可查看状态、技能、装备详情及道具箱。原版 1.1-preview 上完成中文初领、保存配装和英文生产，工票 5 → 2。另测配装实际命中。 / Stock 1.0-preview covered both read-only pages and the item box. On stock 1.1-preview, claimed the starter kit, saved a loadout, forged in English (5 → 2 tickets) and tested an actual hit. |
| 纹章子页 / Other RM submenus | 初版两场误接管 X，退出码均为 0。修正后在两种加载顺序各查道具箱和加工店。纹章页按 X 留在页内，B 一次返回，首行按 X 打开曙光，关闭再进纹章。四场无配装写入。 / Two clean exits masked a shortcut conflict. All four focused reruns kept the peer page in control until Back, activated Sunbreak once at the original first row and let the peer reopen without writing a loadout. |
| 单装双刀、交还独立管理 / Weapon only, then personal control | 均为 `mode=0`、`skills=2c20`，两次受控攻击序列的目标体力均从 2940 变为 2918。 / Both used personal skills and reduced target HP from 2940 to 2918. |
| 全部 GU / All GU | 本地开关开启，`mode=1, gear=0, rise=0`，保留狩技绑定。 / Local toggle on, GU actions and bindings retained. |
| 曙光装备 + GU / Sunbreak gear with GU moves | `mode=1, gear=1, rise=0`，命中日志显示 243 攻击、20 会心和 400 防御。 / Hit path received 243 attack, 20 affinity and 400 defense. |
| GU 装备 + 曙光 / GU gear with Sunbreak moves | 本地开关关闭，`mode=2, gear=0, rise=1`，读取登记的书页。 / Personal toggle off, registered scrolls applied. |
| 全部曙光 / All Sunbreak | 个人技能为零，`mode=3, gear=1, rise=1`，连击 1、翔虫使 3、合气 0，目标体力从 2940 降至 2878。另一场采样为 2893。 / Burst 1, Whisperer 3 and Redirection off. Target HP ended at 2878 and 2893 in separate samples. |
| 受击 / Incoming hit | 同一任务和受击动作，GU 防御 731 扣 4，曙光防御 400 扣 8。受击后 GU 原值均为 731。两模块和 11 模块均复现。 / Identical reaction, 4 vs 8 HP lost. GU defense was 731 after both hits in both loadouts. |
| 生产与奖励 / Crafting and rewards | 5 → 2 → 5 张，完成奖励只保存一次。成功路线用隔离测试指令把目标体力设为 1，再由实际命中结束。 / One debit and one award. The reward test set target HP to 1 before the real finishing hit. |
| 全解锁、出发、放弃、回村 / Trial round trip | 试穿混茫套，任务中查看状态、双书和装备，放弃后未发票，结束试用恢复，再选全部 GU。 / Changed sets, inspected both scrolls and gear, abandoned without a reward, discarded the trial and selected All GU. |
| 菜单 / Menus | 中文、英文，720p、1080p。右摇杆旋转和按下切换武器显示不移动列表。 / Chinese and English, 720p and 1080p. Preview rotation and weapon pose preserved selection. |

实机命中使用辅助摆位。伤害记录用于确认取值路径，不作武器强度对比。已核对退出码、加载顺序、Hook 报告、GU `system` 与双刀个人文件。原始日志、存档、画面及第三方包保留在本地验证流程中，不进入仓库。

**混装限制**　正反顺序覆盖 `rise-db`、`sunbreak-core`、`free-transmog` 2.1、`hunter-wardrobe` 3.4、`rise-hammer` 0.9、`rise-hh` 0.1、`rise-ig` 0.1、`rise-ls` 3.8、`rise-sa` 2.7、`cb-combat` 4.1 和 `gu-levels` 0.9.28 点数制允许免素材版。验证了道具箱与工房的相邻入口和双刀路线。其他武器的完整战斗、秘传珠另两个变体及联机未验。`compat` 对仅有预留的核心、笛和操虫棍报告未知 ID。登记检查与游戏实测分别记录。

**宿主限制**　Wine 下原 1.0 和 1.1 预览宿主即使加载成功也能复现秘传珠单装回调错误。使用 [Relink #118](https://github.com/MHRelink/MHGUXX-Relink/pull/118) 的 WAMR 修复后复测。一次 11 模块回村退出先报 0，后报 20，按失败计入。原样重试正常。加入 [Relink #126](https://github.com/MHRelink/MHGUXX-Relink/pull/126) 后，反序回村在 5 ms 内等到游戏线程暂停，只有一次退出码 0。正序同路线为 8 ms。同步 bca55020 后用团队双刀源码重建，反序复测为 3 ms。这些结果不能排除其他线程或超时情形。Windows 原生环境、Android 真机、联机均待验。

离线检查用 GCC、ASan 和 UBSan。两种构建配置均运行 48,000 次控制器输入及 4,320 个预览角度，另覆盖损坏记录、失败写入、重复结算、旧版导入和快照校验。Windows x64、Android ARM64 均通过构建与静态检查。

## English implementation notes

Pin the [shared header](../include/sunbreak_api.h) in the weapon. Resolve both ABI 1 tables through Relink on the game thread, copy values synchronously and drop the pointers. `SB_TOWN` identifies the local hunter, W11 and the supported mask. `SB_DEPART` freezes the revision, unique departure number, gear, skill source and scroll choices. `SB_REPORT` tracks actual control. The next town request releases the snapshot. Personal skill data stays with the weapon.

`sunbreak.rules` preserves the original 32-byte request and 40-byte response prefixes. Check size and tag before reading optional scroll fields. The weapon supplies its own bilingual catalog. Only explicit Sunbreak style uses custom scroll rows. Missing services preserve standalone behavior. Incomplete or impossible loadout levels revert to GU moves. Zero is a valid override. For `sunbreak.equipment` match slot, weapon, revision, departure and mode. Reject stale or invalid values. Non-Guild Dual Blades retain GU moves even when the gear stats apply.

The core owns 53 private catalog entries, eight shared-stock loadouts and a ticket economy. It saves alternating 368-byte SB02 records in its own data folder per GU slot. SB01 import is read-only. Trial changes are discarded. The weapon applies attack, affinity, defense and five resistances within the local collision path. Restoration is conditional on the value still matching the override. Native GU skills, elements, ailments, sharpness and appearance remain.

A peer can draw a submenu while the native parent keeps ticking with the same list size. Check the first command and its help resource type, group and text ID together before showing a hint or accepting X. A custom string can retain the native text ID. The four item-box and smithy checks used `1604e8b9` with both Relink fixes below.

The table above records controlled offline Wine tests. Target positioning was assisted. Both load orders were exercised, including the neighboring decoration and crafting commands. The published registry does not cover every pilot ID. Only the points variant of gu-levels listed above was exercised. Its callbacks required [Relink #118](https://github.com/MHRelink/MHGUXX-Relink/pull/118). One exit logged 0 then 20 and was classified as failed. A direct retry succeeded. The same reversed route with [Relink #126](https://github.com/MHRelink/MHGUXX-Relink/pull/126) parked the gameplay thread in 5 ms and returned a single 0. The forward route parked in 8 ms. The reversed route with the rebuilt team client and bca55020 plus both fixes parked in 3 ms. A timeout or another thread can still overlap cleanup. Native Windows, Android hardware, multiplayer and complete behavior of the other weapons remain unverified.
