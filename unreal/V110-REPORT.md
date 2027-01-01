# Forbidden Realms v1.1.0 — Unique Route Worlds Report (Dec 31, 2026)

Orders: Alexander, Dec 31 2026 6:19 PM PT — "build the map and everything better it still looks like shit" (v1.0.0 screenshots), then clarification: every world fairly unique, no flat/linear rhyme-or-reason, windy/twisty/up/down/loops, genre feel only, original layouts. Later same evening: Forsaken L1 layout map V1 scored 4/10 (better, needs open areas, shortcuts, more hidden things, maybe mini-boss); V2 direction applied below. Alexander V2 map score pending; v1.1.0 picture score blank.
Credits: Legendary Godking (Alexander Lerbakken) author/vision, Clifford coordinator/co-author, Gemini/ChatG/Qwen/Perplexity/Copilot proposal support (values only). Date: Dec 31, 2026. Alexander score: ___/10. Below 9/10 gate.
Original characters/realms/code/assets only. No ripped Dark Legacy assets/levels/code, no ROM use.

## Maps — S-path deleted, 13 unique routes
- Flat rectangular S-path core removed: no 680-high perimeter/divider black slabs, no neon center/guide stripe, no center runner/rune-circle clutter, no duplicated floor title/objective text (HUD + story banner carry it).
- Each playable level has its own node route (stepped terraces, low rails, node rooms, supports under elevated spans, arch gateways, realm landmarks):
  Forsaken1 graveyard loop-over; Mountain1 switchback ascent; Castle1 bailey spiral; Sky1 island zigzag; Forest1 canopy helix; Desert1 dune-belt arcs; Ice1 broken-sea zigzag; Dream1 impossible crossing loop; Forsaken2 descending spiral; Mountain2 storm-crown loop climb; Castle2 tightening ring; Sky2 storm-crown sky loop; Forest2 heartwood root twist.
- Elevation range per route up to ~1,250 (Sky2); hero stairs (MaxStepHeight 95), enemies follow route nodes + route height (no wall-cutting, no flat-Z clipping).
- Alexander V2 direction applied to all 13: open arenas (node discs 735 / arena 1040 / mini-boss arena 1280), 2 gold-trim shortcuts rejoining ahead per level, 1 hidden spur branch per level ending in a broken-wall alcove with treasure/potion/key, mini-boss arena with pillar ring and a real mini-boss battle (brute x1.95 scale, HP 520 L1 / 680 L2, spawns on approach, +300 gold/+150 XP on kill, logged MINI-BOSS SPAWN/DOWN).
- Spawners, pickups, exit, hero start all placed on the route; secret key-door alcove retained (optional, never gates exit/spawners).

## Visuals
- Hero bigger (1.58x), armor/skin lightened, metal metallic 0.55->0.22, glow trims halved, team marker is now a thin ring with dark centre (no bright disc), attached fill light 2800/1250, camera 2780 @ -48deg.
- Shadows: sky fill 3.30, sun 3.1, fog 0.00042 lighter inscatter, big slabs/env dressing cast no shadow bands, stone palette roughly doubled in brightness, terrain slabs brightened.
- Glow capped at 1.05 and desaturated 38%, emissive x0.30; Forest violet accent muted (no blown pink/purple orbs in Forest2 shot).
- Floor texture repeat cut ~6x from v1.0.0 (big flagstones, no small-tile noise); hub sign boards 1040x440 -> 640x250, title 96->54, price 68->40, trim glow muted; spawner/arch labels shrunk; carpet/pews lightened.
- Saturation/contrast 1.02, vignette 0.12, bloom 0.06, exposure bias +0.12.

## Preserved systems
Completions (13), sequential portals, save/load roundtrip, announcer "[color] [class] needs health" + Jester "Down the hatch", combo/block/strong/pause, seals/runes/Ares-gate HUD, log + debug (F1, [4] exposure [5] zoom), store, variants.

## Build/test evidence (Randy, UE 5.8, single instance)
- Widget synced before Randy work. Counts before: ForbiddenRealms/UnrealEditor/UnrealEditor-Cmd/Blender = 0, PowerShell = 1 (the check); only enabled FR* task was FreeDownloadManagerHelperService (not ours); H: 1,929.3 GB free.
- Final build Dec 31 2026 6:41-6:46 PM PT: BUILD_EXIT=0, package BUILD SUCCESSFUL, AutomationTool ExitCode=0. Exe Packaged\Windows\ForbiddenRealms.exe 171,520 bytes (6:46:15 PM PT), pak 10,657,219 bytes (6:46:52 PM PT).
- One compile failure during iteration (comment swallowed a declaration, BUILD_EXIT=6) fixed and rebuilt; first-pass screenshots inspected and iterated (camera/shadows/glow/dressing) before final.
- Final test session 1, one launcher+child (ForbiddenRealms=2 = launcher+child, PowerShell=2 = test script + check): TEST DONE all 13 completions=1, seals 8/8, V110 SAVE ROUNDTRIP PASS, V110 SYSTEMS line present, announcer "Green Jester needs health" played, ROUTE/HIDDEN BRANCH/MINI-BOSS SPAWN lines logged per level, keys collected on route (not required), zero ForbiddenRealms/UnrealEditor/UnrealEditor-Cmd/Blender after kill, one-shot tasks FRV110Build/FRV110Test deleted (verified absent).
- Route sweep still logs blocked=1 per level (dressing props intersect the centerline sweep sphere); completions/teleports unaffected, but a walking player may meet dressing props on some spans — honest flaw, not hidden.

## Screenshots inspected personally
unreal/screenshots-v110/fr-01-hub.png, fr-03-level1.png (Forsaken1 arena + shortcut), fr-07-mountain1.png, fr-13-sky1.png, fr-25-dream1.png, fr-40-forest2.png.
Improved: no neon stripe, no pink orbs, thin team ring, twisty elevated route with gold shortcut trim and open arena discs visible, HUD/story readable.
Still below gate: primitive block/cone/sphere meshes, hero reads boxy from top-down, dark shadow patches remain, stone tile grid still obvious, hub store signs still clip frame edge at spawn, old per-realm dressing can occlude spans. Not sculpted, not Elden Ring fidelity, not turnaround-matched. Boss fights/Ares/hell/Diablo/playable Warlock/4P still not built; spawner kinds still 12 procedural.
