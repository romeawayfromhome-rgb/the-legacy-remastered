# Forbidden Realms v0.5.7-v0.5.8 Dec 27 2026
Alexander Lerbakken author/vision, Clifford coordinator/co-author. Below 9/10 gate.

## Landed
- Level 1 dressing density at edges: tombstone rows, sarcophagi/dead trees alternating,
  rubble+bone piles at lane shoulders, wall soul-fire torches, pillar banners,
  braziers flanking lane.
- Centre floor detail flat/passable: runner with gold borders, 5 rune circles,
  bone inlay crosses, moss/crack patches. Sweep top <60, lane open.
- 4 enemy silhouettes mixed from spawners: skeleton (helm/shield/sword),
  hunched ghoul (long arms/claws/spine spikes, fast/weak), floating wraith
  (robe/hood/staff), brute (wide/horns/big fists, slow/tank). Per-kind HP/speed.
- Spawner readability: ground glow ring, soul-fire beam, taller bone spikes,
  bigger core/skull, SPAWNER / ATTACK IT - NO KEY labels pitch45.
- v0.5.8 tone fix: neon moss discs -> small subtle patches, runner stone,
  ghoul scale up. (v0.5.7 pictures showed neon moss + pale runner.)

## Builds/tests (Randy scheduled FR_V057/FR_V058, Packaged057/058)
BUILD_EXIT=0, package BUILD SUCCESSFUL both.
v0.5.7 log: PASSABLE SWEEP blocked=0, TWINSTICK PASS moveDX=-106,
SPAWNERS DESTROYED attacks=6 keys=0, LEVEL PASSABLE complete=1,
TEST DONE hub=1 deaths=1 complete=1. No ENV MISSING.
v0.5.8 log: same except TWINSTICK FAIL moveDX=-63 (threshold -80; movement
code unchanged, passed v0.5.7 — frame/enemy-body variance, needs retest).
Log/debug preserved. H drive untouched, no game instances killed.

## Honest scores (pictures v0.5.8)
- Level 1: 5/10 (density/path read, floor still pale slabs, runner plank-like)
- Enemies: 5/10 (skeleton/wraith/brute distinct; ghoul reads as grey bits)
- Combat/spawner: 4.5/10 (spawner alive not framed in combat shot; tree oversized orange)
- Hub: 5.5/10 unchanged
- Overall: 5/10, below 9/10 gate.
Next: sculpted meshes, floor texture detail, ghoul colour/form, spawner-alive
picture, twin-stick retest.
