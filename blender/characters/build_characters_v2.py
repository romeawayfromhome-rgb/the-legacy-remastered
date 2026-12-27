#!/usr/bin/env python3
"""
Forbidden Realms - Blender character detail pass v0.3.0 (Dec 27, 2026)
Author/vision: Alexander "Legendary Godking" Lerbakken. Coordinator/co-author: Clifford.
Shared humanoid skeleton per shared-skeleton-spec.md; mesh parts are sculpted-profile
lathes / beveled plates / cloth panels with procedural PBR (noise color breakup,
bump, roughness variation), joined into one skinned mesh with vertex groups named
exactly as bones. Idle/Run/Attack/Death actions authored on the shared rig.
Seven trim colors: Trim_red/blue/green/yellow/purple/orange/white materials in the
.blend (fake-user); swap the Trim_* slot to recolor a hero for duplicate-class play.
Shield-off trick: REF_dagger_holdpoint (hide_render) sits at the shield_L socket so
the off-hand hold point stays visible while modeling with the shield hidden.
Log + debug: build.log + DEBUG dict written beside outputs; version below.
Usage: blender -b --python build_characters.py -- <outdir> <char,char,...>
"""
import bpy, bmesh, math, os, sys, json, random
from mathutils import Vector, Euler, Quaternion

VERSION = "0.3.0"
random.seed(27)
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = ARGS[0] if len(ARGS) > 0 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")
WANT = ARGS[1].split(",") if len(ARGS) > 1 else ["dwarf", "warrior", "knight", "archer",
                                                  "wizard", "warlock", "valkyrie", "jester"]
TEXDIR = ARGS[2] if len(ARGS) > 2 else os.path.join(OUT, "textures")
os.makedirs(OUT, exist_ok=True)
LOG = []
def log(*a):
    s = " ".join(str(x) for x in a); LOG.append(s); print("[FR]", s, flush=True)

TRIM_COLORS = {"red": (0.55, 0.02, 0.02), "blue": (0.02, 0.10, 0.55),
               "green": (0.03, 0.45, 0.05), "yellow": (0.65, 0.45, 0.02),
               "purple": (0.30, 0.03, 0.50), "orange": (0.65, 0.22, 0.01),
               "white": (0.85, 0.85, 0.82)}

# ---------------------------------------------------------------- materials

DETAIL_FILE = {"steel": "steel", "steel_dark": "steel", "bronze": "steel", "chain": "chain",
               "leather": "leather", "under": "leather", "cloth": "cloth", "cape": "cloth",
               "trim": "cloth", "fur": "fur", "hair": "hair", "skin": "skin", "wood": "wood",
               "ground": "stone"}
DETAIL_SCALE = {"steel": 2.0, "steel_dark": 2.0, "bronze": 2.6, "chain": 2.7, "leather": 2.3,
                "under": 2.8, "cloth": 2.7, "cape": 2.3, "trim": 3.0, "fur": 3.4, "hair": 3.8,
                "skin": 3.0, "wood": 2.5, "ground": 0.32}
METAL_ROLES = ("steel", "steel_dark", "bronze", "chain")

def make_mat(name, color, metallic=0.0, rough=0.6, emission=0.0, noise_scale=6.0,
             bump=0.35, sheen=0.0, role=None):
    """Layered PBR: base ramp x generated detail texture (box projection) x AO,
    pointiness edge-wear (bright worn metal / dark grime), chained bump, SSS skin."""
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True; m.use_fake_user = True
    color = tuple(c ** 1.9 for c in color)
    nt = m.node_tree; bsdf = nt.nodes["Principled BSDF"]
    tex = nt.nodes.new("ShaderNodeTexCoord")
    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = noise_scale
    noise.inputs["Detail"].default_value = 7.0
    noise.inputs["Roughness"].default_value = 0.8
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].color = tuple(c * 0.42 for c in color) + (1,)
    ramp.color_ramp.elements[1].color = tuple(min(1.0, c * 1.3 + 0.012) for c in color) + (1,)
    nt.links.new(tex.outputs["Object"], noise.inputs["Vector"])
    nt.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
    base_out = ramp.outputs["Color"]
    bump_prev = None
    # generated detail texture
    dfile = DETAIL_FILE.get(role)
    dpath = os.path.join(TEXDIR, f"detail_{dfile}.png") if dfile else None
    if dpath and os.path.exists(dpath):
        img = bpy.data.images.load(dpath)
        mapping = nt.nodes.new("ShaderNodeMapping")
        sc_ = DETAIL_SCALE.get(role, 2.5)
        mapping.inputs["Scale"].default_value = (sc_, sc_, sc_)
        inode = nt.nodes.new("ShaderNodeTexImage")
        inode.image = img; inode.projection = "BOX"; inode.projection_blend = 0.35
        nt.links.new(tex.outputs["Object"], mapping.inputs["Vector"])
        nt.links.new(mapping.outputs["Vector"], inode.inputs["Vector"])
        bright = nt.nodes.new("ShaderNodeVectorMath"); bright.operation = "SCALE"
        bright.inputs["Scale"].default_value = 1.72
        nt.links.new(inode.outputs["Color"], bright.inputs[0])
        mixd = nt.nodes.new("ShaderNodeMixRGB"); mixd.blend_type = "MULTIPLY"
        mixd.inputs["Fac"].default_value = 0.82
        nt.links.new(base_out, mixd.inputs["Color1"])
        nt.links.new(bright.outputs["Vector"], mixd.inputs["Color2"])
        base_out = mixd.outputs["Color"]
        bw = nt.nodes.new("ShaderNodeRGBToBW")
        nt.links.new(inode.outputs["Color"], bw.inputs["Color"])
        rr = nt.nodes.new("ShaderNodeMapRange")
        rr.inputs["To Min"].default_value = max(0.08, rough - 0.30)
        rr.inputs["To Max"].default_value = min(1.0, rough + 0.28)
        nt.links.new(bw.outputs["Val"], rr.inputs["Value"])
        nt.links.new(rr.outputs["Result"], bsdf.inputs["Roughness"])
        bump_img = nt.nodes.new("ShaderNodeBump")
        bump_img.inputs["Strength"].default_value = min(1.0, bump * 1.15)
        bump_img.inputs["Distance"].default_value = 0.010
        nt.links.new(bw.outputs["Val"], bump_img.inputs["Height"])
        bump_prev = bump_img.outputs["Normal"]
    else:
        rramp = nt.nodes.new("ShaderNodeMapRange")
        rramp.inputs["To Min"].default_value = max(0.08, rough - 0.26)
        rramp.inputs["To Max"].default_value = min(1.0, rough + 0.24)
        nt.links.new(noise.outputs["Fac"], rramp.inputs["Value"])
        nt.links.new(rramp.outputs["Result"], bsdf.inputs["Roughness"])
    # edge wear / grime from pointiness (Cycles)
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    pramp = nt.nodes.new("ShaderNodeValToRGB")
    pramp.color_ramp.elements[0].position = 0.44
    pramp.color_ramp.elements[0].color = (0, 0, 0, 1)
    pramp.color_ramp.elements[1].position = 0.60
    wear_amt = 0.62 if role in METAL_ROLES else 0.34
    pramp.color_ramp.elements[1].color = (wear_amt, wear_amt, wear_amt, 1)
    nt.links.new(geo.outputs["Pointiness"], pramp.inputs["Fac"])
    mixw = nt.nodes.new("ShaderNodeMixRGB")
    worn = (0.55, 0.56, 0.58, 1) if role in METAL_ROLES else tuple(c * 0.30 for c in color) + (1,)
    mixw.inputs["Color2"].default_value = worn
    nt.links.new(pramp.outputs["Color"], mixw.inputs["Fac"])
    nt.links.new(base_out, mixw.inputs["Color1"])
    base_out = mixw.outputs["Color"]
    # baked-in crevice AO (Cycles AO node)
    ao = nt.nodes.new("ShaderNodeAmbientOcclusion")
    ao.inputs["Distance"].default_value = 0.38
    try: ao.samples = 8
    except Exception: pass
    mixa = nt.nodes.new("ShaderNodeMixRGB"); mixa.blend_type = "MULTIPLY"
    mixa.inputs["Fac"].default_value = 0.58
    nt.links.new(base_out, mixa.inputs["Color1"])
    nt.links.new(ao.outputs["Color"], mixa.inputs["Color2"])
    nt.links.new(mixa.outputs["Color"], bsdf.inputs["Base Color"])
    # chained bump: detail -> noise
    bumpn = nt.nodes.new("ShaderNodeBump")
    bumpn.inputs["Strength"].default_value = bump * 0.7
    bumpn.inputs["Distance"].default_value = 0.008
    nt.links.new(noise.outputs["Fac"], bumpn.inputs["Height"])
    if bump_prev: nt.links.new(bump_prev, bumpn.inputs["Normal"])
    nt.links.new(bumpn.outputs["Normal"], bsdf.inputs["Normal"])
    bsdf.inputs["Metallic"].default_value = metallic
    if "Specular IOR Level" in bsdf.inputs:
        bsdf.inputs["Specular IOR Level"].default_value = 0.5
    if role == "skin" and "Subsurface Weight" in bsdf.inputs:
        bsdf.inputs["Subsurface Weight"].default_value = 0.32
        bsdf.inputs["Subsurface Scale"].default_value = 0.012
        if "Subsurface Radius" in bsdf.inputs:
            bsdf.inputs["Subsurface Radius"].default_value = (1.0, 0.38, 0.22)
    if sheen and "Sheen Weight" in bsdf.inputs:
        bsdf.inputs["Sheen Weight"].default_value = sheen
        if "Sheen Color" in bsdf.inputs:
            bsdf.inputs["Sheen Color"].default_value = tuple(min(1.0, c * 1.3) for c in color) + (1,)
    if emission:
        bsdf.inputs["Emission Color"].default_value = tuple(color) + (1,)
        bsdf.inputs["Emission Strength"].default_value = emission
    return m


def palette(spec):
    out = {}
    bump_map = {"chain": 1.0, "fur": 0.85, "hair": 0.7, "leather": 0.7, "under": 0.7,
                "steel": 0.5, "steel_dark": 0.5, "bronze": 0.5, "cloth": 0.45, "cape": 0.45,
                "skin": 0.32, "wood": 0.6}
    for role, v in spec.items():
        em = v[3] if len(v) > 3 else 0.0
        ns = 16.0 if role in ("chain", "fur", "hair") else 7.0
        out[role] = make_mat(f"{CUR}_{role}", v[0], v[1], v[2], em, ns,
                             bump_map.get(role, 0.45), role=role,
                             sheen=0.55 if role in ("cloth", "cape") else 0.0)
    if "under" not in out:  # dark gambeson/chain underlayer seen in armor gaps
        out["under"] = make_mat(f"{CUR}_under", (0.075, 0.06, 0.05), 0.15, 0.85,
                                noise_scale=14.0, bump=0.7, role="under")
    for cname, col in TRIM_COLORS.items():
        make_mat(f"Trim_{cname}", col, 0.15, 0.42, emission=0.42, noise_scale=5.0,
                 bump=0.3, role="trim")
    out["trim"] = bpy.data.materials[f"Trim_{CUR_TRIM}"]
    out["eye"] = make_mat("eye_dark", (0.012, 0.010, 0.010), 0.0, 0.12, bump=0.05)
    out["eyewhite"] = make_mat("eye_white", (0.82, 0.80, 0.76), 0.0, 0.18, bump=0.05)
    out["lip"] = make_mat(f"{CUR}_lip", (0.34, 0.13, 0.11), 0.0, 0.5, bump=0.2, role="skin")
    return out

def _finish(obj, mat, bone, weapon=False, smooth=True):
    if mat: obj.data.materials.append(mat)
    if smooth:
        for p in obj.data.polygons: p.use_smooth = True
    try:
        wn = obj.modifiers.new("wn", "WEIGHTED_NORMAL"); wn.keep_sharp = True
    except Exception: pass
    (WEAPON if weapon else PARTS).append((obj, bone))
    return obj

def ell(loc, scale, mat, bone, rot=(0, 0, 0), weapon=False, seg=24):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=max(8, seg // 2), location=loc)
    o = bpy.context.object; o.scale = scale; o.rotation_euler = rot
    return _finish(o, mat, bone, weapon)

def bbox(loc, size, mat, bone, rot=(0, 0, 0), weapon=False, bevel=0.012):
    bpy.ops.mesh.primitive_cube_add(location=loc)
    o = bpy.context.object; o.dimensions = size; o.rotation_euler = rot
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    mod = o.modifiers.new("bev", "BEVEL"); mod.width = min(bevel, min(size) * 0.45); mod.segments = 4
    return _finish(o, mat, bone, weapon, smooth=False)

def cone(loc, r1, r2, depth, mat, bone, rot=(0, 0, 0), weapon=False, verts=16):
    bpy.ops.mesh.primitive_cone_add(vertices=verts, radius1=r1, radius2=r2, depth=depth, location=loc)
    o = bpy.context.object; o.rotation_euler = rot
    return _finish(o, mat, bone, weapon)

def torus(loc, major, minor, mat, bone, rot=(0, 0, 0), scale=(1, 1, 1), weapon=False):
    bpy.ops.mesh.primitive_torus_add(major_radius=major, minor_radius=minor,
                                     major_segments=32, minor_segments=10, location=loc)
    o = bpy.context.object; o.rotation_euler = rot; o.scale = scale
    return _finish(o, mat, bone, weapon)

def _mesh_obj(name, verts, faces, uvs=None):
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces); me.update()
    if uvs:
        layer = me.uv_layers.new(name="UVMap")
        for loop in me.loops: layer.data[loop.index].uv = uvs[loop.vertex_index]
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    return o


