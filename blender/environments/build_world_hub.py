"""
Forbidden Realms - World Hub environment skin pass.
Version: ENV_SKIN 0.1.0 (Dec 27, 2026)

Author/vision: Alexander Lerbakken (Legendary Godking)
Coordinator/co-author: Clifford
Producing AI: Clifford (subagent, script/prep round - NOT rendered yet)
Score: unrendered, below the 9/10 gate until run on Randy + scored.

Canon (AGENTS.md): circular seal platform, EIGHT realm lanes each with
5 glowing level pads then a boss arch/portal, ONE finale lane:
2 levels -> Ares -> 2 levels -> Diablo. Realm order: Forsaken Province,
Mountain Kingdom, Castle Stronghold, Sky Dominion, Forest Realm,
Desert Lands, Ice Domain, Dream World.

Concept refs matched:
  renders/media-generation-original-modern-co-op-dungeon-0-222e63d2-*.webp
  (approved hub: central seal circle, colour-coded lanes, warm braziers,
   finale gate) + references/hub-ref-1.jpg / hub-ref-2.jpg (mood only -
   glowing pads, seal lines, braziers; upgraded original, nothing copied)

Colour differentiation is the whole point: warm hub stone + gold + teal
seal at centre, then ONE saturated hue per lane (pad glow, arch portal,
floor tint, banner) so a player reads their realm from across the hub.

Run on Randy (Blender 4.x):
  blender --background --python build_world_hub.py -- ^
      --out export_out --render
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402,F401
import fr_env_common as C  # noqa: E402
from build_forsaken_province_l1 import brazier as _forsaken_brazier  # noqa: E402

TAG = "world_hub"
RNG = random.Random(C.DEBUG["seed"] + 7)

# Lane geometry (metres). Centre platform r=11; lanes run outward.
PLATFORM_R = 11.0
PAD_R = 1.55
PAD_SPACING = 4.6
LANE_START = 13.5          # first pad centre distance from hub centre
LANE_WIDTH = 6.4


# --------------------------------------------------------------------------
# SET PIECES
# --------------------------------------------------------------------------
def seal_platform(mats, coll, log):
    """Tiered circular seal platform: warm flagstone tiers, gold trim
    rings, teal seal inlay (concentric rings + 8 spokes + rune ticks),
    8 seal-shard pedestals, central obelisk plinth, rim braziers sockets."""
    parts = []
    C.cyl(parts, mats["stone_wall"], (0, 0, 0.35), PLATFORM_R + 1.6, 0.7,
          vertices=48)
    C.cyl(parts, mats["flagstone"], (0, 0, 0.85), PLATFORM_R, 0.35,
          vertices=48)
    C.cyl(parts, mats["flagstone"], (0, 0, 1.1), 7.6, 0.2, vertices=48)
    C.cyl(parts, mats["stone_trim"], (0, 0, 1.28), 4.6, 0.18, vertices=40)
    # Gold + teal inlay rings lying in the floor.
    for radius, mat, tube in ((10.4, mats["gold"], 0.09),
                              (7.35, mats["seal"], 0.07),
                              (5.6, mats["seal"], 0.055),
                              (3.1, mats["gold"], 0.07),
                              (2.2, mats["seal"], 0.06)):
        C.torus(parts, mat, (0, 0, 1.06 if radius > 8 else 1.24),
                radius, tube, major_seg=64, minor_seg=8)
    # Eight seal spokes pointing down each realm lane + rune ticks.
    for i in range(8):
        ang = lane_angle(i)
        mid_r = 6.4
        C.box(parts, mats["seal"],
              (mid_r * math.cos(ang), mid_r * math.sin(ang), 1.13),
              (5.6, 0.22, 0.06), rot=(0, 0, ang))
    C.rune_ring(parts, mats["seal"], 6.45, 1.26, 40, tick_len=0.4)
    C.rune_ring(parts, mats["gold"], 9.55, 1.08, 48, tick_len=0.34,
                phase=math.pi / 48)
    # Central plinth + floating-look seal obelisk (static mesh; Unreal
    # animates bob/rotate - noted in spec).
    C.cyl(parts, mats["stone_trim"], (0, 0, 1.55), 1.7, 0.4, vertices=8)
    C.cyl(parts, mats["gold"], (0, 0, 1.82), 1.35, 0.14, vertices=8)
    C.cone(parts, mats["seal"], (0, 0, 3.15), 0.62, 0.05, 2.1, vertices=6)
    C.cone(parts, mats["seal"], (0, 0, 2.35), 0.05, 0.5, 0.7, vertices=6)
    C.torus(parts, mats["gold"], (0, 0, 2.95), 1.05, 0.06, major_seg=36)
    parts[-1].rotation_euler = (math.radians(72), 0, math.radians(20))
    # Eight seal-shard pedestals, one per realm, shard in lane colour.
    for i, (key, _n, _h, _d, _t) in enumerate(C.REALMS):
        ang = lane_angle(i)
        x, y = 8.9 * math.cos(ang), 8.9 * math.sin(ang)
        C.box(parts, mats["stone_trim"], (x, y, 1.55), (0.85, 0.85, 1.05),
              rot=(0, 0, ang))
        C.box(parts, mats["gold"], (x, y, 2.14), (0.95, 0.95, 0.12),
              rot=(0, 0, ang))
        C.cone(parts, mats["pad_" + key], (x, y, 2.75), 0.3, 0.02, 1.05,
               vertices=6)
    # Rim curb blocks with gaps where lanes leave the platform.
    for i in range(72):
        ang = 2 * math.pi * i / 72
        if any(abs(_ang_diff(ang, lane_angle(k))) < 0.30 for k in range(8)):
            continue
        if abs(_ang_diff(ang, math.pi / 2)) < 0.34:
            continue
        C.box(parts, mats["stone_trim"],
              ((PLATFORM_R - 0.25) * math.cos(ang),
               (PLATFORM_R - 0.25) * math.sin(ang), 1.3),
              (0.95, 0.45, 0.55), rot=(0, 0, ang + math.pi / 2))
    return C.join_parts(parts, "SM_FR_Hub_SealPlatform_Center",
                        coll, log, bevel=True)


def lane_angle(index):
    """Finale lane owns due north (+Y). Eight realm lanes fill the rest
    of the circle evenly, Forsaken first clockwise from north-west."""
    return math.radians(90 + 40 + index * 40)  # 130,170,...,410->50 deg


def _ang_diff(a, b):
    d = (a - b) % (2 * math.pi)
    return d - 2 * math.pi if d > math.pi else d


def lane_bridge(mats, coll, log, floor_key="flagstone",
                name="SM_FR_Hub_LaneBridge"):
    """One lane segment (4.6 m, pad-to-pad pitch): tinted flagstone deck,
    gold edge strips, side curbs, under-arch supports, brazier sockets.
    Floor tint material is swapped per realm in the assembly copies by
    using the per-realm variants built below."""
    parts = []
    L, W = PAD_SPACING, LANE_WIDTH
    C.box(parts, mats[floor_key], (0, 0, 0.55), (L, W, 0.5))
    C.box(parts, mats["stone_wall"], (0, 0, 0.18), (L, W - 0.7, 0.36))
    for sgn in (-1, 1):
        C.box(parts, mats["gold"], (0, sgn * (W / 2 - 0.32), 0.84),
              (L, 0.16, 0.08))
        C.box(parts, mats["stone_trim"], (0, sgn * (W / 2 - 0.22), 1.05),
              (L, 0.44, 0.5))
        for sx in (-L / 2 + 0.45, L / 2 - 0.45):
            C.box(parts, mats["stone_trim"], (sx, sgn * (W / 2 - 0.22),
                                              1.5), (0.55, 0.55, 0.45))
            C.sphere(parts, mats["gold"], (sx, sgn * (W / 2 - 0.22), 1.85),
                     0.16, segments=12)
        # Under-arch: pier + diagonal brace (floating-island read).
        C.box(parts, mats["stone_wall"], (0, sgn * (W / 2 - 0.7), -1.15),
              (0.8, 0.8, 2.3))
        C.tube_between(parts, mats["stone_trim"],
                       (0, sgn * (W / 2 - 0.7), -2.1),
                       (0, sgn * (W / 2 - 2.0), 0.15), 0.24, 0.24,
                       vertices=8)
    # Deck detail: centre seam + worn cross joints.
    C.box(parts, mats["gold"], (0, 0, 0.82), (L, 0.12, 0.05))
    for sx in (-L / 4, L / 4):
        C.box(parts, mats["stone_trim"], (sx, 0, 0.81), (0.14, W - 1.2,
                                                           0.05))
    return C.join_parts(parts, name, coll, log, bevel=True)


def level_pad(mats, coll, log, realm_key):
    """Glowing level pad in the realm hue: stone ring, emissive disc,
    rune ticks, gold rim. One mesh per realm (material is the identity)."""
    parts = []
    C.cyl(parts, mats["stone_trim"], (0, 0, 0.86), PAD_R + 0.42, 0.22,
          vertices=36)
    C.cyl(parts, mats["stone_wall"], (0, 0, 0.97), PAD_R + 0.18, 0.16,
          vertices=36)
    C.cyl(parts, mats["pad_" + realm_key], (0, 0, 1.04), PAD_R, 0.1,
          vertices=36)
    C.torus(parts, mats["gold"], (0, 0, 1.08), PAD_R + 0.05, 0.055,
            major_seg=44, minor_seg=8)
    C.torus(parts, mats["pad_" + realm_key], (0, 0, 1.1), PAD_R * 0.62,
            0.045, major_seg=36, minor_seg=8)
    C.rune_ring(parts, mats["pad_" + realm_key], PAD_R * 0.82, 1.11, 16,
                tick_len=0.3, tick_w=0.08, tick_h=0.045)
    C.cone(parts, mats["pad_" + realm_key], (0, 0, 1.32), 0.3, 0.02, 0.5,
           vertices=6)
    return C.join_parts(parts, "SM_FR_Hub_LevelPad_" + realm_key,
                        coll, log, bevel=True)


def boss_arch(mats, coll, log, realm_key, scale_name=""):
    """Boss arch/portal at a lane end: twin pylons, pointed arch, portal
    disc in realm hue, banners, braziers. Faces -X (back down the lane)
    when placed with rotation = lane angle."""
    parts = []
    pad_mat = mats["pad_" + realm_key]
    for sgn in (-1, 1):
        y = sgn * 2.55
        C.box(parts, mats["stone_wall"], (0, y, 2.6), (1.15, 1.15, 5.2))
        C.box(parts, mats["stone_trim"], (0, y, 0.45), (1.55, 1.55, 0.9))
        C.box(parts, mats["gold"], (0, y, 4.55), (1.3, 1.3, 0.22))
        C.cone(parts, mats["stone_trim"], (0, y, 5.95), 0.62, 0.03, 1.55,
               vertices=8)
        C.sphere(parts, pad_mat, (0, y, 6.85), 0.17, segments=12)
        C.box(parts, mats["cloth"], (-0.68, y, 3.3), (0.07, 0.85, 2.1))
        C.torus(parts, pad_mat, (-0.74, y, 3.75), 0.26, 0.035,
                rot=(0, math.pi / 2, 0), major_seg=24)
        # Vertical glow strip up the pylon face.
        C.box(parts, pad_mat, (-0.6, y, 2.5), (0.06, 0.18, 3.6))
    # Pointed arch beam between pylons (tube segments in the YZ plane).
    prof = C.pointed_arch_profile(2.55, 4.9, 6.6, steps=10)
    arch = sorted([p for p in prof if p[1] >= 4.9], key=lambda p: p[0])
    for a, b in zip(arch, arch[1:]):
        C.tube_between(parts, mats["stone_trim"], (0, a[0], a[1]),
                       (0, b[0], b[1]), 0.34, 0.34, vertices=10)
        C.tube_between(parts, pad_mat, (-0.3, a[0], a[1] - 0.28),
                       (-0.3, b[0], b[1] - 0.28), 0.07, 0.07, vertices=8)
    # Portal disc + swirl rings inside the arch.
    C.cyl(parts, pad_mat, (0.25, 0, 2.9), 2.05, 0.09, vertices=40,
          rot=(0, math.pi / 2, 0))
    for r in (1.55, 1.0, 0.5):
        C.torus(parts, pad_mat, (-0.05, 0, 2.9), r, 0.045,
                rot=(0, math.pi / 2, 0), major_seg=40)
    C.box(parts, mats["flagstone"], (0, 0, 0.4), (2.6, 6.6, 0.8))
    C.rune_ring(parts, pad_mat, 2.45, 0.84, 20, tick_len=0.36)
    return C.join_parts(parts, "SM_FR_Hub_BossArch_" + realm_key
                        + scale_name, coll, log, bevel=True)


def finale_gate(mats, coll, log, who):
    """Ares gate / Diablo gate: oversized obsidian arch, curved horns,
    lava cracks, ember portal. Diablo is the bigger, redder of the two."""
    parts = []
    big = 1.35 if who == "Diablo" else 1.0
    pad_mat = mats["pad_" + who]
    for sgn in (-1, 1):
        y = sgn * 3.1 * big
        C.box(parts, mats["obsidian"], (0, y, 3.4 * big),
              (1.5 * big, 1.5 * big, 6.8 * big))
        C.box(parts, mats["obsidian"], (0, y, 0.5), (2.0 * big, 2.0 * big,
                                                     1.0))
        # Curved horn: three tapering segments sweeping up/out.
        pts = [(0, y, 6.6 * big), (0, y + sgn * 1.1 * big, 8.0 * big),
               (0, y + sgn * 1.7 * big, 9.6 * big),
               (0, y + sgn * 1.55 * big, 11.0 * big)]
        for a, b in zip(pts, pts[1:]):
            C.tube_between(parts, mats["obsidian"], a, b, 0.42 * big,
                           0.16 * big, vertices=10)
        C.box(parts, mats["lava"], (-0.78 * big, y, 3.2 * big),
              (0.07, 0.2, 4.6 * big))
        C.sphere(parts, pad_mat, (0, y, 7.05 * big), 0.24 * big,
                 segments=12)
    prof = C.pointed_arch_profile(3.1 * big, 6.2 * big, 8.6 * big,
                                  steps=10)
    arch = sorted([p for p in prof if p[1] >= 6.2 * big],
                  key=lambda p: p[0])
    for a, b in zip(arch, arch[1:]):
        C.tube_between(parts, mats["obsidian"], (0, a[0], a[1]),
                       (0, b[0], b[1]), 0.5 * big, 0.5 * big, vertices=10)
        C.tube_between(parts, mats["lava"], (-0.42 * big, a[0], a[1] - 0.4),
                       (-0.42 * big, b[0], b[1] - 0.4), 0.08, 0.08,
                       vertices=8)
    C.cyl(parts, pad_mat, (0.3, 0, 3.6 * big), 2.6 * big, 0.1,
          vertices=44, rot=(0, math.pi / 2, 0))
    for r in (1.95, 1.25, 0.6):
        C.torus(parts, mats["lava"], (-0.05, 0, 3.6 * big), r * big,
                0.055, rot=(0, math.pi / 2, 0), major_seg=44)
    C.box(parts, mats["floor_Finale"], (0, 0, 0.4),
          (3.2 * big, 8.2 * big, 0.8))
    # Lava crack strips across the threshold.
    for i in range(6):
        C.box(parts, mats["lava"],
              (RNG.uniform(-1.2, 1.2) * big, RNG.uniform(-3, 3) * big,
               0.83), (RNG.uniform(0.8, 1.8), 0.09, 0.05),
              rot=(0, 0, RNG.uniform(0, math.pi)))
    return C.join_parts(parts, "SM_FR_Finale_Gate_" + who, coll, log,
                        bevel=True)


def realm_accent(mats, coll, log, realm_key):
    """Small silhouette prop per lane so realms differ by SHAPE too, not
    colour alone: ice crystals, desert rocks, forest stump+moss, etc."""
    parts = []
    # Floating-islet rock under every accent (hub is a sky platform).
    C.cone(parts, mats["stone_wall"], (0, 0, -0.75), 0.95, 0.08, 1.6,
           vertices=9)
    parts[-1].rotation_euler = (math.pi, 0, 0)
    if realm_key in ("Ice", "Mountain", "Sky"):
        mat = mats["crystal_ice"] if realm_key != "Sky" \
            else mats["pad_Sky"]
        for i in range(5):
            ang = RNG.uniform(0, 2 * math.pi)
            dist = RNG.uniform(0.1, 0.55)
            C.cone(parts, mat, (dist * math.cos(ang), dist * math.sin(ang),
                                RNG.uniform(0.5, 1.0)),
                   RNG.uniform(0.16, 0.3), 0.01, RNG.uniform(1.0, 2.1),
                   vertices=6,
                   rot=(RNG.uniform(-0.25, 0.25), RNG.uniform(-0.25, 0.25),
                        0))
        C.cyl(parts, mats["stone_trim"], (0, 0, 0.18), 0.85, 0.36,
              vertices=10)
    elif realm_key in ("Desert", "Castle"):
        C.scatter_rocks(parts, mats["stone_trim"], RNG, (0, 0), 0.8, 9,
                        size=0.34, z_base=0.1)
        C.box(parts, mats["cloth"], (0, 0, 1.15), (0.08, 0.8, 1.5))
        C.cyl(parts, mats["iron"], (0, 0, 1.1), 0.04, 2.2, vertices=8)
        C.sphere(parts, mats["pad_" + realm_key], (0, 0, 2.3), 0.14,
                 segments=12)
    elif realm_key in ("Forest", "Forsaken"):
        C.cyl(parts, mats["stone_wall"], (0, 0, 0.55), 0.42, 1.1,
              vertices=12, radius_top=0.34)
        for i in range(4):
            ang = i * math.pi / 2 + 0.4
            C.tube_between(parts, mats["stone_wall"], (0, 0, 1.0),
                           (0.75 * math.cos(ang), 0.75 * math.sin(ang),
                            1.75), 0.09, 0.02, vertices=8)
        C.sphere(parts, mats["pad_" + realm_key], (0, 0, 1.35), 0.2,
                 segments=12)
        C.scatter_rocks(parts, mats["stone_trim"], RNG, (0, 0), 0.85, 6,
                        size=0.16)
    else:  # Dream: floating-look violet shards over a plinth
        C.cyl(parts, mats["stone_trim"], (0, 0, 0.3), 0.8, 0.6,
              vertices=8)
        for i in range(6):
            ang = i * math.pi / 3
            C.cone(parts, mats["pad_Dream"],
                   (0.55 * math.cos(ang), 0.55 * math.sin(ang),
                    1.15 + 0.22 * math.sin(i * 2.1)),
                   0.16, 0.01, 0.85, vertices=6,
                   rot=(RNG.uniform(-0.4, 0.4), RNG.uniform(-0.4, 0.4), 0))
    return C.join_parts(parts, "SM_FR_Hub_RealmAccent_" + realm_key,
                        coll, log)


# --------------------------------------------------------------------------
# ASSEMBLY - full hub: centre + 8 lanes x (5 pads + boss arch) + finale
# lane (2 pads -> Ares gate -> 2 pads -> Diablo gate), braziers throughout.
# --------------------------------------------------------------------------
def build_assembly(pieces, mats, coll, log):
    by_name = {o.name: o for o in pieces}
    C.place_copy(by_name["SM_FR_Hub_SealPlatform_Center"], coll, (0, 0, 0))
    brazier = by_name["SM_FR_Hub_Brazier_Warm"]

    # --- Eight realm lanes: 5 pads then boss arch (canon) ---
    for i, (key, display, _h, _d, _t) in enumerate(C.REALMS):
        ang = lane_angle(i)
        direction = (math.cos(ang), math.sin(ang))
        side = (-direction[1], direction[0])
        bridge = by_name["SM_FR_Hub_LaneBridge_" + key]
        for step in range(6):  # 5 pad segments + 1 arch segment
            d = LANE_START + step * PAD_SPACING
            C.place_copy(bridge, coll,
                         (direction[0] * d, direction[1] * d, 0),
                         rot_z=ang)
            if step < 5:
                C.place_copy(by_name["SM_FR_Hub_LevelPad_" + key], coll,
                             (direction[0] * d, direction[1] * d, 0),
                             rot_z=ang)
            for sgn in (-1, 1):  # warm braziers flank every pad
                bx = direction[0] * d + side[0] * sgn * 2.75
                by = direction[1] * d + side[1] * sgn * 2.75
                C.place_copy(brazier, coll, (bx, by, 0.8), scale=0.82)
        arch_d = LANE_START + 5 * PAD_SPACING
        C.place_copy(by_name["SM_FR_Hub_BossArch_" + key], coll,
                     (direction[0] * arch_d, direction[1] * arch_d, 0),
                     rot_z=ang)
        accent_d = LANE_START - 2.6
        for sgn in (-1, 1):
            C.place_copy(
                by_name["SM_FR_Hub_RealmAccent_" + key], coll,
                (direction[0] * accent_d + side[0] * sgn * 4.4,
                 direction[1] * accent_d + side[1] * sgn * 4.4, 0.55),
                rot_z=RNG.uniform(0, 6.28))
        log.line("lane %-22s angle=%5.1f deg pads=5 boss_arch=%s"
                 % (display, math.degrees(ang) % 360, key))

    # --- Finale lane (north): 2 pads -> Ares -> 2 pads -> Diablo ---
    ang = math.pi / 2
    direction = (math.cos(ang), math.sin(ang))
    side = (-direction[1], direction[0])
    bridge = by_name["SM_FR_Hub_LaneBridge_Finale"]
    finale_seq = [("pad", "SM_FR_Hub_LevelPad_Ares"),
                  ("pad", "SM_FR_Hub_LevelPad_Ares"),
                  ("gate", "SM_FR_Finale_Gate_Ares"),
                  ("pad", "SM_FR_Hub_LevelPad_Diablo"),
                  ("pad", "SM_FR_Hub_LevelPad_Diablo"),
                  ("gate", "SM_FR_Finale_Gate_Diablo")]
    for step, (kind, name) in enumerate(finale_seq):
        d = LANE_START + step * (PAD_SPACING + (1.6 if kind == "gate"
                                                else 0))
        C.place_copy(bridge, coll, (direction[0] * d, direction[1] * d, 0),
                     rot_z=ang)
        C.place_copy(by_name[name], coll,
                     (direction[0] * d, direction[1] * d, 0), rot_z=ang)
        for sgn in (-1, 1):
            C.place_copy(brazier, coll,
                         (direction[0] * d + side[0] * sgn * 2.75,
                          direction[1] * d + side[1] * sgn * 2.75, 0.8),
                         scale=0.9)
    log.line("finale lane north: 2 pads -> Ares gate -> 2 pads -> "
             "Diablo gate (canon, one lane only)")
    log.line("assembly: centre seal + 8 lanes x(5 pads+boss arch) + "
             "finale lane, braziers flanking every pad")


def main():
    log = C.BuildLog(TAG)
    out_dir = C.parse_cli(sys.argv, log)
    C.reset_scene(log)
    mats = C.hub_materials()
    log.line("materials: %d named slots" % len(mats))
    modular = C.get_collection("FR_Hub_MODULAR")
    pieces = [seal_platform(mats, modular, log)]
    # Neutral bridge + one tinted bridge per realm + finale (floor tint
    # is half the colour-differentiation read).
    pieces.append(lane_bridge(mats, modular, log))
    for key, _n, _h, _d, _t in C.REALMS:
        pieces.append(lane_bridge(mats, modular, log,
                                  floor_key="floor_" + key,
                                  name="SM_FR_Hub_LaneBridge_" + key))
    pieces.append(lane_bridge(mats, modular, log, floor_key="floor_Finale",
                              name="SM_FR_Hub_LaneBridge_Finale"))
    for key, _n, _h, _d, _t in C.REALMS:
        pieces.append(level_pad(mats, modular, log, key))
    pieces.append(level_pad(mats, modular, log, "Ares"))
    pieces.append(level_pad(mats, modular, log, "Diablo"))
    for key, _n, _h, _d, _t in C.REALMS:
        pieces.append(boss_arch(mats, modular, log, key))
    pieces.append(finale_gate(mats, modular, log, "Ares"))
    pieces.append(finale_gate(mats, modular, log, "Diablo"))
    for key, _n, _h, _d, _t in C.REALMS:
        pieces.append(realm_accent(mats, modular, log, key))
    # Warm hub brazier reuses the Forsaken silhouette, warm palette.
    hub_mats_as_forsaken = dict(mats)
    hub_mats_as_forsaken.update({
        "soulfire": mats["flame"], "bone": mats["stone_trim"],
        "bone_aged": mats["gold"], "earth": mats["stone_wall"]})
    pieces.append(_forsaken_brazier(
        hub_mats_as_forsaken, modular, log,
        name="SM_FR_Hub_Brazier_Warm", flame_key="soulfire",
        stone_key="stone_trim", accent_key="bone_aged"))
    pieces = [p for p in pieces if p]
    x = 0.0
    for piece in pieces:
        piece.location = (x, -55.0, 0)
        x += 10.0
    if C.DEBUG["build_assembly"]:
        build_assembly(pieces, mats, C.get_collection("FR_Hub_ASSEMBLY"),
                       log)
    C.export_pieces(pieces, out_dir, TAG, log)
    C.setup_preview(
        log, cam_loc=(34, -42, 30), cam_target=(0, 6, 0),
        sun_colour=(1.0, 0.88, 0.72, 1.0), sun_energy=2.2,
        world_hex="#2A3644",
        points=[((0, 0, 6), C.PALETTE["seal_teal"], 900),
                ((0, 30, 6), C.FINALE["diablo_hue"], 700)])
    C.render_preview(out_dir, TAG, log)
    log.line("DONE %d modular pieces. Unrendered pieces are BELOW the "
             "9/10 gate until Alexander scores a Randy render."
             % len(pieces))
    log.save(out_dir)


if __name__ == "__main__":
    main()
