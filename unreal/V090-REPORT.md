# Forbidden Realms v0.9.0 — Visual Overhaul (LOCAL SOURCE ONLY, NOT BUILT)

Date: Dec 28, 2026. Author/vision: Legendary Godking. Coordinator/co-author: Clifford.
Alexander scored the game graphics **3-4/10, terrible**, Dec 28, 2026 5:55 AM PT.
No new levels. Below the 9/10 gate until Alexander scores pictured proof.

## Blocker
Randy SSH checked **once** via proxyconnect pattern: proxy connects, remote
closes at key exchange (`Connection closed by UNKNOWN port 65535`, exit 255).
Not hammered. Therefore: v0.8.4 push to public repo
romeawayfromhome-rgb/the-legacy-remastered is **still pending** (fr-41/fr-42/log
already collected locally in screenshots-v084/), and v0.9.0 is **unbuilt,
unpictured, untested**. When Randy returns: push v0.8.4 first (verify public),
then build/package/test v0.9.0 single instance, screenshots hub/Forsaken L1/
Forest L2, kill/verify zero, push.

## Diagnosis from v0.8.4 screenshots (fr-01 hub, fr-40 Forest L2)
1. **Emissive wash**: SetColorSlot renormalised every dark authored colour up
   to a pale bright value and pulled hue 16% toward white — dark carpet read
   pink, violet runner read neon pink-lavender, floors pale marble-green.
2. **Glow material on huge surfaces**: cape, path-guide bars, spawner/rune
   ground rings, white team disc under hero — blown pastel slabs.
3. **Texture scale inverted**: large slabs got ~1.7 repeats over 78 m = giant
   marble veins instead of flagstone detail.
4. **Blown lights**: brazier point lights 9000, spawner lights 12000, bloom
   0.32 @ threshold 0.90, auto-exposure bias +0.12 lifting shadows.
5. Hero/enemies boxy-bubble, no contact shadows (only colliding parts cast).

## Changes (FRGame.cpp, DefaultEngine.ini; version 0.9.0)
- Material core: authored colour is truth; fixed per-surface exposure
  (stone 2.6, wood 2.0, moss 1.8, cloth 1.25, metal 1.25, flesh 1.10,
  bone 1.05) preserves hue ratios, subtle per-prop variation only. Glow base
  dark (×0.30), emissive ×0.85 under bloom threshold except true cores.
- PBR: stone rough 0.88, metal rough 0.42/metallic 0.90, bone 0.72,
  flesh 0.62, wood 0.82. Texture repeat ∝ size (~220 cm tiles at any scale).
- Lighting: sun 3.1 warm at -54° (contact shadows top-down), sky fill dim
  cool 0.32, fog denser violet void, unbound post volume filmic grade
  (gamma/gain/fringe), camera bloom 0.16 @ 1.05, saturation/contrast 1.14,
  exposure bias -0.30, vignette 0.34. Point lights 9000→3200, 12000→4200.
- Shadows: every non-glow part casts; glow casts nothing.
- Hero anti-bubble appended detail (anim indices 0/1/8/9/13/16 untouched):
  waist taper, forearm guards, hands, thigh plates, boot toes, pauldron rims,
  belt pouches, hair mass rooted into skull, back scabbard, chest trim.
  Cape is cloth, not glow. White team disc removed.
- Enemy ghoul ground ring dark moss, not glow plate. Level path guides are
  inlaid stone strips; spawner/rune rings stone; spawner core dimmed.
- Dressing: 90 shoulder scatter props (rubble/tufts/bones) + 40 dark crack
  inlays flanking lanes, no collide, low, lanes readable.
- Renderer: AO + bloom default features, TSR anti-aliasing (method 4).
- Gameplay/levels/announcer/log/debug untouched. Original assets only.

## Honest state
Source-only. Brace/paren balance verified; ~109 diff lines vs v0.8.4.
Compile risk low (no new APIs beyond APostProcessVolume settings already
included via header) but **unproven until Randy builds it**. Still primitive-
based meshes — this fixes wash/light/material/shadow, not sculpted fidelity.
Below 9/10 until built, pictured, and Alexander scores.

## Built Dec 28, 2026 11:06-11:19 PM PT (Randy returned)
- First compile FAILED BUILD_EXIT=6: two v0.9.0 comments swallowed closing
  braces (Sky/Fog lines). Fixed by moving braces before comments; local
  source corrected. Rebuild BUILD_EXIT=0, PACKAGE BUILD SUCCESSFUL,
  fresh exe/pak Dec 28 11:14 PM PT.
- Test single launcher+child pair session 1, TEST DONE all completions=1
  incl forest2Complete=1, announcer plays, spawners destroyed keys=0.
  Killed, verified ForbiddenRealms/UnrealEditor/UnrealEditor-Cmd/Blender=0.
- Screenshots screenshots-v090/fr-01-hub.png, fr-03-level1.png,
  fr-40-forest2.png. Wash fixed: deep red carpet, true violet runner,
  dark green tile floors, contact shadows. Honest flaws: shadows now
  very dark, hero reads near-black silhouette, glow orbs still blown
  pink, chromatic fringe visible, primitive meshes remain.
  Below 9/10 until Alexander scores.