def tube(p1, p2, r1, r2, mat, bone, weapon=False, bulge=1.10, seg=20, cap=True, flat=0.84):
    """Tapered limb/shaft: narrow tendons at ends, muscle peak in upper third,
    elliptical (flattened front-back) section - no balloon profile."""
    p1, p2 = Vector(p1), Vector(p2); axis = p2 - p1; length = axis.length
    b = 1.0 + (bulge - 1.0) * 0.38
    prof = [(0.0, r1 * 0.84), (0.14, r1 * b), (0.38, (r1 * 0.72 + r2 * 0.28) * 0.99),
            (0.68, (r1 * 0.38 + r2 * 0.62) * 0.94), (0.90, r2 * 0.92), (1.0, r2 * 0.82)]
    verts, faces, uvs = [], [], []
    for ti, (t, r) in enumerate(prof):
        for i in range(seg):
            a = 2 * math.pi * i / seg
            rr = r * (1.0 - 0.045 * math.cos(2 * a))
            verts.append((rr * math.cos(a), rr * flat * math.sin(a), t * length))
            uvs.append((i / seg, t))
    for ti in range(len(prof) - 1):
        for i in range(seg):
            a, bb = ti * seg + i, ti * seg + (i + 1) % seg
            faces.append((a, bb, bb + seg, a + seg))
    if cap:
        c0 = len(verts); verts.append((0, 0, -r1 * 0.34)); uvs.append((0.5, 0))
        c1 = len(verts); verts.append((0, 0, length + r2 * 0.34)); uvs.append((0.5, 1))
        top = (len(prof) - 1) * seg
        for i in range(seg):
            faces.append((c0, (i + 1) % seg, i))
            faces.append((c1, top + i, top + (i + 1) % seg))
    o = _mesh_obj("tube", verts, faces, uvs)
    o.location = p1
    o.rotation_mode = "QUATERNION"
    o.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(axis.normalized())
    return _finish(o, mat, bone, weapon)


def lathe(center, profile, mat, bone, sx=1.0, sy=0.72, weapon=False, seg=36,
          cap_top=True, flute=0.0, flute_freq=9):
    """Vertical profile lathe, elliptical section, optional vertical cloth fluting.
    No subsurf (subsurf was inflating every torso/robe into a balloon)."""
    verts, faces, uvs = [], [], []
    for ti, (dz, r) in enumerate(profile):
        for i in range(seg):
            a = 2 * math.pi * i / seg
            rr = r * (1.0 + flute * math.sin(a * flute_freq + dz * 2.2))
            verts.append((center[0] + rr * sx * math.cos(a),
                          center[1] + rr * sy * math.sin(a), center[2] + dz))
            uvs.append((i / seg, ti / max(1, len(profile) - 1)))
    for ti in range(len(profile) - 1):
        for i in range(seg):
            a, bb = ti * seg + i, ti * seg + (i + 1) % seg
            faces.append((a, bb, bb + seg, a + seg))
    if cap_top:
        c = len(verts)
        verts.append((center[0], center[1], center[2] + profile[-1][0] + 0.025)); uvs.append((0.5, 1))
        top = (len(profile) - 1) * seg
        for i in range(seg): faces.append((c, top + i, top + (i + 1) % seg))
    o = _mesh_obj("lathe", verts, faces, uvs)
    return _finish(o, mat, bone, weapon)


def panel(top, width, length, mat, bone, facing=-1, jag=0.10, curve=0.06, tilt=0.10,
          cols=13, rows=11, fold=0.038):
    """Cloth panel with real fold displacement (grows toward hem), tattered hem."""
    verts, faces, uvs = [], [], []
    for r in range(rows + 1):
        t = r / rows
        for c in range(cols + 1):
            u = c / cols - 0.5
            hem = 0.0
            if r == rows:
                hem = jag * (0.45 + 0.55 * math.sin(u * 23.0 + 1.7)) \
                    + jag * 0.7 * max(0.0, math.sin(u * 41.0))
            x = top[0] + u * width * (1.0 + 0.30 * t) + 0.012 * math.sin(t * 5.0 + u * 9.0)
            y = top[1] + facing * (curve * math.cos(u * math.pi) + tilt * t * length
                                   + fold * math.sin(u * 21.0 + 1.3) * (0.25 + 0.75 * t))
            z = top[2] - t * length + hem
            verts.append((x, y, z)); uvs.append((c / cols, 1 - t))
    for r in range(rows):
        for c in range(cols):
            a = r * (cols + 1) + c
            faces.append((a, a + 1, a + cols + 2, a + cols + 1))
    o = _mesh_obj("panel", verts, faces, uvs)
    sol = o.modifiers.new("sol", "SOLIDIFY"); sol.thickness = 0.005
    return _finish(o, mat, bone)

def prism(outline, thick, loc, mat, bone, rot=(0, 0, 0), weapon=False):
    """Extruded 2D outline (blade/shield/emblem) in local XY, thickness in Z."""
    n = len(outline); verts, faces, uvs = [], [], []
    for z in (-thick / 2, thick / 2):
        for (x, y) in outline: verts.append((x, y, z)); uvs.append((x + 0.5, y + 0.5))
    faces.append(tuple(range(n - 1, -1, -1))); faces.append(tuple(range(n, 2 * n)))
    for i in range(n):
        j = (i + 1) % n; faces.append((i, j, j + n, i + n))
    o = _mesh_obj("prism", verts, faces, uvs)
    o.location = loc; o.rotation_euler = rot
    bev = o.modifiers.new("bev", "BEVEL"); bev.width = min(0.008, thick * 0.3); bev.segments = 2
    return _finish(o, mat, bone, weapon, smooth=False)


def shell(center, profile, mat, bone, arc_center=-math.pi / 2, arc=2.5, sx=1.0, sy=0.72,
          thick=0.012, seg=22, weapon=False):
    """Hard-surface armor shell: partial lathe arc with thickness. Front=-Y (arc_center
    -pi/2), back=+Y (pi/2), left=+X (0), right=-X (pi). Layer over dark underlayer."""
    verts, faces, uvs = [], [], []
    for ti, (dz, r) in enumerate(profile):
        for i in range(seg + 1):
            a = arc_center - arc / 2 + arc * i / seg
            verts.append((center[0] + r * sx * math.cos(a),
                          center[1] + r * sy * math.sin(a), center[2] + dz))
            uvs.append((i / seg, ti / max(1, len(profile) - 1)))
    for ti in range(len(profile) - 1):
        for i in range(seg):
            a, bb = ti * (seg + 1) + i, ti * (seg + 1) + i + 1
            faces.append((a, bb, bb + seg + 1, a + seg + 1))
    o = _mesh_obj("shell", verts, faces, uvs)
    sol = o.modifiers.new("sol", "SOLIDIFY"); sol.thickness = thick
    bev = o.modifiers.new("bev", "BEVEL"); bev.width = 0.004; bev.segments = 2
    return _finish(o, mat, bone, weapon)

def shell_axis(p1, p2, radii, mat, bone, facing=(0, -1, 0), arc=2.6, thick=0.010, seg=16):
    """Armor shell along a limb axis (vambrace/greave/cuisse), arc facing `facing`."""
    p1, p2 = Vector(p1), Vector(p2); axis = (p2 - p1).normalized()
    f = Vector(facing) - axis * Vector(facing).dot(axis); f.normalize()
    u = axis.cross(f)
    verts, faces, uvs = [], [], []
    for ti, (t, r) in enumerate(radii):
        c = p1.lerp(p2, t)
        for i in range(seg + 1):
            th = -arc / 2 + arc * i / seg
            v = c + r * (math.cos(th) * f + math.sin(th) * u)
            verts.append(tuple(v)); uvs.append((i / seg, t))
    for ti in range(len(radii) - 1):
        for i in range(seg):
            a, bb = ti * (seg + 1) + i, ti * (seg + 1) + i + 1
            faces.append((a, bb, bb + seg + 1, a + seg + 1))
    o = _mesh_obj("shell_axis", verts, faces, uvs)
    sol = o.modifiers.new("sol", "SOLIDIFY"); sol.thickness = thick
    bev = o.modifiers.new("bev", "BEVEL"); bev.width = 0.0035; bev.segments = 2
    return _finish(o, mat, bone)

def card(top, length, width, mat, bone, out=(0, -1), sway=0.0, flare=0.22, taper=0.72):
    """Hair/fur/feather card: tapered hanging strip, center tip longest."""
    top = Vector(top); outv = Vector((out[0], out[1], 0))
    if outv.length: outv.normalize()
    tang = Vector((-outv.y, outv.x, 0))
    cols, rows = 2, 5; verts, faces, uvs = [], [], []
    for r in range(rows + 1):
        t = r / rows
        c = top + outv * (flare * length * t * t) + Vector((sway * t, 0, -length * t))
        w = width * (1.0 - taper * t) / 2
        for ci in range(cols + 1):
            u = ci / cols - 0.5
            tip = length * 0.10 if (r == rows and ci == 1) else 0.0
            v = c + tang * (u * 2 * w) + Vector((0, 0, -tip))
            verts.append(tuple(v)); uvs.append((ci / cols, 1 - t))
    for r in range(rows):
        for ci in range(cols):
            a = r * (cols + 1) + ci
            faces.append((a, a + 1, a + cols + 2, a + cols + 1))
    o = _mesh_obj("card", verts, faces, uvs)
    sol = o.modifiers.new("sol", "SOLIDIFY"); sol.thickness = 0.0035
    return _finish(o, mat, bone)

def hair_cards(L, mat, length=0.34, count=26, arc=4.4, bone="head", width=0.045):
    """Strand cards around sides/back of head (arc centered on back, +Y)."""
    hd, hr = L["head"], 0.068 * L["H"]
    for i in range(count):
        t = -arc / 2 + arc * i / max(1, count - 1)  # 0=back, +-pi=front
        x = hr * 0.94 * math.sin(t); y = hd.y + hr * 0.90 * math.cos(t)
        ln = length * (0.82 + 0.30 * abs(math.sin(i * 2.39)))
        card((x, y, hd.z + hr * 0.62), ln, width, mat, bone,
             out=(math.sin(t), math.cos(t)), sway=0.012 * math.sin(i * 3.7), flare=0.30)

def beard_cards(L, mat, length=0.34, count=17, width=0.042):
    hd, hr = L["head"], 0.068 * L["H"]
    for i in range(count):
        t = -1.05 + 2.10 * i / max(1, count - 1)
        x = hr * 0.82 * math.sin(t); y = hd.y - hr * 0.80 * math.cos(t)
        ln = length * (1.0 - 0.38 * abs(t) / 1.05) * (0.9 + 0.18 * abs(math.sin(i * 2.9)))
        card((x, y, hd.z - hr * 0.52), ln, width, mat, "head",
             out=(0.45 * math.sin(t), -1), sway=0.008 * math.sin(i * 4.1), flare=0.16)

def pauldron_lames(sh, sx, bulk, mat, bone, spikes=False):
    """Layered shell lames over shoulder + dome cop + riveted rim (not ellipsoids)."""
    arc_c = 0.0 if sx > 0 else math.pi
    ell((sh.x + sx * 0.012, sh.y, sh.z + 0.052), (0.104 * bulk, 0.106 * bulk, 0.062 * bulk),
        mat, bone, rot=(0, sx * 0.30, 0))
    for i in range(4):
        r = (0.112 + i * 0.007) * bulk
        z = sh.z + 0.045 - i * 0.046
        shell((sh.x + sx * (0.008 + i * 0.010), sh.y, z - 0.052),
              [(0, r), (0.030, r * 0.99), (0.058, r * 0.90)], mat, bone,
              arc_center=arc_c, arc=2.75, sx=1.0, sy=1.0, thick=0.011)
    rivets((sh.x + sx * 0.118 * bulk, sh.y - 0.075 * bulk, sh.z - 0.10),
           (sh.x + sx * 0.118 * bulk, sh.y + 0.075 * bulk, sh.z - 0.10), 5, 0.0075,
           M.get("steel_dark", mat), bone)
    if spikes:
        cone((sh.x + sx * 0.045, sh.y, sh.z + 0.155), 0.024, 0.002, 0.135, mat, bone,
             rot=(0, sx * -0.32, 0), verts=12)

