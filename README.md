# MHGUXX Sunbreak · 曙光系统

[中文接入设计](docs/integration.zh-CN.md) · [Integration guide](docs/integration.en.md) · [English](#english)

为 [MHGUXX-Relink](https://github.com/MHRelink/MHGUXX-Relink) 设计的可选装备与战斗系统。玩家可以用曙光配装打勇气太刀，也能穿 GU 防具玩曙光双刀。喜欢整套玩法的玩家可以在村里一键切换。

**当前是设计草案。** 仓库只有文档，尚无可构建的 MOD、安装包或实机兼容结论。无需改动游戏、存档或现有 MOD。首个验证目标是离线单人的曙光双刀。

## 玩家怎么选

| 选择 | 装备与技能 | 战斗方式 |
| --- | --- | --- |
| 自由搭配 | 按角色选择 GU 或曙光装备规则 | 每把武器分别选择 GU、曙光或已接入的其他风格 |
| GU 经典预设 | 恢复 GU 配装与技能规则 | 恢复保存的 GU 风格、狩技与 SP |
| 曙光预设 | 使用独立配装与等级制技能 | 已接入的武器使用曙光动作、翔虫和疾替 |
| 交还各 MOD 管理 | 回到 GU 装备，由各 MOD 沿用自己的设置 | 恢复玩家原先的独立选择，包括原先已启用的曙光武器 |

两个预设都使用自由搭配的选项。切换前会列出缺少的能力和受影响的设置，保留上次自由搭配。未参与切换的怪物、任务和辅助 MOD 继续按玩家的选择运行。GU 经典只管理已接入的行为，无法保证任意第三方组合都等同于干净原版。

## 作者维护什么

**每个 MOD 保留一个源码主仓、一个模块 ID 和一套玩法实现。** 单装时从自己的设置读取规则，联动时从本次任务的有效配装读取规则。原 MOD 继续执行动作和技能效果。修复一次，两种用法都受益。

- **武器作者**维护招式、命中、资源消耗和技能触发。以[双刀接入示例](docs/integration.zh-CN.md#dual-blades)为起点。
- **怪物作者**继续维护怪物和素材。曙光配方引用素材归属，不重复登记，也无需复制怪物工程。
- **技能和界面作者**声明自己能提供或显示哪些数据。每个效果只结算一次。
- **本仓库**维护选项、预设、装备规则、接入约定和跨模块验收场景。现有 MOD 保留独立安装能力。

[Monster-Ports](https://github.com/MHRelink/MHGUXX-Monster-Ports) 继续管理移植内容及武器风格预留。[Mod-Compatibility](https://github.com/MHRelink/MHGUXX-Mod-Compatibility) 继续管理团队登记、授权源码同步、冲突检查和混装证据。正式源码同步沿用团队流程，修复回到对应源码主仓。

## 交付目标

仅使用 Relink Runtime Mods。每个功能变体计划提供一个 Windows x64 与 Android ARM64 共用的 ZIP，单装和联动使用同一个文件。首次发布后将在[发布页](https://github.com/MHRelink/MHGUXX-Sunbreak/releases)提供下载、版本、安装、更新、配置、卸载、构建和分平台验证说明。

## English

MHGUXX Sunbreak is an optional equipment and combat system proposed for [MHGUXX-Relink](https://github.com/MHRelink/MHGUXX-Relink). Pair a Sunbreak armor set with Valor Long Sword, or keep GU armor and play Sunbreak Dual Blades. Players who prefer a complete ruleset can switch presets in town.

**Design draft only.** There is no buildable mod, installer, or in-game compatibility claim yet. Leave your game, saves and installed mods unchanged. The first planned trial covers offline solo Dual Blades.

### Player choices

| Choice | Equipment and skills | Combat |
| --- | --- | --- |
| Mix and match | Pick GU or Sunbreak equipment rules per hunter | Choose GU, Sunbreak or another integrated style per weapon |
| GU Classic preset | Restore GU equipment and skill rules | Restore the saved GU style, Hunter Arts and SP |
| Sunbreak preset | Use separate loadouts and skill levels | Use Sunbreak moves, Wirebugs and Switch Skill Swap on supported weapons |
| Return control to individual mods | Return to GU equipment and each mod’s settings | Restore the player’s standalone choices, including previously enabled Sunbreak weapons |

Both presets use the same options as manual selection. Preview missing capabilities and affected settings before applying a preset. Keep the last custom selection. Unrelated quests, monsters and utilities retain the player’s choices. GU Classic covers participating behavior only. Third-party mods may still change gameplay.

### Author responsibilities

**Keep one development source, one module ID and one gameplay implementation per mod.** Read settings locally in standalone play or take effective rules from the current quest loadout when integrated. The original mod executes the moves and effects. A fix applies to both uses.

- **Weapon authors** own moves, hits, resource use and skill triggers. Start with the [Dual Blades example](docs/integration.en.md#dual-blades).
- **Monster authors** keep ownership of monsters and materials. Recipes reference the existing materials without registering them again or copying the port.
- **Skill and UI authors** declare which values they supply or display. Each effect applies once.
- **This project** owns choices, presets, equipment rules, integration contracts and cross-mod acceptance scenarios. Existing mods remain independently installable.

[Monster-Ports](https://github.com/MHRelink/MHGUXX-Monster-Ports) remains authoritative for port and weapon style reservations. [Mod-Compatibility](https://github.com/MHRelink/MHGUXX-Mod-Compatibility) retains team registrations, authorized source sync, conflict checks and mixed-mod evidence. Follow the existing release sync workflow and fix each implementation in its source project.

### Delivery target

Relink Runtime Mods only. Each feature variant will use one universal ZIP for Windows x64 and Android ARM64, identical for standalone and integrated play. The first [release](https://github.com/MHRelink/MHGUXX-Sunbreak/releases) will include downloads, version, installation, update, configuration, removal, build instructions and platform-specific test coverage.
