# Forbidden Realms v0.7.2 — report (Dec 28, 2026)

Credits: Legendary Godking — author/vision; Clifford — coordinator/co-author; producing AI: Clifford (Muse). Alexander score: ___/10 (below 9/10 gate until he pictures/scores it; honest self-estimate ~5.0/10 visuals, systems + audio pass).

Deadline: finalized by Dec 29, 2026 3:00 AM PT. Original assets/names/code only.

## What changed from v0.7.1
- **Hub scale/density**: outer promenade ring (48 segments) around the oval church, grand second colonnade (20 taller columns + capitals + orbs), flying buttress arms, 8 realm statue sentinels, 36-candle ring, nave floor tile checker inlay. Pathways/bridges clear.
- **Male/female variants selectable**: V key toggles variant for every class (same rig/stats). Female: narrower proportions, hair back panel, circlet, tassets, tapered breastplate. Male: broad chest plate, jaw guard, wider pauldron caps. HUD shows (M)/(F).
- **Spawner variety**: 12 procedural kinds (tombstone, mailbox, garbage can, bone pile, crypt door, well, statue, barrels, sarcophagus, dead tree, banner pole, cauldron), deterministic kind hash, kind name label over each spawner. Canon target 1000+ still open.
- **Level density**: divider statues with soul-fire eyes, hanging wall chains, grass tufts, puddles — all off the passable lane.
- Kept: announcer audio (63 SoundWaves), wall fix, melee/ranged split, weakened spawners, twin-stick, store, log/debug/Share Log, version 0.7.2.

## Verification (Randy Marsh, UE 5.8, single instance, RTX 2080)
- Pre-check: FR scheduled tasks Disabled, zero ForbiddenRealms/Unreal/Blender, H drive untouched.
- Build `BUILD_EXIT=0`, package fresh pak Dec 28 ~1:06 AM PT. SSH dropped twice mid-build/package; finished via one-shot tasks, deleted immediately after.
- First test: PASSABLE SWEEP blocked=1 (new divider statue clipped west-bend sweep) — collision removed, rebuilt, retested.
- Final log PASS: STORE TEST PASS; PASSABLE SWEEP blocked=0 hits=0; TWINSTICK PASS back-up-while-shooting; ANNOUNCER PLAY Green Jester needs health; WALLBLOCK blocks=3750; SPAWNERS DESTROYED attacks=12 keys=0; LEVEL PASSABLE complete=1; TEST DONE complete=1.
- Test ran as one interactive one-shot task (launcher+child pair), deleted after; game killed, zero ForbiddenRealms/Unreal/Blender verified.
- Screenshots: `screenshots-v072/` (hub, level1, spawner + log).

## Honest gaps (below 9/10)
- Still primitive-geometry heroes/environments — sculpted Blender heroes, true 4–8x world rebuild, 1000+ spawner kinds, other realms playable remain open.
- Buttress arms read as sticks at frame edges; sign text still clips; hero small top-down.
- No game files published; public repo gets source/docs only.
