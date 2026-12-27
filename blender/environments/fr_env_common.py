"""
Forbidden Realms - environment skin pass, shared library.
Version: ENV_SKIN 0.1.0 (Dec 27, 2026)

Author/vision: Alexander Lerbakken (Legendary Godking)
Coordinator/co-author: Clifford
Producing AI: Clifford (subagent, script/prep round - NOT rendered yet)

WHAT THIS IS
------------
Shared palettes, procedural PBR materials and geometry helpers for the
Forsaken Province L1 set pieces and the World Hub set. Imported by
build_forsaken_province_l1.py and build_world_hub.py. Do not run alone.

DESIGN INTENT (Alexander, Dec 27, 2026 - level scored 0/10)
------------------------------------------------------------
- No more flat grey. Every zone reads instantly by colour family:
  Forsaken = cold blue-black gothic stone + bone white + sickly soul-green.
  Hub      = warm brown-gold stone + teal seal glow, one saturated hue
             per realm lane, finale lane ember/red.
- Elden Ring bar for texture detail, consistent across the board:
  multi-scale procedural noise, voronoi crack networks, brick/ashlar
  coursing, moss/grime breakup, roughness variation and bump on EVERY
  surface. No clean flat-shaded primitive ships.
- PS5 bar: bevelled edges (catches light), layered materials, emissive
  accents for HDR glow, modular pieces with base-centre pivots for Unreal.

HONEST LIMITS
-------------
- Procedural node graphs do NOT travel through FBX. FBX carries geometry,
  UVs, vertex-colour tint and material SLOT NAMES + flat base colour.
  Unreal must rebuild the look from MATERIALS_TEXTURE_SPEC.md (master
  material + instances named exactly like the slots), or bake these node
  graphs to 2K maps in Blender first (bake recipe in the spec).
- Unrendered = below Alexander's 9/10 gate until run on Randy and scored.
"""

import math
import os
import random
import time

import bpy
from mathutils import Matrix, Vector

ENV_SKIN_VERSION = "0.1.0"
BUILD_DATE = "2026-12-27"

# --------------------------------------------------------------------------
# DEBUG / CONFIG - live-tweakable knobs. Every run logs these values.
# --------------------------------------------------------------------------
DEBUG = {
    "detail": "high",          # high | low  (low = fewer props/segments)
    "bevel_stone": True,       # small bevel so edges catch light (PS5 bar)
    "bevel_width_m": 0.012,
    "smart_uv": True,          # UV unwrap on finalize (guarded, may warn)
    "vertex_tint": True,       # per-vertex tint layer that survives FBX
    "export_fbx": True,        # one FBX per modular piece + combined set
    "build_assembly": True,    # preview layout collection (not exported)
    "render_preview": False,   # EEVEE stills, only when --render passed
    "seed": 20261227,          # deterministic scatter/jitter
}

# --------------------------------------------------------------------------
# PALETTES - exact hex. Source of truth; MATERIALS_TEXTURE_SPEC.md mirrors
# this table. Change colour HERE and in the spec together.
# --------------------------------------------------------------------------
PALETTE = {
    # Forsaken Province: cold gothic stone, bone, soul-fire green.
    "forsaken_stone_shadow": "#14181C",
    "forsaken_stone_mid":    "#2E3A3F",
    "forsaken_stone_light":  "#5A6B66",
    "forsaken_mortar":       "#0D1013",
    "forsaken_bone":         "#D8CFB4",
    "forsaken_bone_aged":    "#A99B7A",
    "forsaken_bone_shadow":  "#6E6250",
    "soulfire_core":         "#CFFFE0",
    "soulfire":              "#39FF7A",
    "soulfire_deep":         "#0E8F4D",
    "forsaken_glass":        "#1DBE6B",
    "forsaken_moss":         "#3F5A2E",
    "forsaken_moss_light":   "#5C7A35",
    "iron_dark":             "#1A1C1E",
    "iron_rust":             "#5A3A26",
    "forsaken_cloth":        "#1E2A24",
    "forsaken_fog":          "#0E2226",
    "moonlight":             "#9FC4C8",
    # World Hub: warm stone, gold, teal seal - deliberately the opposite
    # temperature to Forsaken so the player knows where they are.
    "hub_stone_shadow":      "#3A3129",
    "hub_stone_mid":         "#6B5B4A",
    "hub_stone_light":       "#9A8468",
    "hub_mortar":            "#241D16",
    "hub_gold":              "#C9973F",
    "hub_gold_bright":       "#FFD27A",
    "seal_teal":             "#2EE6C8",
    "seal_teal_deep":        "#0E7A72",
    "brazier_flame":         "#FF9A3C",
    "brazier_core":          "#FFE6B0",
    "hub_cloth":             "#5A1F24",
}

