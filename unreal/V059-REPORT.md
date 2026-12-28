# Forbidden Realms v0.5.9 — single-instance build Dec 27 2026
Alexander Lerbakken author/vision, Clifford coordinator/co-author. Overall 5.5/10, below 9/10 gate.

## Single-instance lock verified
- Before: INSTANCE_CHECK_BEFORE count=1 (PID 5332), killed.
- Prelaunch: count=0. Test PID 8060, launcher+child = 2 processes, one game.
- After screenshots: kill by name, INSTANCE_CHECK_AFTER count=0. Verified externally COUNT=0 DONE=True.
- Free RAM before 21.37GB. H drive/5TB transfer untouched.

## Build/test (Randy scheduled FR_V059, Packaged059)
- BUILD_EXIT=0, package BUILD SUCCESSFUL, BEAM_MATERIAL_EXIT=0.
- STORE TEST PASS gold=400 potions=2 upgrade=1 weapon=1 hp=140/140 dmgmul=1.60
- PASSABLE SWEEP blocked=0; TWINSTICK moveDX=-244 aimX=1 PASS back-up-while-shooting (retest fixed)
- SPAWNER ALIVE SHOT gen0 hp=78 alive=1; SPAWNERS DESTROYED attacks=6 keys=0
- LEVEL PASSABLE complete=1; TEST DONE hub=1 deaths=1 complete=1; no ENV MISSING. Log/debug preserved.

## Honest scores
- Hub 5.5/10 — nave/pews/signs readable, primitive, sign occlusion at edges.
- Level 1 5/10 — floor darker, path/circles read, still pale slabs/plank runner.
- Spawner-alive 5.5/10 — framed, ATTACK IT - NO KEY readable, tree still orange-brown in shot.
- Enemies 5/10 — skeleton/wraith/brute distinct, ghoul pale bits.
- Overall 5.5/10 below gate. Next: sculpt/PBR hero+enemies, floor material, tree colour verify.

Screenshots: screenshots-v059/ (13 PNG + logs). Run script v059-run.ps1 with lock.
