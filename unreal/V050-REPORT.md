# Forbidden Realms v0.5.0 Dec 27 2026
Alexander Lerbakken author/vision, Clifford coordinator/co-author. Below 9/10 gate.

## Store logic wired (Packaged050, scheduled FR_V050 on Randy)
- F = interact at nearest church store station (E = potion, split from old F/E potion conflict). Starting gold 300.
- STORE-GOLD: heal full + turbo, 50 gold. POTIONS: +1 potion, 100 gold.
- UPGRADES: +10 MaxHP, +0.25 damage multiplier per tier, 200 gold.
- WEAPONS: weapon tier, +0.35 damage multiplier per tier, 250 gold. Damage multiplier applies to melee arc + projectiles.
- CHANGE CHARACTER: free, cycles Dwarf/Warrior/Knight/Archer/Wizard/Sorceress/Valkyrie/Jester, rebuilds hero body.
- Insufficient gold: denied event + STORE DENIED log, no charge.
- HUD prompt: price/effect per station + gold/potions/upgrade/weapon tiers. Sign boards get price line (HEAL 50 GOLD / 100 / 200 / 250 GOLD / FREE), sign text size 104->118 warm white.
- Hub edge declutter: realm banners + pew gold-end spheres removed, crate/barrel alternate stations only.

## Test log (screenshots-v050/ForbiddenRealms.log)
STORE TEST START gold=1000 potions=1
STORE BUY heal cost=50 gold=950 hp=100/100
STORE BUY potion cost=100 gold=850 potions=2
STORE BUY upgrade tier=1 cost=200 gold=650 maxhp=110 dmgmul=1.25
STORE BUY weapon tier=1 cost=250 gold=400 dmgmul=1.60
STORE CHANGE character=Warrior class=1 gold=400
STORE TEST PASS gold=400 potions=2 upgrade=1 weapon=1 character=Warrior hp=110/110 dmgmul=1.60
PASSABLE SWEEP center lane blocked=0; TWINSTICK PASS; SPAWNERS DESTROYED attacks=6 keys=0 (damage up); LEVEL PASSABLE complete=1; TEST DONE deaths=1 complete=1. No ENV MISSING.
BUILD_EXIT=0, package BUILD SUCCESSFUL. Log/debug preserved. H drive untouched, no game instances killed.

## Honest scores
- Store logic: 8/10 (all five stations functional, tested, logged; character change is name/body rebuild only, no distinct class stats/mesh yet)
- Store visual: 5/10 (HUD prompt clear, price signs present but sign text still grey/flat, price line crowds board)
- Hub spawn shot: 2/10 (fr-01-hub near-black, exposure/camera settle at 2.5s; later shots lit normally)
- Overall: 5.5/10, below 9/10 gate.
Next: sign text material emissive, hub shot timing/exposure, distinct hero class meshes/stats, sculpt/PBR.