# One saturated identity hue per realm lane (hub pads / arches / floor tint)
# plus the finale lane. Adjacent lanes never share a hue family.
REALMS = [
    # key,        display name,        lane hue,   deep hue,   floor tint
    ("Forsaken",  "Forsaken Province", "#39FF7A", "#0E8F4D", "#1E3328"),
    ("Mountain",  "Mountain Kingdom",  "#BFE3FF", "#5E86AD", "#33424F"),
    ("Castle",    "Castle Stronghold", "#D63A3A", "#7A1E1E", "#4A2E2A"),
    ("Sky",       "Sky Dominion",      "#5FB8FF", "#2563A8", "#2A3D4F"),
    ("Forest",    "Forest Realm",      "#2FBF71", "#17663C", "#2C4030"),
    ("Desert",    "Desert Lands",      "#E8B45A", "#A8742A", "#54432A"),
    ("Ice",       "Ice Domain",        "#AEEFFF", "#4E9DB8", "#33505A"),
    ("Dream",     "Dream World",       "#9A5CFF", "#55279E", "#3A2E52"),
]
FINALE = {
    "ares_hue": "#FF6A2A", "ares_deep": "#8F3410",
    "diablo_hue": "#FF2A1E", "diablo_deep": "#7A0E08",
    "lava": "#FF7A1A", "floor_tint": "#45221C",
}


def hex_to_linear(hex_str):
    """'#RRGGBB' -> linear-space RGBA tuple Blender expects for colours."""
    h = hex_str.lstrip("#")
    srgb = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]

    def to_lin(c):
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4

    return tuple(to_lin(c) for c in srgb) + (1.0,)


def pal(key):
    return hex_to_linear(PALETTE[key])


# --------------------------------------------------------------------------
# LOG - every build ships a log (standing rule). Lines are prefixed so the
# Randy runner can grep them; the full log lands in environments/logs/.
# --------------------------------------------------------------------------
class BuildLog:
    def __init__(self, tag):
        self.tag = tag
        self.lines = []
        self.t0 = time.time()
        self.line("Forbidden Realms ENV SKIN v%s (%s) - %s"
                  % (ENV_SKIN_VERSION, BUILD_DATE, tag))
        self.line("DEBUG config: %r" % (DEBUG,))

    def line(self, msg):
        stamp = "[%6.2fs]" % (time.time() - self.t0)
        text = "%s %s" % (stamp, msg)
        self.lines.append(text)
        print("FR_ENV_LOG " + text)

    def warn(self, msg):
        self.line("WARNING: " + msg)

    def save(self, out_dir):
        log_dir = os.path.join(out_dir, "logs")
        os.makedirs(log_dir, exist_ok=True)
        name = "%s_%s.log" % (self.tag, time.strftime("%Y%m%d_%H%M%S"))
        path = os.path.join(log_dir, name)
        with open(path, "w", encoding="utf-8") as fh:
            fh.write("\n".join(self.lines) + "\n")
        print("FR_ENV_LOG log saved: " + path)
        return path


# --------------------------------------------------------------------------
# PROCEDURAL PBR MATERIALS
# Recipe per surface (consistent detail bar): large-scale tonal noise +
# fine grain + voronoi crack network feeding a palette ColorRamp, bump
# from the same fields, roughness varied by noise. Brick texture for
# ashlar coursing on walls. Emissives get noise breakup so glow is not flat.
# --------------------------------------------------------------------------
def _set_input(node, names, value):
    """Set a Principled input across Blender 3.x/4.x socket renames."""
    for name in names:
        if name in node.inputs:
            node.inputs[name].default_value = value
            return True
    return False


def _link(links, src, src_socket, dst, dst_socket):
    links.new(src.outputs[src_socket], dst.inputs[dst_socket])


def _ramp(nodes, stops, x, y):
    """ColorRamp from [(pos, hex), ...]."""
    ramp = nodes.new("ShaderNodeValToRGB")
    ramp.location = (x, y)
    els = ramp.color_ramp.elements
    els[0].position, els[0].color = stops[0][0], hex_to_linear(stops[0][1])
    els[1].position, els[1].color = stops[-1][0], hex_to_linear(stops[-1][1])
    for pos, hex_col in stops[1:-1]:
        el = els.new(pos)
        el.color = hex_to_linear(hex_col)
    return ramp


def _noise(nodes, links, coord_out, scale, detail, x, y, stretch=(1, 1, 1)):
    mapping = nodes.new("ShaderNodeMapping")
    mapping.location = (x - 180, y)
    mapping.inputs["Scale"].default_value = stretch
    noise = nodes.new("ShaderNodeTexNoise")
    noise.location = (x, y)
    noise.inputs["Scale"].default_value = scale
    noise.inputs["Detail"].default_value = detail
    noise.inputs["Roughness"].default_value = 0.65
    _link(links, coord_out[0], coord_out[1], mapping, "Vector")
    _link(links, mapping, "Vector", noise, "Vector")
    return noise


