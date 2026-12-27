# Forbidden Realms — AGENTS.md

Canonical brief for every AI agent working on Forbidden Realms. Read this first; do not invent canon. Alexander Lerbakken (Legendary Godking) is author/vision; Clifford is coordinator/co-author. Created Dec 26, 2026; this file Dec 27, 2026.

## What this is
Modern Gauntlet Dark Legacy-style 4-player co-op dungeon crawler, remade for 2026 with original characters, realms, code, and assets. Same feel/magic, better execution. No ripped/copyrighted assets, names, code, or designs from any existing game. Mechanics reference only.

## Engine and quality bar
- **Unreal Engine** (5.8 on Randy Marsh) is the real build. Browser builds are prototypes/reference only.
- **PS5 / 2026 quality bar.** Must not look PS2-era or amateur. Lumen, Virtual Shadow Maps, DX12, HDR glow, polished lighting/materials within RTX 2080 budgets.
- Every build ships **log + debug section**: Share Log, log created at launcher open, live debug sliders/toggles, reset-to-default, values written to log on share. Bump version every update.
- **Public / open source** (Alexander, Dec 27, 2026): repo is public so other AIs/people can read AGENTS.md and help. Not for money, no copyright misconstrual. "We don't provide shit code, we provide shit that works."
- **9/10 acceptance gate** (Alexander, Dec 27, 2026): do not accept AI packs/assets below 9/10 — send back, redo, make it perfect, no mistakes. Script-only / unrendered packs are below gate until run and pictured.
- **Elden Ring-level texture detail**, consistent across the board (Alexander, Dec 27, 2026). No balloon/cartoon/PS2-era assets. First Blender heroes scored 4.5/10 by Alexander (elements present, too cartoonish/balloon); v0.3.2 level scored 0/10 (no color differentiation), concept 1/10, death mechanic works. Can die on level 1, no tutorial — just not instant.

## Heroes and secret partners (canon)
- Magic: **Wizard / Jackal**, **Sorceress / Medusa**
- Armor: **Valkyrie / Falconess**, **Knight / Unicorn**
- Strength: **Warrior / Minotaur**, **Dwarf / Ogre** (orcs are enemies)
- Speed: **Archer / Tigress**, **Jester / Hyena**
- **Warlock**: ninth hero, unlockable after beating main boss Fallen Angel Ares (not after Diablo).
- Do not gender-swap characters. Lich King stays Lich King.
- Sorceress still needs approved concept/turnaround design.

## Bosses (canon)
1. Forsaken Province — Bone King
2. Mountain Kingdom — Frost Giant
3. Castle Stronghold — Armored Warlord
4. Sky Dominion — Vermilion-Eyes Obsidian Dragon
5. Forest Realm — Violet-Heart Blackwood Oak
6. Desert Lands — Spider Queen
7. Ice Domain — Lich King
8. Dream World — Dream Weaver / Nightmare Weaver (Vesperine proposed)
9. Main boss — Fallen Angel Ares (beating him frees/unlocks Warlock)
10. Finale boss — Diablo (Alexander's name; final shipped name pending his check-off before release)

## World Hub (canon)
- Eight realm lanes, each **5 glowing level pads, then a boss arch/portal**.
- **Gated portals, sequential unlock** (Alexander, Dec 27, 2026): sealed/visible gates, players cannot wander into dead portals. First realm opens automatically; finishing a realm opens the next portal, and so on.
- **13 hidden runes** hidden throughout the levels/worlds (Alexander, Dec 27, 2026). Collect all 13 to open the gate to Ares, then Diablo. Hub shows a **circle of the 13 runes on the entranceway to the Ares sector**.
- **One finale lane only: 2 levels → Ares → 2 hell levels → Diablo.** Beating Ares unlocks secret character Warlock; the two post-Ares levels are hell.
- Realms in order: Forsaken Province, Mountain Kingdom, Castle Stronghold, Sky Dominion, Forest Realm, Desert Lands, Ice Domain, Dream World, then finale lane.
- Intro monologue plays forced during load into main menu (exact text in design-notes.md).

## Characters: skeleton-first
Build every character/enemy/boss from a skeletal armature/rig, wrap/skin mesh around it, animate the skeleton, **ragdoll on death**. No static statues. Front/side/back turnaround profiles before modeling. Pictures for Alexander's 0–10 score before implementation; **9/10 gate** (see above).
- **Playable heroes share one standardized skeleton** (same bone names/structure, proportions scaled; Dwarf shorter/wider on same rig) so animations are shared — do not reanimate per character. See shared-skeleton-spec.md.
- **Bosses get differential/individual skeletons**, animated individually (Spider Queen, Dream Weaver, Lich King differ from players/each other). **Ares and Diablo each have their very own individual rig.**
- Enemy rig families: humanoid; dog/cat quadruped; horse/deer quadruped; winged/flying; spider/octoped; scorpion; snake; dragon.
- Turnaround trick: remove shield, give dagger as hand/hold-point reference so body is not obscured.
- Blender assets first, matching concept/turnaround photos, then into Unreal. Python-primitive balloon meshes are the known bottleneck — sculpt/detail + texture projection from turnarounds is the route to 9/10.

## Seven colors
Every hero recolorable in **seven colors** (working list: red, blue, green, yellow, purple, orange, white) for duplicate-class readability. Color on trim, weapon glow, projectiles, marker, HUD. Callouts are color + class: "green Jester needs help", "blue Jester used a potion".

## Core mechanics
Enemy generators (destroy to stop flow; weakened generators spawn weaker enemies), keys/doors, potions, food, treasure/shop, XP/leveling, turbo (piercing; adjacent-player combination turbo), quick/strong melee combos, block/charge/strafe, secrets/side paths, seal shards from guardians.

## Plot
Eight realms were one kingdom bound by eight seals. Diablo could not break them from outside, so he made bargains with each guardian; each realm twisted around its guardian's bargain. Heroes are the last free fighters pulled through the last portal; secret partners refused the bargains. Break guardians, recover seal shards, face Ares at the gate, free Warlock from his breastplate, then Diablo — tear up every contract.

## AI stack rules
- Names exactly: **ChatG**, **Alpaca**, **Grooak** (G-R-O-O-A-K). Also Gemini, Claude, DeepSeek, Qwen, GLM, Mistral, Cohere, Perplexity, Copilot. Kimi, Meta AI, Hugging Face removed — do not re-add.
- Lanes: Gemini props/signs/songs/slots, Claude scripting/physics/paths, ChatG dialogue, Grooak chaos/radio/names, Alpaca local useful work.
- **Token self-report:** every AI reports its own estimated input/output/total tokens at the end of each pack. Never estimate another AI's burn in a prompt.
- Credits in every deliverable/README: Legendary Godking author/vision, Clifford coordinator/co-author, producing AI, date, 0–10 rating when scored.
- Canon names need Alexander's approval before they harden in shipped text. Flag invented names/realms as proposals, not canon.
- Report honestly: claim only what was checked. Say "I don't know" over bluffing.

## Repo
**Public / open source:** https://github.com/romeawayfromhome-rgb/the-legacy-remastered (Clifford's GitHub, made public on Alexander's explicit approval Dec 27, 2026). Read AGENTS.md there first. Push via Randy Marsh `gh` (already logged in as romeawayfromhome-rgb) to avoid consent taps. Verify public after push.
