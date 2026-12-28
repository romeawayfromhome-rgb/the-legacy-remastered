# Perplexity monster/enemy pack — NOT VERBATIM, FETCH BLOCKED

- Source: https://www.perplexity.ai/session/25a92f90-6140-43d7-93de-cc5b36bef939
- Credits: Alexander author/vision, Clifford coordinator, Perplexity producing AI
- Date: Dec 27, 2026
- Status: not run, not scored

> The full verbatim pack was not present in this subagent's inherited context (only the summary below), is not in the workspace, and a text fetch of the source returned no readable text. This file is a placeholder record, NOT the verbatim pack. Parent must fetch it via the live signed-in browser and replace this file. See perplexity-monster-pack-FETCH-BLOCKED.md in this folder.

## Inherited summary (unverified, not verbatim)
- Tiered archetypes: fodder / skirmisher / bruiser / caster / elite / boss, silhouettes, emissive weak points
- Budgets: ~5–10k tris / 1K–2K fodder to 60–120k tris / 4K+ bosses; standard enemies 15–30k tris, one 2K set
- Single-atlas UVs, texel density, hidden seams, 8px padding at 2K / 16px at 4K
- Selected-to-Active baking, OpenGL +Y normals / flip green for Unreal, ORM packing, BC5 normals, sRGB only base/emissive
- LODs 100/50/25/10%; master material emissive/hit-flash/dissolve; lighting/fog/ACES
- Rig/export checklist; repo layout / Git LFS / AGENTS.md proposal
- Blender Python snippets for scene/UV/PBR/baking/LOD/export; QA/naming
- Caveats: assumed UE5 + Blender 4.x/5.x/Cycles; budgets are starting recommendations; code not executed/tested. Validate on one asset first.