def cuirass(L, bulk, mat, trim=True, female=False):
    """Front+back shell plates over underlayer, central ridge, fauld band, rivets."""
    H, W = L["H"], L["W"]
    prof = [(0, 0.152), (0.07 * H, 0.160), (0.14 * H, 0.176), (0.205 * H, 0.172),
            (0.26 * H, 0.140)]
    prof = [(dz, r * W * bulk) for dz, r in prof]
    shell((0, 0, 0.545 * H), prof, mat, "spine_02", arc_center=-math.pi / 2, arc=2.55,
          sx=1.0, sy=0.70, thick=0.013)
    shell((0, 0, 0.545 * H), prof, mat, "spine_02", arc_center=math.pi / 2, arc=2.55,
          sx=1.0, sy=0.70, thick=0.013)
    if female:
        for s in (1, -1):
            ell((s * 0.066 * W, -0.104 * bulk, 0.712 * H), (0.056, 0.034, 0.058), mat, "spine_02")
    # central ridge + trim inlay (thin, inset - not a neon tube)
    bbox((0, -0.126 * W * bulk, 0.685 * H), (0.020, 0.014, 0.30 * H), mat, "spine_02",
         rot=(0.06, 0, 0), bevel=0.004)
    if trim:
        bbox((0, -0.134 * W * bulk, 0.685 * H), (0.007, 0.006, 0.26 * H), M["trim"],
             "spine_02", rot=(0.06, 0, 0), bevel=0.002)
    for i in range(2):  # fauld lames
        shell((0, 0, (0.545 - i * 0.026) * H),
              [(0, (0.158 + i * 0.006) * W * bulk), (0.028 * H, (0.154 + i * 0.006) * W * bulk)],
              mat, "pelvis", arc_center=-math.pi / 2, arc=3.6, sx=1.0, sy=0.70, thick=0.010)
    rivets((-0.11 * W * bulk, -0.098 * bulk, 0.565 * H),
           (0.11 * W * bulk, -0.098 * bulk, 0.565 * H), 7, 0.0068,
           M.get("steel_dark", mat), "pelvis")


def braid(start, length, r, mat, bone, sway=0.02):
    """Three-strand twisted braid (helix tubes) + card tuft - replaces bead spheres."""
    start = Vector(start); steps = max(8, int(length / 0.026))
    for strand in range(3):
        prev = None
        for i in range(steps + 1):
            t = i / steps
            a = t * length * 26.0 + strand * 2.094
            rr = r * 0.52 * (1.0 - 0.30 * t)
            p = start + Vector((rr * math.cos(a) + sway * math.sin(t * 6.0),
                                rr * math.sin(a) * 0.8 - 0.012 * t, -t * length))
            if prev is not None:
                tube(tuple(prev), tuple(p), r * 0.40, r * 0.38, mat, bone,
                     seg=8, bulge=1.0, cap=False, flat=1.0)
            prev = p
    for i in range(5):
        card(tuple(start + Vector(((i - 2) * r * 0.35, -0.01, -length))),
             r * 2.6, r * 0.85, mat, bone, out=((i - 2) * 0.25, -0.6), flare=0.35)


def fur_ring(center, radius, mat, bone, count=26, size=0.09, tilt=0.7):
    """Two staggered rows of thin fur spikes, varied length/tilt."""
    for row, (rad, sz, zz) in enumerate(((radius, size, 0.0), (radius * 0.86, size * 0.78, size * 0.42))):
        n = int(count * (1.5 if row == 0 else 1.15))
        for i in range(n):
            a = 2 * math.pi * (i + row * 0.37) / n
            vary = 0.78 + 0.45 * abs(math.sin(i * 12.9898 + row * 4.7))
            x = center[0] + rad * math.cos(a); y = center[1] + rad * 0.8 * math.sin(a)
            cone((x, y, center[2] + zz - sz * 0.3), sz * 0.30, 0.002, sz * 1.85 * vary,
                 mat, bone, rot=(math.pi + tilt * math.sin(a), -tilt * math.cos(a), 0), verts=7)

def rivets(p1, p2, n, r, mat, bone, weapon=False):
    for i in range(n):
        t = i / max(1, n - 1)
        ell(tuple(Vector(p1).lerp(Vector(p2), t)), (r, r, r), mat, bone, weapon=weapon, seg=10)

def chain(p1, p2, n, r, mat, bone, sag=0.06):
    for i in range(n):
        t = i / max(1, n - 1); p = Vector(p1).lerp(Vector(p2), t)
        p.z -= sag * math.sin(t * math.pi)
        torus(tuple(p), r, r * 0.32, mat, bone, rot=(0, math.pi / 2 if i % 2 else 0, 0))

# ---------------------------------------------------------------- skeleton
def landmarks(H, W):
    L = {}
    L["pelvis"] = Vector((0, 0, 0.52 * H)); L["waist"] = Vector((0, 0, 0.60 * H))
    L["chest"] = Vector((0, 0, 0.70 * H)); L["neck"] = Vector((0, 0, 0.815 * H))
    L["head"] = Vector((0, -0.01, 0.895 * H)); L["top"] = H
    for s, sx in (("L", 1), ("R", -1)):
        L[f"clav{s}"] = Vector((sx * 0.07 * W, 0, 0.79 * H))
        L[f"sh{s}"] = Vector((sx * 0.215 * W, 0, 0.775 * H))
        L[f"el{s}"] = Vector((sx * 0.305 * W, -0.015, 0.625 * H))
        L[f"wr{s}"] = Vector((sx * 0.355 * W, -0.045, 0.495 * H))
        L[f"hip{s}"] = Vector((sx * 0.095 * W, 0, 0.515 * H))
        L[f"knee{s}"] = Vector((sx * 0.115 * W, -0.01, 0.285 * H))
        L[f"ank{s}"] = Vector((sx * 0.125 * W, 0, 0.065 * H))
        L[f"toe{s}"] = Vector((sx * 0.125 * W, -0.17, 0.03 * H))
    L["H"], L["W"] = H, W
    return L

BONES = [  # name, head key/fn, tail, parent
    ("root", "root", "pelvis", None), ("pelvis", "pelvis", "waist", "root"),
    ("spine_01", "waist", "chest", "pelvis"), ("spine_02", "chest", "neck", "spine_01"),
    ("neck", "neck", "head", "spine_02"), ("head", "head", "headtop", "neck")]

def build_armature(name, L):
    arm_data = bpy.data.armatures.new(name + "_rig")
    arm = bpy.data.objects.new(name + "_rig", arm_data)
    bpy.context.collection.objects.link(arm)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="EDIT")
    pts = {"root": Vector((0, 0, 0)), "pelvis": L["pelvis"], "waist": L["waist"],
           "chest": L["chest"], "neck": L["neck"], "head": L["head"],
           "headtop": Vector((0, -0.01, L["top"]))}
    defs = list(BONES)
    for s in "LR":
        pts[f"clav{s}"], pts[f"sh{s}"], pts[f"el{s}"], pts[f"wr{s}"] = L[f"clav{s}"], L[f"sh{s}"], L[f"el{s}"], L[f"wr{s}"]
        pts[f"handtip{s}"] = L[f"wr{s}"] + Vector((0.01 if s == "L" else -0.01, -0.02, -0.11))
        pts[f"hip{s}"], pts[f"knee{s}"], pts[f"ank{s}"], pts[f"toe{s}"] = L[f"hip{s}"], L[f"knee{s}"], L[f"ank{s}"], L[f"toe{s}"]
        defs += [(f"clavicle_{s}", f"clav{s}", f"sh{s}", "spine_02"),
                 (f"upperarm_{s}", f"sh{s}", f"el{s}", f"clavicle_{s}"),
                 (f"forearm_{s}", f"el{s}", f"wr{s}", f"upperarm_{s}"),
                 (f"hand_{s}", f"wr{s}", f"handtip{s}", f"forearm_{s}"),
                 (f"thigh_{s}", f"hip{s}", f"knee{s}", "pelvis"),
                 (f"shin_{s}", f"knee{s}", f"ank{s}", f"thigh_{s}"),
                 (f"foot_{s}", f"ank{s}", f"toe{s}", f"shin_{s}"),
                 (f"toe_{s}", f"toe{s}", f"toe{s}", f"foot_{s}")]
    pts["toeL"] = L["toeL"]; pts["toeR"] = L["toeR"]
    # weapon/shield sockets off hands
    pts["weap_head"] = pts["handtipR"] + Vector((0, -0.03, 0.02))
    pts["weap_tail"] = pts["weap_head"] + Vector((0, -0.05, -0.18))
    pts["shield_head"] = pts["handtipL"] + Vector((0.03, -0.04, 0.05))
    pts["shield_tail"] = pts["shield_head"] + Vector((0.05, -0.02, -0.18))
    defs += [("weapon_R", "weap_head", "weap_tail", "hand_R"),
             ("shield_L", "shield_head", "shield_tail", "hand_L")]
    made = {}
    for bname, hk, tk, parent in defs:
        eb = arm_data.edit_bones.new(bname)
        eb.head = pts[hk]
        eb.tail = pts[tk] if pts[tk] != pts[hk] else pts[hk] + Vector((0, -0.09, 0))
        if parent: eb.parent = made[parent]
        eb.use_connect = False
        made[bname] = eb
    bpy.ops.object.mode_set(mode="OBJECT")
    arm.show_in_front = False
    arm["fr_version"] = VERSION
    arm["trim_colors"] = ",".join(TRIM_COLORS.keys())
    arm["debug"] = "log+debug: build.log beside outputs; REF_dagger_holdpoint = shield-off hold point"
    return arm

# ---------------------------------------------------------------- body kit

def face(L, skin, hair, beard_len=0.0, female=False, elf=False, mask=None):
    """Structured face: narrow cranium, cheekbones, angular jaw, brow ridge, inset
    eyes (white+iris+lid), nose bridge/tip, lips. Beard = cards over dark core."""
    H, hd = L["H"], L["head"]; hr = 0.068 * H * (0.92 if female else 1.0)
    fm = mask or skin
    ell(tuple(hd + Vector((0, hr * 0.10, hr * 0.16))), (hr * 0.80, hr * 0.90, hr * 1.04), fm, "head")
    ell((0, hd.y - hr * 0.30, hd.z - hr * 0.28), (hr * 0.70, hr * 0.62, hr * 0.72), fm, "head")
    for s in (1, -1):  # cheekbones
        ell((s * hr * 0.52, hd.y - hr * 0.62, hd.z - hr * 0.22),
            (hr * 0.30, hr * 0.24, hr * 0.30), fm, "head", seg=16)
    bbox((0, hd.y - hr * 0.34, hd.z - hr * 0.88), (hr * (0.92 if not female else 0.76),
         hr * 0.72, hr * 0.62), fm, "head", rot=(0.18, 0, 0), bevel=hr * 0.16)  # jaw
    ell((0, hd.y - hr * 0.62, hd.z - hr * 1.08), (hr * 0.30, hr * 0.26, hr * 0.22), fm, "head", seg=14)
    # brow ridge + brows
    bbox((0, hd.y - hr * 0.80, hd.z + hr * 0.30), (hr * 1.06, hr * 0.30, hr * 0.24),
         fm, "head", rot=(0.25, 0, 0), bevel=hr * 0.08)
    for s in (1, -1):
        bbox((s * hr * 0.36, hd.y - hr * 0.88, hd.z + hr * 0.36),
             (hr * 0.52, hr * 0.13, hr * 0.11), hair, "head",
             rot=(0.15, 0, s * (-0.30 if not female else -0.12)), bevel=0.003)
        # eye: dark socket, white, iris, upper lid
        ell((s * hr * 0.35, hd.y - hr * 0.80, hd.z + hr * 0.10),
            (hr * 0.21, hr * 0.13, hr * 0.15), M["eye"], "head", seg=14)
        ell((s * hr * 0.35, hd.y - hr * 0.88, hd.z + hr * 0.10),
            (hr * 0.155, hr * 0.09, hr * 0.115), M["eyewhite"], "head", seg=14)
        ell((s * hr * 0.35, hd.y - hr * 0.955, hd.z + hr * 0.10),
            (hr * 0.075, hr * 0.045, hr * 0.085), M["eye"], "head", seg=12)
        bbox((s * hr * 0.35, hd.y - hr * 0.86, hd.z + hr * 0.235),
             (hr * 0.38, hr * 0.10, hr * 0.07), fm, "head", rot=(0.35, 0, 0), bevel=0.002)
        if elf:
            cone((s * hr * 1.18, hd.y + hr * 0.08, hd.z + hr * 0.30), hr * 0.15, 0.002,
                 hr * 1.25, skin, "head", rot=(0, s * 1.30, 0), verts=12)
        else:
            ell((s * hr * 0.82, hd.y + hr * 0.02, hd.z - hr * 0.02),
                (hr * 0.11, hr * 0.20, hr * 0.28), fm, "head", seg=12)
    # nose: bridge wedge + tip + nostril shadow
    bbox((0, hd.y - hr * 0.88, hd.z - hr * 0.02), (hr * 0.24, hr * 0.34, hr * 0.62),
         fm, "head", rot=(0.32, 0, 0), bevel=hr * 0.07)
    ell((0, hd.y - hr * 1.00, hd.z - hr * 0.34), (hr * 0.20, hr * 0.16, hr * 0.16), fm, "head", seg=14)
    ell((0, hd.y - hr * 0.92, hd.z - hr * 0.50), (hr * 0.24, hr * 0.12, hr * 0.09),
        M["eye"], "head", seg=10)
    # lips
    ell((0, hd.y - hr * 0.80, hd.z - hr * 0.72), (hr * 0.30, hr * 0.13, hr * 0.09),
        M["lip"], "head", seg=14)
    ell((0, hd.y - hr * 0.78, hd.z - hr * 0.84), (hr * 0.26, hr * 0.12, hr * 0.10),
        M["lip"], "head", seg=14)
    if beard_len:
        lathe((0, hd.y - hr * 0.62, hd.z - hr * 0.55 - beard_len),
              [(0, 0.014), (beard_len * 0.4, hr * 0.62), (beard_len * 0.8, hr * 0.80),
               (beard_len, hr * 0.52)], hair, "head", sx=1.0, sy=0.66, flute=0.06)
        beard_cards(L, hair, length=beard_len * 1.02, count=19)
        for s in (1, -1):  # mustache cards
            card((s * hr * 0.20, hd.y - hr * 0.92, hd.z - hr * 0.60), hr * 0.85, hr * 0.34,
                 hair, "head", out=(s * 0.55, -1), flare=0.30)


