# Dual Blades integration · v0.8-Relink

[Home](../README.md) · [中文](integration.zh-CN.md) · [Interface](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/c4649b2d0a46e22ff34499b5bf33addd7395646b/include/sunbreak_api.h) · [Build and settlement](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/c4649b2d0a46e22ff34499b5bf33addd7395646b/docs/planner.md)

`rise-db` v2.4-Relink owns style selection, actions, switch skills and personal settings. The optional `sunbreak-core` owns loadouts, departure snapshots and local stat handling. Dual Blades queries `sunbreak.rules` ABI 1 through Relink RM. A missing core or invalid plan leaves standalone settings in control.

1. Select Sunbreak style and confirm gear in town. Each character slot uses two alternating plan files in the core data directory for its current set and eight presets.
2. Departure freezes the confirmed set. Once the local Guild Dual Blades client reports ownership, the core supplies ten levels including zeros. Switch skills stay local to the weapon.
3. The core handles base stat and native equipment skill queries while retaining subsequent item bonuses. Peers sharing a native skill bit cannot always be distinguished. Quest menus are read-only. Y hands control to GU.
4. Town releases the snapshot. GU style and other weapons bypass the core. GU gear, skill bits, saves and private weapon settings stay intact.

See the [compatibility registration](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/30) for shared hooks and tested combinations. Future weapons need independent checks for ownership, duplicate bonuses, standalone play and restoration in town.
