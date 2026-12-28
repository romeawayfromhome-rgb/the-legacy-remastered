# Forbidden Realms v0.4.7–v0.4.9 Dec 27 2026
Alexander Lerbakken author/vision, Clifford coordinator/co-author. Below 9/10 gate.

## v0.4.7 (Packaged047, scheduled FR_V047)
- Upright store signs (posts/board/awning/rug/crate/barrel), HUD proximity prompt `[F] POTIONS` readable in store shot.
- Translucent additive beam material M_FR_Beam created on Randy (make_beam_material_v047.py), nested beam columns + sparkles.
- Rune numbers 34→118 with backing boards; pad numbers 104; arch labels 78.
- South gate depth: stepped rings, flanking pylons/chains/braziers, glow path.
- Hub dressing: realm banners, aisle glow, medallion rings, pew gold ends.
- BUILD_EXIT=0, package BUILD SUCCESSFUL. Log: PASSABLE SWEEP blocked=0, TWINSTICK PASS, SPAWNERS DESTROYED attacks=9 keys=0, LEVEL PASSABLE complete=1, TEST DONE deaths=1 complete=1. No ENV MISSING. Log/debug preserved. H untouched.
- Pictures: sign text dark/back-facing, beams black solid poles (material shader fault), south beam occluded gate. Overall ~4.5/10.

## v0.4.8 (Packaged048, scheduled FR_V048)
- Text pitch sign flipped: FORBIDDEN REALMS / CHANG(E) / OPEN / rune numbers 4–10 readable in pictures.
- Beam emissive×opacity + renamed params, south beam radius 300→170. Beams still black poles — fresnel/OneMinus node suspected shader fault.
- BUILD_EXIT=0, BUILD SUCCESSFUL, same test passes (TWINSTICK moveDX=-504 PASS, SPAWNERS 9/0, TEST DONE complete=1).
- Scores: hub 5/10, store 4.5/10 (HUD prompt readable, sign partly occluded), bridge 5.5/10, platform 4/10 (black beams), south 5/10 (numbers/pylons read, black beam center). Overall 5/10, below gate.

## v0.4.9
- Simplified beam material (no fresnel): emissive=BeamColor×BeamOpacity, opacity=BeamOpacity, additive unlit two-sided.
- Store signs shifted nave-ward to clear columns.
- Result/scores appended after collect-v049 fetch.
- v0.4.9 result: BUILD_EXIT=0, package BUILD SUCCESSFUL (Packaged049), BEAM_MATERIAL_EXIT=0.
  Log: PASSABLE SWEEP blocked=0, TWINSTICK moveDX=-478 PASS, SPAWNERS DESTROYED attacks=9 keys=0,
  LEVEL PASSABLE complete=1, TEST DONE hub=1 deaths=1 complete=1. No ENV MISSING.
- Pictures: beams now translucent additive light columns with sparkles (not solid/black poles);
  UPGRADES / STORE-GOLD / CHANGE CHARACTER signs readable, HUD `[F] POTIONS` prompt readable;
  rune numbers 4–10 visible on backing boards; south pink gate disc + pylons/rings read.
- Honest scores v0.4.9: hub 5.5/10, store 5/10, bridge 5.5/10, platform 5.5/10, south 5.5/10.
  Overall 5.5/10, below 9/10 gate. Still primitive dressing/hero, sign text grey/flat-ish,
  hub clutter at edges. Next: sculpt/PBR hero+env, brighter sign text material, store logic wiring.
