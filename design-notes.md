# Forbidden Realms — design notes

Started Dec 26, 2026. Alexander's direction, Clifford building.
Original characters/world inspired by the genre; no copied Dark Legacy assets, names, or designs.

## Core
- Modern graphics, controls, and options; DLSS upscaling on PC (Unreal vertical slice proposed, platform pick pending).
- Four-player co-op dungeon crawler: enemy generators, keys, potions, leveling, loot, bosses, realms.

## Heroes (Alexander, Dec 26, 2026)
Eight classes total (Alexander, Dec 26, 2026): Clifford's main four below, plus the remaining four from the Horsemen — Warrior, Valkyrie, Archer, Knight. Character approval renders come before any other build work; Blender models after he checks off the designs.
Assignments done Dec 26: Gemini = Valkyrie (Alexander: "looks fucking awesome"), ChatG = Archer 9/10 agreed, bowstring defect — Alexander chose the realistic re-render with vertical bow as reference, Grooak = Knight (crimson plume/trim design; render from Grooak description, original in Grok chat), Claude = Warrior spec + render (name Torvek Ashmane proposed, needs approval). Main four (Dwarf/Jester/Wizard/Warlock) liked, dwarf height corrected. All eight concept sheets in renders/; Blender models after final check-off.
GLM fixed Dec 26: signed in LegendaryGodKing / romeawayfromhome@gmail.com, GLM-5.3-Flash, 7 free uses left. Copilot fixed Dec 26 via Gmail account (Microsoft 365 Free); Hotmail password rejected, abandoned per Alexander.
Clifford's main four:
1. **Dwarf** — strength specialist. Magic potions turn nearby junk piles into silver at level 25, gold at level 50.
2. **Jester** — speed/reflex specialist. Magic potions reveal secret-area walls at level 25, destroy them at level 50.
3. **Wizard / Sorceress** — ranged magic, superior magic and magic-potion abilities. Their magic potions cleanse poisoned fruit after level 25 and poisoned meat after level 50 (Alexander reading the reference, Dec 26, 2026).
4. **Warlock** — warrior-style armor/protection specialist (melee + dark magic). Magic potions disable traps at level 25, destroy them at level 50.

## Stats (Alexander, Dec 26, 2026)
Each hero is unmatched in certain areas — magic, strength, speed, armor. Proposed starting spread (1–10), pending his approval:

| Hero | Strength | Speed | Armor | Magic |
|---|---|---|---|---|
| Dwarf | 10 | 4 | 10 | 3 |
| Jester | 5 | 10 | 4 | 6 |
| Wizard | 3 | 6 | 3 | 10 |
| Warlock | 7 | 4 | 10 | 7 |

Stats grow with leveling; class identity stays (Dwarf strongest, Jester fastest, Wizard best magic, Warlock best armor).

## Colors
- Every hero can be recolored in **seven different colors** (Alexander, Dec 26, 2026).
- Proposed seven, pending his pick: red, blue, green, yellow, purple, orange, white.
- Color applies to armor/clothing trim, weapon glow, projectiles, and player marker/HUD so co-op players stay readable.
- Duplicate classes allowed: four players can all pick the same hero (e.g. four Jesters), told apart by color.
- Announcer/HUD callouts use color + class (Alexander, Dec 26, 2026): "Green Jester needs help," "Blue Jester used a potion."

## Class pairings (Alexander dictating reference, Dec 26, 2026)
- Magic: Wizard/Jackal, Sorceress/Medusa.
- Armor: Valkyrie/Falconess, Knight/Unicorn.
- Strength: Warrior/Minotaur, Dwarf/Ogre (confirmed Dec 26: Ogre like the reference). Orcs added as enemies.
- Speed: Archer/Tigress, Jester/Hyena.
- Warlock is the ninth hero: unlockable, earned by beating the main boss but before the finale boss (Alexander, Dec 26).
- Dwarf turnaround scored 10/10 by Alexander.

## Build method (Alexander, Dec 26, 2026)
- Turnaround profiles for every hero: front, side, back — each Horseman does their own hero (Gemini Valkyrie, ChatG Archer, Grooak Knight, Claude Warrior), Clifford does Dwarf/Jester/Wizard/Warlock.
- Characters built on skeletal bones (armature/rig) with the mesh wrapped/skinned around them, modern-game style — rig first, skin weights, then animation. No static statues.

