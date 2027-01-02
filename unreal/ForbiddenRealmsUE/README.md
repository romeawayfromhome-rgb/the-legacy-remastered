# Forbidden Realms v0.3.3 — Unreal Engine 5.8
Vision: Alexander "Legendary Godking" Lerbakken. Build/coordinator: Clifford. Dec 27, 2026.
Original modern co-op dungeon crawler. Browser builds were prototype only; this is the real Unreal build.
Hub: 8 realm lanes x 5 pads + boss arch, finale lane 2 pads -> Ares -> 2 pads -> Diablo.
Playable: Forsaken Province Level 1 (3 generators, keys/doors, potions/food/treasure, exit to hub).
Controls: WASD, J/mouse attack, K turbo, E potion, Space jump, C team color (7), H hub, F1 debug/log, L share log (clipboard).
Log: Saved/ForbiddenRealms.log (packaged: Packaged/Windows/ForbiddenRealms/Saved/)
v0.3.2: fixed spring-arm camera (pawn-control rotation flattened it), death mechanic
(downed -> YOU DIED -> respawn, deaths counted), procedural animation placeholder
(limb swing/attack/death tip, enemy death fall), procedural material/detail pass
(mottled stone, flagstone seams, moss, cracks, rubble). Still primitive meshes —
not PS5/Elden Ring bar yet; shared-skeleton skinned meshes are the next step
(see ../../shared-skeleton-spec.md). 9/10 gate applies.
v0.3.3 (VERIFIED on Randy Dec 27 2026: BUILD_EXIT=0, PACKAGE_EXIT=0 -NoUBA,
-FRTest screenshots fr-01..06 + log in ../screenshots/, TEST DONE deaths=1;
zone-tinted palette build, hero FBX synced to FBXHeroes/ but NOT imported -
4.5/10 balloon meshes, no anim clips, import would regress to T-pose; see
../V033-IMPORT-PLAN.md. Clifford scores: hub 4/10, level 3-4/10, below gate): darker Elden-style stone palette,
zone color differentiation (hub lanes realm-tinted, finale blood-dark, Forsaken
Level 1 spawn warm-ash / mid green-grey / exit deep-green with gold thresholds),
per-surface PBR material kinds (Stone/Metal/Cloth/Bone/Wood/Flesh/Glow) plumbed
through SetColor/AddPart/SpawnProp/Prop, emissive parameter for glow pieces.
Full PBR needs M_FR_Master material asset (BasicShapeMaterial may only expose
Color) + Blender FBX skinned assets: see ../V033-IMPORT-PLAN.md. Verify on Randy:
build.bat -> package.bat -> test.bat, screenshots fr-01..fr-06, Alexander scores.