def make_material(name, kind, base_hex, dark_hex, light_hex,
                  roughness=0.9, metallic=0.0, emission_hex=None,
                  emission_strength=0.0, noise_scale=3.0, crack_scale=6.0,
                  moss_hex=None, brick=False, bump_strength=0.55):
    """Build (or return cached) procedural PBR material.

    kind: 'stone' | 'bone' | 'metal' | 'cloth' | 'emissive' | 'glass'
    Colours are hex strings so palettes stay readable/auditable.
    """
    existing = bpy.data.materials.get(name)
    if existing:
        return existing
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    # Flat base colour is what FBX/Unreal sees before the master-material
    # rebuild, so it must already be the right zone colour on its own.
    mat.diffuse_color = hex_to_linear(base_hex)
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    nodes.clear()

    out = nodes.new("ShaderNodeOutputMaterial")
    out.location = (760, 0)
    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.location = (520, 0)
    _link(links, bsdf, "BSDF", out, "Surface")
    _set_input(bsdf, ["Metallic"], metallic)
    _set_input(bsdf, ["Roughness"], roughness)
    if kind == "bone":
        _set_input(bsdf, ["Subsurface Weight", "Subsurface"], 0.25)
        _set_input(bsdf, ["Subsurface Radius"], (0.35, 0.25, 0.15))

    coord = nodes.new("ShaderNodeTexCoord")
    coord.location = (-980, 0)
    gen = (coord, "Generated")

    # Large tonal breakup -> palette ramp (dark -> base -> light [+ moss]).
    big = _noise(nodes, links, gen, noise_scale, 6.0, -640, 220)
    stops = [(0.0, dark_hex), (0.45, base_hex), (0.78, light_hex)]
    if moss_hex:
        stops.append((0.93, moss_hex))
    else:
        stops.append((1.0, light_hex))
    ramp = _ramp(nodes, stops, -380, 220)
    _link(links, big, "Fac", ramp, "Fac")

    colour_src = (ramp, "Color")

    if brick:
        # Ashlar coursing: brick rows in palette tones, dark mortar lines.
        brick_node = nodes.new("ShaderNodeTexBrick")
        brick_node.location = (-640, -60)
        brick_node.inputs["Color1"].default_value = hex_to_linear(base_hex)
        brick_node.inputs["Color2"].default_value = hex_to_linear(dark_hex)
        brick_node.inputs["Mortar"].default_value = hex_to_linear(
            PALETTE["forsaken_mortar"] if "Forsaken" in name
            else PALETTE["hub_mortar"])
        brick_node.inputs["Scale"].default_value = 2.2
        brick_node.inputs["Mortar Size"].default_value = 0.012
        brick_node.inputs["Brick Width"].default_value = 0.62
        brick_node.inputs["Row Height"].default_value = 0.24
        brick_node.offset = 0.5
        _link(links, coord, "Generated", brick_node, "Vector")
        mult = nodes.new("ShaderNodeVectorMath")
        mult.operation = "MULTIPLY"
        mult.location = (-140, 120)
        mult.inputs[1].default_value = (1.35, 1.35, 1.35)
        _link(links, brick_node, "Color", mult, 0)
        # Multiply coursing by tonal noise so blocks are not uniform.
        mult2 = nodes.new("ShaderNodeVectorMath")
        mult2.operation = "MULTIPLY"
        mult2.location = (60, 120)
        _link(links, mult, "Vector", mult2, 0)
        _link(links, ramp, "Color", mult2, 1)
        colour_src = (mult2, "Vector")

    if kind in ("stone", "bone") and crack_scale > 0:
        # Voronoi distance -> dark crack lines multiplied into base colour.
        vor = nodes.new("ShaderNodeTexVoronoi")
        vor.location = (-640, -320)
        vor.feature = "F1"
        vor.inputs["Scale"].default_value = crack_scale
        _link(links, coord, "Generated", vor, "Vector")
        crack_ramp = _ramp(nodes, [(0.0, "#050607"), (0.06, "#3A3F42"),
                                   (0.16, "#FFFFFF"), (1.0, "#FFFFFF")],
                           -380, -320)
        _link(links, vor, "Distance", crack_ramp, "Fac")
        cmult = nodes.new("ShaderNodeVectorMath")
        cmult.operation = "MULTIPLY"
        cmult.location = (260, 60)
        _link(links, colour_src[0], colour_src[1], cmult, 0)
        _link(links, crack_ramp, "Color", cmult, 1)
        colour_src = (cmult, "Vector")
        bump_src = (crack_ramp, "Color")
    else:
        bump_src = (big, "Fac")

    _link(links, colour_src[0], colour_src[1], bsdf, "Base Color")

    # Fine grain bump + roughness variation (wet-look patches on stone).
    fine = _noise(nodes, links, gen, noise_scale * 9.0, 5.0, -640, -560)
    bump = nodes.new("ShaderNodeBump")
    bump.location = (300, -260)
    bump.inputs["Strength"].default_value = bump_strength
    bump.inputs["Distance"].default_value = 0.06
    _link(links, fine, "Fac", bump, "Height")
    _link(links, bump, "Normal", bsdf, "Normal")
    rough_ramp = _ramp(nodes, [(0.0, "#8A8A8A"), (0.55, "#C9C9C9"),
                               (1.0, "#F2F2F2")], -380, -560)
    _link(links, fine, "Fac", rough_ramp, "Fac")
    if kind == "stone":
        # Damp sheen in the low patches, like the concept's wet flagstones.
        _link(links, rough_ramp, "Color", bsdf, "Roughness")

    if emission_hex:
        _set_input(bsdf, ["Emission Strength"], emission_strength)
        eramp = _ramp(nodes, [(0.0, dark_hex), (0.5, emission_hex),
                              (0.85, light_hex), (1.0, light_hex)],
                      -140, -320)
        _link(links, big, "Fac", eramp, "Fac")
        _link(links, eramp, "Color", bsdf,
              "Emission Color" if "Emission Color" in bsdf.inputs
              else "Emission")
    if kind == "glass":
        _set_input(bsdf, ["Alpha"], 0.82)
        if hasattr(mat, "blend_method"):
            mat.blend_method = "BLEND"
    return mat