## Reference mechanics (Wikipedia, read Dec 26, 2026)
Source: https://en.wikipedia.org/wiki/Gauntlet_Dark_Legacy — used as a mechanics reference only; our names, art, and world are original.
- Quick weak attack + slow strong attack; melee combos from sequencing them.
- Turbo gauge refills over time; turbo attacks pierce enemies/walls; two adjacent players can combine turbo attacks.
- Blocking, charging (lance-like, blocks, costs turbo), strafing while firing.
- Enemies spawn from generators; weakened generators spawn weaker enemies; destroy the generator to stop the flow.
- Side paths hide treasure, boss-weakening legendary weapons, and progression collectibles; food heals by type; treasure buys shop items.
- Stat effects: magic = potion range/damage, strength = attack damage, speed = move/attack speed, armor = durability.
- Progression shape: hub tower, eight realms with bosses, collectibles unlock later worlds, then temple/underworld/battlefield finale.

## Reference scope (researched Dec 26, 2026)
- Dark Legacy has eight main realms, plus a hub tower and endgame areas (temple, underworld, battlefield).
- Our game uses original realm names/designs at a similar scope, built realm by realm after a vertical slice.

## Build standard
- Log + debug section in every build, version bump every update (standing rule).
- Private until verified working; public only on Alexander's word.

## Realm bosses (brainstorm, Dec 26 2026)
- Desert Lands: Spider Queen (Alexander)
- Ice Domain: Lich King (Alexander, corrected from Lich Queen)
- Dream World: Dream Weaver / Nightmare Weaver (Alexander, name undecided)
- Clifford pitches pending check-off: Forsaken Province bone king, Mountain Kingdom frost giant, Castle Stronghold armored warlord, Sky Dominion thunder drake, Forest Realm corrupted treant.
- Secret partners rendered Dec 26: Jackal, Medusa, Tigress (Clifford version 8/10 chosen over ChatG 6/10; ChatG redo saved backup), Hyena, Falconess, Minotaur, Ogre, Unicorn. Grooak hit image generation limit after Unicorn.
- Finale boss: Diablo, literally the devil (Alexander, Dec 26 2026). Original devil design; final in-game name pending his check-off.
- Alexander personal perspective noted Dec 26 2026: gender-swapping established characters is not cool in his book; keep character genders as he sets them.
- Main boss: the Fallen Angel Ares (Alexander, Dec 26 2026). Beating Ares unlocks the Warlock; Diablo is the finale after him.
- Boss roster approved Dec 26 2026: Forsaken Province bone king, Mountain Kingdom frost giant, Castle Stronghold armored warlord, Sky Dominion dragon (Alexander replaced thunder drake), Forest Realm corrupted treant, Desert Lands Spider Queen, Ice Domain Lich King, Dream World Dream/Nightmare Weaver, main boss Fallen Angel Ares, finale Diablo the devil.
- Sky Dominion dragon needs a cool name in the Red-Eyes/Blue-Eyes style (Alexander reference, Yu-Gi-Oh); candidates pitched Dec 26 2026 pending his pick.
- Sky Dominion dragon name approved Dec 26 2026: Vermilion-Eyes Obsidian Dragon.

## Boss renders Dec 26 2026
- Diablo finale boss: Alexander 10/10, "exactly what I was looking for... hardest boss you'll ever meet."
- Forest boss locked: Violet-Heart Blackwood Oak (Alexander picked first). Claude names liked: Hrodmar Summit Warden, Aurex Mordane Gilded Tyrant, Vesperine the Weaver, Morwood Rotheart (superseded by Violet-Heart name).
- ChatG out of images until Dec 27 22:25 PT; Grooak image limit hit. Widget Polaroid no-image badge added between timer and stoplight, single diagonal, no X.