def hair_cap(L, hair, long_back=0.25, sweep=0.0):
    """Swept hair: tight scalp shell offset back + strand cards sides/back/front."""
    H, hd = L["H"], L["head"]; hr = 0.068 * H
    ell((0, hd.y + hr * 0.34, hd.z + hr * 0.42), (hr * 0.88, hr * 0.92, hr * 0.94), hair, "head")
    for i in range(9):  # swept-back top cards
        t = -0.85 + 1.70 * i / 8
        card((hr * 0.78 * math.sin(t), hd.y - hr * 0.55 * math.cos(t), hd.z + hr * 1.02),
             hr * (1.7 + sweep), hr * 0.34, hair, "head",
             out=(0.35 * math.sin(t), 1), flare=0.85)
    if long_back:
        hair_cards(L, hair, length=long_back + hr * 1.2, count=28)
    else:
        hair_cards(L, hair, length=hr * 2.2, count=18, arc=3.6)


def torso(L, bulk, mat, bone_split=True, female=False, bare_chest=False):
    H, W = L["H"], L["W"]
    lathe((0, 0, 0.50 * H), [(0, 0.138 * W * bulk), (0.06 * H, 0.148 * W * bulk),
          (0.12 * H, 0.124 * W * bulk), (0.19 * H, 0.156 * W * bulk),
          (0.26 * H, 0.166 * W * bulk), (0.31 * H, 0.110 * W * bulk)],
          mat, "spine_01", sx=1.0, sy=0.68)
    ell((0, 0.015, 0.798 * H), (0.128 * W * bulk, 0.072 * bulk, 0.048), mat, "spine_02")  # traps
    if female:
        for s in (1, -1):
            ell((s * 0.064 * W, -0.088 * bulk, 0.715 * H), (0.052, 0.034, 0.056), mat, "spine_02")
    elif bare_chest:
        for s in (1, -1):
            ell((s * 0.082 * W * bulk, -0.092 * bulk, 0.722 * H),
                (0.090 * bulk, 0.034, 0.066), mat, "spine_02", rot=(0, 0, s * -0.10))
            for i in range(3):
                ell((s * 0.042 * W * bulk, -0.104 * bulk, (0.662 - i * 0.042) * H),
                    (0.042 * bulk, 0.022, 0.030), mat, "spine_01", seg=14)
            tube((s * 0.115 * W * bulk, -0.06, 0.66 * H), (s * 0.085 * W * bulk, -0.05, 0.56 * H),
                 0.030 * bulk, 0.024 * bulk, mat, "spine_01", seg=12)  # obliques
    tube((0, 0, 0.775 * H), (0, -0.01, 0.858 * H), 0.048 * bulk, 0.044 * bulk,
         M.get("skin", mat), "neck")


def arms(L, bulk, upper_mat, fore_mat, hand_mat, pauldron=None, spikes=False, plate=True):
    for s in "LR":
        sx = 1 if s == "L" else -1
        tube(tuple(L[f"sh{s}"]), tuple(L[f"el{s}"]), 0.054 * bulk, 0.041 * bulk,
             upper_mat, f"upperarm_{s}", bulge=1.28)
        ell(tuple(L[f"sh{s}"] + Vector((sx * 0.012, 0, 0.018))),
            (0.062 * bulk, 0.058 * bulk, 0.072 * bulk), upper_mat, f"upperarm_{s}")  # deltoid
        tube(tuple(L[f"el{s}"]), tuple(L[f"wr{s}"]), 0.046 * bulk, 0.034 * bulk,
             M["under"] if plate else fore_mat, f"forearm_{s}", bulge=1.22)
        if plate:  # vambrace shell over underlayer, gap at wrist/elbow
            p1 = L[f"el{s}"].lerp(L[f"wr{s}"], 0.10); p2 = L[f"el{s}"].lerp(L[f"wr{s}"], 0.94)
            shell_axis(tuple(p1), tuple(p2),
                       [(0, 0.052 * bulk), (0.45, 0.056 * bulk), (1, 0.044 * bulk)],
                       fore_mat, f"forearm_{s}", facing=(sx * 0.55, -1, 0), arc=2.9)
            ell(tuple(L[f"el{s}"] + Vector((0, 0.028, 0))), (0.042 * bulk, 0.034, 0.046 * bulk),
                fore_mat, f"forearm_{s}", seg=16)  # elbow cop
        wr = L[f"wr{s}"]
        bbox((wr.x, wr.y - 0.008, wr.z - 0.052), (0.064 * bulk, 0.036, 0.104), hand_mat,
             f"hand_{s}", rot=(0.15, 0, sx * 0.08), bevel=0.014)
        for f in range(4):  # two-segment tapered fingers, slight curl
            fx = wr.x + (f - 1.5) * 0.0165 * bulk
            ln = (0.052, 0.060, 0.056, 0.044)[f]
            tube((fx, wr.y - 0.026, wr.z - 0.098), (fx, wr.y - 0.040, wr.z - 0.098 - ln * 0.55),
                 0.0088 * bulk, 0.0078, hand_mat, f"hand_{s}", seg=8, bulge=1.0)
            tube((fx, wr.y - 0.040, wr.z - 0.098 - ln * 0.55),
                 (fx, wr.y - 0.058, wr.z - 0.098 - ln), 0.0078, 0.0062,
                 hand_mat, f"hand_{s}", seg=8, bulge=1.0)
        tube((wr.x - sx * 0.030 * bulk, wr.y - 0.028, wr.z - 0.055),
             (wr.x - sx * 0.042 * bulk, wr.y - 0.048, wr.z - 0.105),
             0.010 * bulk, 0.008, hand_mat, f"hand_{s}", seg=8, bulge=1.0)  # thumb
        if pauldron:
            pauldron_lames(L[f"sh{s}"], sx, bulk, pauldron, f"clavicle_{s}", spikes=spikes)


def legs(L, bulk, thigh_mat, shin_mat, boot_mat, armored=False):
    for s in "LR":
        sx = 1 if s == "L" else -1
        tube(tuple(L[f"hip{s}"]), tuple(L[f"knee{s}"]), 0.074 * bulk, 0.052 * bulk,
             thigh_mat, f"thigh_{s}", bulge=1.26)
        tube(tuple(L[f"knee{s}"]), tuple(L[f"ank{s}"]), 0.054 * bulk, 0.037 * bulk,
             M["under"] if armored else shin_mat, f"shin_{s}", bulge=1.30)
        calf = L[f"knee{s}"].lerp(L[f"ank{s}"], 0.30)
        ell((calf.x, calf.y + 0.026, calf.z), (0.046 * bulk, 0.040, 0.085),
            M["under"] if armored else shin_mat, f"shin_{s}", seg=16)
        if armored:
            p1 = L[f"knee{s}"].lerp(L[f"ank{s}"], 0.06); p2 = L[f"knee{s}"].lerp(L[f"ank{s}"], 0.96)
            shell_axis(tuple(p1), tuple(p2),
                       [(0, 0.060 * bulk), (0.4, 0.062 * bulk), (1, 0.047 * bulk)],
                       shin_mat, f"shin_{s}", facing=(sx * 0.25, -1, 0), arc=2.7)
            q1 = L[f"hip{s}"].lerp(L[f"knee{s}"], 0.08); q2 = L[f"hip{s}"].lerp(L[f"knee{s}"], 0.82)
            shell_axis(tuple(q1), tuple(q2),
                       [(0, 0.082 * bulk), (0.5, 0.078 * bulk), (1, 0.060 * bulk)],
                       thigh_mat, f"thigh_{s}", facing=(sx * 0.3, -1, 0), arc=2.3)
            kn = L[f"knee{s}"]
            shell((kn.x, kn.y, kn.z - 0.055), [(0, 0.058 * bulk), (0.055, 0.062 * bulk),
                  (0.11, 0.052 * bulk)], shin_mat, f"shin_{s}", arc_center=-math.pi / 2,
                  arc=2.4, sx=1.0, sy=1.0, thick=0.010)
            cone((kn.x, kn.y - 0.072, kn.z - 0.005), 0.016, 0.002, 0.055, shin_mat,
                 f"shin_{s}", rot=(math.pi / 2, 0, 0), verts=10)
        ank = L[f"ank{s}"]
        bbox((ank.x, ank.y - 0.055, 0.018), (0.105 * bulk, 0.285, 0.036), M["under"],
             f"foot_{s}", bevel=0.012)  # sole
        bbox((ank.x, ank.y - 0.045, 0.062), (0.098 * bulk, 0.235, 0.075), boot_mat,
             f"foot_{s}", rot=(0.05, 0, 0), bevel=0.026)
        toe = cone((ank.x, ank.y - 0.185, 0.048), 0.044 * bulk, 0.010, 0.115, boot_mat,
                   f"toe_{s}", rot=(math.pi / 2, 0, 0), verts=14)
        toe.scale = (1.0, 1.0, 0.62)
        bbox((ank.x, ank.y + 0.055, 0.030), (0.085 * bulk, 0.055, 0.060), boot_mat,
             f"foot_{s}", bevel=0.010)  # heel
        for i, zz in enumerate((0.105, 0.165)):  # boot straps
            torus((ank.x, 0, zz), 0.056 * bulk, 0.011, M["under"] if i else boot_mat,
                  f"shin_{s}", scale=(1, 0.86, 0.62))


def belt(L, bulk, mat, buckle_mat, pouches=True):
    H, W = L["H"], L["W"]
    torus((0, 0, 0.562 * H), 0.148 * W * bulk, 0.030, mat, "pelvis", scale=(1, 0.72, 0.58))
    torus((0, 0, 0.592 * H), 0.146 * W * bulk, 0.016, mat, "pelvis", scale=(1, 0.72, 0.58))
    fy = -0.112 * W * bulk
    for dx, dz, sx_, sz_ in ((0, 0.040, 0.105, 0.016), (0, -0.040, 0.105, 0.016),
                             (-0.048, 0, 0.016, 0.096), (0.048, 0, 0.016, 0.096)):
        bbox((dx, fy, 0.565 * H + dz), (sx_, 0.026, sz_), buckle_mat, "pelvis", bevel=0.005)
    bbox((0, fy - 0.006, 0.565 * H), (0.040, 0.014, 0.040), M["trim"], "pelvis",
         rot=(0, 0, math.pi / 4), bevel=0.004)
    if pouches:
        for s in (1, -1):
            bbox((s * 0.140 * W * bulk, -0.045, 0.515 * H), (0.082, 0.062, 0.115), mat,
                 "pelvis", rot=(0, 0, s * 0.08), bevel=0.018)
            bbox((s * 0.140 * W * bulk, -0.082, 0.552 * H), (0.086, 0.018, 0.052),
                 buckle_mat, "pelvis", bevel=0.006)
            ell((s * 0.140 * W * bulk, -0.095, 0.530 * H), (0.013,) * 3, buckle_mat,
                "pelvis", seg=10)
            bbox((s * 0.075 * W * bulk, -0.105, 0.500 * H), (0.026, 0.014, 0.13), mat,
                 "pelvis", rot=(0.08, 0, s * 0.12), bevel=0.005)  # hanging strap


