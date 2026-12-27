# Forbidden Realms — Environment Materials & Texture Spec

Version: ENV_SKIN 0.1.0 · Dec 27, 2026
Author/vision: Alexander Lerbakken (Legendary Godking) · Coordinator/co-author: Clifford
Producing AI: Clifford (script/prep round) · Score: **unrendered — below the 9/10 gate until Alexander scores a Randy render**

Why this exists: Alexander scored the Dec 27 level **0/10** — no colour
differentiation, can't tell what area he's in. This spec is the fix, applied
consistently across the board at an Elden Ring texture-detail bar on a PS5
quality target. Concept refs: Forsaken environment sheet
`renders/media-generation-environment-concept-sheet-orig-0-c8f4ae63-aa47-446d-a81f-54fcab36c353.webp`,
approved hub `renders/media-generation-original-modern-co-op-dungeon-0-222e63d2-0c30-427a-b34e-13ed6711574e.webp`,
`references/hub-ref-1.jpg`, `references/hub-ref-2.jpg` (mood only, original work).

Source of truth for values: `fr_env_common.py` (`PALETTE`, `REALMS`, `FINALE`).
Change a colour there and here together, never one alone.

---

## 1. Colour differentiation rules (the 0/10 fix)

1. **Every zone owns a hue family + a temperature.** Forsaken is cold
   (blue-black stone, teal fog) with one hot accent (soul-green). The hub is
   warm (brown-gold stone, amber braziers) with a teal seal. A player knows
   which space they're in from a single screenshot with the HUD off.
2. **One saturated identity hue per realm lane** — pad glow, boss-arch
   portal, lane floor tint, banner sigil and seal-shard all share it.
   Adjacent lanes never share a hue family (lane order around the hub:
   Forsaken → Mountain → Castle → Sky → Forest → Desert → Ice → Dream,
   finale lane due north).
3. **Colour is never the only signal.** Each lane also differs by prop
   silhouette (ice crystals, desert rocks/banner, forest stump, dream
   shards…), floor tint value, and light colour. Colourblind-safe-ish by
   value contrast: emissive pads are the brightest thing in their lane.
4. **Emissive = gameplay.** Soul-fire green means Forsaken/generator/flame;
   teal means hub seal; lane hue means that realm's pads/portal; ember/red
   means finale. No decorative emissive borrows another zone's hue.
5. **No flat grey anywhere.** Every surface gets multi-scale noise, crack
   network, roughness variation and bump (§4). If a screenshot reads grey,
   it's a bug, not a style.

## 2. Forsaken Province palette (exact)

| Role | Hex | Used on |
|---|---|---|
| Gothic stone shadow | `#14181C` | wall/floor dark stop, recesses |
| Gothic stone mid | `#2E3A3F` | `M_FR_Forsaken_GothicStone_Wall` base |
| Gothic stone light | `#5A6B66` | worn edges, trim highlight |
| Mortar / seams | `#0D1013` | ashlar mortar, flagstone gaps |
| Bone white | `#D8CFB4` | `M_FR_Forsaken_BoneWhite`, skulls, ribs |
| Bone aged | `#A99B7A` | `M_FR_Forsaken_BoneAged`, rings, trim |
| Bone shadow | `#6E6250` | bone dark stop |
| Soul-fire core | `#CFFFE0` | flame/portal hottest centre |
| Soul-fire | `#39FF7A` | `M_FR_Forsaken_SoulFire`, braziers, sigils |
| Soul-fire deep | `#0E8F4D` | flame base, portal edge |
| Stained glass | `#1DBE6B` | `M_FR_Forsaken_StainedGlass_Soul` |
| Moss | `#3F5A2E` / light `#5C7A35` | seams, bases, tombstones |
| Dark iron / rust | `#1A1C1E` / `#5A3A26` | `M_FR_IronDark_Rusted`, chains, bowls |
| Banner cloth | `#1E2A24` | `M_FR_Forsaken_BannerCloth` |
| Fog / sky | `#0E2226` | scene fog + world colour |
| Moonlight | `#9FC4C8` | key light colour |

Lighting (Unreal target): fog `#0E2226`, density ~0.035 exp²; moonlight
directional `#9FC4C8` low intensity through windows; soul-fire point lights
`#39FF7A` at every brazier/generator (the green pools in the concept);
exposure locked so bone white is the brightest diffuse and soul-fire blooms.

