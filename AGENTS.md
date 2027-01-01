# Forbidden Realms — AGENTS.md

Canonical brief for every AI agent working on Forbidden Realms. Read this first; do not invent canon. Alexander Lerbakken (Legendary Godking) is author/vision; Clifford is coordinator/co-author. Created Dec 26, 2026; this file Dec 27, 2026.

**CANON ENFORCEMENT (Alexander, Dec 27, 2026):** Every AI prompt must start by directing the AI to read this file at https://github.com/romeawayfromhome-rgb/the-legacy-remastered/blob/main/AGENTS.md and quote back the 8 realms, 7 colors, and finale sequence before working. Any invented realm/color/boss/hero name is an automatic redo. Exact realms: Forsaken Province, Mountain Kingdom, Castle Stronghold, Sky Dominion, Forest Realm, Desert Lands, Ice Domain, Dream World. Exact colors: red, blue, green, yellow, purple, orange, white. Finale: 13 runes → Ares gate → defeat Fallen Angel Ares → Warlock hero unlocked → two hell levels → Diablo.

## What this is
Modern Gauntlet Dark Legacy-style 4-player co-op dungeon crawler, remade for 2026 with original characters, realms, code, and assets. Same feel/magic, better execution. No ripped/copyrighted assets, names, code, or designs from any existing game. Mechanics reference only.
- **Camera (locked, Alexander, Dec 27, 2026): angled top-down third-person**, like Dark Legacy, so four people can play simultaneously. **Never first-person.** Any pack designed first-person / no-combat / no-HUD is wrong and below gate — redo it.

## Engine and quality bar
- **Unreal Engine** (5.8 on Randy Marsh) is the real build. Browser builds are prototypes/reference only.
- **PS5 / 2026 quality bar.** Must not look PS2-era or amateur. Lumen, Virtual Shadow Maps, DX12, HDR glow, polished lighting/materials within RTX 2080 budgets.
- Every build ships **log + debug section**: Share Log, log created at launcher open, live debug sliders/toggles, reset-to-default, values written to log on share. Bump version every update.
- **Public / open source** (Alexander, Dec 27, 2026): repo is public so other AIs/people can read AGENTS.md and help. Not for money, no copyright misconstrual. "We don't provide shit code, we provide shit that works."
- **9/10 acceptance gate** (Alexander, Dec 27, 2026): do not accept AI packs/assets below 9/10 — send back, redo, make it perfect, no mistakes. Script-only / unrendered packs are below gate until run and pictured.
- **Elden Ring-level texture detail**, consistent across the board (Alexander, Dec 27, 2026). No balloon/cartoon/PS2-era assets. First Blender heroes scored 4.5/10 by Alexander (elements present, too cartoonish/balloon); v0.3.2 level scored 0/10 (no color differentiation), concept 1/10, death mechanic works. Can die on level 1, no tutorial — just not instant.
- **Expanded full 2026 PC scale** (Alexander, Dec 27, 2026 evening playtest): hub and levels must be large, not claustrophobic or handheld-feeling. The earlier hub was "way too small" and the first level tiny versus Gauntlet — do not shrink the game to make it easier. Design rooms, bridges, platforms, and arenas at full PC scale with room for four players to move, kite, and fight at once.

