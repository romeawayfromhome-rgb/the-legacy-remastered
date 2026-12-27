# Forbidden Realms v0.3.3 — FBX Import + Palette Plan
Vision: Alexander "Legendary Godking" Lerbakken. Coordinator/co-author: Clifford. Dec 27, 2026.
Status: LOCAL PREP ONLY. Nothing here was compiled, packaged, or run on Randy in this pass.
Alexander scores (Dec 27): level 0/10 (no color differentiation), concept 1/10, visuals 4/10
primitive, death works, can die in Level 1 with no tutorial but not instantly.
Bar: Elden Ring texture detail, PS5/2026, 9/10 gate before anything is accepted.

---

## 1. Audit — current Unreal material/color code (v0.3.2)

Everything is one module, pure C++, no Content assets at all in the local mirror
(`unreal/ForbiddenRealmsUE/` has Source/, Config/, .uproject, 4 .bat files, README;
no Content/ folder — the world is built procedurally in the Entry map).

| File | What owns color/material |
|---|---|
| `Source/ForbiddenRealms/FRGame.cpp` (683 lines v0.3.2) | ALL of it: palette, materials, hub, level, hero, enemies, lighting, HUD |
| `Source/ForbiddenRealms/FRGame.h` (107 lines) | Class/state decls only; no color |
| `Config/DefaultEngine.ini` | Lumen GI + reflections, Virtual Shadow Maps, DX12, auto-exposure range |
| `Config/DefaultGame.ini` | ProjectVersion was stale at 0.3.0 (fixed to 0.3.3 in this pass) |
| `build.bat` / `package.bat` / `test.bat` / `PLAY-Forbidden-Realms.bat` | UE 5.8 at `C:\Program Files\Epic Games\UE_5.8\...`, paths relative to `%~dp0` |

Exact functions in FRGame.cpp (v0.3.2 line numbers approx):
- `RealmCol(i)` / `TeamCol(i)` / `TeamName(i)` (~L30-33): 8 realm colors, 7 team colors. Fine, keep.
- `SetColor(C, Col)` (~L38-53): THE material function. Creates a
  `UMaterialInstanceDynamic` from `/Engine/BasicShapes/BasicShapeMaterial`, sets
  `Color`/`BaseColor`, fixed `Roughness 0.82`, `Metallic 0.08` for EVERY surface,
  plus hash mottling (0.78–1.20 value) skipped for HDR glow (max channel ≥ 1.2).
- `AddPart(...)` / `SpawnProp(...)` / `Prop(...)`: spawn `/Engine/BasicShapes/{Cube,Cylinder,Sphere}`,
  attach, scale, call SetColor. Every visual in the game flows through these three.
- `Stone(v)` = `(0.16, 0.17, 0.20)*v` blue-grey; `GoldCol()` = `(0.85, 0.62, 0.18)`.
- `AFRHero::BuildBody(Team)`: 18 primitive parts (legs/boots/torso/trim/pauldrons/arms/
  head/helm/crest/cape/shield/sword), armor `(0.28,0.30,0.36)`, team-color trim ×1.6–2.0.
  Part indices are load-bearing: Tick animates Parts[0,1] legs, [8,9] arms, [13] cape, [16] sword.
- `EnemyActor(GM, P, Bone)`: skeleton enemy from cylinders/spheres, bone `(0.88,0.84,0.72)`,
  green glow eyes. Spawned in `Tick` generator loop; death = tip-over + sink in Tick.
- `BuildHub()`: disc platform, 8 lanes × 5 pads + `Arch()`, finale lane, `Brazier()`s.
  Zone differentiation was ONLY the thin glow strip/pad/arch color — all stone identical.
- `BuildLevel1()`: 3900×3900 arena, one stone floor, green inlay cross, flagstone seams,
  moss/cracks/rubble, perimeter walls + battlements, 6 pillars, 6 braziers, tombstones,
  mid wall + exit gate door, 3 bone generators, exit pad/arch, pickups (`PickupProp`).
  Whole level = same Stone() + same green. This is the 0/10.
- `BeginPlay()` lighting: directional sun 2.4 warm `(1, 0.82, 0.62)` pitch -48 yaw 32,
  sky light 0.55 blue, sky atmosphere, exponential fog 0.0016 dark blue.
