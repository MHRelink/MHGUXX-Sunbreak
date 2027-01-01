# Supporting standalone play and Sunbreak loadouts in one mod

[Project home](../README.md) · [中文](integration.zh-CN.md)

**Dual Blades pilot implemented.** v0.3-Relink provides native menu entry points, separate storage, ticket crafting, level calculations, scroll choices and an independent style switch. See the [actual API and verification scope](pilot.md). More weapons, shared skill owners, cross-language negotiation and shared materials are future work.

## 1. Choose the rules once

Dual Blades use the same code for Demon Mode, hits, Burst counters, Wirebug recovery and effects in both setups. The choice at departure determines who supplies the rules.

```text
Weapon preferences ─┐
                    ├─ Resolve once ─→ Existing weapon moves, effects and costs
Sunbreak loadout ───┘              └→ Read-only view for the status display
```

| Participant | Owns | Integration |
| --- | --- | --- |
| Sunbreak system | Equipment box, recipes, skill levels, presets and selection UI | Resolve the loadout, identify the executor of each effect and expose a read-only result for this quest |
| Weapon or style | Moves, hits, specialized effects, scrolls and personal settings | Declare supported styles and skills. Read the effective rules and pass through when another style is selected |
| General skill or utility mod | Its own effects and settings | Opt in per feature, operate independently or hand control back to GU. Apply each effect once |
| Monster or quest | Species, quests, rewards and drops | Usually no code changes. Recipes reference existing materials and become unavailable when their source is missing |
| HUD or appearance mod | Display, editing and personal preferences | Read effective levels and state as needed. Never infer or modify gameplay from the displayed values |

Each independent mod keeps its original project, ID, builder and universal package. Integrate where it reads its rules. This project maintains the [interface declarations](../include/sunbreak_api.h). Authors can pin a compatible revision and include the required declarations for offline builds. Players need no extra bridge plugin. Fix gameplay in the original implementation and follow the [team workflow][team] for authorized release source sync and registration.

## 2. Presets combine choices

Select equipment rules per hunter, combat style per weapon and which utilities may follow a preset. Presets store combinations of those choices. Manual selections and presets use the same validation and application steps.

| Equipment | Dual Blades combat | Expected result |
| --- | --- | --- |
| GU | GU | GU skills, saved style, Hunter Arts and SP. The weapon mod releases control |
| GU | Sunbreak Dual Blades | Keep standalone behavior, including GU equipment and personal skill choices |
| Sunbreak | GU | Apply supported general equipment effects and keep GU Hunter Arts. Mark skills that require Wirebugs or Switch Skill Swap as inapplicable |
| Sunbreak | Sunbreak Dual Blades | The loadout supplies levels. Dual Blades execute the effects once, without stacking personal skill choices |

The same choices can extend to Valor Long Sword, Frontier styles and others. One implementation controls a weapon’s moves at a time. Presets map weapons to their respective registered styles or verified stock carriers. Follow the [weapon registry][ports] for new styles.

**Installing the system leaves mods independent by default.** With the system absent or control handed back, mods use their own settings. An explicit GU selection releases participating behavior even when Sunbreak combat was locally enabled. Presets override runtime choices only. Keep personal settings and the last custom combination. Do not rewrite enablement, load order or other mods’ preferences.

## 3. From town to quest and back

