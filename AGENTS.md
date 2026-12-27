# Forbidden Realms — AGENTS.md

Canonical brief for every AI agent working on Forbidden Realms. Read this first; do not invent canon. Alexander Lerbakken (Legendary Godking) is author/vision; Clifford is coordinator/co-author. Created Dec 26, 2026; this file Dec 27, 2026.

## What this is
Modern Gauntlet Dark Legacy-style 4-player co-op dungeon crawler, remade for 2026 with original characters, realms, code, and assets. Same feel/magic, better execution. No ripped/copyrighted assets, names, code, or designs from any existing game. Mechanics reference only.

## Engine and quality bar
- **Unreal Engine** (5.8 on Randy Marsh) is the real build. Browser builds are prototypes/reference only.
- **PS5 / 2026 quality bar.** Must not look PS2-era or amateur. Lumen, Virtual Shadow Maps, DX12, HDR glow, polished lighting/materials within RTX 2080 budgets.
- Every build ships **log + debug section**: Share Log, log created at launcher open, live debug sliders/toggles, reset-to-default, values written to log on share. Bump version every update.
- Private until verified working; public only on Alexander's word. "We don't provide shit code, we provide shit that works."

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
- **One finale lane only: 2 levels → Ares → 2 levels → Diablo.**
- Realms in order: Forsaken Province, Mountain Kingdom, Castle Stronghold, Sky Dominion, Forest Realm, Desert Lands, Ice Domain, Dream World, then finale lane.
- Intro monologue plays forced during load into main menu (exact text in design-notes.md).

## Characters: skeleton-first
Build every character/enemy/boss from a skeletal armature/rig, wrap/skin mesh around it, animate the skeleton, **ragdoll on death**. No static statues. Front/side/back turnaround profiles before modeling. Pictures for Alexander's 0–10 score before implementation; 9/10 is the usual usable bar.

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
Private backup: `romeawayfromhome-rgb/the-legacy-remastered` (Clifford's GitHub). Verify private before every push. Do not make public without Alexander's explicit approval.