def skirt_panels(L, mat, length=0.34, front=True, sides=True, tasset_mat=None):
    H, W = L["H"], L["W"]
    if front:
        panel((0, -0.118, 0.555 * H), 0.185 * W, length, mat, "pelvis", facing=-1,
              jag=0.075, tilt=0.15, fold=0.045)
        # rune diamond inlay on tabard (thin trim bars, not a neon stripe)
        cz = 0.555 * H - length * 0.52
        for sgn in (1, -1):
            bbox((sgn * 0.033, -0.150, cz + 0.045), (0.009, 0.006, 0.115), M["trim"],
                 "pelvis", rot=(0.14, 0, sgn * 0.62), bevel=0.002)
            bbox((sgn * 0.033, -0.158, cz - 0.045), (0.009, 0.006, 0.115), M["trim"],
                 "pelvis", rot=(0.14, 0, sgn * -0.62), bevel=0.002)
        bbox((0, -0.154, cz), (0.009, 0.006, 0.13), M["trim"], "pelvis",
             rot=(0.14, 0, 0), bevel=0.002)
    panel((0, 0.108, 0.555 * H), 0.32 * W, length * 1.14, mat, "pelvis", facing=1,
          jag=0.10, tilt=0.10, fold=0.05)
    if sides:  # layered pointed tasset plates
        tm = tasset_mat or mat
        for s in (1, -1):
            for i in range(2):
                out = [(-0.055, 0.075), (0.055, 0.075), (0.048, -0.045), (0, -0.115),
                       (-0.048, -0.045)]
                prism(out, 0.014, (s * (0.152 + i * 0.012) * W, -0.015 - i * 0.01,
                      (0.515 - i * 0.075) * H), tm, "pelvis",
                      rot=(math.pi / 2, 0, s * 0.38))


def cape(L, mat, length=None, fur=None):
    H = L["H"]; length = length or 0.62 * H
    panel((0, 0.118, 0.795 * H), 0.44 * L["W"], length, mat, "spine_02", facing=1,
          jag=0.16, tilt=0.20, curve=0.085, fold=0.062)
    for s in (1, -1):  # clasp discs + chain at throat
        ell((s * 0.105 * L["W"], -0.098, 0.782 * H), (0.030, 0.016, 0.030),
            M.get("bronze", mat), "spine_02", seg=14)
    chain((-0.105 * L["W"], -0.112, 0.782 * H), (0.105 * L["W"], -0.112, 0.782 * H),
          9, 0.016, M.get("steel_dark", mat), "spine_02", sag=0.035)
    if fur:
        fur_ring((0, 0.015, 0.795 * H), 0.195 * L["W"], fur, "spine_02", count=34, size=0.115)
        for i in range(22):  # fur mantle cards over shoulders/back
            t = -1.9 + 3.8 * i / 21
            card((0.20 * L["W"] * math.sin(t), 0.10 * math.cos(t), 0.815 * H),
                 0.30, 0.055, fur, "spine_02", out=(math.sin(t), math.cos(t)), flare=0.42)


def sword(hand, length, blade_mat, grip_mat, bone="weapon_R", glow=True, wide=0.055):
    """Blade with fuller + bright edge strips, tapered guard, wrapped grip, faceted pommel."""
    tube(tuple(hand + Vector((0, 0.01, 0.10))), tuple(hand + Vector((0, -0.01, -0.06))),
         0.019, 0.019, grip_mat, bone, weapon=True, seg=12, bulge=1.0, flat=1.0)
    for i in range(5):
        torus(tuple(hand + Vector((0, 0.006 - i * 0.004, 0.075 - i * 0.032))),
              0.021, 0.005, M.get("under", grip_mat), bone, weapon=True)
    pom = ell(tuple(hand + Vector((0, 0.015, 0.135))), (0.030, 0.030, 0.042), blade_mat,
              bone, weapon=True, seg=10)
    for p in pom.data.polygons: p.use_smooth = False
    guard = [(-0.13, 0.016), (-0.05, 0.026), (0.05, 0.026), (0.13, 0.016),
             (0.10, -0.018), (-0.10, -0.018)]
    prism(guard, 0.034, tuple(hand + Vector((0, -0.015, -0.075))), blade_mat, bone,
          rot=(math.pi / 2, 0, 0), weapon=True)
    for s in (1, -1):
        cone(tuple(hand + Vector((s * 0.145, -0.015, -0.085))), 0.016, 0.002, 0.055,
             blade_mat, bone, rot=(0.5, s * math.pi / 2, 0), weapon=True, verts=10)
    out = [(-wide, 0), (wide, 0), (wide * 0.70, -length * 0.84), (0, -length),
           (-wide * 0.70, -length * 0.84)]
    prism(out, 0.015, tuple(hand + Vector((0, -0.045, -0.09))), blade_mat, bone,
          rot=(math.pi / 2 + 0.10, 0, 0), weapon=True)
    edge = M.get("steel", blade_mat)
    for s in (1, -1):  # sharpened edge strips
        bbox(tuple(hand + Vector((s * wide * 0.82, -0.052, -0.09 - length * 0.40))),
             (0.010, 0.004, length * 0.78), edge, bone, rot=(0.10, s * 0.05, 0),
             weapon=True, bevel=0.001)
    bbox(tuple(hand + Vector((0, -0.055, -0.09 - length * 0.38))),
         (0.013, 0.004, length * 0.72), M.get("steel_dark", blade_mat), bone,
         rot=(0.10, 0, 0), weapon=True, bevel=0.001)  # fuller
    if glow:
        bbox(tuple(hand + Vector((0, -0.058, -0.09 - length * 0.38))),
             (0.005, 0.003, length * 0.66), M["trim"], bone, rot=(0.10, 0, 0),
             weapon=True, bevel=0.001)


def shield(hand, w, h, face_mat, rim_mat, bone="shield_L", tower=False, emblem=True):
    c = hand + Vector((0.06, -0.13, -0.02))
    if tower:
        out = [(-w/2, h/2), (w/2, h/2), (w/2, -h*0.28), (w*0.30, -h/2), (-w*0.30, -h/2), (-w/2, -h*0.28)]
    else:
        out = [(-w/2, h*0.32), (-w*0.30, h/2), (w*0.30, h/2), (w/2, h*0.32),
               (w*0.36, -h*0.22), (0, -h/2), (-w*0.36, -h*0.22)]
    prism(out, 0.032, tuple(c), rim_mat, bone, rot=(math.pi / 2, 0, 0), weapon=True)
    inner = [(x * 0.855, y * 0.895) for x, y in out]
    prism(inner, 0.046, tuple(c + Vector((0, -0.008, 0))), face_mat, bone,
          rot=(math.pi / 2, 0, 0), weapon=True)
    # plate seams on the face
    for fx in (-0.24, 0.24):
        bbox(tuple(c + Vector((fx * w, -0.034, 0))), (0.008, 0.006, h * 0.80),
             M.get("steel_dark", rim_mat), bone, weapon=True, bevel=0.001)
    bbox(tuple(c + Vector((0, -0.034, h * 0.18))), (w * 0.78, 0.006, 0.008),
         M.get("steel_dark", rim_mat), bone, weapon=True, bevel=0.001)
    boss = ell(tuple(c + Vector((0, -0.052, 0.02))), (0.070, 0.038, 0.070), rim_mat, bone,
               weapon=True, seg=14)
    for p in boss.data.polygons: p.use_smooth = False
    ring = torus(tuple(c + Vector((0, -0.040, 0.02))), 0.105, 0.009, rim_mat, bone,
                 rot=(math.pi / 2, 0, 0), weapon=True)
    ring.scale = (1, 1, 0.55)
    bbox(tuple(c + Vector((0, -0.040, 0))), (0.042, 0.016, h * 0.84), rim_mat, bone, weapon=True)
    bbox(tuple(c + Vector((0, -0.040, 0.05))), (w * 0.78, 0.016, 0.042), rim_mat, bone, weapon=True)
    if emblem:
        emb = [(0, 0.16), (0.038, 0.015), (0.085, 0.08), (0.034, -0.05), (0.052, -0.16),
               (0, -0.08), (-0.052, -0.16), (-0.034, -0.05), (-0.085, 0.08), (-0.038, 0.015)]
        prism([(x * w * 1.55, y * h * 1.05) for x, y in emb], 0.010,
              tuple(c + Vector((0, -0.056, 0))), M["trim"], bone,
              rot=(math.pi / 2, 0, 0), weapon=True)
    for sx in (1, -1):
        rivets(tuple(c + Vector((sx * w * 0.40, -0.036, h * 0.40))),
               tuple(c + Vector((sx * w * 0.40, -0.036, -h * 0.32))), 7, 0.0095,
               rim_mat, bone, weapon=True)
    rivets(tuple(c + Vector((-w * 0.36, -0.036, h * 0.43))),
           tuple(c + Vector((w * 0.36, -0.036, h * 0.43))), 7, 0.0095, rim_mat, bone, weapon=True)


def axe(hand, length, steel, wood, bone="weapon_R"):
    top = hand + Vector((0, -0.02, 0.16)); bot = hand + Vector((0.02, -0.06, -length))
    tube(tuple(top), tuple(bot), 0.024, 0.021, wood, bone, weapon=True, seg=14, flat=1.0)
    for i in range(6):
        p = top.lerp(bot, 0.10 + i * 0.15)
        torus(tuple(p), 0.027, 0.007, M.get("leather", wood), bone, weapon=True)
    head_c = bot + Vector((0, -0.02, 0.10))
    out = [(0.02, 0.235), (-0.10, 0.225), (-0.175, 0.16), (-0.205, 0.02), (-0.175, -0.16),
           (-0.10, -0.225), (0.02, -0.235), (0.045, -0.08), (0.045, 0.08)]
    prism(out, 0.042, tuple(head_c), steel, bone, rot=(math.pi / 2, 0, 0), weapon=True)
    out2 = [(x * -0.70, y * 0.78) for x, y in out]
    prism(out2, 0.038, tuple(head_c + Vector((0.035, 0, 0))), steel, bone,
          rot=(math.pi / 2, 0, 0), weapon=True)
    edge = [(-0.205, 0.02), (-0.175, 0.16), (-0.155, 0.145), (-0.182, 0.02),
            (-0.155, -0.145), (-0.175, -0.16)]
    prism(edge, 0.044, tuple(head_c + Vector((0, -0.002, 0))), M.get("steel", steel), bone,
          rot=(math.pi / 2, 0, 0), weapon=True)  # bright cutting edge
    boss = ell(tuple(head_c + Vector((0, -0.032, 0))), (0.046, 0.028, 0.046),
               M.get("bronze", steel), bone, weapon=True, seg=12)
    for p in boss.data.polygons: p.use_smooth = False
    ell(tuple(head_c + Vector((0, -0.052, 0))), (0.016,) * 3, M["trim"], bone,
        weapon=True, seg=10)
    cone(tuple(top + Vector((0, 0, 0.055))), 0.026, 0.003, 0.105, steel, bone,
         weapon=True, verts=12)

def build_dwarf():
    global M; L = landmarks(1.38, 1.12); bulk = 1.18
    M = palette({"skin": ((0.62, 0.38, 0.26), 0, 0.55), "steel": STEEL, "steel_dark": DARKSTEEL,
                 "bronze": BRONZE, "leather": LEATHER, "chain": CHAIN,
                 "cloth": ((0.38, 0.045, 0.03), 0, 0.85), "hair": ((0.40, 0.085, 0.018), 0, 0.85),
                 "fur": ((0.30, 0.20, 0.12), 0, 0.95), "wood": ((0.30, 0.18, 0.09), 0, 0.8)})
    face(L, M["skin"], M["hair"], beard_len=0.34)
    hair_cap(L, M["hair"], long_back=0.30)
    hd = L["head"]
    for s in (1, -1):  # signature twin beard braids + beads
        braid((s * 0.085, hd.y - 0.145, hd.z - 0.06), 0.36, 0.036, M["hair"], "head")
        ell((s * 0.085, hd.y - 0.155, hd.z - 0.32), (0.026,) * 3, M["steel"], "head", seg=14)
    braid((0, hd.y - 0.17, hd.z - 0.10), 0.38, 0.047, M["hair"], "head")
    torso(L, bulk, M["under"])
    cuirass(L, bulk, M["steel"])
    torus((0, 0, 0.80 * L["H"]), 0.17, 0.045, M["fur"], "spine_02", scale=(1, 0.8, 0.7))
    fur_ring((0, 0.01, 0.79 * L["H"]), 0.19, M["fur"], "spine_02", count=24, size=0.08)
    for s in (1, -1):  # chest straps
        bbox((s * 0.07, -0.175, 0.68 * L["H"]), (0.07, 0.025, 0.34), M["leather"], "spine_02",
             rot=(0, s * 0.6, 0))
    ell((0, -0.19, 0.70 * L["H"]), (0.045,) * 3, M["bronze"], "spine_02", seg=16)
    arms(L, bulk, M["chain"], M["steel"], M["skin"], pauldron=M["steel"])
    legs(L, bulk, M["chain"], M["steel"], M["leather"], armored=True)
    belt(L, bulk, M["leather"], M["bronze"])
    chain((-0.16, -0.17, 0.53 * L["H"]), (0.16, -0.17, 0.50 * L["H"]), 11, 0.022, M["steel_dark"], "pelvis")
    skirt_panels(L, M["cloth"], length=0.36, tasset_mat=M["steel"])
    axe(L["wrR"] + Vector((0, -0.02, -0.05)), 0.42, M["steel"], M["wood"])
    shield(L["wrL"], 0.46, 0.78, M["cloth"], M["steel"], tower=True)
    return L

