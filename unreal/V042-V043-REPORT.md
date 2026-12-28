# Forbidden Realms v0.4.2 / v0.4.3 hub report Dec 27-28 2026
Alexander Lerbakken author/vision, Clifford coordinator/co-author.

## v0.4.2 collect status: BLOCKED on Randy SSH
- Local `screenshots-v042/fr-01-hub.png` is a partial/corrupt scp copy (670,720 bytes, undecodable). No v0.4.2 log fetched.
- Randy SSH via proxyconnect (`legen@100.75.207.16`) closed repeatedly this run: "Connection closed by UNKNOWN port 65535" on every attempt (12+ tries). Alexander said he reconnected Randy earlier; SSH still not stable from here. Needs Alexander to check Randy/Tailscale/SSH, then rerun fetch.
- v0.4.2 code on disk (spawn in nave, beams Cyl17, fog dark, camera 3400/FOV58) was never pictured/scored. Do not claim it.

## Honest score from v0.4.1 pictures on hand (below 9/10 gate)
- Hub spawn fr-01: 3/10. Opaque blown-white portal sheet fills frame between camera and hero; church/store/bridges not readable.
- Realm circle fr-02-pad: 3.5/10. Circle/bridge structure reads, but teleporter beams are huge white cylinders, sky is blue daytime (not space-time continuum), pads blown mint-white.
- fr-02b-arch: 3/10. Chandelier/brazier orbs blown white balls, altar disc flat tan, vault/columns occlude.
- Structure matches Alexander drawing (oval church, seven bridges, circles, south Ares/Diablo, store) per V041-REPORT; look is primitive/blown. Overall hub 3.5/10, far below gate. Level/twin-stick/spawners verified in v0.4.1 log (TWINSTICK PASS, SPAWNERS DESTROYED attacks=9 keys=0, LEVEL PASSABLE complete=1, TEST DONE deaths=1 complete=1). Center-lane sweep still blocked=1 at X=-150 (unidentified static actor, level still completable).

## v0.4.3 fixes prepared locally, NOT yet built/pictured
Source: `ForbiddenRealmsUE/Source/ForbiddenRealms/FRGame.cpp` VERSION 0.4.3. Run script: `v043-run.ps1` (scheduled-task route, Packaged043, collect-v043).
- Spawn portal: opaque portal sheet removed entirely; thin glow edge/top strips only, opening see-through.
- Beams: teleporter beam Cyl17x380 PC*0.7 -> Cyl9x340 PC*0.38; pad disc/cap dimmed; env pad/soulfire/seal-teal slot glow dimmed.
- Space sky: SkyAtmosphere removed (was blue daytime); sun 2.3 warm -> 1.35 violet-blue; skylight 0.45 -> 0.22 dark purple; fog density 0.0028 -> 0.0016, inscattering near-black; nebula discs smaller/dimmer, realm orbs/stars dimmed.
- Blown orbs: chandelier/brazier/arch/rose/store-sign/stained-glass glow gains roughly halved.
- Camera: arm 3400 -> 3800, pitch -47 -> -52 (less claustrophobic, more hub visible).
- Test shots added with settle time: fr-01-hub (spawn nave), fr-01b-store, fr-02-bridge, fr-02-pad (Forsaken circle), fr-02b-south-rune-circle (south track to Ares 13-rune circle), then level1/twinstick/combat/exit/death/final. Log/debug preserved (F1 debug, Share Log unchanged).
- Brace/paren balance checked locally; compile not verified (needs Randy).

## Next when Randy SSH stable
1. Fetch `collect-v042` screenshots/log first, score v0.4.2 honestly.
2. Sync FRGame.cpp + v043-run.ps1 to Randy, run via scheduled task, fetch collect-v043.
3. Score hub/bridge/platform/store/south rune circle pictures vs 9/10; iterate.
H drive untouched. No Alexander game instances killed.
