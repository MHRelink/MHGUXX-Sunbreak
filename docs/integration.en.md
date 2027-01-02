# Dual Blades integration · v2.9-Relink

[Home](../README.md) · [中文](integration.zh-CN.md) · [Interface](../include/sunbreak_api.h) · [Build and settlement](../docs/planner.md)

`rise-db` v3.7-Relink owns style selection, actions, switch skills and personal settings. The optional `sunbreak-core` owns loadouts, departure snapshots and local stat handling. Dual Blades queries `sunbreak.rules` ABI 1 through Relink RM. A missing core or invalid plan leaves standalone settings in control.

1. Select Sunbreak style and confirm gear in town. Each character slot uses two alternating plan files in the core data directory for its current set and eight presets.
2. Departure freezes the confirmed set. Once the local Guild Dual Blades client reports ownership, the core supplies ten levels including zeros. Switch skills stay local to the weapon.
3. The core handles base stat and native equipment skill queries while retaining subsequent item bonuses. Peers sharing a native skill bit cannot always be distinguished. Quest menus are read-only. Y hands control to GU.
4. Town releases the snapshot. GU style and other weapons bypass the core. GU gear, skill bits, saves and private weapon settings stay intact.

See the [compatibility registration](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/main/sources/rise-db/relink/PILOT.md) for shared hooks and tested combinations. Future weapons need independent checks for ownership, duplicate bonuses, standalone play and restoration in town.

Once the local Dual Blades client reports ownership, the core manages the live gauge and colour queries. Use the GU gauge helper for costs and restores. Leave the cap, colour and purple correction to the core.

Poison, Paralysis, Sleep and Blast Attack apply per blade. Buildup Boost increases raw damage only on contacts carrying status buildup. Foray and Status Trigger require Dual Blades v2.5. Poisoned or paralyzed large targets activate Foray. A successful evade guarantees eligible status buildup for 5, 8 or 12 seconds. Chameleos Blessing Lv3 extends local blade poison without changing tick damage. The weapon owns motion and stance factors. The core tracks local poison attribution and extends only the live poison timer.

With rise-db v3.7-Relink, planned builds reuse the existing Berserk and Strife checks. Mail of Hellfire trades defense for attack on Red and resistances for element on Blue. Dereliction drains 1 HP/s down to 1 HP. Berserk can still kill. At 50/100 actual HP drained, bonuses increase. Swapping resets the counter and requests 50/100 healing subject to the cap and Berserk. Red boosts element and status, Blue boosts attack. Static previews exclude transient changes. No Qurio models or extra stun on Dual Blades.

Survival skills with core 1.6 and DB 2.7
Kushala Blessing 3+ heals 1 base HP/s outside ordinary red recovery, infection and Dereliction. Recovery Speed accelerates ordinary red only. Recovery Up adds 10/20/30% before Berserk’s 0.75 multiplier. Blood Rite heals 3/6/10% of confirmed local damage on broken parts with a 0.2s cooldown. Ambiguous bundles, plain staggers and unverified species-specific breaks give no credit.
Bloodlust starts on the first attributed large monster strike. Infection drains 1 HP/s and affects attack, element, status, DB stamina costs and dodge timing. Overcome at 600 cumulative motion value, rising by 100 per clear up to 1000. This restores red health, fills the Berserk pool, triggers Coalescence and grants 20/25/25 affinity for 60/60/90s. After 120s without overcoming Frenzy, ordinary red health is removed for 90s. No new infection or overcome bonus is possible during this period. No additional damage multiplier. Kushala 4 uses GU Heat Cancel (16) for environmental heat. It does not block fire attacks.

Heaven-Sent, Wind Mantle, Powder Mantle and Frenzied Bloodlust (core 1.7, DB 2.8)
Stay near the last confirmed large monster after landing a hit. Heaven-Sent activates in 30/15/15 seconds. It halves DB stamina costs and one incoming hit. Swapping restores up to 50 sharpness. Rank 3 prevents stamina and melee sharpness loss and clears elemental blights, poison, bleed and blast on swap. Coalescence refreshes a single 30s window on observed recovery. Red health and Kushala restart their timers on transition. Distance and knockback cancel it.
Wind Mantle reuses DB Silkbind recovery at 20/40 hits. Powder Mantle needs 75/56/38 attributed hits. Orange lasts 20 seconds and triggers on damaging knockback. Blue lasts 10 seconds and triggers on the next hit. One GU damage request uses 30% or 125% of departure attack before quest defense. Only the last target is considered. No area blast or particle effect. Overcoming Bloodlust opens a fourth independent Wirebug slot for 30/60/90 seconds with Frenzied Bloodlust. Sheathing for 1/3/3 seconds removes it.

Sunbreak Combat Loadouts v2.9 and Dual Blades v3.7
Latent Power uses proximity after a confirmed large monster hit. Allow 165 seconds with a 0.25 second credit per update with hits outside Demon Mode. This approximates attention and attack time. For 120 seconds each rank adds 10 affinity, with 30% lower action stamina cost at ranks 1–2 and 50% at ranks 3–5.
Redirection 1 retains 30% of incoming damage rounded up and resists ordinary knockback on a timed swap. No automatic evade or refund. Stun and ailments use normal processing. Rank 2 and standalone DB retain the automatic evade.

Dragon Conversion and Furious (core 2.1, Dual Blades 3.0)
Conversion adds 3/5/10 to each resistance. Land 40 confirmed large monster hits on blue for another 10/15/15. A 10s gap resets unfinished chains. Red converts 15/15/25% of summed positive resistances (each capped at 50, round down after summing) to elemental attack and zeros defensive resistances. Returning to blue restarts the chain. Status buildup is unaffected.
Furious grants 10/20/30 defense and 5/10/20 to each resistance on red before conversion. Approximate combat by staying near the last confirmed large monster. Charge for 100s on red with one second of credit per damaging contact. Switch to blue at full charge for 30/60/90s of free stamina, ending on return to red. Earlier swaps preserve partial charge. Area changes, fainting and quest end reset counters. The static preview excludes these effects.

