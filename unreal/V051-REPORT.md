# Forbidden Realms v0.5.1 Dec 27 2026
Alexander Lerbakken author/vision, Clifford coordinator/co-author. Below 9/10 gate.

## Fixes (Packaged051, scheduled FR_V051 on Randy, BUILD_EXIT=0, BUILD SUCCESSFUL)
- Hub spawn exposure: removed dark auto-exposure clamp (0.35/0.85 -> -2/+2, bias +1.1, faster adaptation), sun 1.35->2.6, sky 0.22->0.55, hub test shot at 5.0s settle. Measured mean luminance fr-01-hub 11.4 (v0.5.0 near-black) -> 124.4. Now lit, slightly overbright/washed.
- Sign text bright not grey: pure-white titles, bright-gold prices, per-sign face point light, stronger glow strips. Prices read in pictures (HEAL 50 GOLD / FREE / 200 GOLD); titles still partly clipped by board/awning from top-down camera.
- Price board spacing: board 240->350 tall, 980->1040 wide, title/price vertical gap widened (618 vs 478), glow strips moved to new edges.
- Character change distinct class stats/colors per canon roster: Dwarf/Warrior/Knight/Archer/Wizard/Sorceress/Valkyrie/Jester Str/Spd/Arm/Mag table (main four from design-notes, pair categories preserved; Warlock ninth locked until Ares, not in cycle). ApplyClass sets MaxHP (70+Arm*6+upgrade/level), walk speed (560+Spd*45), class damage multiplier in melee+projectiles, distinct armor/accent colours per class; team colour stays crest/ring/projectiles for seven-colour callouts. HUD shows colour+class, event shows stats.

## Test log (screenshots-v051/ForbiddenRealms.log)
CLASS APPLY Dwarf str10 spd4 arm10 mag3 maxhp130 speed740 classdmg1.36
STORE TEST PASS gold400 potions2 upgrade1 weapon1 character=Dwarf hp140/140 (full 8-class cycle logged: Warrior128/785, Knight140/740, Archer104/1010, Wizard98/830, Sorceress98/875, Valkyrie134/830, Jester104/1010, back Dwarf140/740)
PASSABLE SWEEP blocked=0; TWINSTICK PASS; SPAWNERS DESTROYED attacks=6 keys=0; LEVEL PASSABLE complete=1; TEST DONE deaths=1 complete=1. No ENV MISSING.
Log/debug preserved. H drive untouched, no game instances killed (5 pre-existing left running).

## Honest scores
- Hub spawn: 5/10 (near-black fixed, now overbright/washed, sign titles clipped)
- Store visual: 5.5/10 (bright prices, spacing better, titles occluded top-down)
- Class change logic: 8.5/10 (distinct stats/speed/HP/damage/colours tested all 8; body still placeholder mesh, Warlock locked)
- Overall: 6/10, below 9/10 gate.
Next: exposure dial back ~half, sign title offset/tilt so not clipped, distinct hero meshes/sculpt.