- `AFRHero` ctor camera post: bloom 0.85/threshold 0.55, vignette 0.42, saturation 1.12,
  contrast 1.06, exposure clamp 0.35–1.05. Spring arm fixed v0.3.2 — do not touch.
- HUD/debug/log: `AFRHUD::DrawHUD`, F1 debug panel (speed/damage/spawn sliders via
  keys 1/2/3, G god, R reset, L share log to clipboard), `AFRGameMode::Log` →
  `Saved/ForbiddenRealms.log`, created fresh in BeginPlay. Preserve all of this verbatim.

### Why it reads flat (root causes, in order)
1. **One stone color everywhere.** Hub lanes, finale, spawn/mid/exit of Level 1 all
   Stone(v) with only brightness variation. No hue separation between zones.
2. **One PBR response.** Roughness 0.82 / Metallic 0.08 on stone, gold, bone, cloth,
   skin, sword alike — nothing reads as metal vs matte, so no material separation.
3. **Master material may ignore the PBR params.** `BasicShapeMaterial` is only
   guaranteed to expose a `Color` vector parameter; `BaseColor`/`Roughness`/`Metallic`
   sets may be silent no-ops (UE does not crash on missing params). UNVERIFIED — must
   open the material on Randy or replace it with our own `M_FR_Master` (Section 3).
   Even in v0.3.2 the 0.82/0.08 values may never have applied.
4. **No textures/normals/AO.** Flat-shaded primitives + value mottling only. Elden Ring
   bar needs authored albedo/normal/roughness maps on real meshes (Blender FBX, Section 4).
5. **Glow faked by HDR color >1** into bloom — washes out, no true emissive control.
6. Stone too light: 0.16–0.20 linear under sun 2.4 + sky 0.55 reads light grey, not dark Souls stone.

---

## 2. Local edits already made in this pass (mirror only, NOT compiled)

Files: `FRGame.cpp`, `FRGame.h` (comment), `Config/DefaultGame.ini`, `README.md`.
All edits are signature-compatible (new params have defaults; old call sites unchanged
in behavior except color values). No new includes, no new UE APIs beyond
`GetRelativeScale3D()` (standard USceneComponent) and MID parameter sets already in use.

1. **Version 0.3.3**: `VERSION` in FRGame.cpp, README title + changelog,
   `ProjectVersion=0.3.3` in DefaultGame.ini (was stale 0.3.0).
2. **`EFRMat` material kinds** + `SetColor(C, Col, Mat=Stone)`:
   Stone rough 0.93/metal 0 · Metal 0.38/0.85 · Cloth 0.96/0 · Bone 0.72/0 ·
   Wood 0.88/0 · Flesh 0.62/0 · Glow 0.40/0. Threaded through
   `AddPart(..., bCollide, Mat)`, `SpawnProp(...)`, `Prop(...)` as trailing defaulted param.
   Glow/HDR pieces also set `EmissiveColor` = color; others black (takes effect once
   M_FR_Master exists; harmless no-op until then).
3. **Stronger mottling**: value spread 0.60–1.18 (was 0.78–1.20), slight hue drift,
   hash now includes component scale so stacked same-location parts differ.
4. **Darker stone**: `Stone()` 0.16/0.17/0.20 → **0.070/0.078/0.098** (cold dark grey-blue).
5. **`ZoneStone(zone, v)`**: 0 hub neutral cold · 1 Forsaken spawn warm ash
   (0.105,0.082,0.062) · 2 Forsaken mid sickly green-grey (0.058,0.088,0.066) ·
   3 Forsaken exit deep green (0.042,0.092,0.058) · 4 finale blood-dark (0.092,0.048,0.055).
6. **`RealmStone(realm, v)`**: dark stone pulled toward realm color — hub lane strips
   and pad bases now tinted per realm; finale lane/pads ZoneStone(4).
7. **Level 1 zones**: three floor slabs (west spawn warm / center green-grey / east exit
   deep green, visual-only, above seams) + gold metal threshold strips at x=-550/+550;
   walls/battlements ZoneStone(2), pillars tinted by their zone, mid wall + exit pad
   ZoneStone(3), generator base ZoneStone(2). Door wood darker + Wood kind, bars Metal.