def build_warrior():
    global M; L = landmarks(1.96, 1.04); bulk = 1.22
    M = palette({"skin": ((0.55, 0.33, 0.22), 0, 0.5), "steel": STEEL, "steel_dark": DARKSTEEL,
                 "bronze": BRONZE, "leather": LEATHER, "chain": CHAIN,
                 "cloth": ((0.16, 0.05, 0.05), 0, 0.9), "cape": ((0.20, 0.04, 0.04), 0, 0.92),
                 "hair": ((0.10, 0.06, 0.04), 0, 0.85), "fur": ((0.26, 0.17, 0.10), 0, 0.95)})
    face(L, M["skin"], M["hair"], beard_len=0.13)
    hair_cap(L, M["hair"], long_back=0.42, sweep=0.4)
    braid((0, L["head"].y - 0.16, L["head"].z - 0.08), 0.30, 0.032, M["hair"], "head")
    torso(L, bulk, M["skin"], bare_chest=True)
    for s in (1, -1):  # crossed harness + glowing chest plate
        bbox((s * 0.06, -0.175, 0.69 * L["H"]), (0.075, 0.03, 0.46), M["leather"], "spine_02",
             rot=(0, s * 0.72, 0))
    prism([(-0.10, 0.10), (0.10, 0.10), (0.06, -0.06), (0, -0.14), (-0.06, -0.06)], 0.035,
          (0, -0.185, 0.715 * L["H"]), M["steel_dark"], "spine_02", rot=(math.pi / 2, 0, 0))
    bbox((0, -0.21, 0.715 * L["H"]), (0.018, 0.01, 0.17), M["trim"], "spine_02", bevel=0.003)
    bbox((0, -0.21, 0.75 * L["H"]), (0.09, 0.01, 0.018), M["trim"], "spine_02", bevel=0.003)
    arms(L, bulk, M["skin"], M["steel_dark"], M["skin"], pauldron=None)
    # single big pauldron on left (concept), fur on right shoulder
    pauldron_lames(L["shL"], 1, bulk * 1.12, M["steel"], "clavicle_L", spikes=True)
    fur_ring((L["shR"].x, 0, L["shR"].z + 0.045), 0.115, M["fur"], "clavicle_R", count=20, size=0.10)
    # red war-paint stripes on left arm (trim)
    for i in range(3):
        p = L["shL"].lerp(L["elL"], 0.3 + i * 0.22)
        torus(tuple(p), 0.072 - i * 0.007, 0.0055, M["trim"], "upperarm_L",
              rot=(0.35, 0.5, 0))
    legs(L, bulk, M["skin"], M["leather"], M["steel_dark"], armored=False)
    for s in "LR":  # fur boot cuffs
        fur_ring((L[f"ank{s}"].x, 0, 0.20), 0.085, M["fur"], f"shin_{s}", count=16, size=0.07)
    belt(L, bulk, M["leather"], M["bronze"])
    ell((0, -0.185, 0.545 * L["H"]), (0.10, 0.04, 0.11), M["steel_dark"], "pelvis")
    bbox((0, -0.225, 0.545 * L["H"]), (0.016, 0.01, 0.13), M["trim"], "pelvis", bevel=0.003)
    skirt_panels(L, M["fur"], length=0.34, tasset_mat=M["leather"])
    cape(L, M["cape"], length=1.18, fur=M["fur"])
    sword(L["wrR"] + Vector((0, -0.02, -0.04)), 0.78, M["steel_dark"], M["leather"], wide=0.062)
    return L