# --- Named material library (slot names are the Unreal contract) ----------
def forsaken_materials():
    p = PALETTE
    return {
        "stone_wall": make_material(
            "M_FR_Forsaken_GothicStone_Wall", "stone",
            p["forsaken_stone_mid"], p["forsaken_stone_shadow"],
            p["forsaken_stone_light"], roughness=0.92, noise_scale=2.4,
            crack_scale=5.0, moss_hex=p["forsaken_moss"], brick=True),
        "stone_trim": make_material(
            "M_FR_Forsaken_GothicStone_Trim", "stone",
            "#3D4A4C", p["forsaken_stone_shadow"], "#6E8078",
            roughness=0.85, noise_scale=3.5, crack_scale=7.0),
        "flagstone": make_material(
            "M_FR_Forsaken_Flagstone_Wet", "stone",
            "#33413F", "#161D1E", "#5F7268", roughness=0.62,
            noise_scale=4.0, crack_scale=9.0, moss_hex=p["forsaken_moss"],
            bump_strength=0.7),
        "flagstone_alt": make_material(
            "M_FR_Forsaken_Flagstone_Alt", "stone",
            "#2A3538", "#12181A", "#52655E", roughness=0.7,
            noise_scale=5.0, crack_scale=11.0,
            moss_hex=p["forsaken_moss_light"], bump_strength=0.7),
        "bone": make_material(
            "M_FR_Forsaken_BoneWhite", "bone",
            p["forsaken_bone"], p["forsaken_bone_shadow"],
            "#EFE7CE", roughness=0.72, noise_scale=6.0, crack_scale=14.0,
            bump_strength=0.35),
        "bone_aged": make_material(
            "M_FR_Forsaken_BoneAged", "bone",
            p["forsaken_bone_aged"], p["forsaken_bone_shadow"],
            p["forsaken_bone"], roughness=0.85, noise_scale=7.0,
            crack_scale=16.0, moss_hex=p["forsaken_moss"],
            bump_strength=0.4),
        "soulfire": make_material(
            "M_FR_Forsaken_SoulFire", "emissive",
            p["soulfire_deep"], "#063D22", p["soulfire_core"],
            roughness=0.4, emission_hex=p["soulfire"],
            emission_strength=7.0, noise_scale=5.0, crack_scale=0),
        "soulfire_portal": make_material(
            "M_FR_Forsaken_SoulPortal", "emissive",
            p["soulfire_deep"], "#04280F", p["soulfire_core"],
            roughness=0.3, emission_hex=p["soulfire"],
            emission_strength=10.0, noise_scale=3.0, crack_scale=0),
        "glass": make_material(
            "M_FR_Forsaken_StainedGlass_Soul", "glass",
            p["forsaken_glass"], "#0B4A2A", "#8FFFC0",
            roughness=0.25, emission_hex=p["forsaken_glass"],
            emission_strength=2.6, noise_scale=8.0, crack_scale=0),
        "iron": make_material(
            "M_FR_IronDark_Rusted", "metal",
            "#2B2E30", p["iron_dark"], p["iron_rust"],
            roughness=0.48, metallic=0.85, noise_scale=8.0,
            crack_scale=0, bump_strength=0.3),
        "moss": make_material(
            "M_FR_Forsaken_Moss", "stone",
            p["forsaken_moss"], "#22331A", p["forsaken_moss_light"],
            roughness=1.0, noise_scale=14.0, crack_scale=0,
            bump_strength=0.8),
        "cloth": make_material(
            "M_FR_Forsaken_BannerCloth", "cloth",
            p["forsaken_cloth"], "#101613", "#33473A",
            roughness=0.95, noise_scale=9.0, crack_scale=0,
            bump_strength=0.25),
        "bark_dead": make_material(
            "M_FR_Forsaken_DeadBark", "stone",
            "#2E2A26", "#141210", "#4E463C", roughness=1.0,
            noise_scale=10.0, crack_scale=18.0, bump_strength=0.85),
        "earth": make_material(
            "M_FR_Forsaken_GraveEarth", "stone",
            "#26221C", "#100E0A", "#453C2E", roughness=1.0,
            noise_scale=9.0, crack_scale=12.0,
            moss_hex=p["forsaken_moss"], bump_strength=0.9),
    }


