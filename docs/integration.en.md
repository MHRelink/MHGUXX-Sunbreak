# Integration · Dual Blades pilot v0.4-Relink

[中文](integration.zh-CN.md) · [ABI](../include/sunbreak_api.h) · [Verification](pilot.md) · [Build](../BUILD.md)

## One weapon package

The [Dual Blades client](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/234e3e3/sources/rise-db/relink/01_plugins/rise_dual_blades) owns style selection, moves, effects, resources, preferences and switch skill catalogs. Core provides builds, ten weapon levels, optional scroll choices and local queries. The client has no link-time dependency and keeps its own defaults when Core is absent.

| Event | Behavior |
| --- | --- |
| SB_TOWN | Check slot, module, weapon and capabilities. The local switch, equipped weapon and Guild base must all match. Return SB_LOCAL so the weapon retains authority. |
| SB_DEPART | Read the seven equipped parts on the game thread. Freeze a verified SB_LOADOUT with ten valid levels including zero. Append both five-row scrolls only when the player has set an override. |
| SB_REPORT | Require the current local owner and weapon. Suspend effects while ownership is lost, resume the frozen build when it returns and release on return to town. |
| Fallback | Other weapons or styles, a disabled switch, missing interface, invalid snapshot or absent ownership leave GU in control. |

[Core](../src/core.c) publishes only `sunbreak.rules` ABI 1 through Relink RM. The legacy `sunbreak.equipment` declaration remains for source compatibility. This provider does not publish absolute collision stats. Borrowed tables and strings last one synchronous call. HUD draws a copy.

## From GU items to a build

1. [Read](../src/gu_gear.h) live GU series, upgrade level, weapon stats, elements, sharpness, armor, talisman and existing decorations. Appearance stays read-only. The box index scans batches of 44-byte rows up to 2,000 slots. Recheck a candidate before handing it back to GU. Only a validated native cursor can move. The player still confirms the actual equipment change in GU.
2. [Project](../src/projection.h) exact part, series and level overrides before generic templates. Round positive points up in groups of three per source. Limit each GU talisman skill to three levels. Bound native jewel levels by socket cost to avoid inflating results under point mods. Unmapped armor gets a labeled part fallback. Empty parts grant nothing. Ordinary 0/1/2/3 socket counts map to empty, 2, 3-1 and 4-2-1. Weapons have additional rules and a rampage slot.
3. [Resolve](../src/armory.h) armor, talisman and jewel contributions before applying caps. A separate talisman replaces the entire GU talisman contribution. Inherit, mask or replace each jewel locally. Eight presets reference shared stock. Changed series clear local overrides. GU talisman identity also considers both trees, point rolls and slots. Presets cannot create items.
4. [Accessories](../src/catalog.h) use decoration IDs, skill caps and melding ranges checked against local Sunbreak data. Five fixed designs use pattern 10. No claim is made about the exact joint probability of a natural roll. Names, recipes, limits and GU conversions are mod choices. No Sunbreak weapons, armor or runtime data dump are required.
5. [Profiles](../src/storage.h) alternate between `data/loadout_{0..2}_{a,b}.bin` for three slots. SB03 is 476 bytes. Validate slot, revision, checksum, stock and sets. Commit only after a successful write. Recover from a damaged side when possible. Incompatible records or two invalid copies suspend integration. Only scroll choices can seed a fresh profile from valid SB02 data. Old files remain untouched. Trial rollback affects Core only.

## Shared hooks

[Combat queries](../src/combat.h) use MHGU 1.4.0 offsets with entry checks. Base stats at `+0xe0b54` AFTER 40 replace unchanged native answers and retain later item and buff processing. Skills at `+0xe0da0` AFTER 40 substitute tiered GU effects and suppress native activations to avoid double counting. A true result without a native bit is preserved. Mods sharing a native bit cannot always be distinguished.

Affinity at `+0x17885c` AROUND 20 always continues the chain. A local weak hit gets a temporary adjustment, restored only if still owned. Critical Boost changes only a stock positive physical multiplier. The GU equipment record, skill bitmap, materials and character file stay untouched. Other weapons remain independent. New clients need their own ownership checks, reservation and coexistence evidence.