## 3. World Hub palette (exact)

Warm opposite of Forsaken — that temperature flip *is* the differentiation.

| Role | Hex | Used on |
|---|---|---|
| Warm stone shadow | `#3A3129` | wall dark stop |
| Warm stone mid | `#6B5B4A` | `M_FR_Hub_WarmStone_Wall` base |
| Warm stone light | `#9A8468` | trim, worn edges |
| Mortar | `#241D16` | ashlar mortar |
| Gold trim | `#C9973F`, bright `#FFD27A` | `M_FR_Hub_GoldTrim`, rings, rims |
| Seal teal | `#2EE6C8`, deep `#0E7A72` | `M_FR_Hub_SealTeal`, centre seal |
| Brazier flame | `#FF9A3C`, core `#FFE6B0` | `M_FR_Hub_BrazierFlame` |
| Banner cloth | `#5A1F24` | `M_FR_Hub_BannerCloth` |
| Obsidian (finale) | base `#241A1C` | `M_FR_Finale_Obsidian` gates |
| Lava crack | `#FF7A1A` | `M_FR_Finale_LavaCrack` |

### Realm lane identity hues (pads / portals / floor tint / shard)

| Lane (hub order) | Pad + portal hue | Deep stop | Lane floor tint |
|---|---|---|---|
| Forsaken Province | `#39FF7A` soul green | `#0E8F4D` | `#1E3328` |
| Mountain Kingdom | `#BFE3FF` frost white-blue | `#5E86AD` | `#33424F` |
| Castle Stronghold | `#D63A3A` crimson | `#7A1E1E` | `#4A2E2A` |
| Sky Dominion | `#5FB8FF` azure | `#2563A8` | `#2A3D4F` |
| Forest Realm | `#2FBF71` emerald | `#17663C` | `#2C4030` |
| Desert Lands | `#E8B45A` amber sand | `#A8742A` | `#54432A` |
| Ice Domain | `#AEEFFF` pale cyan | `#4E9DB8` | `#33505A` |
| Dream World | `#9A5CFF` violet | `#55279E` | `#3A2E52` |
| Finale — Ares | `#FF6A2A` ember orange | `#8F3410` | `#45221C` |
| Finale — Diablo | `#FF2A1E` hell red | `#7A0E08` | `#45221C` |

Forest emerald vs Forsaken soul-green is the closest pair on purpose-checked:
soul green is neon-bright on near-black cold stone; forest emerald is deeper
on warm hub stone with stump/moss silhouettes. If Alexander's render score
says they blur, Forest shifts toward `#7AC74F` yellow-green first.

Hub lighting: warm sun `#FFE0B8`, sky/fog `#2A3644` (dusk blue so lane hues
pop), teal point light over the seal, amber points at braziers (or emissive
+ Lumen only, RTX 2080 budget — decide on Randy perf pass).

## 4. Texture detail bar (Elden Ring consistency, every surface)

Implemented procedurally in Blender now; same recipe in Unreal (§5):

- **Three noise scales**: large tonal breakup (palette ramp dark→base→light,
  moss stop at the top end on Forsaken stone), fine grain bump, roughness
  variation with damp low patches on flagstones (wet sheen, concept-matched).
- **Voronoi crack network** multiplied into base colour + bump on all stone
  and bone. Crack scale: walls 5, trim 7, flagstone 9–11, bone 14–16.
- **Ashlar coursing** on walls: brick-texture mortar lines *plus* real
  protruding block relief geometry (texture alone reads flat at co-op zoom).
- **Geometry detail, not just maps**: individual flagstone tiles with seams,
  height jitter, inlaid crack strips and moss blobs; cluster pillars with
  colonnettes/collars; tracery + rose window; ribcage generator; skulls
  with soul-glow eye pinpoints; rune-tick rings on every pad/seal.
- **Bevelled stone edges** (12 mm, 2 segments) so rims catch light — the
  single cheapest "PS5 not PS2" cue.
- **Vertex-colour `Tint` layer** on every piece (0.88–1.0 value variation):
  tiling breakup that survives FBX before any texture bake.
- Texel target when baked: **512 px/m** (2K per 4 m floor tile, 2K walls,
  1K props, 512 small props). No surface ships below this density.

## 5. FBX → Unreal contract (read before importing)

FBX carries **geometry, UVs, vertex tint, material slot names and flat base
colour only**. Blender node graphs do not travel. Two routes, pick on Randy:

- **Route A (recommended): Unreal master material.** `M_FR_Master_Env` with
  parameters (BaseDark/BaseMid/BaseLight/Moss, NoiseScale, CrackScale,
  Roughness range, EmissiveColour/Strength, BrickToggle) implementing §4
  with world-aligned triplanar noise + voronoi; one Material Instance per
  slot name below, values from §2/§3. Vertex `Tint` multiplies base colour.
  Emissive instances pulse (soul-fire 7.0, portal 10.0, seal 6.0, pads 6.5,
  finale pads 7–8, glass 2.6 — strengths as authored in Blender).
- **Route B: bake in Blender.** Bake Base Colour / Roughness / Normal per
  piece at §4 densities (Cycles bake, margin 16 px), ship PNGs beside FBX.
  Slower, heavier, but WYSIWYG. Only if Route A look misses the concept.

Import settings: metres, pivot at base centre (already authored), combine
meshes **off** (modular placement), generate lightmap UVs off (Lumen),
material slot names preserved exactly:

`M_FR_Forsaken_*` (GothicStone_Wall/Trim, Flagstone_Wet/Alt, BoneWhite,
BoneAged, SoulFire, SoulPortal, StainedGlass_Soul, Moss, BannerCloth,
DeadBark, GraveEarth), `M_FR_IronDark_Rusted`, `M_FR_Hub_*`
(WarmStone_Wall/Trim, Flagstone_Warm, GoldTrim, SealTeal, BrazierFlame,
BannerCloth, IceCrystal, Pad_<Realm>, LaneFloor_<Realm>),
`M_FR_Finale_*` (Obsidian, LavaCrack, Pad_Ares/Diablo, LaneFloor).

Gameplay hooks already separated by slot: generator portal
(`M_FR_Forsaken_SoulPortal`) swaps/dims when weakened/destroyed; pad emissive
instances switch locked (deep stop, strength 0.4) → available (full) →
cleared (gold rim pulse) without touching geometry.

## 6. Piece list (modular, FBX-exportable, base-centre pivot)

Forsaken L1 (15): FlagstoneFloor_4x4, NaveWall_ArchedWindow,
NaveWall_Plain, Pillar_Cluster, BoneGenerator, Brazier_SoulFire,
Tombstone_Cross/Rounded/Pointed, Sarcophagus, Banner, DeadTree,
Stairs_5Step, BoneThroneDais, RubbleBonePile.
Assembly preview: 16×24 m nave, throne north, 2 generators, 6 braziers.

World Hub (40): SealPlatform_Center, LaneBridge (+8 realm-tinted + finale),
LevelPad ×10 (8 realms + Ares + Diablo), BossArch ×8, Finale Gate_Ares /
Gate_Diablo, RealmAccent ×8, Brazier_Warm.
Assembly preview: centre seal + 8 lanes × (5 pads + boss arch) + finale lane
(2 pads → Ares gate → 2 pads → Diablo gate), braziers flanking every pad,
realm accents as floating islets beside lane entries (pivot above islet tip).

Canon check: 8 lanes × 5 pads + boss arch; ONE finale lane 2 → Ares → 2 →
Diablo; realm order per AGENTS.md. No invented realms, no copied assets.

## 7. Log + debug (standing rule)

Every run writes `logs/<set>_<timestamp>.log` (config, per-piece tri counts
and material slots, FBX paths, warnings) and prints `FR_ENV_LOG` lines.
Debug knobs live in `fr_env_common.DEBUG` (detail, bevel, smart UV, vertex
tint, export/assembly/render toggles, seed) and CLI flags
`--out --no-export --no-assembly --render --detail high|low`.
Deterministic seed `20261227`: same run, same scatter, every time.

## 8. Honest limits

- **Nothing here has been rendered.** Scripts are syntax-checked only.
  Below Alexander's 9/10 gate until the Randy run produces stills he scores.
- Procedural look in Blender ≠ Unreal look until Route A/B (§5) is done;
  flat FBX base colours alone will read better than the 0/10 grey (right
  zone hues) but not at concept detail.
- Smart-project UVs are serviceable, not lightmap-grade; triplanar Route A
  makes this mostly moot.
- Flame/portal/seal motion, floating obelisk bob, fog and bloom are Unreal
  side (materials/particles/post), specified above, not in the meshes.
