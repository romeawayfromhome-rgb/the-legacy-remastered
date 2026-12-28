# Forbidden Realms v0.4.4 / v0.4.5 Dec 27 2026
Alexander Lerbakken author/vision, Clifford coordinator/co-author. Below 9/10 gate.

## v0.4.4 (Packaged044, scheduled task FR_V044, BUILD_EXIT=0, BUILD SUCCESSFUL)
- Vault ribs: full ribs + center spine removed, short stubs from columns only; chandelier solid discs/rods removed (candle ring only); shadows only on colliders so overhead/glow no longer black out nave. Hub picture: nave/pews/carpet/hero readable, no black oval. Hub 5/10.
- Hero 1.3x scale, camera arm 3800->3050 pitch -50 FOV55, team ring + brighter armor/cape. Hero readable top-down.
- Teleporter beam cone attempt read as traffic cones in picture (platform 4/10) — replaced v0.4.5.
- Store: dark sign backing + floor labels added, but labels still invisible in v0.4.4 picture — root cause found below.
- Center-lane sweep identified blocker: actor loc 0,0,0 bounds E165/203/239 impact X=-150.

## Root cause (big): root-origin bug
New scene root registers at origin and resets actor location. Every actor built that way stacked at world origin: all SpawnEnv meshes, all text labels (store/arch/pad/rune/title), all 3 spawners (the center cluster + blocked lane), enemies/pickups (tick repositioned them). Labels were never at their stations; spawners were never at GP positions visually.

## v0.4.5 (Packaged045, FR_V045, BUILD_EXIT=0, package BUILD SUCCESSFUL, test done)
- SetActorLocation restored after SetRootComponent at all 12 sites (env, text x7, spawner, enemy, pickup).
- Beam = slim tall cylinder column r30/r14 h520, no cap disc, no cone.
- Log verified: PASSABLE SWEEP center lane blocked=0 hits=0; TWINSTICK PASS; SPAWNERS DESTROYED attacks=9 keys=0; LEVEL PASSABLE complete=1; TEST DONE deaths=1 complete=1. No ENV MISSING in fetched log.
- Hub picture fetched: labels now at true stations but upside-down (text plane horizontal, yaw180 wrong); X inlay visible; hero/ring/cape read. Hub 5/10.
- Store/bridge/platform/south/level pictures: collect-v045 on Randy, fetch blocked by SSH flapping after hub+log (store png partial/corrupt locally). Do not score unfetched pictures.

## v0.4.6 prepared locally, NOT built yet (Randy SSH down at report time)
- Labels yaw -90 (reading = screen right, letter-up = screen up), floor labels flat pitch0; X center disc dimmed.
- Run script v046-run.ps1 ready; sync+scheduled-task build/package/test + fetch collect-v046 when SSH returns, then score hub/store/bridge/platform/south vs 9/10.
H drive untouched. No Alexander game instances killed (none running at start; test instances killed by run script after 75s as before).
Log/debug preserved (F1 debug, Share Log unchanged).