## Plot — Forbidden Realms (Clifford rewrite, Dec 26 2026, pending Alexander approval)
Eight realms were once one kingdom, held together by the Concord of Eight Seals. Diablo, the devil, could not break the seals from outside — so he made bargains. Each realm's guardian was offered exactly what they wanted most: endless war for Ares, a kingdom that never falls for the Bone King, a pass no army could cross, a sky no rival could claim, a forest that would never be cut, a desert of endless prey, an ice throne that never melts, dreams that never end. Each took the deal. Each seal broke from the inside, and each realm twisted around its guardian's bargain — that is why the realms are what they are, and why every boss is a prisoner of the thing they asked for.
The heroes are not chosen ones. They are the last free fighters of the eight realms — Dwarf, Jester, Wizard, Sorceress, Warrior, Valkyrie, Archer, Knight — pulled through the last unbroken portal into the hub tower when their homes fell. Their secret partners are realm natives who refused the bargains. To reach Diablo, the heroes must break each guardian's bargain by defeating them, recover the eight seal shards, and face Ares, who guards the gate because his bargain was the first and the strongest. Beating Ares frees the Warlock, the ninth hero, who was sealed inside Ares's breastplate seal. Then the gate opens on Diablo himself — and the final fight is not for a kingdom, it is to tear up every contract at once.

## Intro monologue — forced dialogue during load into main menu (Alexander approved Dec 26 2026)
"In an age before memory, the eight realms were one kingdom, bound by eight seals. Diablo could not break them from without, so he whispered bargains within. To Ares he gave endless war, to the Bone King a kingdom that never falls, to the others a pass uncrossed, a sky unclaimed, a forest uncut, prey without end, an ice throne that never melts, dreams that never end. Each guardian took the gift and shattered its seal from within, and the world twisted around their greed. Now the last free fighters of those realms are dragged through the final portal, not chosen, just left. Their secret kin who refused the deals stand with them. Break the guardians, gather the shards, strike down Ares at the gate and free the Warlock from his breastplate, then face Diablo himself, and shatter every contract at once. No one has dared until now."
Plays as forced dialogue on intro screen while game loads into main menu, like last project.
- Dec 26 23:08 PT: Alexander blanket approval next two days, all Horsemen help Blender/rendering/ideas, use as much as wanted.
- First realm vertical slice: Forsaken Province (Alexander tap).
- ALL characters skeleton-first, mesh wrapped/skinned, ragdoll physics on death, animate skeleton not every mesh move (Alexander Dec 26 23:08 PT).
- World Hub pathways: each realm path shows 7 levels then boss fight (Alexander Dec 26 23:18 PT, Gauntlet structure). Hub references staged references/hub-ref-1.jpg, hub-ref-2.jpg, mood only, upgraded original.
- Finale ONE lane: 2 levels, then Ares, then 2 levels, then Diablo (Alexander Dec 26 23:20 PT). Hub = 8 realm lanes (5 pads+boss) + 1 finale lane.
- Alexander Dec 26 23:21 PT: Forbidden Realms is Dark Legacy feel remade 2026, original, no ripped assets/code/copyright, doing better. Hub finale lane approved as main hub level.
- Why: sequel Dark Sorrows lost the magic chasing new gamer style, nobody wanted it (Alexander Dec 26 23:25 PT). Forbidden Realms keeps original magic.
- Backup: private GitHub repo `romeawayfromhome-rgb/the-legacy-remastered` (Clifford's account; Alexander's own GitHub is Legendary Godking), created Dec 26 2026 at Alexander's direction, reference renders included. Keep backing up there; verify private before every push.
- Swarm order Dec 26 2026: all Horsemen loaded with realm ideas — maps, secrets, Easter eggs for every realm; Alexander: burn whatever tokens it takes, keep everyone working.
- World Hub liked Dec 26 2026: glowing-circle pathways to each boss door (realm lanes of level pads then boss; exact pad count per realm to confirm — Alexander was unsure 7 vs 5, reference structure is 4–5 levels then boss). Finale is ONE lane: 2 levels → Ares → 2 levels → Diablo. This is the main hub level.
- Alexander has beaten Gauntlet Dark Legacy three times (Dec 26 2026) and offered Clifford a full day playing it on one of his computers to learn the feel; build to his hands-on knowledge, not screenshots alone.
- Gemini note Dec 26 2026: only AI Alexander pays for; most tokens, but that night slow/unresponsive — he expects fastest/most responsive from the paid one.
- CORRECTION Alexander Dec 26 23:33 PT: Forbidden Realms is UNREAL ENGINE, not browser game. Browser builds are prototype only. Real build on Randy Unreal.
- Quality target PS5 game, not PS2/browser (Alexander Dec 26 23:34 PT).
Runes hidden levels open gate Ares then Diablo
Collect all 13 runes
Hub circle 13 runes entrance Ares sector
Hub gated portals sequential unlock, 13 runes -> Ares -> secret Warlock -> 2 hell levels -> Diablo