## Heroes and secret partners (canon)
- Magic: **Wizard / Jackal**, **Sorceress / Medusa**
- Armor: **Valkyrie / Falconess**, **Knight / Unicorn**
- Strength: **Warrior / Minotaur**, **Dwarf / Ogre** (orcs are enemies)
- Speed: **Archer / Tigress**, **Jester / Hyena**
- **Warlock**: ninth hero, unlockable after beating main boss Fallen Angel Ares (not after Diablo).
- Do not gender-swap characters. Lich King stays Lich King.
- Sorceress: Gemini produced a front/side/back turnaround Dec 27, 2026 (https://gemini.google.com/app/f4261908c6bf4c07); download not yet captured to workspace, Alexander score pending. Not approved until captured and scored.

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

## World Hub (canon — church remake, Alexander, Dec 27, 2026 evening)
Supersedes the earlier "eight realm lanes × 5 level pads + boss arch / one finale lane" layout. Do not build the old lane hub.
- **Center: the inside of a church, oval in shape**, floating in the multiverse / space-time continuum, with the outside visible around it. Reference drawing `workspace/user/files/1000170663_1_2vfu.jpg` — the X in the middle is the church area; the drawing is a shape guide, not exact lines to trace.
- **Seven bridges** come out of the oval church center to **circular platforms arranged in a circle**; the platforms hold the **teleporters to each level/realm**.
- **South / bottom platform is the track to Ares and Diablo.**
- **Store inside the church**: spend gold on potions and upgrades, and change weapons or change character there.
- **Gated portals, sequential unlock** (Alexander, Dec 27, 2026): sealed/visible gates, players cannot wander into dead portals. First realm opens automatically; finishing a realm opens the next portal, and so on.
- **13 hidden runes** hidden throughout the levels/worlds (Alexander, Dec 27, 2026). Collect all 13 to open the gate to Ares, then Diablo. Hub shows a **circle of the 13 runes on the entranceway to the Ares sector**.
- Realms in order: Forsaken Province, Mountain Kingdom, Castle Stronghold, Sky Dominion, Forest Realm, Desert Lands, Ice Domain, Dream World, then the south Ares/Diablo track.
- Intro monologue plays forced during load into main menu (exact text in design-notes.md).

### UNRESOLVED — flag, do not silently resolve
1. **Seven bridges vs eight realms.** Alexander said seven bridges from the oval, with the south/bottom platform as the Ares/Diablo track, but there are eight realms. Whether that means seven realm platforms + the south finale platform (one realm sharing/doubling), eight realm platforms plus south, or another layout is **not decided**. Build/show a picture for Alexander's score and correction; do not harden a count in code or packs until he confirms.
2. **Finale structure ambiguity.** Earlier canon: "2 levels → Ares → 2 hell levels → Diablo," plus sequential realm gating, plus all 13 runes opening the Ares gate. Whether the 2 pre-Ares finale levels remain **in addition to** realm progression + runes, or the runes/realms replace them, is **not decided**. The settled parts: beating Ares unlocks secret character Warlock; the two post-Ares levels are hell; then Diablo. Flag the pre-Ares question for Alexander; do not silently change it.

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
Enemy generators/spawners (destroy to stop flow; weakened generators spawn weaker enemies), keys/doors, potions, food, treasure/shop, XP/leveling, turbo (piercing; adjacent-player combination turbo), quick/strong melee combos, block/charge/strafe, secrets/side paths, seal shards from guardians.
- **Twin-stick controls** (Alexander, Dec 27, 2026 playtest): move and shoot/aim independently in any direction — back up while still shooting. Shooting only in the facing/movement direction is wrong.
- **Spawners/generators are destroyable by attacks. No keys required to destroy them** (Alexander, Dec 27, 2026: "You shouldn't have to find keys to destroy them"). Keys are for doors/secrets, never a gate on destroying a spawner, and never a softlock.

## Plot
Eight realms were one kingdom bound by eight seals. Diablo could not break them from outside, so he made bargains with each guardian; each realm twisted around its guardian's bargain. Heroes are the last free fighters pulled through the last portal; secret partners refused the bargains. Break guardians, recover seal shards, face Ares at the gate, free Warlock from his breastplate, then Diablo — tear up every contract.

## AI stack rules
- Names exactly: **ChatG**, **Alpaca**, **Grooak** (G-R-O-O-A-K). Also Gemini, Claude, DeepSeek, Qwen, GLM, Mistral, Cohere, Perplexity, Copilot. Kimi, Meta AI, Hugging Face removed — do not re-add.
- Lanes: Gemini props/signs/songs/slots, Claude scripting/physics/paths, ChatG dialogue, Grooak chaos/radio/names, Alpaca local useful work.
- **Token self-report, ask once** (Alexander, Dec 27, 2026): ask each AI once for its own estimated input/output/total tokens at the end of a pack and catalog the answer. **If it does not answer, stop asking** — repeated asking just burns tokens. Never estimate another AI's burn in a prompt.
- Credits in every deliverable/README: Legendary Godking author/vision, Clifford coordinator/co-author, producing AI, date, 0–10 rating when scored.
- Canon names need Alexander's approval before they harden in shipped text. Flag invented names/realms as proposals, not canon.
- Report honestly: claim only what was checked. Say "I don't know" over bluffing.

## Repo
**Public / open source:** https://github.com/romeawayfromhome-rgb/the-legacy-remastered (Clifford's GitHub, made public on Alexander's explicit approval Dec 27, 2026). Read AGENTS.md there first. Push via Randy Marsh `gh` (already logged in as romeawayfromhome-rgb) to avoid consent taps. Verify public after push.

## GitHub is the system (Alexander, Dec 27, 2026)
GitHub is version control, backups, and the way to inform/use other AIs without re-explaining canon every time. Every pack/code/report gets saved to this repo with source URL, date, producing AI, rating pending/below gate. Prompts give the AGENTS.md URL only, not a re-typed brief.
- **Level shape (Alexander playtest Dec 27, 2026):** levels are linear one-way paths toward the end like Gauntlet, winding corridors/rooms/branches that rejoin. Never a square box arena you walk across. Forsaken L1 square box rejected.
- **Beta v0.5.9 playtest scores (Alexander Dec 27, 2026):** character models 4/10, movement sluggish, mouse cursor locked while firing, level too square/box. All below 9/10 gate, redo.

## Variant builds (Alexander Dec 27 2026)
Keep other AIs building assets/levels/textures/Blender assets/enemies continuously. Build same level multiple times (variants) so Alexander can pick best.

## Enemies procedural (Alexander Dec 27 2026)
Huge amount of enemies. Procedurally generate variants so unique/customized, less repetitive.

## Hub scale (Alexander Dec 27 2026 beta)
Hub 4x bigger, currently clustered, pathways don't make sense.

## World scale (Alexander Dec 27 2026)
Individual worlds/maps 4x, 6x, or 8x bigger than Gauntlet Dark Legacy originals. Reference photos/maps of originals. 2026, 30 years ahead, must do 30 years better.

- **Scale (Alexander Dec 27, 2026 night): hub 4x bigger, clustered pathways must make sense; worlds/maps 4-8x bigger than Dark Legacy originals, reference original maps for layout scale. Huge procedural enemies, variant levels. NOT in v0.6.1 (linear L1 + mouse/movement fix); next major rebuild v0.7.0 hub/world scale-up.**

## Visual target (Alexander Dec 27 2026)
Elden Ring transformed into Gauntlet Dark Legacy. PS5 graphics, 2026 rendering/view distance/texture detail, modern game refreshing old idea.

## Spawners variety (Alexander Dec 27 2026)
Well over 1000 different spawner kinds, procedural. Tombstone, garbage can, mailbox examples. Never all same.

## v0.6.1 playtest (Alexander Dec 27 2026)
Mouse aiming works correctly. Enemies wander through walls - bug, fix collision/nav.

## Attacks (Alexander Dec 27 2026)
Not all ranged. Jester throws bombs. Dwarf hammer swing, Knight sword swing melee. Sorceress, Jester, Archer ranged.

## Deadline (Alexander Dec 27 2026 11pm)
Keep generating enemies spawners worlds, orchestrate Horsemen, finalized game by Dec 29 3AM, about one day left.

## Sellable fantasy + variants (Alexander Dec 27 2026)
Fantasy magic bombs unrealistic ok, not 1:1 realistic, must look sellable. Not Bubble Minecraft. All characters male and female variants.

## Turnaround proof renders (Dec 27 2026 night)
Playtest v0.6.1 closed on Randy, count verified 0. Gemini build_dwarf_archer_turnaround.py still only in Gemini chat, pull pending. Fallback v2 builder run single Blender on Randy: Dwarf/Archer front/side/back/hero in blender/renders-turnaround-proof/, EXIT=0, counts 0 after. Honest ~5.5/5, below 9/10 gate, Alexander score pending.

## Scores Dec 27 2026
Dwarf render 4/10 Archer 4/10 bubbly. Skeleton better than render.
Beard floating fix
Callouts Jester Down the hatch

## Randy pileup — Dec 28, 2026 12:02 AM PT
Alexander: "You have permission to use the computer. You don't have permission to abuse the computer. There's a difference." One PowerShell at a time, one Unreal/game/Blender instance at a time. Cause: 32 leftover FR one-shot scheduled tasks all triggered Dec 27 23:59 PT, opening ~30 cmd/PowerShell windows plus multiple Unreal/ForbiddenRealms/Blender. All 32 FR tasks stopped and disabled, all those processes killed and verified zero, 21.5 GB RAM free, transfer untouched. Do not re-enable FR tasks; delete/disable one-shot Randy tasks immediately after their run and check for leftovers before any launch.
Hard limit clarified Dec 28, 2026 12:03 AM PT: at most two PowerShells and two game instances total on Randy; more than two instances of anything is fucking up. Default one, two is ceiling.

## v0.7.0 (Dec 28, 2026)
Enemy wall-wandering fixed (lane waypoint nav + swept collision slide + spawn validation), melee/ranged split (Dwarf/Warrior/Knight/Valkyrie melee, Archer/Wizard/Sorceress ranged, Jester bombs), 6 varied spawners (tombstone/mailbox/garbage-can kinds), weakened spawners spawn weaker enemies, announcer needs-health trigger wired (63 WAVs staged on Randy, SoundWave import pending), Share Log clipboard+Downloads. Build/package/test PASS single instance, report unreal/V070-REPORT.md, commit 9f9b92b. Below 9/10 gate, Alexander score pending. Deadline Dec 29 2026 3AM PT.

## v0.7.1 (Dec 28, 2026)
Announcer 63 WAVs imported as SoundWave assets, audio plays (log ANNOUNCER PLAY). De-washed materials/lighting, anti-bubble angular hero + beard rooted, hub colonnade ring. Build/package/test PASS single instance, zero verified, report unreal/V071-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.7.2 (Dec 28, 2026)
Hub promenade ring + grand colonnade + buttresses + 8 realm statues + candle ring + tile grid; male/female variant selectable (V key, all classes, same rig/stats); 12 procedural spawner kinds with kind labels; level density (divider statues/chains/tufts/puddles). Build/package/test PASS single instance, zero verified, report unreal/V072-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.7.3 (Dec 28, 2026)
Mountain Kingdom L1 playable via hub portal, sequential unlock after Forsaken L1 (locked message before), linear snow/rock ascent over proven S-path nav, 6 destroyable weakened spawners no keys, announcer plays, Frost Giant foreshadow statue at exit (not fought), exit returns hub. Build/package/test PASS single instance, zero verified, report unreal/V073-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.7.4 (Dec 28, 2026)
Castle Stronghold L1 playable via hub portal, sequential unlock after Mountain L1 (locked message before), fortress dressing over proven S-path (warm stone, red carpet route, corner towers, portcullis arches, banners, weapon racks), 6 destroyable weakened spawners no keys, announcer plays, Armored Warlord foreshadow statue at exit (not fought), exit returns hub. Build/package/test PASS single instance, zero verified, report unreal/V074-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.7.5 (Dec 28, 2026)
Sky Dominion L1 playable via hub portal, sequential unlock after Castle L1 (locked message before), floating-isle dressing over proven S-path (cloud sea, floating shards, crystal spires, chain arches, vermilion accent), 6 destroyable weakened spawners no keys, announcer plays, Vermilion-Eyes Obsidian Dragon foreshadow statue at exit (not fought), exit returns hub. Build/package/test PASS single instance, zero verified, report unreal/V075-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.7.6 (Dec 28, 2026)
Forest Realm L1 playable via hub portal, sequential unlock after Sky L1 (locked message before), blackwood dressing over proven S-path (giant edge trunks/canopy off lane, root arches, violet mushrooms/runestones/fireflies, violet-heart accent), 6 destroyable weakened spawners no keys, announcer plays, Violet-Heart Blackwood Oak foreshadow statue at exit (not fought), exit returns hub, Desert portal message on clear. Build/package/test PASS single instance, zero verified, report unreal/V076-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.7.7 (Dec 28, 2026)
Desert Lands L1 playable via hub portal, sequential unlock after Forest L1 (locked message before), desert dressing over proven S-path (dune banks, obelisks, cacti, web arches, egg sacs, bones, pyramids, amber accent), 6 destroyable weakened spawners no keys, announcer plays, Spider Queen foreshadow statue at exit (not fought), exit returns hub, Ice portal message on clear. Crash fix: texture cache + master material AddToRoot (stale cache pointer crashed sixth realm build). Build/package/test PASS single instance, zero verified, report unreal/V077-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.7.8 (Dec 28, 2026)
Ice Domain L1 playable via hub portal, sequential unlock after Desert L1 (locked message before), frozen-court dressing over proven S-path (glacial floors/crack inlay, ice banks/spires, frozen court statues, soul crystals, icicle arches, aurora edges, glacial-blue accent), 6 destroyable weakened spawners no keys, announcer plays, Lich King foreshadow statue at exit (not fought; Lich King stays Lich King), exit returns hub, Dream portal message on clear. Build/package/test PASS single instance, zero verified, report unreal/V078-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.7.9 (Dec 28, 2026)
Dream World L1 playable via hub portal, sequential unlock after Ice L1 (locked message before; Dream bridge materializes only after Ice clear, 7-vs-8 bridge count still Alexander pictured decision), split dream/nightmare dressing over proven S-path (indigo-to-purple-red floors, mist banks, floating shards, mirror discs, sleeping statues, thread spools, loom/thread arches, moons), 6 destroyable weakened spawners no keys, announcer plays, Dream Weaver / Nightmare Weaver foreshadow statue at exit (not fought; both names kept, unresolved), exit returns hub, all eight realm L1s now playable in sequence. Build/package/test PASS single instance, zero verified, report unreal/V079-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.8.0 (Dec 28, 2026)
Forsaken Province L2 playable via hub pad 2, sequential unlock after Forsaken L1 (locked message before), harder (8 destroyable weakened spawners HP104 no keys, enemy cap 32, faster spawns, +35% enemy HP), ossuary dressing over proven S-path (skull stacks, hanging cages, ribcage arches, blood banners), announcer plays, Bone King foreshadow statue at exit (not fought), exit returns hub. Bugs fixed in verification: comment swallowed Gens.Add (gens=0 instant exit), test attack loop fired early in L2. Build/package/test PASS single instance, zero verified, report unreal/V080-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.8.1 (Dec 28, 2026)
Mountain Kingdom L2 playable via hub pad 2, sequential unlock after Mountain L1 (locked message before), harder (8 destroyable weakened spawners HP104 no keys, enemy cap 32, faster spawns, +35% enemy HP), storm-summit dressing over proven S-path (avalanche chutes, icefall arches, icicle curtains, frozen cairns), announcer plays, Frost Giant foreshadow statue at exit with ice crown/maul (not fought), exit returns hub. Bugs fixed in verification: header comment swallowed declaration line, ReturnHub ternary paren error rewritten if/else, test attack loop split by level. Build/package/test PASS single instance, zero verified, report unreal/V081-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.8.2 (Dec 28, 2026)
Castle Stronghold L2 playable via hub pad 2, sequential unlock after Castle L1 (locked message before), harder (8 destroyable weakened spawners HP104 no keys, enemy cap 32, faster spawns, +35% enemy HP), inner-keep dressing over proven S-path (armor sentinels, shield displays, black war banners, siege braziers, chandeliers, arrow-slit ember glow, portcullis chains), announcer plays, Armored Warlord foreshadow statue at exit with war crown/banner cape (not fought), exit returns hub. Build/package/test PASS single instance, zero verified, report unreal/V082-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.8.3 (Dec 28, 2026)
Sky Dominion L2 playable via hub pad 2, sequential unlock after Sky L1 (locked message before), harder (8 destroyable weakened spawners HP104 no keys, enemy cap 32, faster spawns, +35% enemy HP), storm-crown dressing over proven S-path (dragon-egg clusters, lightning rods, sky-sail masts, storm arches), announcer plays, Vermilion-Eyes Obsidian Dragon foreshadow statue at exit with raised wings/ember throat (not fought), exit returns hub. Build/package/test PASS single instance, zero verified, report unreal/V083-REPORT.md. Below 9/10 gate, Alexander score pending.

## v0.8.4 (Dec 28, 2026)
Forest Realm L2 playable via hub pad 2, sequential unlock after Forest L1 (locked message before), harder (8 destroyable weakened spawners HP104 no keys, enemy cap 32, faster spawns, +35% enemy HP), heartwood-deep dressing over proven S-path (heart-crystal clusters, heartwood totems, mushroom rings, hanging lanterns, thorn-vine arches), announcer plays, Violet-Heart Blackwood Oak foreshadow statue at exit with root crown/sap veins (not fought), exit returns hub. Build/package/test PASS single instance, zero verified, report unreal/V084-REPORT.md. Alexander scored game graphics 3-4/10 terrible Dec 28 5:55 AM PT; below 9/10 gate, next build visual overhaul v0.9.0, no new level before it.

## v0.9.0 visual overhaul (Dec 28, 2026, LOCAL SOURCE ONLY)
Alexander scored graphics 3-4/10 terrible Dec 28 5:55 AM PT. Randy SSH down (proxy connects, remote closes at key exchange, checked once); v0.8.4 push still pending, v0.9.0 unbuilt/unpictured. Source overhaul: authored-colour materials (killed pale renormalization/emissive wash), glow only on true cores, texture repeat proportional to size, sun/shadow/fog/post grade, dimmed point lights, hero anti-bubble detail, stone path inlays, shoulder dressing scatter, TSR/AO. Report unreal/V090-REPORT.md. When Randy returns: push v0.8.4 (verify public), build/test v0.9.0 single instance, screenshots hub/Forsaken/Forest, Alexander scores. Below 9/10 gate.

## v0.9.0 built (Dec 28, 2026 11:19 PM PT)
Randy returned. v0.8.4 pushed e2ffa4f (public verified), Payhip backups
pushed 7566e39 (private verified). v0.9.0 first compile failed (comments
swallowed two closing braces), fixed, BUILD_EXIT=0, package SUCCESSFUL,
test TEST DONE all completions=1, zero processes verified. Screenshots
unreal/screenshots-v090/ hub/Forsaken L1/Forest L2. Wash fixed, shadows
very dark, hero near-black, glow orbs blown pink. Below 9/10 gate,
Alexander score pending.

## v1.0.0 rebuild (Dec 31, 2026)
Alexander order Dec 31 5:19 PM PT: rebuild entire game, Dark Legacy remade with AI in 2026 visuals/features/storytelling, update git, build game. Visuals: fixed flicker-light override bug (10500 -> 2400±650), capped arch/store/chandelier/spawner lights, glow emissive 0.85->0.55, bloom threshold 1.05->1.60 intensity 0.10, chromatic fringe 0.6->0, exposure bias -0.30->+0.05, sun 3.6/sky fill 0.85, fog 0.0009, metal less black (metallic 0.55), hero dark/skin lightened + attached fill light, Dream boss sign DREAM WEAVER (Vesperine proposal not hardened). Features/story: intro title card, realm bargain story banners, seal shards x/8, hidden rune pickup in each of 13 playable levels x/13 lighting hub rune circle, finale HUD state, save/load progression (Saved/ForbiddenRealmsSave.txt, skipped in test), combo counter + gold bonus, Q block, Shift strong attack, P/Esc pause overlay, debug exposure [4]/zoom [5] sliders, optional key secret door + treasure/rune alcove per level (never gates exit/spawners), distinct per-realm shoulder partitions/alcoves, spawners-left/XP HUD, Jester "Down the hatch" potion/food, announcer "needs help" spam removed. Still primitive-based meshes, S-path nav retained, boss fights/Ares/hell/Diablo/Warlock playable not built, 4P not built. Below 9/10 gate until Alexander scores pictures. Report unreal/V100-REPORT.md. Credits: Legendary Godking author/vision, Clifford coordinator/co-author, Gemini/ChatG/Qwen/Perplexity/Copilot proposal support Dec 31 2026, Alexander score: ___/10.


## v1.1.0 unique route worlds (Dec 31, 2026)
Alexander rejected v1.0.0 look 6:19 PM PT ("still looks like shit") and directed: every world fairly unique, not flat/linear, windy/twisty/up/down/loops, genre feel only, original layouts. Forsaken L1 layout map V1 scored 4/10 6:33 PM PT (better; needs open areas, shortcuts, hidden things, maybe mini-boss); V2 direction applied, V2 score pending. Built: flat S-path core deleted (no black divider/perimeter slabs, no neon stripe, no duplicated floor title); 13 distinct node routes with stepped terraces/rails/arenas (735/1040/1280 discs), 2 gold shortcuts + 1 hidden spur alcove (treasure/potion/key) + mini-boss arena/battle (HP520 L1/680 L2) per level; enemies follow route nodes/height; hero bigger, thin team ring, glow capped/desaturated, Forest violet muted, big flagstones, hub signs shrunk, shadow lift. Build/package/test PASS single instance on Randy (BUILD_EXIT=0, BUILD SUCCESSFUL, all 13 completions=1, save roundtrip PASS, announcer plays, zero processes after, one-shot tasks deleted). Route sweep blocked=1 (dressing on centerline) honest flaw. Still primitive meshes, below 9/10 gate, Alexander v1.1.0 picture score ___/10 blank. Report unreal/V110-REPORT.md, screenshots unreal/screenshots-v110/. Boss turnaround backup: boss-turnarounds/ 10 sheets + 8K JPEGs, Alexander Nebula/Mister Nebula + his Muse producing, Alexander 9/10 Dec 31 2026. Credits: Legendary Godking author/vision, Clifford coordinator/co-author.