Partbreaker, Blood Rite and Blood Awakening (core 2.3, DB 3.2)

Partbreaker uses GU's eligibility and a single skill answer. Eligible part damage scales by 1.10/1.20/1.30 without increasing HP damage. Ranks 1–2 need the RM float result API and attributable hits. Special monsters and aggregated hits have limited coverage. DB owns Recovery Up while linked.
Blood Rite requires a confirmed local hit on a previously broken part. Use species thresholds, independent stages or confirmed break flags, never a flinch alone. Recover 3/6/10% of HP lost every 0.2 s at most. Apply Recovery Up and then blue Berserk ×0.75.
Blood Awakening counts modified drain before the HP cap, even at full HP. Potions and passive healing do not count. At 50 HP gain 5/5/15 raw and element. At 150 replace with 10/20/40 raw and 10/20/30 element. Each stage lasts 30 s. Promotion restarts the timer, further drain at stage two does not. Elemental hands only for element. Reset at quest end.

RM ABI 1 · SbBloodSnapshot extends SbDragonSnapshot with SB_BLOOD_TAG and rank 0–3. Short replies retain the earlier fields. The paired client requires Blood Rite, packs rank into bits 11–12 of its private vital word and masks Bloodlust separately. Core +0x6c208 AFTER 40 uses rm_native_call_f32_get/set during the local game.hit.settle scope. No saved skill bits, part HP or equipment writes.

Berserk and Strife sustain (core 2.5, DB 3.3)
With Kushala Blessing 3+, a GU Immunizer doubles passive recovery while its native timer is active. Recovery Up 3 and blue Berserk yield 1.95 HP/s against 2 HP/s base drain at Berserk 2. Swap back to red after taking damage to reset faster drain. Immunizer neither boosts Blood Rite nor charges Awakening.
Per DB poll, only the first confirmed local hit on a previously broken part supplies Blood Rite. Hits inside the 0.2 s cooldown are discarded. Ambiguous aggregates remain excluded. Frenzy retains all attributable motion values.

Guts and bleeding in planner mode
Guts requires 80/72/64 current HP at levels 1/2/3. The first qualifying lethal hit leaves 1 HP per life. Swapping scrolls does not refresh it. Blue Berserk takes priority and drain cannot trigger Guts.
Bleeding starts at 15 and caps at 60. Add 1 per DB attack action, 5 per evade and 1 per two seconds of running. The next damaging contact consumes the total once. GU handles cures. Clearing removes any balance and boosts recovery for 60 seconds. A Heaven-Sent 3 swap can also trigger Coalescence. No buildup gauge yet.

SbSurvivalSnapshot extends the blood prefix. Both sides require sufficient capacity, a valid size, tag and rank to opt in. Older peers retain GU bleeding.

Attack and element (Loadouts 2.7 with Dual Blades 3.5)
Feral applies to the weapon component before flat attack. Demon and Archdemon modes, Strife and blue Mail apply before flat element, Burst, Dragon Conversion and Blood Awakening on the current hand. Older providers retain the previous calculation. Update both modules together.

SbBasesSnapshot appends six departure words. Word 0 stores multiplicative attack ×100. Words 1–5 use Sunbreak element IDs, low 24 bits for multiplicative element ×10000, high byte for the flat bonus.

If both hands carry different amounts of the same element, that element’s word is zero. Each hand keeps its own sheet value and the client uses the legacy hit path for that element.


### Optional Lunagaron Bloodblight challenge (off by default)

Install the team's sunbreak-lunagaron separately. In town with Sunbreak DB style, open Select Equipment at the item box, press X for the planner, Y for sets, then Right for page 2. Press X and confirm with A. Repeat to disable. This custom challenge applies only to quest 12000133, for the current character and session. No save changes. Other GU monsters are unaffected.

Damaging direct hits apply or refresh a 20-second timer. Red health drains first. Passive and Kushala healing pause. Recognized drinking actions restore 65% for regular potions or 45.5% for Max and Ancient Potions. Local damage restores 18% with red health (cap 40) or 9% otherwise (cap 15), even on intact parts. Bloodblight and Blood Rite each have a separate 0.2 s cooldown. Silver Slicers boost both by 10%. Both count toward Blood Awakening. An eligible Heaven-Sent 3 swap shortens the remaining timer by 20% at most once every 10 seconds (provisional port tuning). Coalescence from Bloodblight waits for actual expiry.

On the RM game thread query `sunbreak-core / sunbreak.bloodblight`, ABI 1. Legacy consumers require only `offsetof(SbBloodblight, inflict)` bytes. With `apply(actor, token, ticks)`, the provider owns the ailment and the weapon owns drain. To delegate the entire status, check `header.size >= sizeof(SbBloodblight)` and use `inflict` instead. Never combine the two. Query a nonzero `token(actor)` for the current local hunter on infliction. Use 1–1200 ticks at 60 Hz or zero on the same method to cure. Zero return means success. Reject unavailable actors, stale tokens and conflicting owners. Discard tokens on faint or departure.

A weapon opts into full status by setting `SB_BLIGHT_DETAIL` in phase 13. The low 16 bits are still the attributed drain. Phase 14 is reserved for confirmed hits in the built-in challenge. Phase 15 is reserved for successful Heaven-Sent 3 swaps. Neither consumes a hit. External providers only need the API above. Do not grant healing twice, add a second drain or write GU saves.