8. **Hero/enemy/pickups**: armor darker steel (0.15,0.17,0.22) Metal, cloth near-black,
   skin Flesh, cape Cloth, crest/trim/shield-boss Glow, sword/hilt Metal; enemy bone
   slightly darker (0.80,0.76,0.64) Bone kind, eyes Glow, sword Metal; generator bones
   Bone, core Glow; key/potion/food/treasure Metal/Glow/Flesh/Wood kinds; brazier/arch
   gold Metal, flames/orbs/portal sheets Glow.

Risk notes: darker palette + existing exposure clamp could read too dark in shadowed
corners — screenshot check fr-01/fr-03 first; if too dark, raise SkyLight 0.55→0.7 or
Stone base +20%, do NOT raise sun (blows out glow). Zone slabs at z=12 (top ~14.5) sit
above seam boxes (top ~12) — watch for z-fight shimmer in screenshots; if seen, raise
slabs to z=16. None of this is verified until Randy builds it.

---

## 3. M_FR_Master material (do on Randy, editor Python — makes PBR real)

Create `Content/ForbiddenRealms/Materials/M_FR_Master.uasset`: Material, Shading Model
Default Lit, parameters: `BaseColor` (Vector, default dark stone), `Roughness`
(Scalar 0.93), `Metallic` (Scalar 0), `EmissiveColor` (Vector black), plus texture
parameters `AlbedoTex`/`NormalTex`/`RoughTex` (Texture2D, multiplied/lerped so
untextured primitives still work with flat color). Then one-line C++ change in
`SetColor`: load `/Game/ForbiddenRealms/Materials/M_FR_Master.M_FR_Master` instead of
BasicShapeMaterial, keep BasicShapeMaterial as fallback if load fails (log it).
Create via editor Python (`unreal.MaterialEditingLibrary`) in a scheduled-task editor
run (Section 6), save, then cook. Verify in screenshots that gold/metal now speculars
differently from stone — that is the proof params apply.

Per-zone material instances (when FBX environments land): `MI_Stone_Hub`,
`MI_Stone_ForsakenSpawn/Mid/Exit`, `MI_Stone_Finale`, `MI_Realm_<Name>` ×8 —
parent M_FR_Master, BaseColor = ZoneStone/RealmStone values above, shared stone
albedo/normal/roughness textures, tint does the differentiation.

---

## 4. FBX import plan — Blender assets from sibling children

Incoming (not present in local mirror yet — `blender/` did not exist at audit time):
`blender/characters/` (skinned heroes/enemies) and `blender/environments/`
(hub/level meshes). Gate first: pictures scored by Alexander, 9/10 to accept;
unrendered/script-only = below gate (shared-skeleton-spec.md).

### 4.1 Export contract (Blender side — reject FBX that breaks it)
- Units: Blender metric, scale 0.01 applied / FBX export Scale 1.0 with
  `apply_unit_scale` so UE reads centimeters (UE unit = 1 cm; hero capsule r36 h92,
  hero ~184 cm tall — mesh must match, feet at origin, facing +X in game code;
  Blender forward -Y/+Z-up exports to UE +X with standard FBX axis conversion —
  verify on first import, fix in export settings, never by rotating in code).
- Shared humanoid skeleton, exact bone names/hierarchy (shared-skeleton-spec.md):
  root, pelvis, spine_01, spine_02, neck, head, clavicle_L/R, upperarm_L/R,
  forearm_L/R, hand_L/R, thigh_L/R, shin_L/R, foot_L/R, toe_L/R.
  Sockets weapon_R / shield_L. Add-on bones (cape/crest/beard/wings) parented to
  core bones only. Dwarf = same rig, proportions scaled in mesh, not renamed bones.
- One FBX per character: mesh + armature + skin weights; animations as separate
  FBX per clip on the same skeleton (Idle, Walk, Run, Strafe L/R, AttackLight x3,
  AttackHeavy, Turbo, Potion, HitReact, Block, Charge, Downed, Death, Revive, Victory)
  or one FBX with named actions — decide with the character child, then freeze it.