def hub_materials():
    p = PALETTE
    mats = {
        "stone_wall": make_material(
            "M_FR_Hub_WarmStone_Wall", "stone",
            p["hub_stone_mid"], p["hub_stone_shadow"], p["hub_stone_light"],
            roughness=0.88, noise_scale=2.4, crack_scale=5.0, brick=True),
        "stone_trim": make_material(
            "M_FR_Hub_WarmStone_Trim", "stone",
            "#7D6A52", p["hub_stone_shadow"], "#B39A76",
            roughness=0.8, noise_scale=3.5, crack_scale=7.0),
        "flagstone": make_material(
            "M_FR_Hub_Flagstone_Warm", "stone",
            "#5E4F3E", "#2E261D", "#8F7A5C", roughness=0.75,
            noise_scale=4.0, crack_scale=9.0, bump_strength=0.65),
        "gold": make_material(
            "M_FR_Hub_GoldTrim", "metal",
            p["hub_gold"], "#6E4E16", p["hub_gold_bright"],
            roughness=0.32, metallic=1.0, noise_scale=6.0, crack_scale=0,
            bump_strength=0.2),
        "seal": make_material(
            "M_FR_Hub_SealTeal", "emissive",
            p["seal_teal_deep"], "#04332E", "#C8FFF4",
            roughness=0.35, emission_hex=p["seal_teal"],
            emission_strength=6.0, noise_scale=4.0, crack_scale=0),
        "flame": make_material(
            "M_FR_Hub_BrazierFlame", "emissive",
            "#B85A12", "#5A2A06", p["brazier_core"],
            roughness=0.4, emission_hex=p["brazier_flame"],
            emission_strength=8.0, noise_scale=5.0, crack_scale=0),
        "iron": make_material(
            "M_FR_IronDark_Rusted", "metal",
            "#2B2E30", p["iron_dark"], p["iron_rust"],
            roughness=0.48, metallic=0.85, noise_scale=8.0,
            crack_scale=0, bump_strength=0.3),
        "cloth": make_material(
            "M_FR_Hub_BannerCloth", "cloth",
            p["hub_cloth"], "#2E0F12", "#7E3238",
            roughness=0.95, noise_scale=9.0, crack_scale=0,
            bump_strength=0.25),
        "crystal_ice": make_material(
            "M_FR_Hub_IceCrystal", "glass",
            "#AEEFFF", "#3E7E96", "#FFFFFF", roughness=0.15,
            emission_hex="#6FCFE8", emission_strength=1.2,
            noise_scale=6.0, crack_scale=0),
        "obsidian": make_material(
            "M_FR_Finale_Obsidian", "stone",
            "#241A1C", "#0C0708", "#4A2E30", roughness=0.55,
            noise_scale=4.0, crack_scale=8.0, bump_strength=0.6),
        "lava": make_material(
            "M_FR_Finale_LavaCrack", "emissive",
            "#8F2A06", "#3A0E02", "#FFD27A", roughness=0.5,
            emission_hex=FINALE["lava"], emission_strength=9.0,
            noise_scale=6.0, crack_scale=0),
    }
    # Per-realm lane emissive + floor tint: the colour-differentiation core.
    for key, _name, hue, deep, tint in REALMS:
        mats["pad_" + key] = make_material(
            "M_FR_Hub_Pad_" + key, "emissive", deep, deep, "#FFFFFF",
            roughness=0.35, emission_hex=hue, emission_strength=6.5,
            noise_scale=4.0, crack_scale=0)
        mats["floor_" + key] = make_material(
            "M_FR_Hub_LaneFloor_" + key, "stone", tint, "#1C1A17",
            tint, roughness=0.8, noise_scale=4.0, crack_scale=9.0,
            bump_strength=0.6)
    mats["pad_Ares"] = make_material(
        "M_FR_Finale_Pad_Ares", "emissive", FINALE["ares_deep"],
        FINALE["ares_deep"], "#FFFFFF", roughness=0.35,
        emission_hex=FINALE["ares_hue"], emission_strength=7.0,
        noise_scale=4.0, crack_scale=0)
    mats["pad_Diablo"] = make_material(
        "M_FR_Finale_Pad_Diablo", "emissive", FINALE["diablo_deep"],
        FINALE["diablo_deep"], "#FFFFFF", roughness=0.35,
        emission_hex=FINALE["diablo_hue"], emission_strength=8.0,
        noise_scale=4.0, crack_scale=0)
    mats["floor_Finale"] = make_material(
        "M_FR_Finale_LaneFloor", "stone", FINALE["floor_tint"], "#170B09",
        FINALE["floor_tint"], roughness=0.8, noise_scale=4.0,
        crack_scale=9.0, bump_strength=0.6)
    return mats


