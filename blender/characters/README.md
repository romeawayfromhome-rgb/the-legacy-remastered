# Forbidden Realms — Blender Characters (skin pass v0.2.2, Dec 27 2026)

Author/vision: Alexander "Legendary Godking" Lerbakken. Coordinator/co-author: Clifford.
Producing AI: Clifford (subagent run). Rating: pending Alexander 0–10 (9/10 gate; honest
self-scores in the run report — these do NOT yet clear 9/10 vs the concept turnarounds).

## What is here
- `build_characters.py` — one builder for all 8 heroes (Dwarf, Warrior, Knight, Archer,
  Wizard, Warlock, Valkyrie, Jester) on the shared humanoid skeleton from
  `../../shared-skeleton-spec.md`: root, pelvis, spine_01, spine_02, neck, head,
  clavicle/upperarm/forearm/hand L/R, thigh/shin/foot/toe L/R, weapon_R, shield_L.
  Dwarf uses the same rig scaled shorter/wider.
- Meshes: profile-lathe limbs/torsos (muscle bulge), beveled plates, layered pauldrons,
  cloth panels (cape/tabard/skirt, jagged hems), braids, fur rings, rivets, chains.
  Joined into one skinned mesh `SK_<name>` (+ `SK_<name>_weapon`) with vertex groups
  named exactly as bones, Armature modifier bound.
- Materials: procedural PBR per role (noise color breakup, bump, roughness variation,
  sheen on cloth, emissive trim). Seven recolor trims in every .blend:
  `Trim_red/blue/green/yellow/purple/orange/white` — swap the Trim_* material slot to
  recolor a hero (duplicate-class callouts: "green Jester needs help").
- Actions on the shared rig: `Idle` (48f loop), `Run` (24f loop), `Attack` (30f),
  `Death` (40f, ragdoll-blend target). Exported into FBX (all actions baked).
- Shield-off trick: `REF_dagger_holdpoint` empty at the shield_L socket (hide_render)
  keeps the off-hand hold point visible while modeling with the shield hidden.
- Log + debug: `build.log` + `debug.json` (bones, vertex groups, actions, polygon
  counts, paths) beside this file; `*_attack_debug.png` renders check swing direction.
  Armature custom props carry version + trim list.

## Outputs
- Renders (front/side/back + attack debug, EEVEE 640×800): `../renders/`
- FBX (UE-ready, -Z forward / Y up export): `../fbx/SK_<name>.fbx`
- .blend sources stay on Randy: `C:\Users\legen\Desktop\Clifford-Work\ForbiddenRealmsUE\BlenderChars\out\`

## Rebuild (Randy, Blender 5.3)
```
"C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --python build_characters.py -- <outdir> dwarf,warrior,knight,archer,wizard,warlock,valkyrie,jester
```
H drive untouched. Only Blender OR Alpaca on Randy at a time.

## Known gaps vs concept (honest)
Procedural parts cannot match the painted turnaround detail (engraved armor, fur/hair
strands, faces). Silhouette, palette, signature props (Dwarf twin braids + tower shield,
Warrior fur cape + chest rune, Knight red plume + glowing shield emblem, Archer green
hood/cape + bow/quiver) are matched; surface detail is noise/bump only. Next pass to
approach 9/10: sculpt/retopo or texture painting per hero, real hair cards, cloth sim
capes, and Alexander's score on these renders first.