- Materials: named slots, one per surface kind, names prefixed by kind so import can
  auto-map: `M_Stone_*`, `M_Metal_*`, `M_Cloth_*`, `M_Bone_*`, `M_Wood_*`,
  `M_Flesh_*`, `M_Glow_*`, `M_TeamTrim` (team-color slot, tinted at runtime).
  UVs unwrapped (no overlapping for lightmap channel if baked; Lumen = dynamic,
  still keep clean UV0 for textures). Textures PNG/TGA: albedo (sRGB), normal
  (linear, DirectX/OpenGL flag matched at import), roughness/metallic/AO packed or
  separate — state which in the pack README.
- Environments: modular pieces (floor tile, wall, pillar, arch, pad, brazier,
  generator, tombstone, door) with pivot at base center, collision-friendly
  (simple shapes; complex collision only where needed), LODs optional v0.3.3.
- Naming: `SK_Hero_Warrior.fbx`, `SK_Enemy_Skeleton.fbx`, `SM_Env_Pillar_Forsaken.fbx`,
  textures `T_<Asset>_D/N/R.png`. No spaces. Original assets only, no ripped content.

### 4.2 Import settings (UE 5.8, Interchange/FBX)
Content layout:
```
Content/ForbiddenRealms/
  Characters/Heroes/  Characters/Enemies/  Characters/Bosses/
  Environments/Hub/   Environments/Forsaken/
  Materials/  Textures/  Animations/Shared/  Physics/
```
- Skeletal mesh: Import Mesh + Skeleton: first hero creates
  `SKEL_FR_Humanoid` in `Characters/`; every later hero/humanoid enemy imports with
  **Skeleton = SKEL_FR_Humanoid** (this is the shared-skeleton enforcement point —
  if UE offers to create a new skeleton, bone names/hierarchy mismatched: STOP,
  fix the FBX, do not accept a second skeleton). Import Animations on, Morph Targets
  off (unless pack says otherwise), Material Import: create materials OFF once
  M_FR_Master instances exist — assign instances manually/by script; texture import
  on first pass only. Normal Import Method: Import Normals and Tangents.
  Convert Scene / Force Front X Axis: set per first-import verification, record here.
- Static mesh (environments): Generate Lightmap UVs off (Lumen dynamic), Auto
  Generate Collision off for modular pieces (add simple box/capsule collision in
  editor or via script), Nanite ON for dense environment meshes (RTX 2080 + DX12 +
  VSM already configured; keep Nanite off skinned characters), LOD import if provided.
- Animation FBX: Skeleton = SKEL_FR_Humanoid, import as AnimSequence into
  `Animations/Shared/`, names `A_Humanoid_Idle` etc. Enable root motion only on
  Charge/Turbo if authored that way; default in-place (movement code drives capsule).
- Reimport: same settings, "Reimport" not delete/re-add, so references survive.

### 4.3 Physics Asset (ragdoll)
- One `PHYS_FR_Humanoid` in `Physics/`, shared by all humanoid meshes (per rig family,
  not per character — spec). Capsule per major bone: pelvis, spine_01/02, head,
  upperarm/forearm/hand L/R, thigh/shin/foot L/R. Angular limits: knees/elbows hinge-
  biased, spine/neck limited cone, shoulders wide cone. Collision: Ragdoll profile,
  ignore pawn capsule while alive.
- Death flow replaces tip-over: on death set SkeletalMeshComponent
  `SetSimulatePhysics(true)` + `SetCollisionProfileName("Ragdoll")`, apply impulse
  from killing blow direction, cap active ragdolls (spec: capped, sleep/fade —
  start cap 12, fade/sink after 4 s, destroy by 6 s; enemies already despawn 0.85 s
  in placeholder — extend only for ragdoll corpses, keep gameplay timing).
- Hero death: same ragdoll on downed, YOU DIED panel + 2.6 s respawn unchanged;
  on respawn physics off, mesh reattached to capsule, rotation reset (existing code
  resets actor rotation — keep, add component reset).
- Bosses: bespoke skeleton + Physics Asset each (Spider Queen octoped etc.) — later,
  not v0.3.3 unless a boss FBX actually arrives scored ≥9/10.

