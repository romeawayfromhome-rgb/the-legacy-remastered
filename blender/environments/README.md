# Forbidden Realms — Blender Environments (skin pass)

ENV_SKIN 0.1.0 · Dec 27, 2026
Author/vision: Alexander Lerbakken (Legendary Godking) · Coordinator/co-author: Clifford
Status: **script/prep only, unrendered — below the 9/10 gate until Alexander
scores Randy renders.** Fixes the Dec 27 0/10 level: colour differentiation
per zone, concept-matched detail, PS5 bar. See `MATERIALS_TEXTURE_SPEC.md`.

## Files

- `fr_env_common.py` — palettes, procedural PBR materials, geometry helpers,
  log/debug config. Imported by both builders; don't run alone.
- `build_forsaken_province_l1.py` — 15 modular Forsaken pieces + nave assembly.
- `build_world_hub.py` — 40 modular hub pieces + full hub assembly
  (8 lanes × 5 pads + boss arch, finale lane 2 → Ares → 2 → Diablo).
- `build_all_environments.py` — both sets in one Blender run.
- `MATERIALS_TEXTURE_SPEC.md` — exact palettes, detail bar, FBX→Unreal contract.

## Run on Randy (Blender 4.x, from this folder)

```
blender --background --python build_all_environments.py -- --out export_out --render
```

Or one set at a time:

```
blender --background --python build_forsaken_province_l1.py -- --out export_out --render
blender --background --python build_world_hub.py -- --out export_out --render
```

Flags: `--out DIR` (default `export_out/`), `--render` (EEVEE preview PNG),
`--no-export`, `--no-assembly`, `--detail high|low`.
Outputs under `--out`: `export/fbx/SM_FR_*.fbx` (one per piece, pivot at base
centre, metres), `export/<set>.blend`, `export/<set>_preview.png`,
`logs/<set>_<timestamp>.log`. Watch for `FR_ENV_LOG` / `WARNING` lines;
send Clifford the log + preview PNGs for Alexander's 0–10 score.

## Notes

- Modular pieces sit in a spaced grid in `FR_*_MODULAR` collections;
  `FR_*_ASSEMBLY` holds linked-copy preview layouts (never exported).
- FBX carries geometry/UVs/vertex tint/slot names/flat colour only —
  Unreal rebuilds the procedural look per spec §5 (master material route).
- Deterministic seed; same run = same scatter. Bump `ENV_SKIN_VERSION`
  in `fr_env_common.py` every update.
