# 双刀试点验证 / Dual Blades verification

[接口 / Contract](../include/sunbreak_api.h) · [测试 / Tests](../tests/core_test.c) · [接入设计](integration.zh-CN.md) · [Integration](integration.en.md)

2027-01-01 · `sunbreak-core` v0.4-Relink + `rise-db` v2.4-Relink · MHGU 1.4.0 · Windows x64 on Linux/Wine · 60 FPS target · isolated offline solo

## 测试范围 / Scope

普通与带试用开关两种配置均通过主机模拟测试。覆盖接口寿命、出发冻结与失去控制、存储失败、双副本恢复、SB02 替换技继承、护石同系列不同词条、2000 格箱和失效目标、双语菜单和试用撤销。SDK 18，原生模块使用 ABI 17 的 992 字节视图。RM Tools 的 check、audit 和 universal 无错误，原生库仍标为高风险。Android ARM64 只构建和静态检查。

Both normal and trial-enabled builds passed host tests for interface lifetime, frozen ownership, storage failures, recovery, SB02 scroll import, distinct talisman rolls, the 2,000-slot fixture, stale targets, bilingual panels and trial rollback. SDK 18 with the ABI 17 view of 992 bytes. RM Tools check, audit and universal passed. Native code retains a high-risk classification. Android ARM64 has build and static checks only.

## 实机路线 / Live routes

| 路线 / Route | 结果 / Observations |
| --- | --- |
| GU 装备 / Native equipment | 同名皮制服饰定位到第 1 页第 34 格，GU 二次确认。预览、换装、出发均为攻击 116、会心 40%、防御 569。 / Selected the second duplicate in GU slot 34. Preview, equipped and hunt stats matched at 116 / 40% / 569. |
| 切回 GU / Switch back | 双刀风格由曙光切回公会，狩技与 SP 恢复，首行 X 放行。重新选择曙光后入口恢复。GU system 未变，双刀自己的风格记录按预期更新。 / Switching to Guild restored Arts and SP. X passed through. Re-enabling the style restored Core. The weapon saved its own switch. The GU system file stayed identical. |
| 工房与配装 / Forge and save | 先取消再确认。连击护石、反攻珠和鬼激龙珠分别写入修订 1、2、3。重启后选配饰、珠子、替换技和第一套组合。试用改动止于内存，丢弃后以修订 7 出发，105 / 40% / 731。再次启动仍是 7，可应用组合。 / Cancel, then forge three accessories. Restart at revision 3, register a set and discard trial changes. Hunt and restart used revision 7. The set could be recalled. |
| 放行 / Pass-through | 单装双刀保持独立。只有核心、其他武器、双刀关闭、非公会均未接管。缺少双刀资源的任务未获得控制。 / Standalone DB worked. Core alone, other weapons, disabled DB and non-Guild styles did not take over. A hunt missing DB resources did not gain ownership. |

最终试用构建在 [Relink f5de4fab](https://github.com/MHRelink/MHGUXX-Relink/commit/f5de4fabf10672e504ce26756f0c6c1b640ba28a) 自构建宿主验证。原 1.0-preview 隔离副本验证重启读回。混装秘传珠点数制允许免素材版需要含 [WASM 修复](https://github.com/MHRelink/MHGUXX-Relink/pull/118)及[退出修复](https://github.com/MHRelink/MHGUXX-Relink/pull/126)的宿主。上述存档核对限于本次操作，正常 GU 换装后主动存档仍按原游戏生效。

The final trial build ran on a host built from f5de4fab. A separate 1.0-preview copy verified restart and recall. The tested gu-levels variant requires the linked WASM and shutdown fixes under Wine. File comparisons cover these routes only. Saving native GU equipment changes still follows GU rules.

## 混装与限制 / Coexistence and limits

`rise-db → sunbreak-core → free-transmog → hunter-wardrobe → rise-hammer → rise-hh → rise-ig → rise-ls → rise-sa → cb-combat → gu-levels`

使用该顺序和完全逆序，在任务 636 辅助摆位后实际输入双刀攻击。两种顺序均为 11 项加载、0 失败、攻击 116、会心 40%、防御 731，确认超会心 3 和弱点特效 3 的分支。逆序第一轮只触发超会心，调整站位后复测命中弱点。两顺序命中日志未见短路，均正常退出。不同站位的掉血量不能用于单项倍率归因。工房和道具箱另测外观与秘传珠混装。界面主动接管时存在预期短路。早期同版隔离副本还跑过 29 项菜单冒烟，缺失旧目录及自动发现模块导致启用文件与实载清单有差异。未改启用文件。

Both orders loaded 11 modules with no failures. After assisted positioning, real inputs on quest 636 showed 116 / 40% / 731, Critical Boost 3 and Weakness Exploit 3. The first reverse run only reached Critical Boost. A repeat reached a weak point. Combat logs showed no chain suppression. All exited normally. These hits do not isolate individual multipliers. Separate menu runs covered cosmetics and gu-levels. Focused menus intentionally consumed input. An earlier 29-module smoke run had a stale entry and automatic discovery. The original enablement file stayed unchanged.

实机覆盖部分 GU 装备和代表性技能。未遍历每个词条、配饰组合或其他 MOD，未验证联机。技能等级显示、GU 档位和独立战斗效果应分开验收。撤回时在村里选回 GU 风格，或退出游戏后只禁用核心并保留 data。

Live coverage is representative. Individual skills, combinations, other mods and multiplayer are not exhaustively verified. Check displayed levels, GU thresholds and direct effects separately. To roll back, select a GU style or close the game and disable Core while retaining data.
