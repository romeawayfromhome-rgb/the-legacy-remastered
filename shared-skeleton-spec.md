# Forbidden Realms — Shared Skeleton Spec
Vision: Alexander "Legendary Godking" Lerbakken. Coordinator/co-author: Clifford. Dec 27, 2026. Rating: unscored, Alexander 0–10 gate (9/10 to accept).

## Rule (Alexander, Dec 27, 2026)
- Playable heroes + humanoid enemies: ONE standardized skeleton rig. Same bone names/hierarchy for all; proportions scaled per character (Dwarf shorter/wider, same rig underneath). Mesh skinned/wrapped over skeleton. Animations authored once on the skeleton, shared by every mesh. Ragdoll on death from same skeleton.
- Bosses: own individual skeletons, animated individually (Spider Queen 8-leg, Dream Weaver moth-spider, Lich King humanoid, dragon, Ares one-off, Diablo one-off).
- Enemy rig families: humanoid, dog/cat quadruped, horse/deer, winged, spider (octoped), scorpion, snake, dragon.

## Standard humanoid bone set (UE5.8, cm, Z-up, facing +X in game code)
root, pelvis, spine_01, spine_02, neck, head,
clavicle_L/R, upperarm_L/R, forearm_L/R, hand_L/R (+ weapon_R, shield_L sockets),
thigh_L/R, shin_L/R, foot_L/R, toe_L/R.
Optional per-mesh add-ons only (cape, crest, beard, wings) parented to standard bones — never rename/reorder core bones.

## Shared animation set (author once)
Idle, Walk, Run, Strafe L/R, AttackLight x3 combo, AttackHeavy, Turbo, Potion, HitReact, Block, Charge, Downed, Death (→ ragdoll blend), Revive, Victory.
Placeholder in v0.3.1 C++: procedural limb swing/bob/attack swing/death tip-over on primitive parts, same bone-role indices (legs/arms/sword/cape) so it maps 1:1 onto the skinned rig.

## Ragdoll
Physics Asset per rig family (not per character): capsule per major bone, angular limits, death = simulate + impulse, max active ragdolls capped, sleep/fade. Bosses get bespoke Physics Assets.

## Acceptance gate
No character/enemy/boss pack accepted below 9/10 (Alexander). Script-only/unrendered = below gate until run in Blender on Randy, rendered front/side/back, scored from pictures.