1. **Discover capabilities.** In town after initialization, query ready participants. Each declares its module ID, protocol version, weapons, features and supported effects. Verify actual content registration as well as plugin initialization.
2. **Preview.** List equipment, combat owner, skill source, displaced effects and missing capabilities. If a required participant is absent, incompatible or in conflict, show the reason. Retain the previous selection only if it still matches the current hunter, gear and participants. Otherwise return control to individual mods in town and tell the player. Allow an explicit choice of an available combination.
3. **Confirm.** Changes to the hunter, gear, style or participating mods invalidate the preview. Apply only after all required participants accept the same revision. Discard the draft on failure to avoid applying half a preset.
4. **Depart.** Confirm the selection before GU constructs the quest hunter and Hunter Art gauges. Assign a new departure number for every quest, even with an unchanged preset. Match session, departure, hunter, weapon and revision, then copy values before taking control. Verify the exact timing in an isolated game.
5. **Hunt.** Freeze equipment rules and move ownership. The original executor updates scroll changes, cooldowns, red health and hit counters in real time. Clear temporary state when the actor expires and rebind on respawn only for the same quest and hunter. Do not switch skill sources mid-quest.
6. **Finish.** Clear temporary state owned by the mod on completion, failure, abandonment, return to town or reload. Revalidate for another hunter or quest. Starting without the system must use standalone settings and discard any earlier quest result.

## 4. Optional interfaces and extensions

Native modules discover services through Relink’s [`rm_native_query_interface`][host-api]. The team uses this pattern in [Free Transmog’s Wardrobe integration][wardrobe]. The core publishes `sunbreak.rules` and `sunbreak.equipment`. Dual Blades supply a supported mask and the scroll catalog during the request. A separate `sunbreak.capabilities` service is still a proposal.

- Query by provider ID, interface name, interface ABI and minimum table size. Optional integration requires no system provider during `rmod_init`. Discover after initialization so either load order works.
- Use the borrowed interface table synchronously on the game thread. A query only selects a table. Avoid nested discovery inside that query. Resolve again in later callbacks and retain only copied values.
- An older host or an absent interface leaves standalone play intact. Reject an explicit switch that cannot be validated. Keep optional additions readable by older consumers and bump the interface ABI for semantic changes. Mods can version their releases independently.

**WASM and Lua.** Evaluate the [Relink runtime catalog][catalog] for capability discovery and infrequent results. Reserve identifiers before use and verify the registered owner and data version. Each participant writes only its own records. Native and cross-language views must come from the same resolved rules. Persistent shared files cannot establish provider liveness. Avoid per-frame file access for Wirebug use or damage. Cross-language integration remains unverified.

This partial JSON example uses logical keys. It allocates no game IDs and does not require native combat code to parse JSON.

```json
{
  "schema": 1,
  "session": "trial-7",
  "departure": 18,
  "hunter": "local-1",
  "revision": 12,
  "weapon": "dual_blades",
  "combat_owner": "rise-db",
  "equipment": "sunbreak",
  "skill_source": "loadout",
  "levels": { "burst": 2, "wind_mantle": 0, "berserk": 0 }
}
```

**Level 0 explicitly disables an effect. A missing field means unknown.** Recheck the selection if a required field is absent. Never substitute local levels for zero. Only a verified participant assigned to an effect may execute it.

<a id="dual-blades"></a>
## 5. Pilot integration · Sunbreak Dual Blades

[Dual Blades preferences][talents] store up to three of eight skills per hunter. Combat reads levels through functions including `db_level()`. Keep the menu and save format intact and introduce a resolved set of values for combat.

```text
Local selection      Burst 0, Wind Mantle 3, Berserk 2
Integrated loadout   Burst 2, Wind Mantle 0, Berserk 0
This quest           Burst 2, Wind Mantle 0, Berserk 0
Hand control back    Burst 0, Wind Mantle 3, Berserk 2
```

Review these three paths together.

- [Damage calculation][combat] first checks local skill bits. A loadout with Burst must work even with all local options off. Both the early check and the effect calculation must read effective skills.
- [Wirebug recovery][perks] also uses a shared multiplier. Give the existing built-in Wirebug Whisperer and Redirection effects an explicit source. Retain standalone defaults and use effective levels under loadout control. Only the selected executor handles charges, Wirefall and Switch Skill Swap.
- GU may already apply effects such as Constitution. Check what native behavior remains and assign each effect to GU, a general module or the weapon. Mark combinations unsupported when those paths cannot be isolated.

