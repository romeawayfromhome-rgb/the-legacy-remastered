# Forbidden Realms v0.5.2 Dec 27 2026
Alexander Lerbakken author/vision, Clifford coordinator/co-author. Below 9/10 gate.

## Fixes (Packaged052, scheduled FR_V052 on Randy, BUILD_EXIT=0, BUILD SUCCESSFUL)
- Exposure dialed back half of v0.5.1 washed overshoot: AutoExposureBias 1.1 -> 0.55, sun 2.6 -> 1.95, sky 0.55 -> 0.38, saturation 1.02 -> 1.12, contrast 1.06 -> 1.10, sign face lights 12000 -> 8000. Hub mean luminance fr-01-hub: v0.5.0 11.4 (near-black), v0.5.1 124.4 (washed), v0.5.2 108.5. Better colour separation; floor/carpet still bright.
- Sign titles unclipped top-down: board 350 -> 440 tall, glow strips moved clear (775/355), title/price moved west of board face (-545/-530), pitch 32 -> 45 facing top-down camera, title 112 -> 96, price 76 -> 68. Titles now full-height readable in hub/store pictures (STORE - GOLD, CHANGE CHARACTER, POTIONS, UPGRADES); remaining cut-offs are column/vault-rib occlusion at frame edges, not board clipping.

## Test log (screenshots-v052/ForbiddenRealms.log, v052-run.log)
PASSABLE SWEEP blocked=0; TWINSTICK PASS back-up-while-shooting; SPAWNERS DESTROYED attacks=6 keys=0; LEVEL PASSABLE complete=1; TEST DONE hub=1 deaths=1 complete=1. No ENV MISSING.
Log/debug preserved. H drive untouched, no game instances killed.

## Honest scores
- Hub spawn: 5.5/10 (exposure fixed halfway, titles readable, still primitive/bright floor)
- Store visual: 5.5/10 (titles/prices readable, column/rib occlusion remains)
- Overall: 6/10, below 9/10 gate.
Next: column/rib occlusion of signs, distinct hero meshes/sculpt, floor/carpet tone.