def build_knight():
    global M; L = landmarks(1.90, 1.02); bulk = 1.05
    M = palette({"skin": ((0.5, 0.34, 0.25), 0, 0.55), "steel": ((0.34, 0.34, 0.38), 0.92, 0.36),
                 "steel_dark": ((0.09, 0.09, 0.11), 0.9, 0.45), "bronze": BRONZE,
                 "leather": LEATHER, "chain": CHAIN,
                 "cloth": ((0.30, 0.025, 0.025), 0, 0.9), "hair": ((0.48, 0.035, 0.045), 0, 0.85)})
    face(L, M["steel_dark"], M["steel_dark"])  # helm covers face
    hd = L["head"]; hr = 0.068 * L["H"]
    ell((0, hd.y + 0.01, hd.z + 0.02), (hr * 1.02, hr * 1.08, hr * 1.28), M["steel"], "head")
    cone((0, hd.y, hd.z + hr * 1.35), hr * 0.85, hr * 0.25, hr * 0.8, M["steel"], "head")
    bbox((0, hd.y - hr * 0.98, hd.z + hr * 0.05), (hr * 1.15, 0.02, hr * 0.20), M["eye"], "head", bevel=0.004)  # visor slit
    bbox((0, hd.y - hr * 1.0, hd.z - hr * 0.35), (0.014, 0.012, hr * 1.1), M["trim"], "head", bevel=0.002)
    for i in range(4):  # breath holes
        for s in (1, -1):
            ell((s * hr * (0.25 + 0.18 * (i % 2)), hd.y - hr * 0.95, hd.z - hr * (0.55 + 0.22 * (i // 2))),
                (0.008,) * 3, M["eye"], "head", seg=8)
    # red plume: swept crest of hair cards front-to-back
    for i in range(15):
        t = i / 14
        card((((i % 3) - 1) * 0.016, hd.y - hr * 0.55 + t * hr * 2.3,
              hd.z + hr * (1.62 - 0.42 * t * t)), 0.34 - 0.08 * t, 0.052, M["hair"],
             "head", out=(0, 1), flare=0.95)
    shell((0, hd.y + 0.005, hd.z - hr * 1.05),
          [(0, hr * 0.92), (hr * 1.1, hr * 1.04), (hr * 2.0, hr * 0.94)], M["steel"],
          "head", arc_center=-math.pi / 2, arc=2.5, sx=1.0, sy=1.0, thick=0.010)  # faceplate
    torso(L, bulk, M["under"])
    cuirass(L, bulk, M["steel"])
    bbox((0, -0.140 * bulk, 0.762 * L["H"]), (0.085, 0.006, 0.011), M["trim"],
         "spine_02", bevel=0.002)  # crossbar of chest cross
    arms(L, bulk, M["steel"], M["steel"], M["steel_dark"], pauldron=M["steel"], spikes=True)
    legs(L, bulk, M["steel"], M["steel"], M["steel_dark"], armored=True)
    belt(L, bulk, M["leather"], M["steel"])
    skirt_panels(L, M["cloth"], length=0.46, tasset_mat=M["steel"])
    sword(L["wrR"] + Vector((0, -0.02, -0.04)), 0.82, M["steel"], M["leather"])
    shield(L["wrL"], 0.44, 0.82, M["steel_dark"], M["steel"])
    return L

def build_archer():
    global M; L = landmarks(1.74, 0.86); bulk = 0.78
    M = palette({"skin": ((0.72, 0.50, 0.38), 0, 0.5), "steel": ((0.45, 0.40, 0.34), 0.9, 0.4),
                 "steel_dark": DARKSTEEL, "bronze": BRONZE,
                 "leather": ((0.16, 0.10, 0.07), 0, 0.65), "chain": CHAIN,
                 "cloth": ((0.03, 0.24, 0.04), 0, 0.85), "cape": ((0.025, 0.19, 0.035), 0, 0.88),
                 "hair": ((0.35, 0.22, 0.10), 0, 0.8), "wood": ((0.42, 0.30, 0.16), 0, 0.6)})
    face(L, M["skin"], M["hair"], female=True, elf=True)
    hd = L["head"]; hr = 0.068 * L["H"]
    # green hood: back/side shell + folded rim + peak card, face left open
    shell((0, hd.y + hr * 0.10, hd.z - hr * 1.30),
          [(0, hr * 1.30), (hr * 1.2, hr * 1.26), (hr * 2.2, hr * 1.05), (hr * 2.85, hr * 0.55)],
          M["cloth"], "head", arc_center=math.pi / 2, arc=3.9, sx=1.0, sy=1.0, thick=0.012)
    torus((0, hd.y + hr * 0.16, hd.z - hr * 1.18), hr * 1.24, hr * 0.11, M["cloth"], "head",
          scale=(1, 0.92, 0.62))
    card((0, hd.y + hr * 0.55, hd.z + hr * 1.45), hr * 1.9, hr * 0.85, M["cloth"], "head",
         out=(0, 1), flare=0.80)
    for s in (1, -1):  # face-framing hair strands
        card((s * hr * 0.72, hd.y - hr * 0.62, hd.z + hr * 0.55), hr * 2.6, hr * 0.30,
             M["hair"], "head", out=(s * 0.3, -0.7), flare=0.25)
    hair_cap(L, M["hair"], long_back=0.0)
    torso(L, bulk, M["leather"], female=True)
    cuirass(L, bulk, M["leather"], female=True)
    for s in (1, -1):  # crossed chest straps + trim piping
        bbox((s * 0.045, -0.115, 0.68 * L["H"]), (0.05, 0.02, 0.34), M["bronze"], "spine_02",
             rot=(0, s * 0.65, 0))
        bbox((s * 0.10, -0.10, 0.60 * L["H"]), (0.014, 0.012, 0.20), M["trim"], "spine_01",
             rot=(0, s * -0.5, 0), bevel=0.003)
    arms(L, bulk, M["skin"], M["steel"], M["leather"], pauldron=M["steel"])
    legs(L, bulk, M["leather"], M["leather"], M["leather"], armored=True)
    for s in "LR":  # diamond knee plates + trim chevrons
        kn = L[f"knee{s}"]
        prism([(0, 0.09), (0.055, 0), (0, -0.11), (-0.055, 0)], 0.03,
              (kn.x, kn.y - 0.075, kn.z), M["steel"], f"shin_{s}", rot=(math.pi / 2, 0, 0))
        bbox((kn.x, kn.y - 0.075, kn.z - 0.16), (0.10, 0.012, 0.016), M["trim"], f"shin_{s}",
             rot=(0, 0, 0.0), bevel=0.003)
        bbox((L[f"ank{s}"].x, 0.045, 0.035), (0.07, 0.06, 0.07), M["leather"], f"foot_{s}")  # heel
    belt(L, bulk, M["bronze"], M["steel"])
    skirt_panels(L, M["leather"], length=0.26, tasset_mat=M["steel"])
    cape(L, M["cape"], length=1.12)
    # quiver diagonal on back + green-fletched arrows
    tube((-0.16, 0.16, 0.62 * L["H"]), (0.14, 0.17, 0.92 * L["H"]), 0.055, 0.06,
         M["leather"], "spine_02", seg=14)
    for i in range(6):
        off = Vector(((i % 3 - 1) * 0.03, 0.01 * (i // 3), (i // 3) * 0.02))
        base = Vector((0.14, 0.17, 0.90 * L["H"])) + off
        tube(tuple(base), tuple(base + Vector((0.05, 0.01, 0.30))), 0.006, 0.006,
             M["wood"], "spine_02", seg=6, bulge=1.0)
        cone(tuple(base + Vector((0.055, 0.01, 0.33))), 0.022, 0.002, 0.10, M["trim"],
             "spine_02", rot=(0, -0.16, 0), verts=8)
    # recurve bow in left (shield_L) hand, glowing limbs
    hand = L["wrL"] + Vector((0.02, -0.06, -0.05))
    pts = [hand + Vector((0.05 * math.sin(t * 2.6), -0.03 * math.cos(t * 3.1), t * 0.72))
           for t in (-1, -0.66, -0.33, 0, 0.33, 0.66, 1)]
    for a, b in zip(pts, pts[1:]):
        tube(tuple(a), tuple(b), 0.020, 0.016, M["wood"], "shield_L", weapon=True, seg=10)
    for t in (-0.55, 0.55):
        p = hand + Vector((0.05 * math.sin(t * 2.6), -0.055, t * 0.72))
        ell(tuple(p), (0.022, 0.014, 0.09), M["trim"], "shield_L", weapon=True, seg=14)
    tube(tuple(pts[0]), tuple(pts[-1]), 0.0025, 0.0025, M["steel"], "shield_L",
         weapon=True, seg=5, bulge=1.0)
    tube(tuple(hand + Vector((0, -0.03, 0.09))), tuple(hand + Vector((0, -0.03, -0.09))),
         0.024, 0.024, M["leather"], "shield_L", weapon=True, seg=10)
    return L

def build_wizard():
    global M; L = landmarks(1.86, 0.90); bulk = 0.88
    M = palette({"skin": ((0.66, 0.46, 0.34), 0, 0.55), "steel": STEEL, "steel_dark": DARKSTEEL,
                 "bronze": BRONZE, "leather": LEATHER, "chain": CHAIN,
                 "cloth": ((0.10, 0.14, 0.42), 0, 0.88), "cape": ((0.07, 0.09, 0.32), 0, 0.9),
                 "hair": ((0.78, 0.78, 0.80), 0, 0.9), "wood": ((0.28, 0.17, 0.09), 0, 0.8)})
    face(L, M["skin"], M["hair"], beard_len=0.42)
    hd = L["head"]; hr = 0.068 * L["H"]
    torus((0, hd.y, hd.z + hr * 0.95), hr * 1.85, hr * 0.16, M["cloth"], "head", scale=(1, 1, 0.5))
    cone((0, hd.y + 0.01, hd.z + hr * 2.1), hr * 1.25, hr * 0.55, hr * 2.4, M["cloth"], "head", rot=(0.12, 0, 0))
    cone((0.02, hd.y + 0.07, hd.z + hr * 3.4), hr * 0.55, 0.008, hr * 1.9, M["cloth"], "head", rot=(0.85, 0, -0.2))
    torus((0, hd.y, hd.z + hr * 1.25), hr * 1.18, hr * 0.14, M["trim"], "head", scale=(1, 1, 0.6))
    lathe((0, 0, 0.02), [(0, 0.30), (0.25, 0.24), (0.55, 0.19), (0.85, 0.165),
          (1.10, 0.168), (1.32, 0.182), (1.48, 0.125)], M["cloth"], "spine_01", sx=1.0, sy=0.74, flute=0.055)
    torso(L, bulk, M["cloth"])
    arms(L, bulk, M["cloth"], M["cloth"], M["skin"], pauldron=None, plate=False)
    for s in "LR":  # wide sleeves
        tube(tuple(L[f"el{s}"]), tuple(L[f"wr{s}"] + Vector((0, 0, 0.05))), 0.075, 0.095,
             M["cloth"], f"forearm_{s}", bulge=1.1)
    legs(L, bulk, M["cloth"], M["cloth"], M["leather"])
    belt(L, bulk, M["leather"], M["bronze"])
    cape(L, M["cape"], length=1.25)
    hand = L["wrR"] + Vector((0, -0.03, -0.04))
    tube(tuple(hand + Vector((0, 0, -0.85))), tuple(hand + Vector((0, 0, 0.55))), 0.024, 0.020,
         M["wood"], "weapon_R", weapon=True, seg=12)
    for i in range(4):
        a = i * math.pi / 2
        cone(tuple(hand + Vector((0.05 * math.cos(a), 0.05 * math.sin(a), 0.62))), 0.016, 0.002,
             0.20, M["bronze"], "weapon_R", rot=(0.5 * math.sin(a), -0.5 * math.cos(a), 0), weapon=True)
    ell(tuple(hand + Vector((0, 0, 0.70))), (0.055, 0.055, 0.085), M["trim"], "weapon_R", weapon=True, seg=10)
    return L

def build_warlock():
    global M; L = landmarks(1.92, 1.00); bulk = 1.00
    M = palette({"skin": ((0.45, 0.32, 0.30), 0, 0.55), "steel": ((0.16, 0.13, 0.22), 0.9, 0.4),
                 "steel_dark": ((0.07, 0.06, 0.10), 0.9, 0.45), "bronze": BRONZE,
                 "leather": LEATHER, "chain": CHAIN,
                 "cloth": ((0.20, 0.05, 0.32), 0, 0.9), "cape": ((0.10, 0.03, 0.18), 0, 0.92),
                 "hair": ((0.08, 0.06, 0.10), 0, 0.85)})
    face(L, M["skin"], M["hair"], beard_len=0.10)
    hd = L["head"]; hr = 0.068 * L["H"]
    ell((0, hd.y + 0.02, hd.z + 0.03), (hr * 1.05, hr * 1.1, hr * 1.25), M["steel"], "head")
    bbox((0, hd.y - hr * 0.95, hd.z + hr * 0.1), (hr * 1.1, 0.02, hr * 0.18), M["trim"], "head", bevel=0.004)
    for s in (1, -1):  # curved horns
        p = Vector((s * hr * 0.9, hd.y, hd.z + hr * 0.9))
        for i in range(4):
            q = p + Vector((s * (0.10 - i * 0.018), 0.02 * i, 0.11 - i * 0.012))
            tube(tuple(p), tuple(q), 0.032 - i * 0.006, 0.026 - i * 0.006, M["steel_dark"], "head", seg=10)
            p = q
    torso(L, bulk, M["under"])
    cuirass(L, bulk, M["steel"])
    ell((0, -0.20, 0.72 * L["H"]), (0.045, 0.025, 0.065), M["trim"], "spine_02", seg=12)  # soul gem
    arms(L, bulk, M["steel"], M["steel"], M["steel_dark"], pauldron=M["steel"], spikes=True)
    for s in "LR":  # claw fingers
        wr = L[f"wr{s}"]
        for f in range(4):
            cone((wr.x + (f - 1.5) * 0.02, wr.y - 0.05, wr.z - 0.16), 0.009, 0.001, 0.09,
                 M["steel"], f"hand_{s}", rot=(0.5, 0, 0), verts=8)
    legs(L, bulk, M["steel"], M["steel"], M["steel_dark"], armored=True)
    belt(L, bulk, M["leather"], M["bronze"])
    skirt_panels(L, M["cloth"], length=0.52, tasset_mat=M["steel"])
    cape(L, M["cape"], length=1.30)
    sword(L["wrR"] + Vector((0, -0.02, -0.04)), 0.86, M["steel_dark"], M["leather"], wide=0.06)
    return L

def build_valkyrie():
    global M; L = landmarks(1.82, 0.92); bulk = 0.86
    M = palette({"skin": ((0.72, 0.52, 0.40), 0, 0.5), "steel": ((0.62, 0.64, 0.68), 0.94, 0.30),
                 "steel_dark": DARKSTEEL, "bronze": ((0.55, 0.40, 0.16), 0.92, 0.35),
                 "leather": LEATHER, "chain": CHAIN,
                 "cloth": ((0.75, 0.72, 0.66), 0, 0.85), "cape": ((0.55, 0.08, 0.08), 0, 0.9),
                 "hair": ((0.72, 0.55, 0.20), 0, 0.8)})
    face(L, M["skin"], M["hair"], female=True)
    hair_cap(L, M["hair"], long_back=0.45)
    hd = L["head"]; hr = 0.068 * L["H"]
    ell((0, hd.y + 0.015, hd.z + hr * 0.55), (hr * 1.0, hr * 1.02, hr * 0.85), M["steel"], "head")
    bbox((0, hd.y - hr * 0.92, hd.z + hr * 0.15), (0.03, 0.02, hr * 1.3), M["steel"], "head")
    for s in (1, -1):  # winged helm feathers
        for i in range(6):
            card((s * (hr * 0.92 + i * 0.030), hd.y + 0.015 + i * 0.010,
                  hd.z + hr * (0.72 + i * 0.15)), 0.30 - i * 0.018, 0.042, M["cloth"],
                 "head", out=(s * 1.0, 0.35), flare=-0.55)
    torso(L, bulk, M["under"], female=True)
    cuirass(L, bulk, M["steel"], female=True)
    arms(L, bulk, M["skin"], M["steel"], M["skin"], pauldron=M["steel"])
    legs(L, bulk, M["skin"], M["steel"], M["bronze"], armored=True)
    belt(L, bulk, M["bronze"], M["steel"])
    skirt_panels(L, M["cloth"], length=0.36, tasset_mat=M["steel"])
    cape(L, M["cape"], length=1.10)
    hand = L["wrR"] + Vector((0, -0.03, -0.04))
    tube(tuple(hand + Vector((0, 0, -0.80))), tuple(hand + Vector((0, 0, 0.72))), 0.020, 0.018,
         M["leather"], "weapon_R", weapon=True, seg=12)
    prism([(-0.045, 0), (0.045, 0), (0.02, 0.30), (0, 0.42), (-0.02, 0.30)], 0.018,
          tuple(hand + Vector((0, 0, 0.72))), M["steel"], "weapon_R",
          rot=(math.pi / 2, 0, 0), weapon=True)
    bbox(tuple(hand + Vector((0, -0.014, 0.88))), (0.012, 0.006, 0.30), M["trim"], "weapon_R",
         weapon=True, bevel=0.002)
    shield(L["wrL"], 0.42, 0.62, M["steel"], M["bronze"])
    return L

def build_jester():
    global M; L = landmarks(1.76, 0.88); bulk = 0.80
    M = palette({"skin": ((0.78, 0.72, 0.66), 0, 0.45), "steel": STEEL, "steel_dark": DARKSTEEL,
                 "bronze": ((0.60, 0.44, 0.14), 0.92, 0.32), "leather": LEATHER, "chain": CHAIN,
                 "cloth": ((0.32, 0.06, 0.42), 0, 0.85), "cape": ((0.16, 0.03, 0.24), 0, 0.9),
                 "hair": ((0.12, 0.08, 0.06), 0, 0.85)})
    face(L, M["skin"], M["hair"], mask=M["skin"])
    hd = L["head"]; hr = 0.068 * L["H"]
    ell((0, hd.y - hr * 0.55, hd.z - hr * 0.15), (hr * 0.55, hr * 0.35, hr * 0.30), M["trim"], "head")  # grin mask
    torus((0, hd.y, hd.z + hr * 0.72), hr * 1.05, hr * 0.28, M["cloth"], "head", scale=(1, 1, 0.75))
    for i, ang in enumerate((-0.95, 0.0, 0.95)):  # three drooping points + bells
        base = Vector((math.sin(ang) * hr * 0.8, hd.y, hd.z + hr * 0.95))
        mid = base + Vector((math.sin(ang) * 0.16, 0.02, 0.20))
        tip = mid + Vector((math.sin(ang) * 0.13, -0.03, -0.13))
        tube(tuple(base), tuple(mid), 0.055, 0.038, M["cloth"] if i != 1 else M["trim"], "head", seg=12)
        tube(tuple(mid), tuple(tip), 0.038, 0.014, M["cloth"] if i != 1 else M["trim"], "head", seg=12)
        ell(tuple(tip + Vector((0, 0, -0.03))), (0.030,) * 3, M["bronze"], "head", seg=14)
    fur_ring((0, 0, 0.80 * L["H"]), 0.15, M["cloth"], "spine_02", count=18, size=0.075)  # ruff collar
    torso(L, bulk, M["cloth"])
    for r in range(3):  # diamond motley
        for c in range(3):
            bbox(((c - 1) * 0.085, -0.125 + abs(c - 1) * 0.02, (0.76 - r * 0.075) * L["H"]),
                 (0.055, 0.014, 0.055), M["trim"] if (r + c) % 2 else M["bronze"], "spine_02",
                 rot=(0, 0, math.pi / 4), bevel=0.004)
    arms(L, bulk, M["cloth"], M["trim"], M["skin"], pauldron=None, plate=False)
    for s in "LR":
        ell(tuple(L[f"sh{s}"] + Vector((0, 0, 0.04))), (0.085, 0.085, 0.07), M["cloth"], f"clavicle_{s}")
        ell(tuple(L[f"wr{s}"] + Vector((0, 0, 0.03))), (0.045,) * 3, M["bronze"], f"forearm_{s}", seg=12)
    legs(L, bulk, M["cloth"], M["cloth"], M["leather"])
    for s in "LR":  # curled toe bells
        cone((L[f"ank{s}"].x, -0.24, 0.07), 0.035, 0.006, 0.14, M["leather"], f"toe_{s}",
             rot=(1.15, 0, 0))
        ell((L[f"ank{s}"].x, -0.30, 0.12), (0.026,) * 3, M["bronze"], f"toe_{s}", seg=12)
    belt(L, bulk, M["bronze"], M["trim"])
    skirt_panels(L, M["cloth"], length=0.30)
    cape(L, M["cape"], length=0.95)
    # dagger in right hand (jester) - also the shield-off reference shape
    sword(L["wrR"] + Vector((0, -0.02, -0.04)), 0.34, M["steel"], M["bronze"], wide=0.035)
    return L

BUILDERS = {"dwarf": (build_dwarf, "red"), "warrior": (build_warrior, "red"),
            "knight": (build_knight, "red"), "archer": (build_archer, "green"),
            "wizard": (build_wizard, "blue"), "warlock": (build_warlock, "purple"),
            "valkyrie": (build_valkyrie, "white"), "jester": (build_jester, "yellow")}

# ---------------------------------------------------------------- assemble
def join_parts(parts, name, arm):
    bpy.ops.object.select_all(action="DESELECT")
    for obj, bone in parts:
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        for mod in list(obj.modifiers):
            try: bpy.ops.object.modifier_apply(modifier=mod.name)
            except Exception as e: log("modifier apply failed", obj.name, e)
        vg = obj.vertex_groups.new(name=bone)
        vg.add(list(range(len(obj.data.vertices))), 1.0, "REPLACE")
        obj.select_set(False)
    for obj, _ in parts: obj.select_set(True)
    bpy.context.view_layer.objects.active = parts[0][0]
    bpy.ops.object.join()
    joined = bpy.context.object; joined.name = name
    mod = joined.modifiers.new("Armature", "ARMATURE"); mod.object = arm
    joined.parent = arm
    return joined

def key(arm, bone, frame, rot=None, loc=None):
    pb = arm.pose.bones[bone]; pb.rotation_mode = "XYZ"
    if rot is not None:
        pb.rotation_euler = rot; pb.keyframe_insert("rotation_euler", frame=frame)
    if loc is not None:
        pb.location = loc; pb.keyframe_insert("location", frame=frame)

def make_actions(arm):
    if not arm.animation_data: arm.animation_data_create()
    def new_action(name):
        act = bpy.data.actions.new(name); arm.animation_data.action = act
        for pb in arm.pose.bones:
            pb.rotation_mode = "XYZ"; pb.rotation_euler = (0, 0, 0); pb.location = (0, 0, 0)
        return act
    D = math.radians
    # Idle: breathing + sway, loop 48f
    new_action("Idle")
    for f, ph in ((1, 0), (12, 1), (24, 0), (36, -1), (48, 0)):
        key(arm, "spine_02", f, rot=(D(2.2 * ph), 0, D(1.2 * ph)))
        key(arm, "head", f, rot=(D(-1.5 * ph), D(3 * ph), 0))
        key(arm, "upperarm_L", f, rot=(D(3 * ph), 0, D(2)))
        key(arm, "upperarm_R", f, rot=(D(-3 * ph), 0, D(-2)))
        key(arm, "pelvis", f, loc=(0, 0, 0.008 * ph))
    # Run: opposite arm/leg swing, knee bend, bob, lean; loop 24f
    new_action("Run")
    for f in range(1, 25, 3):
        ph = math.sin((f - 1) / 24 * 2 * math.pi)
        key(arm, "thigh_L", f, rot=(D(52 * ph), 0, 0)); key(arm, "thigh_R", f, rot=(D(-52 * ph), 0, 0))
        key(arm, "shin_L", f, rot=(D(-38 * max(0, -ph) - 8), 0, 0))
        key(arm, "shin_R", f, rot=(D(-38 * max(0, ph) - 8), 0, 0))
        key(arm, "upperarm_L", f, rot=(D(-42 * ph), 0, D(4)))
        key(arm, "upperarm_R", f, rot=(D(42 * ph), 0, D(-4)))
        key(arm, "forearm_L", f, rot=(D(-55), 0, 0)); key(arm, "forearm_R", f, rot=(D(-55), 0, 0))
        key(arm, "spine_01", f, rot=(D(10), D(6 * ph), 0))
        key(arm, "pelvis", f, loc=(0, 0, 0.035 * abs(math.cos((f - 1) / 24 * 2 * math.pi))))
    # Attack: windup -> slash -> recover, 30f
    new_action("Attack")
    for f, ua, fa, sp in ((1, 0, 0, 0), (8, -115, -70, -14), (13, 55, -5, 20),
                          (18, 70, 10, 24), (30, 0, 0, 0)):
        key(arm, "upperarm_R", f, rot=(D(ua), 0, D(-12)))
        key(arm, "forearm_R", f, rot=(D(fa), 0, 0))
        key(arm, "upperarm_L", f, rot=(D(-ua * 0.35), 0, D(10)))
        key(arm, "spine_02", f, rot=(D(sp * 0.4), D(sp), 0))
        key(arm, "thigh_L", f, rot=(D(-sp * 0.8), 0, 0))
        key(arm, "thigh_R", f, rot=(D(sp * 0.5), 0, 0))
    # Death: stagger -> fall back (ragdoll blend target), 40f
    new_action("Death")
    for f, rx, rz, armx in ((1, 0, 0, 0), (8, -14, 0.02, -35), (16, -48, -0.05, -80),
                            (26, -82, -0.10, -105), (40, -88, -0.12, -95)):
        key(arm, "root", f, rot=(D(rx), 0, 0), loc=(0, 0, rz))
        key(arm, "upperarm_L", f, rot=(D(armx), 0, D(28)))
        key(arm, "upperarm_R", f, rot=(D(armx * 0.8), 0, D(-28)))
        key(arm, "thigh_L", f, rot=(D(18 if f > 8 else 0), 0, D(7)))
        key(arm, "thigh_R", f, rot=(D(-10 if f > 8 else 0), 0, D(-7)))
        key(arm, "head", f, rot=(D(-22 if f > 8 else 0), 0, D(12 if f > 8 else 0)))
    arm.animation_data.action = bpy.data.actions["Idle"]
    return [a.name for a in bpy.data.actions]

def look_at(obj, target):
    d = Vector(target) - obj.location
    obj.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()


def setup_scene(H):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    cy = sc.cycles
    cy.samples = 96; cy.use_denoising = True
    try: cy.denoiser = "OPENIMAGEDENOISE"
    except Exception: pass
    cy.use_adaptive_sampling = True; cy.adaptive_threshold = 0.012
    cy.max_bounces = 6; cy.transparent_max_bounces = 4
    try:
        prefs = bpy.context.preferences.addons["cycles"].preferences
        for typ in ("OPTIX", "CUDA"):
            try:
                prefs.compute_device_type = typ; prefs.get_devices()
                gpus = [d for d in prefs.devices if d.type in ("OPTIX", "CUDA")]
                if gpus:
                    for d in prefs.devices: d.use = d in gpus
                    cy.device = "GPU"; log("cycles GPU", typ, [d.name for d in gpus]); break
            except Exception as e:
                log("cycles gpu try failed", typ, repr(e))
    except Exception as e:
        log("cycles prefs failed", repr(e))
    sc.render.resolution_x, sc.render.resolution_y = 800, 1000
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = "PNG"
    try:
        sc.view_settings.view_transform = "AgX"; sc.view_settings.look = "Medium High Contrast"
        sc.view_settings.exposure = 0.12
    except Exception: pass
    world = bpy.data.worlds.new("FR_world"); sc.world = world; world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.010, 0.011, 0.015, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.55
    def light(name, typ, loc, energy, color, size=2.0):
        ld = bpy.data.lights.new(name, typ); ld.energy = energy; ld.color = color
        if typ == "AREA": ld.shape = "DISK"; ld.size = size
        o = bpy.data.objects.new(name, ld); sc.collection.objects.link(o); o.location = loc
        look_at(o, (0, 0, H * 0.5)); return o
    light("Key", "AREA", (-2.7, -3.3, 3.3), 1500, (1.0, 0.91, 0.80), 2.6)
    light("Fill", "AREA", (2.9, -2.5, 1.5), 380, (0.72, 0.82, 1.0), 2.6)
    light("Rim", "AREA", (1.7, 3.1, 3.1), 1700, (1.0, 0.72, 0.50), 2.2)
    light("RimL", "AREA", (-2.2, 2.6, 2.2), 700, (0.65, 0.78, 1.0), 2.0)
    light("Top", "POINT", (0, -0.7, 3.8), 260, (1, 1, 1))
    bpy.ops.mesh.primitive_circle_add(vertices=64, radius=9.0, fill_type="NGON", location=(0, 0, 0))
    ground = bpy.context.object; ground.name = "Ground"
    ground.data.materials.append(make_mat("ground_dark", (0.045, 0.046, 0.052), 0.05, 0.52,
                                          noise_scale=2.5, bump=0.4, role="ground"))
    cam_data = bpy.data.cameras.new("Cam"); cam_data.lens = 54
    cam = bpy.data.objects.new("Cam", cam_data); sc.collection.objects.link(cam)
    sc.camera = cam
    return sc, cam


def render_views(sc, cam, name, H, outdir, arm):
    d = H * 2.30
    views = {"front": (0, -d, H * 0.54), "side": (d, 0, H * 0.54), "back": (0, d, H * 0.54),
             "hero": (-d * 0.52, -d * 0.86, H * 0.60)}
    if arm.animation_data: arm.animation_data.action = None
    for pb in arm.pose.bones:
        pb.rotation_euler = (0, 0, 0); pb.location = (0, 0, 0)
    paths = []
    for view, loc in views.items():
        cam.location = loc; look_at(cam, (0, 0, H * 0.50))
        sc.render.filepath = os.path.join(outdir, f"{name}_{view}.png")
        bpy.ops.render.render(write_still=True)
        paths.append(sc.render.filepath); log("rendered", sc.render.filepath)
    if "Attack" in bpy.data.actions:
        arm.animation_data.action = bpy.data.actions["Attack"]
        sc.frame_set(13)
        sc.render.resolution_percentage = 50
        cam.location = (-d * 0.7, -d * 0.75, H * 0.6); look_at(cam, (0, 0, H * 0.5))
        sc.render.filepath = os.path.join(outdir, f"{name}_attack_debug.png")
        bpy.ops.render.render(write_still=True)
        paths.append(sc.render.filepath)
        sc.render.resolution_percentage = 100
        arm.animation_data.action = None; sc.frame_set(1)
    return paths

def export_fbx(name, arm, meshes, outdir):
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    for m in meshes: m.select_set(True)
    bpy.context.view_layer.objects.active = arm
    path = os.path.join(outdir, f"SK_{name}.fbx")
    kwargs = dict(filepath=path, use_selection=True, add_leaf_bones=False,
                  bake_anim=True, bake_anim_use_all_actions=True,
                  bake_anim_use_nla_strips=False, mesh_smooth_type="FACE",
                  use_mesh_modifiers=True, axis_forward="-Z", axis_up="Y")
    try:
        bpy.ops.export_scene.fbx(**kwargs)
    except TypeError as e:
        log("fbx kwargs fallback:", e)
        for k in ("bake_anim_use_all_actions", "bake_anim_use_nla_strips", "mesh_smooth_type"):
            kwargs.pop(k, None)
        bpy.ops.export_scene.fbx(**kwargs)
    log("fbx", path, os.path.getsize(path))
    return path

def build_one(name):
    global PARTS, WEAPON, CUR, CUR_TRIM, M
    fn, trim = BUILDERS[name]
    CUR, CUR_TRIM = name, trim
    bpy.ops.wm.read_factory_settings(use_empty=True)
    PARTS, WEAPON, M = [], [], {}
    L = fn()
    log(name, "parts body", len(PARTS), "weapon", len(WEAPON), "H", L["H"])
    arm = build_armature(name, L)
    body = join_parts(PARTS, f"SK_{name}", arm)
    meshes = [body]
    if WEAPON:
        meshes.append(join_parts(WEAPON, f"SK_{name}_weapon", arm))
    # shield-off dagger hold-point reference (hidden in render, visible in viewport)
    ref = bpy.data.objects.new("REF_dagger_holdpoint", None)
    bpy.context.collection.objects.link(ref)
    ref.location = tuple(L["wrL"] + Vector((0.03, -0.05, -0.08)))
    ref.empty_display_type = "ARROWS"; ref.empty_display_size = 0.16
    ref.hide_render = True; ref.parent = arm; ref.parent_type = "BONE"; ref.parent_bone = "shield_L"
    actions = make_actions(arm)
    sc, cam = setup_scene(L["H"])
    renders = render_views(sc, cam, name, L["H"], OUT, arm)
    arm.animation_data.action = bpy.data.actions["Idle"]
    fbx = export_fbx(name, arm, meshes, OUT)
    blend = os.path.join(OUT, f"{name}.blend")
    bpy.ops.wm.save_as_mainfile(filepath=blend)
    tris = sum(len(m.data.polygons) for m in meshes)
    debug = {"character": name, "version": VERSION, "height_m": L["H"],
             "pipeline": "v2 detail: shell armor, hair/beard cards, twisted braids, "
                         "generated detail textures (box projection), Cycles 96spp denoise, "
                         "pointiness edge-wear, AO grime, SSS skin",
             "texdir": TEXDIR, "render_engine": "CYCLES", "samples": 96,
             "bones": [b.name for b in arm.data.bones],
             "vertex_groups": [g.name for g in body.vertex_groups],
             "actions": actions, "polygons": tris, "trim_default": trim,
             "trim_colors": list(TRIM_COLORS), "renders": renders, "fbx": fbx, "blend": blend}
    log("DEBUG", json.dumps(debug))
    return debug

def main():
    log("Forbidden Realms character detail pass v" + VERSION, "out", OUT, "chars", WANT)
    log("blender", bpy.app.version_string)
    results = []
    for name in WANT:
        try:
            results.append(build_one(name))
        except Exception as e:
            import traceback; log("FAILED", name, repr(e)); log(traceback.format_exc())
            results.append({"character": name, "error": repr(e)})
    with open(os.path.join(OUT, "build.log"), "w") as f:
        f.write("\n".join(LOG))
    with open(os.path.join(OUT, "debug.json"), "w") as f:
        json.dump(results, f, indent=1, default=str)
    log("DONE", [r.get("character") for r in results])

main()
