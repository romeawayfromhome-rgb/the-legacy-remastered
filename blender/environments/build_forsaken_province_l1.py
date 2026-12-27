"""
Forbidden Realms - Forsaken Province L1 environment skin pass.
Version: ENV_SKIN 0.1.0 (Dec 27, 2026)

Author/vision: Alexander Lerbakken (Legendary Godking)
Coordinator/co-author: Clifford
Producing AI: Clifford (subagent, script/prep round - NOT rendered yet)
Score: unrendered, below the 9/10 gate until run on Randy + scored.

Concept refs matched:
  renders/media-generation-environment-concept-sheet-orig-0-c8f4ae63-*.webp
  (gothic cathedral nave, bone throne, soul-green braziers/portals,
   wet cracked flagstones, graveyard, dead trees, teal night fog)

Run on Randy (Blender 4.x):
  blender --background --python build_forsaken_province_l1.py -- ^
      --out export_out --render

Outputs: modular FBX per piece + .blend + log (+ preview PNG with --render)
under --out. Pieces sit in a labelled grid in collection
FR_Forsaken_MODULAR; a nave preview layout lives in FR_Forsaken_ASSEMBLY
(linked copies, never exported). All pivots at base centre, metres.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import fr_env_common as C  # noqa: E402

TAG = "forsaken_province_l1"
RNG = random.Random(C.DEBUG["seed"])


# --------------------------------------------------------------------------
# SET PIECES - each returns one joined modular mesh built around origin.
# --------------------------------------------------------------------------
def flagstone_floor(mats, coll, log, size=4.0, tiles=8):
    """4x4 m wet flagstone slab: individual tiles with seams, height
    jitter, inlaid crack lines and moss patches. Tiles the nave floor."""
    parts = []
    step = size / tiles
    for ix in range(tiles):
        for iy in range(tiles):
            x = -size / 2 + step * (ix + 0.5) + RNG.uniform(-0.012, 0.012)
            y = -size / 2 + step * (iy + 0.5) + RNG.uniform(-0.012, 0.012)
            h = 0.14 + RNG.uniform(-0.018, 0.018)
            mat = mats["flagstone"] if (ix + iy) % 2 == 0 \
                else mats["flagstone_alt"]
            C.box(parts, mat, (x, y, h / 2),
                  (step - 0.035, step - 0.035, h),
                  rot=(RNG.uniform(-0.006, 0.006),
                       RNG.uniform(-0.006, 0.006), 0))
            if RNG.random() < 0.30:  # inlaid crack: thin dark jagged line
                ang = RNG.uniform(0, math.pi)
                for seg in range(3):
                    t = (seg - 1) * step * 0.28
                    C.box(parts, mats["earth"],
                          (x + t * math.cos(ang), y + t * math.sin(ang),
                           h + 0.004),
                          (step * 0.30, 0.022, 0.012),
                          rot=(0, 0, ang + RNG.uniform(-0.5, 0.5)))
            if RNG.random() < 0.22:  # moss creeping from a seam
                C.sphere(parts, mats["moss"],
                         (x + RNG.uniform(-0.15, 0.15),
                          y + RNG.uniform(-0.15, 0.15), h + 0.01),
                         RNG.uniform(0.09, 0.17), scale=(1, 1, 0.22),
                         segments=12)
    C.box(parts, mats["earth"], (0, 0, 0.03), (size, size, 0.06))
    return C.join_parts(parts, "SM_FR_Forsaken_FlagstoneFloor_4x4",
                        coll, log, bevel=True)


def _ashlar_courses(parts, mats, width, height, y_face, skip=None):
    """Protruding stone block courses on a wall face - real relief, not
    just texture. skip=(x0,x1,z0,z1) leaves a window opening clear."""
    row_h, block_w = 0.55, 1.05
    rows = int(height / row_h)
    for r in range(rows):
        z = row_h * (r + 0.5)
        offset = (block_w / 2) if r % 2 else 0.0
        x = -width / 2 - offset
        while x < width / 2:
            cx = x + block_w / 2
            if skip and skip[0] < cx < skip[1] and skip[2] < z < skip[3]:
                x += block_w
                continue
            depth = 0.06 + RNG.uniform(0, 0.035)
            C.box(parts, mats["stone_trim"] if RNG.random() < 0.3
                  else mats["stone_wall"],
                  (cx, y_face + depth / 2, z),
                  (block_w - 0.05, depth, row_h - 0.05))
            x += block_w


def nave_wall_window(mats, coll, log):
    """6 m wide x 9 m tall gothic nave wall: pointed-arch stained-glass
    window with tracery, buttress, string course, gargoylesque spouts."""
    parts = []
    W, H, T = 6.0, 9.0, 0.7
    win_hw, win_spring, win_apex, sill = 1.05, 5.6, 7.4, 1.6
    # Wall built as segments around the opening (no fragile booleans).
    side_w = (W / 2 - win_hw)
    C.box(parts, mats["stone_wall"], (-win_hw - side_w / 2, 0, H / 2),
          (side_w, T, H))
    C.box(parts, mats["stone_wall"], (win_hw + side_w / 2, 0, H / 2),
          (side_w, T, H))
    C.box(parts, mats["stone_wall"], (0, 0, sill / 2),
          (win_hw * 2, T, sill))
    C.box(parts, mats["stone_wall"], (0, 0, (H + win_apex) / 2),
          (win_hw * 2, T, H - win_apex))
    # Spandrel wedges either side of the arch curve.
    for sgn in (-1, 1):
        C.box(parts, mats["stone_wall"],
              (sgn * win_hw * 0.82, 0, (win_spring + win_apex) / 2),
              (win_hw * 0.5, T, win_apex - win_spring),
              rot=(0, sgn * 0.32, 0))
    _ashlar_courses(parts, mats, W, H, T / 2,
                    skip=(-win_hw - 0.2, win_hw + 0.2, sill, win_apex))
    # Stained glass (soul-green) + stone tracery mullions + rose circle.
    prof = C.pointed_arch_profile(win_hw, win_spring - sill,
                                  win_apex - sill)
    C.prism(parts, mats["glass"], prof, 0.08, loc=(0, -0.1, sill))
    for mx in (-0.52, 0.0, 0.52):
        C.box(parts, mats["stone_trim"], (mx, 0.02, sill + 2.2),
              (0.11, 0.16, 4.4))
    C.torus(parts, mats["stone_trim"], (0, 0.02, sill + 4.55), 0.42, 0.07,
            rot=(math.pi / 2, 0, 0))
    C.cyl(parts, mats["glass"], (0, -0.05, sill + 4.55), 0.38, 0.06,
          vertices=24, rot=(math.pi / 2, 0, 0))
    C.arch_trim(parts, mats["stone_trim"], win_hw + 0.16, win_spring,
                win_apex + 0.16, T / 2 + 0.05, tube_r=0.11)
    C.arch_trim(parts, mats["bone_aged"], win_hw + 0.34, win_spring,
                win_apex + 0.34, T / 2 + 0.02, tube_r=0.055)
    # Sill, string course, cornice, buttress with setbacks + pinnacle.
    C.box(parts, mats["stone_trim"], (0, T / 2 + 0.08, sill - 0.09),
          (win_hw * 2 + 0.7, 0.34, 0.18))
    C.box(parts, mats["stone_trim"], (0, T / 2 + 0.05, 3.1),
          (W, 0.24, 0.22))
    C.box(parts, mats["stone_trim"], (0, 0.06, H - 0.18), (W + 0.3, T + 0.3, 0.36))
    for sgn in (-1, 1):
        bx = sgn * (W / 2 - 0.45)
        C.box(parts, mats["stone_wall"], (bx, T / 2 + 0.42, 1.5),
              (0.9, 0.85, 3.0))
        C.box(parts, mats["stone_wall"], (bx, T / 2 + 0.3, 4.2),
              (0.8, 0.6, 2.6))
        C.box(parts, mats["stone_trim"], (bx, T / 2 + 0.22, 5.65),
              (0.86, 0.7, 0.3))
        C.cone(parts, mats["stone_trim"], (bx, T / 2 + 0.2, 6.6),
               0.34, 0.02, 1.7, vertices=8)
        C.sphere(parts, mats["bone"], (bx, T / 2 + 0.2, 7.55), 0.13)
        # Gargoyle spout: crouched cone + head sphere, bone-white accent.
        C.cone(parts, mats["stone_trim"], (sgn * 2.1, T / 2 + 0.35, 7.9),
               0.16, 0.05, 0.8, vertices=8, rot=(math.pi / 2.4, 0, 0))
        C.sphere(parts, mats["bone_aged"], (sgn * 2.1, T / 2 + 0.62, 8.05),
                 0.14, scale=(1, 1.25, 0.9))
    # Moss + bone chips at the base, chains either side of the window.
    C.scatter_rocks(parts, mats["moss"], RNG, (0, T / 2 + 0.5), 2.6, 10,
                    size=0.16)
    for sgn in (-1, 1):
        for i in range(9):
            C.torus(parts, mats["iron"],
                    (sgn * (win_hw + 0.55), T / 2 + 0.18, 7.6 - i * 0.34),
                    0.09, 0.028, rot=(0, (i % 2) * math.pi / 2, 0),
                    major_seg=12, minor_seg=6)
    return C.join_parts(parts, "SM_FR_Forsaken_NaveWall_ArchedWindow",
                        coll, log, bevel=True)


def nave_wall_plain(mats, coll, log):
    """Matching 6x9 m plain wall: ashlar relief, blind arch, banner rail,
    torch sconce sockets. Tiles between window walls."""
    parts = []
    W, H, T = 6.0, 9.0, 0.7
    C.box(parts, mats["stone_wall"], (0, 0, H / 2), (W, T, H))
    _ashlar_courses(parts, mats, W, H, T / 2)
    # Blind pointed arch (recessed panel + trim) centre.
    prof = C.pointed_arch_profile(1.15, 4.4, 6.1)
    C.prism(parts, mats["earth"], prof, 0.1, loc=(0, T / 2 + 0.1, 0.7))
    C.arch_trim(parts, mats["stone_trim"], 1.3, 5.1, 6.95, T / 2 + 0.16,
                tube_r=0.1)
    C.box(parts, mats["stone_trim"], (0, T / 2 + 0.05, 3.1),
          (W, 0.24, 0.22))
    C.box(parts, mats["stone_trim"], (0, 0.06, H - 0.18),
          (W + 0.3, T + 0.3, 0.36))
    C.cyl(parts, mats["iron"], (0, T / 2 + 0.3, 7.5), 0.05, 3.4,
          vertices=10, rot=(0, math.pi / 2, 0))
    for sgn in (-1, 1):
        C.cone(parts, mats["iron"], (sgn * 2.2, T / 2 + 0.3, 4.6),
               0.17, 0.06, 0.42, vertices=12)
        C.cone(parts, mats["soulfire"], (sgn * 2.2, T / 2 + 0.3, 5.05),
               0.13, 0.01, 0.55, vertices=10)
    C.scatter_rocks(parts, mats["stone_trim"], RNG, (0, T / 2 + 0.55),
                    2.7, 12, size=0.2)
    return C.join_parts(parts, "SM_FR_Forsaken_NaveWall_Plain",
                        coll, log, bevel=True)


def cluster_pillar(mats, coll, log):
    """Gothic cluster pier, 8.6 m: central shaft + 4 colonnettes, ring
    collars, foliate capital, stepped octagonal base. Nave rhythm piece."""
    parts = []
    C.cyl(parts, mats["stone_trim"], (0, 0, 0.22), 1.05, 0.44, vertices=8)
    C.cyl(parts, mats["stone_wall"], (0, 0, 0.62), 0.88, 0.4, vertices=8)
    C.cyl(parts, mats["stone_trim"], (0, 0, 4.35), 0.58, 7.1, vertices=18)
    for i in range(4):
        ang = math.pi / 4 + i * math.pi / 2
        x, y = 0.66 * math.cos(ang), 0.66 * math.sin(ang)
        C.cyl(parts, mats["stone_wall"], (x, y, 4.35), 0.21, 7.1,
              vertices=12)
        C.sphere(parts, mats["bone_aged"], (x, y, 7.95), 0.17,
                 scale=(1, 1, 1.3))
    for z in (1.0, 3.4, 5.8, 7.75):
        C.torus(parts, mats["bone_aged"], (0, 0, z), 0.62, 0.075,
                major_seg=24)
    C.cyl(parts, mats["stone_trim"], (0, 0, 8.15), 0.95, 0.5, vertices=8,
          radius_top=0.72)
    C.box(parts, mats["stone_wall"], (0, 0, 8.55), (1.7, 1.7, 0.32))
    for i in range(8):  # capital leaf spikes
        ang = i * math.pi / 4
        C.cone(parts, mats["stone_trim"],
               (0.78 * math.cos(ang), 0.78 * math.sin(ang), 8.2),
               0.09, 0.01, 0.55, vertices=6,
               rot=(0.5 * math.sin(ang), -0.5 * math.cos(ang), 0))
    C.scatter_rocks(parts, mats["moss"], RNG, (0, 0), 1.25, 8, size=0.14)
    return C.join_parts(parts, "SM_FR_Forsaken_Pillar_Cluster",
                        coll, log, bevel=True)


def _skull(parts, mats, loc, scale=1.0, rot_z=0.0, mat_key="bone"):
    """Stylised skull: cranium, cheek/jaw block, dark eye sockets,
    soul-glow pinpoints. Reads at co-op camera distance."""
    x, y, z = loc
    fwd = (math.sin(rot_z), -math.cos(rot_z))
    C.sphere(parts, mats[mat_key], (x, y, z), 0.21 * scale,
             scale=(0.92, 1.05, 1.1), segments=16)
    C.box(parts, mats[mat_key],
          (x + fwd[0] * 0.13 * scale, y + fwd[1] * 0.13 * scale,
           z - 0.17 * scale),
          (0.26 * scale, 0.24 * scale, 0.2 * scale), rot=(0, 0, rot_z))
    for sgn in (-1, 1):
        ex = x + fwd[0] * 0.18 * scale - fwd[1] * sgn * 0.085 * scale
        ey = y + fwd[1] * 0.18 * scale + fwd[0] * sgn * 0.085 * scale
        C.sphere(parts, mats["earth"], (ex, ey, z + 0.01 * scale),
                 0.055 * scale, segments=10)
        C.sphere(parts, mats["soulfire"], (ex, ey, z + 0.01 * scale),
                 0.024 * scale, segments=8)


def bone_generator(mats, coll, log):
    """Enemy generator (core mechanic): ribcage arch of curved bones over
    a soul-fire portal, skull crown, bone mound base. Destroyable read:
    portal disc is its own material slot for the weakened/destroyed swap."""
    parts = []
    C.cyl(parts, mats["earth"], (0, 0, 0.16), 1.55, 0.32, vertices=20,
          radius_top=1.25)
    C.cyl(parts, mats["stone_trim"], (0, 0, 0.4), 1.3, 0.2, vertices=8)
    # Ribs: paired curved tubes sweeping up to a spine beam.
    for i in range(5):
        y = -0.85 + i * 0.42
        h = 2.5 - abs(i - 2) * 0.28
        for sgn in (-1, 1):
            pts = [(sgn * 1.25, y, 0.35), (sgn * 1.38, y, h * 0.55),
                   (sgn * 0.95, y, h * 0.88), (sgn * 0.18, y, h)]
            for a, b in zip(pts, pts[1:]):
                C.tube_between(parts, mats["bone"] if i % 2 == 0
                               else mats["bone_aged"], a, b, 0.085, 0.06)
    C.tube_between(parts, mats["bone_aged"], (0, -1.05, 2.62),
                   (0, 1.05, 2.62), 0.11, 0.11)
    for i in range(5):  # vertebra knobs on the spine
        C.sphere(parts, mats["bone"], (0, -0.85 + i * 0.42, 2.68), 0.14,
                 scale=(1, 0.8, 1))
    # Portal: emissive disc + swirl rings, facing -Y (toward players).
    C.cyl(parts, mats["soulfire_portal"], (0, -0.55, 1.45), 0.92, 0.07,
          vertices=32, rot=(math.pi / 2, 0, 0))
    # Torus lies in XY by default; portal faces -Y, so rings stand in XZ.
    for r, tube in ((0.98, 0.05), (0.66, 0.035), (0.36, 0.028)):
        C.torus(parts, mats["soulfire"], (0, -0.62, 1.45), r, tube,
                rot=(math.pi / 2, 0, 0), major_seg=36)
    _skull(parts, mats, (0, -0.95, 2.95), scale=1.5, rot_z=0)
    for sgn in (-1, 1):
        _skull(parts, mats, (sgn * 1.3, -0.8, 0.75), scale=1.0,
               rot_z=sgn * 0.4)
        C.cone(parts, mats["bone_aged"], (sgn * 0.55, -0.95, 3.05),
               0.07, 0.01, 0.85, vertices=8, rot=(0.5, sgn * -0.7, 0))
    # Scattered long bones + moss on the mound.
    for _ in range(14):
        ang, dist = RNG.uniform(0, 2 * math.pi), RNG.uniform(0.9, 1.45)
        x, y = dist * math.cos(ang), dist * math.sin(ang)
        C.tube_between(parts, mats["bone_aged"], (x, y, 0.42),
                       (x + RNG.uniform(-0.4, 0.4),
                        y + RNG.uniform(-0.4, 0.4), 0.48), 0.045, 0.045,
                       vertices=8)
    C.scatter_rocks(parts, mats["moss"], RNG, (0, 0), 1.4, 8, size=0.15,
                    z_base=0.3)
    return C.join_parts(parts, "SM_FR_Forsaken_BoneGenerator",
                        coll, log, bevel=False)


def brazier(mats, coll, log, name="SM_FR_Forsaken_Brazier_SoulFire",
            flame_key="soulfire", stone_key="stone_trim",
            accent_key="bone_aged"):
    """Pedestal brazier with layered emissive flame cones. Shared shape
    language with the hub brazier; colour is what tells the zone."""
    parts = []
    C.cyl(parts, mats[stone_key], (0, 0, 0.14), 0.52, 0.28, vertices=8)
    C.cyl(parts, mats[stone_key], (0, 0, 0.75), 0.3, 1.0, vertices=12,
          radius_top=0.38)
    C.torus(parts, mats[accent_key], (0, 0, 1.28), 0.4, 0.06,
            major_seg=20)
    C.cyl(parts, mats["iron"], (0, 0, 1.45), 0.34, 0.34, vertices=16,
          radius_top=0.58)
    for i in range(8):  # crown spikes around the bowl rim
        ang = i * math.pi / 4
        C.cone(parts, mats["iron"],
               (0.56 * math.cos(ang), 0.56 * math.sin(ang), 1.72),
               0.045, 0.005, 0.3, vertices=6)
    for i in range(3):  # skull feet
        ang = i * 2 * math.pi / 3 + 0.5
        _skull(parts, mats, (0.48 * math.cos(ang), 0.48 * math.sin(ang),
                             0.3), scale=0.75, rot_z=-ang + math.pi)
    C.sphere(parts, mats["earth"], (0, 0, 1.62), 0.42, scale=(1, 1, 0.4))
    # Layered flame: outer / mid / core cones, slight lean + licks.
    C.cone(parts, mats[flame_key], (0, 0, 2.05), 0.34, 0.02, 0.95,
           vertices=14, rot=(0.06, 0.04, 0))
    C.cone(parts, mats[flame_key], (0.05, -0.03, 1.95), 0.22, 0.01, 0.7,
           vertices=12, rot=(-0.1, 0.12, 0))
    C.cone(parts, mats[flame_key], (-0.04, 0.04, 1.88), 0.13, 0.005, 0.5,
           vertices=10)
    for i in range(5):
        ang = RNG.uniform(0, 2 * math.pi)
        C.sphere(parts, mats[flame_key],
                 (0.3 * math.cos(ang), 0.3 * math.sin(ang),
                  RNG.uniform(2.2, 2.75)), RNG.uniform(0.03, 0.06),
                 segments=8)
    return C.join_parts(parts, name, coll, log, bevel=True)


def tombstone(mats, coll, log, variant):
    """Three graveyard silhouettes: cross / rounded / pointed. Tilted,
    cracked, mossy - placed in rows they sell the province instantly."""
    parts = []
    tilt = RNG.uniform(-0.05, 0.05)
    C.box(parts, mats["earth"], (0, 0, 0.09), (0.95, 0.7, 0.18))
    C.box(parts, mats["stone_trim"], (0, 0, 0.24), (0.78, 0.5, 0.14))
    if variant == "Cross":
        C.box(parts, mats["stone_wall"], (0, 0, 0.95), (0.24, 0.2, 1.35),
              rot=(tilt, 0, tilt))
        C.box(parts, mats["stone_wall"], (0, 0, 1.32), (0.78, 0.2, 0.24),
              rot=(tilt, 0, tilt))
        C.torus(parts, mats["bone_aged"], (0, -0.13, 1.32), 0.2, 0.04,
                rot=(math.pi / 2, 0, 0), major_seg=20)
    elif variant == "Rounded":
        prof = [(-0.34, 0), (0.34, 0), (0.34, 0.85)]
        for i in range(1, 8):
            a = math.pi * i / 8
            prof.append((0.34 * math.cos(a), 0.85 + 0.34 * math.sin(a)))
        prof.append((-0.34, 0.85))
        C.prism(parts, mats["stone_wall"], prof, 0.18, loc=(0, 0, 0.3))
        C.box(parts, mats["earth"], (0, -0.11, 0.95), (0.44, 0.04, 0.5))
        _skull(parts, mats, (0, -0.16, 1.28), scale=0.55)
    else:  # Pointed gothic slab
        prof = C.pointed_arch_profile(0.36, 0.95, 1.45)
        C.prism(parts, mats["stone_wall"], prof, 0.18, loc=(0, 0, 0.3))
        C.arch_trim(parts, mats["bone_aged"], 0.26, 1.15, 1.6, -0.12,
                    tube_r=0.035)
        C.sphere(parts, mats["soulfire"], (0, -0.14, 1.05), 0.05,
                 segments=10)
    for _ in range(3):  # crack inlays
        C.box(parts, mats["earth"],
              (RNG.uniform(-0.2, 0.2), -0.12, RNG.uniform(0.5, 1.1)),
              (0.025, 0.03, RNG.uniform(0.25, 0.5)),
              rot=(0, RNG.uniform(-0.4, 0.4), 0))
    C.scatter_rocks(parts, mats["moss"], RNG, (0, 0), 0.5, 6, size=0.11,
                    z_base=0.12)
    return C.join_parts(parts, "SM_FR_Forsaken_Tombstone_" + variant,
                        coll, log, bevel=True)


def sarcophagus(mats, coll, log):
    """Stone coffin with carved lid, bone inlay, soul-glow seam. Secret /
    loot prop read."""
    parts = []
    C.box(parts, mats["stone_trim"], (0, 0, 0.12), (2.5, 1.3, 0.24))
    C.box(parts, mats["stone_wall"], (0, 0, 0.62), (2.3, 1.12, 0.78))
    C.box(parts, mats["stone_trim"], (0, 0, 1.12), (2.42, 1.24, 0.24))
    C.cyl(parts, mats["stone_wall"], (0, 0, 1.24), 0.52, 2.1, vertices=14,
          rot=(0, math.pi / 2, 0))
    parts[-1].scale = (0.55, 1, 1)
    bpy.context.view_layer.objects.active = parts[-1]
    bpy.ops.object.transform_apply(location=False, rotation=False,
                                   scale=True)
    C.box(parts, mats["soulfire"], (0, -0.58, 0.98), (2.2, 0.04, 0.05))
    C.box(parts, mats["soulfire"], (0, 0.58, 0.98), (2.2, 0.04, 0.05))
    for sx in (-0.95, 0.95):
        _skull(parts, mats, (sx, -0.62, 0.62), scale=0.8)
        C.torus(parts, mats["iron"], (sx, 0, 1.3), 0.16, 0.035,
                rot=(0, math.pi / 2, 0), major_seg=16)
    C.scatter_rocks(parts, mats["moss"], RNG, (0, 0), 1.2, 7, size=0.13,
                    z_base=0.2)
    return C.join_parts(parts, "SM_FR_Forsaken_Sarcophagus",
                        coll, log, bevel=True)


def banner(mats, coll, log):
    """Hanging war banner: iron pole, wave-displaced cloth, soul sigil.
    Cloth wave is baked geometry (no cloth sim needed at co-op range)."""
    parts = []
    C.cyl(parts, mats["iron"], (0, 0, 2.3), 0.045, 4.6, vertices=10)
    C.cyl(parts, mats["iron"], (0, 0, 4.35), 0.035, 1.5, vertices=8,
          rot=(0, math.pi / 2, 0))
    C.cone(parts, mats["bone"], (0, 0, 4.85), 0.07, 0.005, 0.5, vertices=8)
    C.cyl(parts, mats["stone_trim"], (0, 0, 0.18), 0.42, 0.36, vertices=8)
    # Cloth: subdivided plane with sine drape, pointed tail.
    cols, rows, w, h = 8, 12, 1.3, 2.5
    verts, faces = [], []
    for r in range(rows + 1):
        v = r / rows
        taper = 1.0 - 0.55 * max(0.0, v - 0.72) / 0.28
        for cix in range(cols + 1):
            u = cix / cols
            x = (u - 0.5) * w * taper
            y = 0.16 * math.sin(u * math.pi * 3 + v * 2.2) * (0.3 + v)
            verts.append((x, y, 4.3 - v * h))
    for r in range(rows):
        for cix in range(cols):
            a = r * (cols + 1) + cix
            faces.append((a, a + 1, a + cols + 2, a + cols + 1))
    mesh = bpy.data.meshes.new("banner_cloth")
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    cloth = bpy.data.objects.new("banner_cloth", mesh)
    bpy.context.collection.objects.link(cloth)
    solid = cloth.modifiers.new("FR_Solidify", "SOLIDIFY")
    solid.thickness = 0.02
    parts.append(cloth)
    cloth.data.materials.append(mats["cloth"])
    C.torus(parts, mats["soulfire"], (0, -0.1, 3.45), 0.34, 0.035,
            rot=(math.pi / 2, 0, 0), major_seg=28)
    C.cone(parts, mats["soulfire"], (0, -0.1, 3.45), 0.16, 0.01, 0.4,
           vertices=4, rot=(math.pi / 2, 0, math.pi / 4))
    return C.join_parts(parts, "SM_FR_Forsaken_Banner", coll, log)


def dead_tree(mats, coll, log):
    """Recursive gnarled dead tree - graveyard/approach silhouette."""
    parts = []

    def branch(p0, direction, length, radius, depth):
        p1 = tuple(p0[i] + direction[i] * length for i in range(3))
        C.tube_between(parts, mats["bark_dead"], p0, p1, radius,
                       radius * 0.62, vertices=8)
        if depth <= 0:
            return
        for _ in range(2 if depth > 1 else RNG.randint(1, 3)):
            spread = 0.55
            nd = [direction[i] + RNG.uniform(-spread, spread)
                  for i in range(3)]
            nd[2] = abs(nd[2]) * 0.8 + 0.25
            norm = math.sqrt(sum(v * v for v in nd)) or 1.0
            branch(p1, [v / norm for v in nd], length * RNG.uniform(
                0.62, 0.8), radius * 0.6, depth - 1)

    C.cyl(parts, mats["earth"], (0, 0, 0.14), 1.0, 0.28, vertices=14,
          radius_top=0.7)
    for i in range(5):  # root flares
        ang = i * 2 * math.pi / 5
        C.tube_between(parts, mats["bark_dead"],
                       (0.15 * math.cos(ang), 0.15 * math.sin(ang), 0.75),
                       (0.95 * math.cos(ang), 0.95 * math.sin(ang), 0.05),
                       0.17, 0.05, vertices=8)
    branch((0, 0, 0.2), [0.06, 0.0, 1.0], 1.7, 0.34, 4)
    _skull(parts, mats, (0.55, -0.4, 0.32), scale=0.85, rot_z=0.5)
    C.scatter_rocks(parts, mats["moss"], RNG, (0, 0), 0.9, 6, size=0.13,
                    z_base=0.22)
    return C.join_parts(parts, "SM_FR_Forsaken_DeadTree", coll, log)


def stairs(mats, coll, log):
    """5-step worn stair, 3 m wide, with cheek walls + skull newels."""
    parts = []
    for i in range(5):
        step_h = 0.28 * (i + 1)
        C.box(parts, mats["flagstone"] if i % 2 == 0
              else mats["flagstone_alt"],
              (0, -1.0 + i * 0.5, step_h / 2), (3.0, 0.56, step_h))
    for sgn in (-1, 1):
        C.box(parts, mats["stone_wall"], (sgn * 1.68, 0, 0.75),
              (0.36, 2.9, 1.5), rot=(-0.51, 0, 0))
        C.box(parts, mats["stone_trim"], (sgn * 1.68, -1.45, 0.5),
              (0.5, 0.5, 1.0))
        _skull(parts, mats, (sgn * 1.68, -1.45, 1.22), scale=0.95)
    C.scatter_rocks(parts, mats["moss"], RNG, (0, -1.2), 1.5, 8,
                    size=0.13)
    return C.join_parts(parts, "SM_FR_Forsaken_Stairs_5Step",
                        coll, log, bevel=True)


def bone_throne_dais(mats, coll, log):
    """Bone King dais backdrop (concept throne): tiered steps, ribbed
    bone fan, skull pile, tattered cloth. Arena anchor piece."""
    parts = []
    for i, (w, d, h) in enumerate(((7.0, 4.6, 0.35), (5.8, 3.8, 0.7),
                                   (4.6, 3.0, 1.05))):
        C.box(parts, mats["flagstone"] if i % 2 == 0
              else mats["flagstone_alt"], (0, 0, h / 2), (w, d, h))
    C.box(parts, mats["stone_wall"], (0, 0.75, 1.55), (1.7, 1.1, 1.0))
    C.box(parts, mats["cloth"], (0, 0.35, 2.12), (1.45, 0.9, 0.16))
    # Bone fan: curved ribs radiating behind the seat.
    for i in range(9):
        ang = math.radians(-72 + i * 18)
        length = 3.6 - abs(i - 4) * 0.32
        base = (0, 1.15, 1.9)
        mid = (math.sin(ang) * length * 0.55, 1.3,
               1.9 + math.cos(ang) * length * 0.6)
        tip = (math.sin(ang) * length, 1.45,
               1.9 + math.cos(ang) * length)
        C.tube_between(parts, mats["bone"], base, mid, 0.11, 0.07)
        C.tube_between(parts, mats["bone_aged"], mid, tip, 0.07, 0.015)
        _skull(parts, mats, (math.sin(ang) * length * 0.82, 1.05,
                             1.9 + math.cos(ang) * length * 0.82),
               scale=0.8, rot_z=0)
    _skull(parts, mats, (0, 0.95, 3.35), scale=1.9)
    for sgn in (-1, 1):
        C.cone(parts, mats["bone_aged"], (sgn * 0.85, 1.0, 3.55),
               0.1, 0.01, 1.25, vertices=8, rot=(0.35, sgn * -0.85, 0))
        C.cone(parts, mats["soulfire"], (sgn * 2.6, -1.5, 1.55),
               0.3, 0.02, 0.95, vertices=12)
        C.cyl(parts, mats["iron"], (sgn * 2.6, -1.5, 0.95), 0.3, 0.55,
              vertices=12, radius_top=0.48)
    C.scatter_rocks(parts, mats["bone_aged"], RNG, (0, -1.6), 2.8, 16,
                    size=0.17, z_base=0.35)
    return C.join_parts(parts, "SM_FR_Forsaken_BoneThroneDais",
                        coll, log, bevel=True)


def rubble_bone_pile(mats, coll, log):
    """Dressing pile: broken stone, bones, skull, moss, soul ember."""
    parts = []
    C.sphere(parts, mats["earth"], (0, 0, 0.05), 0.95, scale=(1, 1, 0.38),
             segments=16)
    C.scatter_rocks(parts, mats["stone_trim"], RNG, (0, 0), 0.85, 14,
                    size=0.26, z_base=0.18)
    C.scatter_rocks(parts, mats["moss"], RNG, (0, 0), 0.9, 8, size=0.15,
                    z_base=0.25)
    for _ in range(10):
        ang = RNG.uniform(0, 2 * math.pi)
        x, y = 0.6 * math.cos(ang), 0.6 * math.sin(ang)
        C.tube_between(parts, mats["bone"], (x, y, 0.4),
                       (x + RNG.uniform(-0.5, 0.5),
                        y + RNG.uniform(-0.5, 0.5), 0.5), 0.04, 0.04,
                       vertices=8)
    _skull(parts, mats, (0.25, -0.35, 0.55), scale=1.0, rot_z=-0.4)
    C.sphere(parts, mats["soulfire"], (-0.3, 0.2, 0.62), 0.07, segments=10)
    return C.join_parts(parts, "SM_FR_Forsaken_RubbleBonePile",
                        coll, log)


# --------------------------------------------------------------------------
# ASSEMBLY PREVIEW - cathedral nave bay so Alexander can score the LOOK,
# not just parts. Linked copies; the modular grid stays the export source.
# --------------------------------------------------------------------------
def build_assembly(pieces, coll, log):
    by_name = {o.name: o for o in pieces}
    floor = by_name["SM_FR_Forsaken_FlagstoneFloor_4x4"]
    wall_win = by_name["SM_FR_Forsaken_NaveWall_ArchedWindow"]
    wall_plain = by_name["SM_FR_Forsaken_NaveWall_Plain"]
    pillar = by_name["SM_FR_Forsaken_Pillar_Cluster"]
    gen = by_name["SM_FR_Forsaken_BoneGenerator"]
    braz = by_name["SM_FR_Forsaken_Brazier_SoulFire"]
    throne = by_name["SM_FR_Forsaken_BoneThroneDais"]
    # Floor: 16 x 24 m nave.
    for ix in range(-2, 2):
        for iy in range(-3, 3):
            C.place_copy(floor, coll, (ix * 4 + 2, iy * 4 + 2, 0))
    # Side walls alternating window/plain, facing inward.
    for i, y in enumerate((-9, -3, 3, 9)):
        src = wall_win if i % 2 == 0 else wall_plain
        C.place_copy(src, coll, (-8.4, y, 0), rot_z=-math.pi / 2)
        C.place_copy(src, coll, (8.4, y, 0), rot_z=math.pi / 2)
    # End wall behind throne + entrance wall.
    C.place_copy(wall_win, coll, (0, 12.4, 0), rot_z=math.pi)
    C.place_copy(wall_plain, coll, (-4.5, -12.4, 0))
    C.place_copy(wall_plain, coll, (4.5, -12.4, 0))
    for x in (-5.2, 5.2):
        for y in (-9, -3, 3, 9):
            C.place_copy(pillar, coll, (x, y, 0))
    C.place_copy(throne, coll, (0, 9.6, 0))
    C.place_copy(gen, coll, (-4.6, 4.5, 0), rot_z=0.5)
    C.place_copy(gen, coll, (4.6, -2.5, 0), rot_z=-0.6)
    for x, y in ((-3.2, -8), (3.2, -8), (-3.2, 0), (3.2, 0),
                 (-3.2, 7.5), (3.2, 7.5)):
        C.place_copy(braz, coll, (x, y, 0))
    for name, spots in (
            ("SM_FR_Forsaken_Tombstone_Cross", ((-6.8, -6), (6.8, 6))),
            ("SM_FR_Forsaken_Tombstone_Rounded", ((-6.8, 1), (6.8, -5))),
            ("SM_FR_Forsaken_Tombstone_Pointed", ((-6.8, 8), (6.8, -9.5))),
            ("SM_FR_Forsaken_Sarcophagus", ((-6.4, -10.5),)),
            ("SM_FR_Forsaken_Banner", ((-7.4, -3), (7.4, 3))),
            ("SM_FR_Forsaken_DeadTree", ((-7.0, 10.5), (7.0, -11))),
            ("SM_FR_Forsaken_RubbleBonePile", ((-2.5, 5.5), (2.8, -5.5))),
    ):
        for x, y in spots:
            C.place_copy(by_name[name], coll, (x, y, 0),
                         rot_z=RNG.uniform(-0.4, 0.4))
    log.line("assembly: nave 16x24 m, throne north, 2 generators, "
             "6 braziers, pillars/walls/floor tiled from modular set")


def main():
    log = C.BuildLog(TAG)
    out_dir = C.parse_cli(sys.argv, log)
    C.reset_scene(log)
    mats = C.forsaken_materials()
    log.line("materials: " + ", ".join(sorted(m.name for m in mats.values())))
    modular = C.get_collection("FR_Forsaken_MODULAR")
    builders = [
        lambda: flagstone_floor(mats, modular, log),
        lambda: nave_wall_window(mats, modular, log),
        lambda: nave_wall_plain(mats, modular, log),
        lambda: cluster_pillar(mats, modular, log),
        lambda: bone_generator(mats, modular, log),
        lambda: brazier(mats, modular, log),
        lambda: tombstone(mats, modular, log, "Cross"),
        lambda: tombstone(mats, modular, log, "Rounded"),
        lambda: tombstone(mats, modular, log, "Pointed"),
        lambda: sarcophagus(mats, modular, log),
        lambda: banner(mats, modular, log),
        lambda: dead_tree(mats, modular, log),
        lambda: stairs(mats, modular, log),
        lambda: bone_throne_dais(mats, modular, log),
        lambda: rubble_bone_pile(mats, modular, log),
    ]
    pieces = [b() for b in builders]
    pieces = [p for p in pieces if p]
    # Inspection grid: pieces spaced on X so nothing overlaps in the .blend.
    x = 0.0
    for piece in pieces:
        piece.location = (x, -30.0, 0)
        x += 9.0
    if C.DEBUG["build_assembly"]:
        assembly = C.get_collection("FR_Forsaken_ASSEMBLY")
        build_assembly(pieces, assembly, log)
    C.export_pieces(pieces, out_dir, TAG, log)
    C.setup_preview(
        log, cam_loc=(15.0, -19.0, 16.0), cam_target=(0, 3.5, 2.2),
        sun_colour=C.pal("moonlight"), sun_energy=1.1,
        world_hex=C.PALETTE["forsaken_fog"],
        points=[((-3.2, -8, 2.6), C.PALETTE["soulfire"], 260),
                ((3.2, 0, 2.6), C.PALETTE["soulfire"], 260),
                ((0, 8.5, 3.4), C.PALETTE["soulfire"], 420),
                ((-4.6, 3.6, 2.0), C.PALETTE["soulfire"], 200)])
    C.render_preview(out_dir, TAG, log)
    log.line("DONE %d modular pieces. Unrendered pieces are BELOW the "
             "9/10 gate until Alexander scores a Randy render."
             % len(pieces))
    log.save(out_dir)


if __name__ == "__main__":
    main()