### 4.4 Replacing primitives in code (exact touch points)
Keep gameplay code; swap visuals behind the same interfaces, with primitive fallback
if an asset fails to load (log it, never crash, never invisible hero):
1. `AFRHero::BuildBody` → load `SK_Hero_<Class>` SkeletalMesh into a new
   `USkeletalMeshComponent` (add to FRGame.h), attach to capsule, offset so feet at
   capsule bottom (-92), team trim slot = MID with TeamCol (C key rebuild path kept).
   Parts[] primitive build stays as fallback. Tick procedural limb swing: disable
   when skinned mesh present; drive AnimBlueprint/state from speed + AtkAnimT +
   bDead instead (Idle/Walk/Run blend, AttackLight montage, Death → ragdoll).
   Until AnimBP exists, single AnimSequence playback (Run when moving, Idle still)
   is acceptable v0.3.3 — label it placeholder in README, do not claim full anim set.
2. `EnemyActor()` → spawn actor with SkeletalMeshComponent `SK_Enemy_Skeleton`
   (shared skeleton, same anims), glow eyes via M_Glow slot; fallback = current
   primitive builder. `FREnemy` struct gains mesh pointer for ragdoll; Tick chase/
   attack/death timing unchanged, death branch swaps tip-over for ragdoll when mesh present.
3. `BuildHub()` / `BuildLevel1()` props → `Prop()` gains a mesh-name variant:
   `PropMesh(GM, "/Game/ForbiddenRealms/Environments/...", Loc, Rot, Scale, MatInstance)`
   falling back to current BasicShape when asset missing. Replace in order: pads,
   arches, pillars, braziers, generator, door, tombstones, floor/wall tiles.
   Collision: keep current BlockAll boxes as invisible collision where FBX collision
   is unproven — gameplay first, visuals second. Lane/pad/arch positions, counts
   (8×5+boss, finale 2-Ares-2-Diablo), pad trigger radius 150, exit logic: unchanged.
4. `PickupProp()` → static meshes when available (key/potion/food/treasure), same
   bob/spin/pickup radius code.
5. `SetColor` stays for primitives/fallback; skinned/static FBX gets material
   instances (Section 3). Team color C key must still recolor trim + HUD + callouts.

### 4.5 Log/debug/version preserved (non-negotiable, every build)
- Log created at launch (BeginPlay) `Saved/ForbiddenRealms.log`, version stamped per
  line; Share Log = F1 panel + L clipboard copy; debug sliders 1/2/3, G god, R reset.
- Add log lines (new, additive only): each FBX asset load success/fallback,
  skeleton used, ragdoll spawn count, M_FR_Master vs BasicShapeMaterial in use.
- Version bump every update: `VERSION` (FRGame.cpp) + README + DefaultGame.ini
  ProjectVersion, all three, same number. v0.3.3 = palette + first FBX import;
  if FBX slips, palette-only still ships as 0.3.3 and FBX becomes 0.3.4 — say so plainly.

---

## 5. Gameplay notes carried into v0.3.3 (from Alexander playtest)
- Death works, can die in Level 1, not instant: keep enemy damage 8 / HurtCd 0.35 /
  HP 100 tuning untouched in the import pass. Do not rebalance while swapping meshes.
- No tutorial: minimum v0.3.3 = in-world sign text at spawn (existing AddText system)
  "WASD move · J attack · K turbo · E potion" + generator objective already in event
  text. Full tutorial level is its own task, not smuggled into import.
- Animation placeholder was scored missing before v0.3.2 fix; skinned mesh without
  anims would regress that — Section 4.4.1 minimum anim playback is required, not optional.

---

## 6. Build / package / test on Randy (scheduled task, parent runs this)
Local mirror has no Randy path recorded; .bat files are `%~dp0`-relative, so run them
from the synced project folder on Randy. `<FR_DIR>` = that folder (parent fills in;
do not guess). Run via scheduled task in the interactive session (GPU/window for
screenshots), one at a time, Blender/Alpaca not contending:

