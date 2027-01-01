# 双刀接入 v1 / Dual Blades integration v1

[声明 / Header](../include/sunbreak_api.h) · [核心 / Provider](../src/core.c) · [测试 / Tests](../tests/core_test.c) · [构建 / Build](../BUILD.md)

## 接口约定

核心通过 Relink 的 `rmod_query_interface` 提供 `sunbreak.rules` ABI 1。双刀保留一份相同的公开声明，运行时只在游戏线程同步调用 `rm_native_query_interface`。每次重新查询，只带走结果值。无需额外桥接 DLL，核心不注册游戏 Hook、不写武器内存、不占内容 ID 或游戏资源。

1. 村里用 `SB_TOWN` 提供角色槽、武器和能力。v1 只接受 `rise-db`、W11、槽 0–2 和完整十项能力。双刀检查当前武器和公会风格。核心不改装备记录。
2. 出发时调用一次 `SB_DEPART`。保存本场序号、配置修订号、动作策略和等级。只有 `SB_LOADOUT` 提供完整的十项等级，包括显式零值。个人等级由武器自己冻结。重复请求取同一份结果。
3. 武器在状态变化时用 `SB_REPORT` 报告是否实际接管。核心页面在任务中只读。回村的 `SB_TOWN` 解除锁定。缺少导出、服务或兼容版本时双刀沿用个人设置。外部等级掩码不全或超界时当场交还 GU。

| 返回值 / Mode | 双刀行为 | Consumer action |
| --- | --- | --- |
| `SB_LOCAL` | 保留个人开关和等级 | Use local preferences |
| `SB_GU` | 放行 GU 动作、狩技与 SP | Preserve GU behavior |
| `SB_STYLE` | 曙光动作与个人技能 | Use integrated moves with local skills |
| `SB_LOADOUT` | 曙光动作与核心等级 | Use integrated moves and supplied levels |

配置按角色交替写入 `save_0/sunbreak_{0,1,2}_{a,b}.bin`，每条 32 字节。首次读取和出发不落盘。写入成功后才替换生效值。损坏时选另一条有效记录。无法读取、角色不符或版本未知时只读并沿用独立管理。自由搭配和曙光预设共用最近一次保存的等级。当前等级来自试用编辑器，仍使用 GU 原生装备。

## Contract

The provider exports an immutable `sunbreak.rules` table via Relink. Pin the same header in the weapon. Look up the table on the game thread on each call, copy the result and drop the pointer. The core has no gameplay hooks, weapon memory writes, content IDs or overlays.

Report the hunter slot and capabilities with `SB_TOWN`. Version 1 accepts only `rise-db`, W11, slots 0–2 and the ten known levels. The weapon checks Guild eligibility. Freeze the selected policy at `SB_DEPART`, including personal levels on the weapon side. Report ownership changes with `SB_REPORT`. Returning to town releases the snapshot. Missing or incompatible services preserve standalone play. An incomplete or invalid external level set yields GU behavior.

Each hunter has two alternating 32-byte records. Reads and departures never save. A successful write commits the change. A damaged record falls back to the other valid record. Unreadable, foreign or unknown-version profiles are read-only and use standalone play. Custom and Sunbreak share the last saved trial levels. Equipment remains native to GU.

## 首轮验证 / Pilot results

Linux + Wine，Windows x64 Relink 1.0-preview，MHGU 1.4.0，隔离测试角色，离线单人任务 636，目标 60 FPS。Android ARM64 已编译并静态检查，未实机验证。测试用受控站位和输入，不据此推断联机、全部招式或全部技能倍率。

Windows x64 Relink 1.0-preview ran under Wine on Linux with isolated hunters, MHGU 1.4.0, offline quest 636 at a 60 FPS target. Android ARM64 was built and statically checked only. Controlled positioning and inputs cover the cases below. Multiplayer, the full moveset and all skill multipliers remain unverified.

| 操作 / Test | 实测 / Observation |
| --- | --- |
| 双刀单装开启、核心接管本地关闭的双刀 / Standalone on vs linked with local off | 同组 11 次输入，目标体力均 2940 → 2920，15 次下降采样 / Same 11 inputs, 15 HP drop samples per run |
| 单装关闭、核心选择 GU 经典 / Standalone off vs Classic | 动作槽 2、1、104、101，两个狩技绑定保留 / Same GU slots and two bound Arts |
| 调换核心和双刀顺序 / Reverse load order | 两场进入 1517、1436，猎人体力 100 → 88 / Same clips and hunter HP during swap with trial Berserk 2 |
| 核心全零、个人狂化 2 / Explicit zero vs local Berserk 2 | 曙光动作仍生效，体力保持 100 / Moves active, HP stayed at 100 |
| 村里保存四次再打开 / Settings and persistence | 连击 3、合气 0 保留，个人技能 0x2c20 未变 / Burst 3 and Redirection 0 retained, local skills unchanged |
| 非公会双刀、任务退出 / Non-Guild and return | 非公会不接管，另场放弃任务回村解锁 / No takeover on non-Guild, lock released on quest return |

测试用的狂化 2 来自专用配置。初始曙光预设为连击 2、翔虫使 3、合气 2。Berserk 2 was set explicitly for the trial. The first Sunbreak preset uses Burst 2, Wirebug Whisperer 3 and Redirection 2.