# --------------------------------------------------------------------------
# GEOMETRY HELPERS - parts are collected then joined into ONE modular mesh
# per piece, origin at base centre (z=0), ready for Unreal placement.
# --------------------------------------------------------------------------
def _finish_part(obj, mat, smooth=False, parts=None):
    if mat:
        obj.data.materials.append(mat)
    if smooth:
        for poly in obj.data.polygons:
            poly.use_smooth = True
    if parts is not None:
        parts.append(obj)
    return obj


def box(parts, mat, loc, dims, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(location=loc, rotation=rot)
    obj = bpy.context.active_object
    obj.dimensions = dims
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return _finish_part(obj, mat, parts=parts)


def cyl(parts, mat, loc, radius, depth, vertices=20, rot=(0, 0, 0),
        radius_top=None):
    if radius_top is None:
        bpy.ops.mesh.primitive_cylinder_add(
            vertices=vertices, radius=radius, depth=depth,
            location=loc, rotation=rot)
    else:
        bpy.ops.mesh.primitive_cone_add(
            vertices=vertices, radius1=radius, radius2=radius_top,
            depth=depth, location=loc, rotation=rot)
    return _finish_part(bpy.context.active_object, mat, smooth=True,
                        parts=parts)


def cone(parts, mat, loc, r_base, r_tip, depth, vertices=14,
         rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cone_add(
        vertices=vertices, radius1=r_base, radius2=r_tip, depth=depth,
        location=loc, rotation=rot)
    return _finish_part(bpy.context.active_object, mat, smooth=True,
                        parts=parts)


def sphere(parts, mat, loc, radius, scale=(1, 1, 1), segments=18):
    bpy.ops.mesh.primitive_uv_sphere_add(
        segments=segments, ring_count=max(8, segments // 2),
        radius=radius, location=loc)
    obj = bpy.context.active_object
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return _finish_part(obj, mat, smooth=True, parts=parts)


def torus(parts, mat, loc, major, minor, rot=(0, 0, 0),
          major_seg=36, minor_seg=10):
    bpy.ops.mesh.primitive_torus_add(
        major_radius=major, minor_radius=minor,
        major_segments=major_seg, minor_segments=minor_seg,
        location=loc, rotation=rot)
    return _finish_part(bpy.context.active_object, mat, smooth=True,
                        parts=parts)


def tube_between(parts, mat, p0, p1, r0, r1=None, vertices=10):
    """Tapered cylinder from p0 to p1 - ribs, horns, branches, chains."""
    a, b = Vector(p0), Vector(p1)
    mid, delta = (a + b) / 2.0, b - a
    length = delta.length
    if length < 1e-6:
        return None
    bpy.ops.mesh.primitive_cone_add(
        vertices=vertices, radius1=r0,
        radius2=r0 if r1 is None else r1, depth=length, location=mid)
    obj = bpy.context.active_object
    obj.rotation_mode = "QUATERNION"
    obj.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(
        delta.normalized())
    return _finish_part(obj, mat, smooth=True, parts=parts)


def prism(parts, mat, profile_xz, depth, loc=(0, 0, 0), rot_z=0.0):
    """Extrude a 2D (x,z) profile along Y. Tombstones, arch glass, banners."""
    n = len(profile_xz)
    verts = [(x, -depth / 2.0, z) for x, z in profile_xz]
    verts += [(x, depth / 2.0, z) for x, z in profile_xz]
    faces = [tuple(reversed(range(n))), tuple(range(n, 2 * n))]
    for i in range(n):
        j = (i + 1) % n
        faces.append((i, j, j + n, i + n))
    mesh = bpy.data.meshes.new("prism")
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    obj = bpy.data.objects.new("prism", mesh)
    bpy.context.collection.objects.link(obj)
    obj.location = loc
    obj.rotation_euler = (0, 0, rot_z)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    obj.select_set(False)
    return _finish_part(obj, mat, parts=parts)


def pointed_arch_profile(half_w, spring_z, apex_z, steps=7):
    """Gothic pointed-arch outline (x,z), base at z=0. Right side up,
    over the apex, left side down."""
    pts = [(-half_w, 0.0), (half_w, 0.0), (half_w, spring_z)]
    for i in range(1, steps):
        t = i / steps
        # Quadratic bezier from (half_w, spring) via control near apex.
        cx, cz = half_w * 0.92, apex_z * 0.97
        x = (1 - t) ** 2 * half_w + 2 * (1 - t) * t * cx
        z = (1 - t) ** 2 * spring_z + 2 * (1 - t) * t * cz + t * t * apex_z
        pts.append((x, z))
    pts.append((0.0, apex_z))
    for x, z in reversed(pts[2:-1]):
        pts.append((-x, z))
    pts.append((-half_w, spring_z))
    return pts


def arch_trim(parts, mat, half_w, spring_z, apex_z, y, tube_r=0.09):
    """Raised pointed-arch moulding following the profile at depth y."""
    prof = pointed_arch_profile(half_w, spring_z, apex_z, steps=9)
    # Walk only the arch portion (from right spring over apex to left).
    arch = [p for p in prof if p[1] >= spring_z - 1e-4]
    arch.sort(key=lambda p: -p[0] if p[1] < apex_z else 0)
    ordered = [(half_w, spring_z)]
    right = sorted([p for p in arch if p[0] > 0.01],
                   key=lambda p: p[1])
    left = sorted([p for p in arch if p[0] < -0.01],
                  key=lambda p: -p[1])
    ordered += right + [(0.0, apex_z)] + left + [(-half_w, spring_z)]
    for a, b in zip(ordered, ordered[1:]):
        tube_between(parts, mat, (a[0], y, a[1]), (b[0], y, b[1]),
                     tube_r, tube_r, vertices=8)


def rune_ring(parts, mat, radius, z, count, tick_len=0.32, tick_w=0.09,
              tick_h=0.05, phase=0.0):
    """Glowing rune ticks around a ring - seal/pad readability at distance."""
    for i in range(count):
        ang = phase + 2.0 * math.pi * i / count
        long_tick = (i % 4 == 0)
        box(parts, mat,
            (radius * math.cos(ang), radius * math.sin(ang), z),
            (tick_len * (1.5 if long_tick else 1.0), tick_w, tick_h),
            rot=(0, 0, ang))


def scatter_rocks(parts, mat, rng, centre, radius, count, size=0.22,
                  z_base=0.0):
    for _ in range(count):
        ang, dist = rng.uniform(0, 2 * math.pi), radius * math.sqrt(
            rng.random())
        s = size * rng.uniform(0.5, 1.6)
        sphere(parts, mat,
               (centre[0] + dist * math.cos(ang),
                centre[1] + dist * math.sin(ang), z_base + s * 0.35),
               s, scale=(1.0, rng.uniform(0.7, 1.1), rng.uniform(0.45, 0.7)),
               segments=10)


def join_parts(parts, name, collection, log, bevel=False):
    """Join parts into one named modular mesh in `collection`, origin at
    world (0,0,0) base centre, bevel + UV + vertex tint per DEBUG."""
    if not parts:
        log.warn("join_parts called with no parts for " + name)
        return None
    bpy.ops.object.select_all(action="DESELECT")
    for obj in parts:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.active_object
    obj.name = name
    obj.data.name = name
    # Origin to base centre so Unreal placement snaps to the floor.
    bpy.context.scene.cursor.location = (0, 0, 0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR", center="MEDIAN")
    if bevel and DEBUG["bevel_stone"]:
        mod = obj.modifiers.new("FR_Bevel", "BEVEL")
        mod.width = DEBUG["bevel_width_m"]
        mod.segments = 2
        mod.limit_method = "ANGLE"
    if DEBUG["smart_uv"]:
        try:
            bpy.ops.object.mode_set(mode="EDIT")
            bpy.ops.mesh.select_all(action="SELECT")
            bpy.ops.uv.smart_project(angle_limit=1.15, island_margin=0.003)
            bpy.ops.object.mode_set(mode="OBJECT")
        except Exception as exc:  # UV failure must not kill the build
            log.warn("smart UV failed for %s: %s" % (name, exc))
            try:
                bpy.ops.object.mode_set(mode="OBJECT")
            except Exception:
                pass
    if DEBUG["vertex_tint"]:
        _add_vertex_tint(obj, name)
    for coll in list(obj.users_collection):
        coll.objects.unlink(obj)
    collection.objects.link(obj)
    tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
    log.line("piece %-46s tris=%-7d mats=%d"
             % (name, tris, len(obj.data.materials)))
    return obj


def _add_vertex_tint(obj, name):
    """Deterministic per-vertex value variation; multiplies in Unreal so
    tiling breakup survives FBX even before textures are baked."""
    rng = random.Random(DEBUG["seed"] + sum(name.encode("utf-8")))
    mesh = obj.data
    layer = mesh.color_attributes.new(name="Tint", type="FLOAT_COLOR",
                                      domain="POINT")
    for i, vert in enumerate(mesh.vertices):
        v = 0.88 + 0.12 * math.sin(vert.co.x * 2.1 + vert.co.y * 1.7
                                   + vert.co.z * 2.9)
        v *= rng.uniform(0.96, 1.0)
        layer.data[i].color = (v, v, v, 1.0)


# --------------------------------------------------------------------------
# SCENE / EXPORT / PREVIEW
# --------------------------------------------------------------------------
def reset_scene(log):
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for block in (bpy.data.meshes, bpy.data.materials, bpy.data.cameras,
                  bpy.data.lights):
        for item in list(block):
            block.remove(item)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    log.line("scene reset, metric units, 1 unit = 1 m")


def get_collection(name):
    coll = bpy.data.collections.get(name)
    if coll is None:
        coll = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(coll)
    return coll


def place_copy(src, collection, loc, rot_z=0.0, scale=1.0):
    """Linked duplicate for preview assemblies (shares mesh, cheap)."""
    dup = src.copy()
    dup.location = loc
    dup.rotation_euler = (0, 0, rot_z)
    dup.scale = (scale, scale, scale)
    collection.objects.link(dup)
    return dup


def export_pieces(pieces, out_dir, tag, log):
    """One FBX per modular piece (origin at floor) + one combined set."""
    if not DEBUG["export_fbx"]:
        log.line("FBX export disabled by DEBUG/CLI")
        return []
    fbx_dir = os.path.join(out_dir, "export", "fbx")
    os.makedirs(fbx_dir, exist_ok=True)
    written = []
    for obj in pieces:
        saved_loc = tuple(obj.location)
        saved_rot = tuple(obj.rotation_euler)
        obj.location = (0, 0, 0)
        obj.rotation_euler = (0, 0, 0)
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        path = os.path.join(fbx_dir, obj.name + ".fbx")
        bpy.ops.export_scene.fbx(
            filepath=path, use_selection=True, apply_unit_scale=True,
            apply_scale_options="FBX_SCALE_ALL", object_types={"MESH"},
            mesh_smooth_type="FACE", use_mesh_modifiers=True,
            add_leaf_bones=False, axis_forward="-Z", axis_up="Y")
        obj.location = saved_loc
        obj.rotation_euler = saved_rot
        written.append(path)
        log.line("FBX " + path)
    blend_path = os.path.join(out_dir, "export", tag + ".blend")
    bpy.ops.wm.save_as_mainfile(filepath=blend_path)
    log.line("BLEND " + blend_path)
    return written


def setup_preview(log, cam_loc, cam_target, sun_colour, sun_energy,
                  world_hex, points=()):
    """Camera + lights + dark world for the optional EEVEE still.
    Lights live outside the export collections on purpose."""
    scene = bpy.context.scene
    for engine in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE"):
        try:
            scene.render.engine = engine
            break
        except Exception:
            continue
    scene.render.resolution_x, scene.render.resolution_y = 1600, 1000
    try:
        scene.view_settings.view_transform = "Filmic"
        scene.view_settings.look = "Medium High Contrast"
    except Exception as exc:
        log.warn("view transform fallback (AgX default kept): %s" % exc)
    world = bpy.data.worlds.new("FR_World") if not scene.world else scene.world
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = hex_to_linear(world_hex)
        bg.inputs[1].default_value = 0.55
    cam_data = bpy.data.cameras.new("FR_PreviewCam")
    cam_data.lens = 32
    cam = bpy.data.objects.new("FR_PreviewCam", cam_data)
    scene.collection.objects.link(cam)
    cam.location = cam_loc
    direction = Vector(cam_target) - Vector(cam_loc)
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    sun_data = bpy.data.lights.new("FR_Sun", "SUN")
    sun_data.energy, sun_data.color = sun_energy, sun_colour[:3]
    sun = bpy.data.objects.new("FR_Sun", sun_data)
    scene.collection.objects.link(sun)
    sun.rotation_euler = (math.radians(52), 0, math.radians(35))
    for i, (loc, colour_hex, energy) in enumerate(points):
        data = bpy.data.lights.new("FR_Point%d" % i, "POINT")
        data.energy = energy
        data.color = hex_to_linear(colour_hex)[:3]
        data.shadow_soft_size = 0.4
        lamp = bpy.data.objects.new("FR_Point%d" % i, data)
        lamp.location = loc
        scene.collection.objects.link(lamp)
    log.line("preview camera/lights set (engine=%s)" % scene.render.engine)


def render_preview(out_dir, tag, log):
    if not DEBUG["render_preview"]:
        log.line("preview render skipped (pass --render to enable)")
        return None
    path = os.path.join(out_dir, "export", tag + "_preview.png")
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    log.line("PREVIEW PNG " + path)
    return path


def parse_cli(argv, log):
    """Args after `--`: --out DIR --no-export --no-assembly --render
    --detail high|low. Returns out_dir."""
    out_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                           "export_out")
    args = argv[argv.index("--") + 1:] if "--" in argv else []
    i = 0
    while i < len(args):
        arg = args[i]
        if arg == "--out" and i + 1 < len(args):
            out_dir = args[i + 1]
            i += 2
            continue
        if arg == "--no-export":
            DEBUG["export_fbx"] = False
        elif arg == "--no-assembly":
            DEBUG["build_assembly"] = False
        elif arg == "--render":
            DEBUG["render_preview"] = True
        elif arg == "--detail" and i + 1 < len(args):
            DEBUG["detail"] = args[i + 1]
            i += 1
        else:
            log.warn("unknown CLI arg ignored: " + arg)
        i += 1
    os.makedirs(out_dir, exist_ok=True)
    log.line("out_dir=" + out_dir)
    return out_dir