```bat
:: 1. sync local mirror -> Randy (parent's route), verify FRGame.cpp VERSION 0.3.3
:: 2. build (editor + game compile check)
schtasks /Create /TN FR_Build /TR "<FR_DIR>\build.bat > <FR_DIR>\build-v033.log 2>&1" /SC ONCE /ST 00:00 /F
schtasks /Run /TN FR_Build
:: expect BUILD_EXIT=0 in log; on failure stop, report first error verbatim
:: 3. package
schtasks /Create /TN FR_Package /TR "<FR_DIR>\package.bat > <FR_DIR>\package-v033.log 2>&1" /SC ONCE /ST 00:00 /F
schtasks /Run /TN FR_Package
:: expect PACKAGE_EXIT=0, Packaged\Windows\ForbiddenRealms.exe fresh timestamp
:: 4. automated test run (screenshots fr-01..fr-06 + log)
schtasks /Create /TN FR_Test /TR "<FR_DIR>\test.bat > <FR_DIR>\test-v033.log 2>&1" /SC ONCE /ST 00:00 /F
schtasks /Run /TN FR_Test
:: expect TEST_EXIT=0; collect Packaged\Windows\ForbiddenRealms\Saved\Screenshots\fr-*.png
::    and Saved\ForbiddenRealms.log (TEST DONE line: deaths=1, gens/enemies sane)
:: 5. cleanup tasks after success
schtasks /Delete /TN FR_Build /F & schtasks /Delete /TN FR_Package /F & schtasks /Delete /TN FR_Test /F
```
Import step (when FBX lands) inserts before build: editor commandlet/Python import
script run the same scheduled-task way
(`UnrealEditor-Cmd.exe ForbiddenRealms.uproject -run=pythonscript -script=import_fr.py`),
then build → package → test. Never hand-import over SSH GUI-less and claim it worked;
screenshots + log are the proof. Verify repo private before any push
(`romeawayfromhome-rgb/the-legacy-remastered`), public only on Alexander's word.

---

## 7. Screenshot checklist (Alexander scores 0–10 from these)
Existing automated set (TickTest, keep names): fr-01-hub, fr-02-pad, fr-03-level1,
fr-04-combat, fr-05-death (YOU DIED), fr-06-final.
Add for v0.3.3 (manual or extend TickTest — extending test is a code change, parent's call):
- [ ] Hub wide: 8 lanes distinguishable by tint alone, finale lane blood-dark, center seal gold
- [ ] Hub close: pad + arch, glow reads, stone dark not washed grey, no z-fight shimmer
- [ ] Level 1 spawn (warm ash) vs mid (green-grey) vs exit (deep green) — three shots, same camera height
- [ ] Gold threshold strip crossing; pillar zone tint change visible
- [ ] Hero close: steel vs cloth vs skin vs glow trim separable; team color C cycle ×7
- [ ] Enemy close + generator: bone vs stone vs glow core separable
- [ ] Combat: attack swing/anim playing (not T-pose, not frozen), projectile glow
- [ ] Death: hero downed/ragdoll + YOU DIED; enemy ragdoll corpse, cap respected
- [ ] Debug panel F1 open (sliders/log path visible) + HUD readable over darkest zone
- [ ] FPS/perf note at 1920×1080 on RTX 2080 (stat fps in log or screenshot), Lumen/VSM on
Gate: pictures to Alexander, his 0–10 per shot; below 9 = redo that piece, not ship-and-hope.

---

## 8. Honest unverified items
- v0.3.3 palette/PBR edits: NOT compiled, NOT packaged, NOT screenshot-verified (local only).
- Whether BasicShapeMaterial exposes Roughness/Metallic/EmissiveColor: unverified;
  M_FR_Master (Section 3) removes the doubt.
- Darker stone readability under current sun/sky/exposure: unverified until fr-01/fr-03.
- Zone slab z-fighting: unverified.
- `blender/characters/` + `blender/environments/` did not exist in the local mirror at
  audit time; FBX quality, bone names, UVs, textures all unverified until packs land + score ≥9/10.
- Randy project path (`<FR_DIR>`), scheduled-task session behavior, import script:
  parent/Randy child owns; commands above are the plan, not a run record.
- Ragdoll/AnimBP code: planned (Section 4.3/4.4), not written in this pass.