The three [gu-levels 0.9.28 variants][jewels] share the same module ID. Confirm the actual point or level ruleset, available interface and effect ownership before integration. The ID and version alone cannot distinguish them. Avoid a second provider overwriting the same decoration and skill tables. Preserve standalone use and identify affected presets when isolation is unverified.

## 6. Saves and content

Store Sunbreak gear, talismans, decorations, loadouts and presets separately per hunter. Persist stable module and content keys, format version and revision. Keep transient actor addresses, interface pointers and session slots out of saves. Retain unavailable entries and revalidate them when their provider returns.

The current pilot commits tickets and inventory in one SB02 record. GU money, materials and item tables stay separate. Sharing ordinary materials in the future would require isolated tests of spending, item creation, cancelled saves, consecutive saves, crashes and recovery. Both inventories would have to recover to the same transaction.

Returning to GU changes rules while registered content remains loaded. [Host registration guidance][registration] warns that cross-table failures can leave partial writes and that hot unloading is unsupported. Block affected combinations after registration failure and advise exiting without saving. Save compatibility after actual removal needs separate validation.

## 7. First acceptance plan

These are long-term acceptance targets. The [pilot record](pilot.md) identifies the tested subset. Use identical candidate packages and isolated saves. Pin game, host and mod versions and target 60 FPS. Record Windows x64, Windows under Wine and Android ARM64 hardware separately.

| Scenario | Required observation |
| --- | --- |
| Dual Blades alone, then with the system installed but inactive | Identical skills, scrolls, style and save behavior. No extra runtime library required |
| Four combinations and both presets | The same manual and preset choices give the same result. GU restores Hunter Arts and SP. Handing control back restores personal choices |
| Cross-check Burst, Wind Mantle and Berserk | Loadout Burst works with all local skills off. Zero effective Wind Mantle and Berserk stay off. HUD and actual effects agree |
| Dual Blades, mobile medicine, gu-levels and skill HUD | Check healing, stamina, hits and display in both actual load orders. Report the reason for any unsupported combination |
| Anjanath, quest collection and recipe | Original hunt remains available. Materials register once. A missing provider disables the recipe and preserves owned gear data |
| Missing interfaces, older versions, hunter change, interruption and restart | No stale effects or partial presets. Original settings survive and the process exits normally |

Keep registry results separate from gameplay evidence. Untriggered branches, untested platforms and multiplayer stay pending.

[host-api]: https://github.com/MHRelink/MHGUXX-Relink/blob/6502a6989271159de399131b03c61229e6bd9232/docs/RUNTIME-MODS-API.md#L1871-L1889
[catalog]: https://github.com/MHRelink/MHGUXX-Relink/blob/6502a6989271159de399131b03c61229e6bd9232/docs/RUNTIME-MODS-API.md#L763-L768
[registration]: https://github.com/MHRelink/MHGUXX-Relink/blob/6502a6989271159de399131b03c61229e6bd9232/docs/RUNTIME-MODS-API.md#L749-L753
[wardrobe]: https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/c525b2247aa65eec9222ca6a0be5d5100bc59f97/sources/free-transmog/relink/01_plugins/free_transmog/wardrobe.inc#L36-L90
[talents]: https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/c525b2247aa65eec9222ca6a0be5d5100bc59f97/sources/rise-db/relink/01_plugins/rise_dual_blades/db_talents.inc#L1-L38
[combat]: https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/c525b2247aa65eec9222ca6a0be5d5100bc59f97/sources/rise-db/relink/01_plugins/rise_dual_blades/combat.inc#L61
[perks]: https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/c525b2247aa65eec9222ca6a0be5d5100bc59f97/sources/rise-db/relink/01_plugins/rise_dual_blades/db_perks.inc#L54-L60
[jewels]: https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/c525b2247aa65eec9222ca6a0be5d5100bc59f97/docs/gu-levels-0.9.28.md
[team]: https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/c525b2247aa65eec9222ca6a0be5d5100bc59f97/docs/team.md
[ports]: https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/8abf67056d1a794064b41747f6576af6c010c3e4/weapons/README.md
