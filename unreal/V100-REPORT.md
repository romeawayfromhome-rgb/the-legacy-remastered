# Forbidden Realms v1.0.0 — Rebuild Report (Dec 31, 2026)

Order: Alexander, Dec 31 2026 5:19 PM PT — rebuild entire game as Dark Legacy remade with AI in 2026 visuals/features/storytelling, update git, build game.
Credits: Legendary Godking (author/vision), Clifford (coordinator/co-author), Gemini/ChatG/Qwen/Perplexity/Copilot proposal support (values only, unresolved items not hardened). Date: Dec 31, 2026. Alexander score: ___/10 (blank until he scores pictures). Below 9/10 gate.

## Visuals
- Root-cause fix: Tick overrode every flicker light to 10500±3500; now 2400±650. Arch lights 14000->2400, store 8000->2200, chandelier 26000->3200, spawner 4200->1800.
- Glow emissive x0.85->x0.55, base x0.30->x0.18; bloom intensity 0.16->0.10, threshold 1.05->1.60; chromatic fringe 0.6->0; vignette 0.34->0.22; saturation/contrast 1.14->1.08/1.06; exposure bias -0.30->+0.05.
- Sun 3.1->3.6 warmer-neutral, sky fill 0.32->0.85, fog density 0.0016->0.0009.
- Hero readability: metal metallic 0.90->0.55 roughness 0.38, cloth/flesh/metal gains up, dark parts/skin lightened, attached warm fill light on hero.
- Distinct realm identity: per-realm/level seeded shoulder partitions, alcove walls, cones (never blocking S-path lanes/bends) plus existing per-realm dressing; secret alcove per level.
- Dream boss sign: DREAM WEAVER (Vesperine was proposal only).

## Features / storytelling
- Intro title card (seals/bargains/Warlock/contracts), realm bargain story banner on entry, seal-shard story on completion.
- Seal shards x/8 on realm completion; hidden rune in each of 13 playable levels, x/13, hub rune circle lights per rune, Ares gate state in HUD.
- Save/load progression to Saved/ForbiddenRealmsSave.txt (gold/potions/keys/level/XP/upgrades/weapon/class/color/variant/runes/seals/completions); test mode uses defaults, roundtrip asserted in log.
- Combo counter with decay +50g every x10; Q/gamepad-LT block (-75% damage); Shift strong attack x1.8; P/Esc pause overlay with controls; debug [4] exposure [5] zoom live sliders + reset.
- Optional key secret door per level (treasure + rune inside; never gates exit/spawners). HUD: runes/seals/combo/spawners-left/XP/finale line. Jester potion/food: "Down the hatch". Announcer non-low "needs help" spam removed; "[color] [class] needs health" retained.

## Honest flaws / below gate
- Meshes still primitive-based; not sculpted, not Elden Ring fidelity, heroes not turnaround-matched.
- S-path nav/geometry retained under new partitions; levels not yet truly distinct topologies or 4-8x scale.
- Boss fights, Ares, two hell levels, Diablo, playable Warlock, secret partners, 4-player co-op: not built (foreshadow/HUD state only).
- Spawner kinds still 12 procedural, not 1000+. Announcer other lines not wired. Intro is title card, not forced monologue cinematic.

## Build/test (final)
- UE 5.8 build BUILD_EXIT=0, package BUILD SUCCESSFUL ExitCode=0 (Dec 31 2026 5:59 PM PT), exe Packaged\Windows\ForbiddenRealms.exe 171,520 bytes, pak 10,657,219 bytes.
- Single launcher+child test session 1: TEST DONE all 13 completions=1, seals 8/8, runes 1/13 collected in test, V100 SAVE ROUNDTRIP PASS, announcer "Green Jester needs health" plays, zero ForbiddenRealms/UnrealEditor/UnrealEditor-Cmd/Blender after kill.
- Screenshots inspected: hub/Forsaken/Dream/Forest2. Floors/HUD/story readable, fringe gone, glow less blown; hero still dark from top, wall shadow bands still near-black, Forest violet orbs still saturated, primitive blocks remain.
