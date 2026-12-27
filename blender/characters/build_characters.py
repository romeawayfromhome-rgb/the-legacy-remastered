#!/usr/bin/env python3
"""
Forbidden Realms - Blender character skin pass v0.2.2 (Dec 27, 2026)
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

VERSION = "0.2.2"
random.seed(27)
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = ARGS[0] if len(ARGS) > 0 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")
WANT = ARGS[1].split(",") if len(ARGS) > 1 else ["dwarf", "warrior", "knight", "archer",
                                                  "wizard", "warlock", "valkyrie", "jester"]
os.makedirs(OUT, exist_ok=True)
LOG = []
def log(*a):
    s = " ".join(str(x) for x in a); LOG.append(s); print("[FR]", s, flush=True)

TRIM_COLORS = {"red": (0.55, 0.02, 0.02), "blue": (0.02, 0.10, 0.55),
               "green": (0.03, 0.45, 0.05), "yellow": (0.65, 0.45, 0.02),
               "purple": (0.30, 0.03, 0.50), "orange": (0.65, 0.22, 0.01),
               "white": (0.85, 0.85, 0.82)}

# ---------------------------------------------------------------- materials
def make_mat(name, color, metallic=0.0, rough=0.6, emission=0.0, noise_scale=6.0,
             bump=0.35, sheen=0.0):
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True; m.use_fake_user = True
    color = tuple(c ** 1.9 for c in color)  # authored sRGB -> linear
    nt = m.node_tree; bsdf = nt.nodes["Principled BSDF"]
    tex = nt.nodes.new("ShaderNodeTexCoord")
    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = noise_scale
    noise.inputs["Detail"].default_value = 6.0
    noise.inputs["Roughness"].default_value = 0.75
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    dark = tuple(c * 0.38 for c in color) + (1,)
    lite = tuple(min(1.0, c * 1.35 + 0.015) for c in color) + (1,)
    ramp.color_ramp.elements[0].color = dark
    ramp.color_ramp.elements[1].color = lite
    bumpn = nt.nodes.new("ShaderNodeBump")
    bumpn.inputs["Strength"].default_value = bump
    bumpn.inputs["Distance"].default_value = 0.02
    rramp = nt.nodes.new("ShaderNodeMapRange")
    rramp.inputs["From Min"].default_value = 0.0; rramp.inputs["From Max"].default_value = 1.0
    rramp.inputs["To Min"].default_value = max(0.05, rough - 0.28)
    rramp.inputs["To Max"].default_value = min(1.0, rough + 0.25)
    nt.links.new(tex.outputs["Object"], noise.inputs["Vector"])
    nt.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(noise.outputs["Fac"], bumpn.inputs["Height"])
    nt.links.new(bumpn.outputs["Normal"], bsdf.inputs["Normal"])
    nt.links.new(noise.outputs["Fac"], rramp.inputs["Value"])
    nt.links.new(rramp.outputs["Result"], bsdf.inputs["Roughness"])
    bsdf.inputs["Metallic"].default_value = metallic
    if "Specular IOR Level" in bsdf.inputs:
        bsdf.inputs["Specular IOR Level"].default_value = 0.55
    if sheen and "Sheen Weight" in bsdf.inputs:
        bsdf.inputs["Sheen Weight"].default_value = sheen
        if "Sheen Color" in bsdf.inputs:
            bsdf.inputs["Sheen Color"].default_value = lite
    if emission:
        bsdf.inputs["Emission Color"].default_value = tuple(color) + (1,)
        bsdf.inputs["Emission Strength"].default_value = emission
    return m

def palette(spec):
    """spec: dict role->(color,metal,rough[,emission]) ; returns role->material"""
    out = {}
    for role, v in spec.items():
        em = v[3] if len(v) > 3 else 0.0
        ns = 14.0 if role in ("chain", "fur", "hair") else 6.0
        bp = 0.8 if role in ("chain", "fur") else 0.35
        out[role] = make_mat(f"{CUR}_{role}", v[0], v[1], v[2], em, ns, bp,
                             sheen=0.6 if role in ("cloth", "cape") else 0.0)
    for cname, col in TRIM_COLORS.items():
        make_mat(f"Trim_{cname}", col, 0.1, 0.45, emission=1.15, noise_scale=4.0)
    out["trim"] = bpy.data.materials[f"Trim_{CUR_TRIM}"]
    out["eye"] = make_mat("eye_dark", (0.01, 0.01, 0.01), 0.0, 0.15)
    return out

# ---------------------------------------------------------------- part kit
PARTS = []      # (obj, bone) body
WEAPON = []     # (obj, bone) weapon/shield
CUR = "char"; CUR_TRIM = "red"; M = {}

def _finish(obj, mat, bone, weapon=False, smooth=True):
    if mat: obj.data.materials.append(mat)
    if smooth:
        for p in obj.data.polygons: p.use_smooth = True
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
    mod = o.modifiers.new("bev", "BEVEL"); mod.width = min(bevel, min(size) * 0.45); mod.segments = 3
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

def tube(p1, p2, r1, r2, mat, bone, weapon=False, bulge=1.18, seg=16, cap=True):
    """Tapered, muscle-bulged limb/shaft between two points (profile lathe)."""
    p1, p2 = Vector(p1), Vector(p2); axis = p2 - p1; length = axis.length
    prof = [(0.0, r1 * 0.92), (0.22, r1 * bulge), (0.5, (r1 + r2) / 2 * bulge),
            (0.78, r2 * 1.05), (1.0, r2 * 0.9)]
    verts, faces, uvs = [], [], []
    for ti, (t, r) in enumerate(prof):
        for i in range(seg):
            a = 2 * math.pi * i / seg
            verts.append((r * math.cos(a), r * math.sin(a), t * length)); uvs.append((i / seg, t))
    for ti in range(len(prof) - 1):
        for i in range(seg):
            a, b = ti * seg + i, ti * seg + (i + 1) % seg
            faces.append((a, b, b + seg, a + seg))
    if cap:
        c0 = len(verts); verts.append((0, 0, -r1 * 0.5)); uvs.append((0.5, 0))
        c1 = len(verts); verts.append((0, 0, length + r2 * 0.5)); uvs.append((0.5, 1))
        top = (len(prof) - 1) * seg
        for i in range(seg):
            faces.append((c0, (i + 1) % seg, i))
            faces.append((c1, top + i, top + (i + 1) % seg))
    o = _mesh_obj("tube", verts, faces, uvs)
    o.location = p1
    o.rotation_mode = "QUATERNION"
    o.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(axis.normalized())
    return _finish(o, mat, bone, weapon)

def lathe(center, profile, mat, bone, sx=1.0, sy=0.78, weapon=False, seg=28, cap_top=True):
    """Vertical profile lathe: profile=[(dz, radius),...] bottom->top. Torso/robe/skirt."""
    verts, faces, uvs = [], [], []
    for ti, (dz, r) in enumerate(profile):
        for i in range(seg):
            a = 2 * math.pi * i / seg
            verts.append((center[0] + r * sx * math.cos(a), center[1] + r * sy * math.sin(a),
                          center[2] + dz)); uvs.append((i / seg, ti / max(1, len(profile) - 1)))
    for ti in range(len(profile) - 1):
        for i in range(seg):
            a, b = ti * seg + i, ti * seg + (i + 1) % seg
            faces.append((a, b, b + seg, a + seg))
    if cap_top:
        c = len(verts); verts.append((center[0], center[1], center[2] + profile[-1][0] + 0.03)); uvs.append((0.5, 1))
        top = (len(profile) - 1) * seg
        for i in range(seg): faces.append((c, top + i, top + (i + 1) % seg))
    o = _mesh_obj("lathe", verts, faces, uvs)
    sub = o.modifiers.new("sub", "SUBSURF"); sub.levels = 1; sub.render_levels = 1
    return _finish(o, mat, bone, weapon)

def panel(top, width, length, mat, bone, facing=-1, jag=0.10, curve=0.06, tilt=0.10, cols=7, rows=7):
    """Cloth panel (cape/tabard/skirt): wavy grid, jagged hem, solidified."""
    verts, faces, uvs = [], [], []
    for r in range(rows + 1):
        t = r / rows
        for c in range(cols + 1):
            u = c / cols - 0.5
            hem = jag * (0.5 + 0.5 * math.sin(u * 19.0)) if r == rows else 0.0
            x = top[0] + u * width * (1.0 + 0.25 * t)
            y = top[1] + facing * (curve * math.cos(u * math.pi) + tilt * t * length)
            z = top[2] - t * length + hem
            verts.append((x, y, z)); uvs.append((c / cols, 1 - t))
    for r in range(rows):
        for c in range(cols):
            a = r * (cols + 1) + c
            faces.append((a, a + 1, a + cols + 2, a + cols + 1))
    o = _mesh_obj("panel", verts, faces, uvs)
    sol = o.modifiers.new("sol", "SOLIDIFY"); sol.thickness = 0.01
    sub = o.modifiers.new("sub", "SUBSURF"); sub.levels = 1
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

def braid(start, length, r, mat, bone, sway=0.02):
    n = max(4, int(length / (r * 0.72)))
    for i in range(n):
        t = i / max(1, n - 1)
        x = start[0] + sway * math.sin(t * 9.0) * (1 if i % 2 else -1)
        ell((x, start[1] - 0.01 * t, start[2] - t * length),
            (r * (1 - 0.35 * t), r * 0.9, r * 1.05), mat, bone,
            rot=(0, (0.5 if i % 2 else -0.5), 0), seg=14)

def fur_ring(center, radius, mat, bone, count=26, size=0.09, tilt=0.7):
    for i in range(count):
        a = 2 * math.pi * i / count
        x, y = center[0] + radius * math.cos(a), center[1] + radius * 0.8 * math.sin(a)
        cone((x, y, center[2] - size * 0.3), size * 0.42, 0.004, size * 1.7, mat, bone,
             rot=(math.pi + tilt * math.sin(a), -tilt * math.cos(a), 0), verts=8)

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
    H, hd = L["H"], L["head"]; hr = 0.068 * H * (0.92 if female else 1.0)
    ell(tuple(hd), (hr * 0.88, hr * 0.95, hr * 1.12), mask or skin, "head")
    ell((0, hd.y - hr * 0.42, hd.z - hr * 0.80), (hr * 0.52, hr * 0.48, hr * 0.55), mask or skin, "head")  # jaw
    cone((0, hd.y - hr * 1.02, hd.z - hr * 0.15), hr * 0.20, hr * 0.05, hr * 0.55,
         mask or skin, "head", rot=(math.pi / 2 + 0.35, 0, 0))  # nose
    for s in (1, -1):
        ell((s * hr * 0.36, hd.y - hr * 0.88, hd.z + hr * 0.12), (hr * 0.13,) * 3, M["eye"], "head", seg=12)
        bbox((s * hr * 0.38, hd.y - hr * 0.90, hd.z + hr * 0.38), (hr * 0.55, hr * 0.16, hr * 0.14),
             hair, "head", rot=(0, 0, s * -0.25), bevel=0.004)  # brow
        if elf:
            cone((s * hr * 1.25, hd.y + hr * 0.1, hd.z + hr * 0.25), hr * 0.16, 0.002, hr * 1.15,
                 skin, "head", rot=(0, s * 1.25, 0))
        else:
            ell((s * hr * 0.90, hd.y, hd.z), (hr * 0.14, hr * 0.22, hr * 0.30), mask or skin, "head", seg=12)
    if beard_len:
        lathe((0, hd.y - hr * 0.95, hd.z - hr * 0.55 - beard_len),
              [(0, 0.012), (beard_len * 0.35, hr * 0.78), (beard_len * 0.75, hr * 1.02),
               (beard_len, hr * 0.66)], hair, "head", sx=1.0, sy=0.72)
        ell((0, hd.y - hr * 0.88, hd.z - hr * 0.60), (hr * 0.46, hr * 0.20, hr * 0.17), hair, "head")  # mustache

def hair_cap(L, hair, long_back=0.25, sweep=0.0):
    H, hd = L["H"], L["head"]; hr = 0.068 * H
    ell((0, hd.y + hr * 0.28, hd.z + hr * 0.38), (hr * 0.98, hr * 1.0, hr * 1.05), hair, "head")
    if long_back:
        panel((0, hd.y + hr * 0.95, hd.z + hr * 0.6), hr * 2.1, long_back, hair, "head",
              facing=1, jag=0.05, curve=0.03, tilt=0.25)
    for s in (1, -1):
        tube((s * hr * 0.85, hd.y + hr * 0.2, hd.z + hr * 0.5),
             (s * hr * (0.95 + sweep), hd.y - hr * 0.2, hd.z - hr * 1.5), hr * 0.34, hr * 0.16, hair, "head")

def torso(L, bulk, mat, bone_split=True, female=False, bare_chest=False):
    H, W = L["H"], L["W"]
    lathe((0, 0, 0.50 * H), [(0, 0.145 * W * bulk), (0.07 * H, 0.155 * W * bulk),
          (0.13 * H, 0.135 * W * bulk), (0.20 * H, 0.165 * W * bulk),
          (0.27 * H, 0.175 * W * bulk), (0.315 * H, 0.115 * W * bulk)],
          mat, "spine_01", sx=1.0, sy=0.72)
    if female:
        for s in (1, -1):
            ell((s * 0.070 * W, -0.095 * bulk, 0.715 * H), (0.058, 0.038, 0.060), mat, "spine_02")
    elif bare_chest:
        for s in (1, -1):
            ell((s * 0.085 * W * bulk, -0.095 * bulk, 0.72 * H), (0.095 * bulk, 0.05, 0.075), mat, "spine_02")
            for i in range(3):
                ell((s * 0.045 * W * bulk, -0.115 * bulk, (0.665 - i * 0.045) * H),
                    (0.045 * bulk, 0.03, 0.032), mat, "spine_01", seg=16)  # abs
    tube((0, 0, 0.78 * H), (0, -0.01, 0.86 * H), 0.055 * bulk, 0.05 * bulk,
         M.get("skin", mat), "neck")

def arms(L, bulk, upper_mat, fore_mat, hand_mat, pauldron=None, spikes=False):
    for s in "LR":
        tube(tuple(L[f"sh{s}"]), tuple(L[f"el{s}"]), 0.062 * bulk, 0.048 * bulk, upper_mat, f"upperarm_{s}", bulge=1.35)
        tube(tuple(L[f"el{s}"]), tuple(L[f"wr{s}"]), 0.052 * bulk, 0.040 * bulk, fore_mat, f"forearm_{s}", bulge=1.25)
        ell(tuple(L[f"el{s}"] + Vector((0, 0.03, 0))), (0.045 * bulk,) * 3, fore_mat, f"forearm_{s}", seg=16)
        wr = L[f"wr{s}"]
        bbox((wr.x, wr.y - 0.01, wr.z - 0.055), (0.075 * bulk, 0.045, 0.115), hand_mat, f"hand_{s}",
             rot=(0.15, 0, 0.08 if s == "L" else -0.08))
        for f in range(4):  # curled fingers
            fx = wr.x + (f - 1.5) * 0.018 * bulk
            tube((fx, wr.y - 0.035, wr.z - 0.10), (fx, wr.y - 0.055, wr.z - 0.145),
                 0.0095 * bulk, 0.008, hand_mat, f"hand_{s}", seg=8, bulge=1.0)
        if pauldron:
            sh = L[f"sh{s}"]; sx = 1 if s == "L" else -1
            for i in range(3):
                ell((sh.x + sx * i * 0.018, sh.y, sh.z + 0.045 - i * 0.052),
                    ((0.090 - i * 0.007) * bulk, 0.092 * bulk, 0.048 * bulk), pauldron,
                    f"clavicle_{s}", rot=(0, sx * 0.35, 0))
            rivets((sh.x + sx * 0.09 * bulk, sh.y - 0.07 * bulk, sh.z + 0.02),
                   (sh.x + sx * 0.09 * bulk, sh.y + 0.07 * bulk, sh.z + 0.02), 5, 0.008,
                   M.get("steel_dark", pauldron), f"clavicle_{s}")
            if spikes:
                cone((sh.x + sx * 0.05, sh.y, sh.z + 0.16), 0.028, 0.002, 0.14, pauldron,
                     f"clavicle_{s}", rot=(0, sx * -0.35, 0))

def legs(L, bulk, thigh_mat, shin_mat, boot_mat, armored=False):
    for s in "LR":
        tube(tuple(L[f"hip{s}"]), tuple(L[f"knee{s}"]), 0.085 * bulk, 0.058 * bulk, thigh_mat, f"thigh_{s}", bulge=1.3)
        tube(tuple(L[f"knee{s}"]), tuple(L[f"ank{s}"]), 0.062 * bulk, 0.042 * bulk, shin_mat, f"shin_{s}", bulge=1.35)
        if armored:
            kn = L[f"knee{s}"]
            ell((kn.x, kn.y - 0.045, kn.z), (0.062 * bulk, 0.045, 0.07), shin_mat, f"shin_{s}")
            cone((kn.x, kn.y - 0.09, kn.z - 0.01), 0.02, 0.002, 0.07, shin_mat, f"shin_{s}",
                 rot=(math.pi / 2, 0, 0))
            for i in range(3):
                z = L[f"ank{s}"].z + 0.05 + i * 0.09
                torus((L[f"ank{s}"].x, 0, z), 0.058 * bulk, 0.012, shin_mat, f"shin_{s}", scale=(1, 0.85, 1))
        ank = L[f"ank{s}"]
        bbox((ank.x, ank.y - 0.06, 0.045), (0.12 * bulk, 0.27, 0.09), boot_mat, f"foot_{s}", bevel=0.03)
        cone((ank.x, ank.y - 0.20, 0.035), 0.048 * bulk, 0.012, 0.11, boot_mat, f"toe_{s}",
             rot=(math.pi / 2, 0, 0))
        torus((ank.x, 0, 0.115), 0.062 * bulk, 0.02, boot_mat, f"shin_{s}", scale=(1, 0.85, 1))

def belt(L, bulk, mat, buckle_mat, pouches=True):
    H, W = L["H"], L["W"]
    torus((0, 0, 0.565 * H), 0.152 * W * bulk, 0.032, mat, "pelvis", scale=(1, 0.74, 0.8))
    fy = -0.148 * W * bulk
    bbox((0, fy, 0.565 * H), (0.11, 0.035, 0.09), buckle_mat, "pelvis")
    bbox((0, fy - 0.02, 0.565 * H), (0.06, 0.012, 0.045), M["trim"], "pelvis", bevel=0.004)
    if pouches:
        for s in (1, -1):
            bbox((s * 0.145 * W * bulk, -0.05, 0.52 * H), (0.09, 0.07, 0.12), mat, "pelvis",
                 rot=(0, 0, s * 0.1))
            bbox((s * 0.145 * W * bulk, -0.09, 0.565 * H), (0.095, 0.02, 0.05), buckle_mat, "pelvis")

def skirt_panels(L, mat, length=0.34, front=True, sides=True):
    H, W = L["H"], L["W"]
    if front:
        panel((0, -0.135, 0.56 * H), 0.20 * W, length, mat, "pelvis", facing=-1, jag=0.07, tilt=0.16)
        panel((0, -0.15, 0.56 * H), 0.035, length * 0.82, M["trim"], "pelvis", facing=-1, jag=0.02, tilt=0.16)
    panel((0, 0.12, 0.56 * H), 0.34 * W, length * 1.12, mat, "pelvis", facing=1, jag=0.09, tilt=0.10)
    if sides:
        for s in (1, -1):  # tasset plates at hips instead of cloth
            ell((s * 0.165 * W, -0.02, 0.50 * H), (0.055, 0.10, 0.13), mat, "pelvis",
                rot=(0, s * 0.25, 0))

def cape(L, mat, length=None, fur=None):
    H = L["H"]; length = length or 0.62 * H
    panel((0, 0.13, 0.80 * H), 0.46 * L["W"], length, mat, "spine_02", facing=1, jag=0.14, tilt=0.22, curve=0.09)
    panel((0, 0.145, 0.80 * H), 0.04, length * 0.9, M["trim"], "spine_02", facing=1, jag=0.05, tilt=0.22)
    if fur: fur_ring((0, 0.02, 0.80 * H), 0.20 * L["W"], fur, "spine_02", count=30, size=0.11)

def sword(hand, length, blade_mat, grip_mat, bone="weapon_R", glow=True, wide=0.055):
    """Sword held pointing down-forward from hand point."""
    tip = hand + Vector((0, -0.10, -length))
    tube(tuple(hand + Vector((0, 0.01, 0.10))), tuple(hand + Vector((0, -0.01, -0.06))),
         0.021, 0.021, grip_mat, bone, weapon=True, seg=12, bulge=1.05)
    ell(tuple(hand + Vector((0, 0.015, 0.13))), (0.032, 0.032, 0.045), blade_mat, bone, weapon=True)
    bbox(tuple(hand + Vector((0, -0.015, -0.075))), (0.24, 0.035, 0.04), blade_mat, bone, weapon=True)
    for s in (1, -1):
        cone(tuple(hand + Vector((s * 0.13, -0.015, -0.075))), 0.02, 0.002, 0.06, blade_mat, bone,
             rot=(0, s * math.pi / 2, 0), weapon=True)
    out = [(-wide, 0), (wide, 0), (wide * 0.72, -length * 0.82), (0, -length), (-wide * 0.72, -length * 0.82)]
    prism(out, 0.016, tuple(hand + Vector((0, -0.045, -0.09))), blade_mat, bone,
          rot=(math.pi/2 + 0.10, 0, 0), weapon=True)
    if glow:
        bbox(tuple(hand + Vector((0, -0.058, -0.09 - length * 0.42))), (0.012, 0.006, length * 0.8),
             M["trim"], bone, rot=(0.10, 0, 0), weapon=True, bevel=0.002)

def shield(hand, w, h, face_mat, rim_mat, bone="shield_L", tower=False, emblem=True):
    c = hand + Vector((0.06, -0.13, -0.02))
    if tower:
        out = [(-w/2, h/2), (w/2, h/2), (w/2, -h*0.28), (w*0.30, -h/2), (-w*0.30, -h/2), (-w/2, -h*0.28)]
    else:
        out = [(-w/2, h*0.32), (-w*0.30, h/2), (w*0.30, h/2), (w/2, h*0.32),
               (w*0.36, -h*0.22), (0, -h/2), (-w*0.36, -h*0.22)]
    prism(out, 0.035, tuple(c), rim_mat, bone, rot=(math.pi/2, 0, 0), weapon=True)
    inner = [(x * 0.86, y * 0.90) for x, y in out]
    prism(inner, 0.05, tuple(c + Vector((0, -0.008, 0))), face_mat, bone,
          rot=(math.pi/2, 0, 0), weapon=True)
    ell(tuple(c + Vector((0, -0.055, 0.02))), (0.075, 0.04, 0.075), rim_mat, bone, weapon=True)
    bbox(tuple(c + Vector((0, -0.045, 0))), (0.05, 0.02, h * 0.86), rim_mat, bone, weapon=True)
    bbox(tuple(c + Vector((0, -0.045, 0.05))), (w * 0.8, 0.02, 0.05), rim_mat, bone, weapon=True)
    if emblem:
        emb = [(0, 0.20), (0.05, 0.02), (0.11, 0.10), (0.045, -0.06), (0.07, -0.20),
               (0, -0.10), (-0.07, -0.20), (-0.045, -0.06), (-0.11, 0.10), (-0.05, 0.02)]
        prism([(x * w * 1.7, y * h * 1.15) for x, y in emb], 0.012,
              tuple(c + Vector((0, -0.062, 0))), M["trim"], bone,
              rot=(math.pi/2, 0, 0), weapon=True)
    for sx in (1, -1):
        rivets(tuple(c + Vector((sx * w * 0.40, -0.04, h * 0.40))),
               tuple(c + Vector((sx * w * 0.40, -0.04, -h * 0.32))), 6, 0.011, rim_mat, bone, weapon=True)

def axe(hand, length, steel, wood, bone="weapon_R"):
    top = hand + Vector((0, -0.02, 0.16)); bot = hand + Vector((0.02, -0.06, -length))
    tube(tuple(top), tuple(bot), 0.026, 0.023, wood, bone, weapon=True, seg=12)
    for i in range(4):
        p = top.lerp(bot, 0.15 + i * 0.18)
        torus(tuple(p), 0.030, 0.008, steel, bone, weapon=True)
    head_c = bot + Vector((0, -0.02, 0.10))
    out = [(0.02, 0.23), (-0.155, 0.185), (-0.20, 0.02), (-0.155, -0.185), (0.02, -0.23),
           (0.045, -0.08), (0.045, 0.08)]
    prism(out, 0.045, tuple(head_c), steel, bone, rot=(math.pi/2, 0, 0), weapon=True)
    out2 = [(x * -0.72, y * 0.8) for x, y in out]
    prism(out2, 0.04, tuple(head_c + Vector((0.035, 0, 0))), steel, bone, rot=(math.pi/2, 0, 0), weapon=True)
    ell(tuple(head_c + Vector((0, -0.035, 0))), (0.05, 0.03, 0.05), M["trim"], bone, weapon=True)
    cone(tuple(top + Vector((0, 0, 0.06))), 0.03, 0.004, 0.11, steel, bone, weapon=True)

# ---------------------------------------------------------------- characters
STEEL = ((0.42, 0.44, 0.48), 0.92, 0.38); DARKSTEEL = ((0.13, 0.13, 0.15), 0.9, 0.42)
BRONZE = ((0.38, 0.24, 0.12), 0.9, 0.45); LEATHER = ((0.23, 0.13, 0.07), 0.0, 0.72)
CHAIN = ((0.30, 0.31, 0.34), 0.85, 0.55)

def build_dwarf():
    global M; L = landmarks(1.38, 1.20); bulk = 1.32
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
    torso(L, bulk, M["steel"])
    ell((0, -0.115, 0.70 * L["H"]), (0.185, 0.075, 0.16), M["steel"], "spine_02")  # barrel cuirass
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
    skirt_panels(L, M["cloth"], length=0.36)
    axe(L["wrR"] + Vector((0, -0.02, -0.05)), 0.42, M["steel"], M["wood"])
    shield(L["wrL"], 0.46, 0.78, M["cloth"], M["steel"], tower=True)
    return L

def build_warrior():
    global M; L = landmarks(1.96, 1.08); bulk = 1.40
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
    sh = L["shL"]
    for i in range(3):
        ell((sh.x + i * 0.02, sh.y, sh.z + 0.05 - i * 0.06), (0.14 - i * 0.01, 0.14, 0.07),
            M["steel"], "clavicle_L", rot=(0, 0.35, 0))
    cone((sh.x + 0.04, sh.y, sh.z + 0.19), 0.035, 0.002, 0.17, M["steel"], "clavicle_L", rot=(0, -0.3, 0))
    ell((L["shR"].x, 0, L["shR"].z + 0.05), (0.15, 0.15, 0.09), M["fur"], "clavicle_R")
    # red war-paint stripes on left arm (trim)
    for i in range(3):
        p = L["shL"].lerp(L["elL"], 0.3 + i * 0.22)
        torus(tuple(p), 0.085 - i * 0.008, 0.010, M["trim"], "upperarm_L",
              rot=(0.35, 0.5, 0))
    legs(L, bulk, M["skin"], M["leather"], M["steel_dark"], armored=False)
    for s in "LR":  # fur boot cuffs
        fur_ring((L[f"ank{s}"].x, 0, 0.20), 0.085, M["fur"], f"shin_{s}", count=16, size=0.07)
    belt(L, bulk, M["leather"], M["bronze"])
    ell((0, -0.185, 0.545 * L["H"]), (0.10, 0.04, 0.11), M["steel_dark"], "pelvis")
    bbox((0, -0.225, 0.545 * L["H"]), (0.016, 0.01, 0.13), M["trim"], "pelvis", bevel=0.003)
    skirt_panels(L, M["fur"], length=0.34)
    cape(L, M["cape"], length=1.18, fur=M["fur"])
    sword(L["wrR"] + Vector((0, -0.02, -0.04)), 0.78, M["steel_dark"], M["leather"], wide=0.062)
    return L

def build_knight():
    global M; L = landmarks(1.90, 1.06); bulk = 1.16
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
    # red plume: swept crest of flattened cones
    for i in range(9):
        t = i / 8
        cone((((i % 3) - 1) * 0.022, hd.y - hr * 0.4 + t * hr * 2.6, hd.z + hr * (1.80 - 0.55 * t * t)),
             0.075 * (1 - 0.3 * t), 0.004, 0.38 - 0.10 * t, M["hair"], "head",
             rot=(0.9 + 0.55 * t, 0, 0), verts=10)
    torso(L, bulk, M["steel"])
    ell((0, -0.10, 0.71 * L["H"]), (0.20, 0.055, 0.19), M["steel"], "spine_02")
    bbox((0, -0.20, 0.70 * L["H"]), (0.016, 0.01, 0.30), M["trim"], "spine_02", bevel=0.003)
    bbox((0, -0.20, 0.765 * L["H"]), (0.11, 0.01, 0.016), M["trim"], "spine_02", bevel=0.003)
    for i in range(3):  # fauld lames
        torus((0, 0, (0.575 - i * 0.028) * L["H"]), 0.165 - i * 0.004, 0.020, M["steel"],
              "pelvis", scale=(1, 0.74, 0.75))
    arms(L, bulk, M["steel"], M["steel"], M["steel_dark"], pauldron=M["steel"], spikes=True)
    legs(L, bulk, M["steel"], M["steel"], M["steel_dark"], armored=True)
    belt(L, bulk, M["leather"], M["steel"])
    skirt_panels(L, M["cloth"], length=0.46)
    sword(L["wrR"] + Vector((0, -0.02, -0.04)), 0.82, M["steel"], M["leather"])
    shield(L["wrL"], 0.44, 0.82, M["steel_dark"], M["steel"])
    return L

def build_archer():
    global M; L = landmarks(1.74, 0.88); bulk = 0.82
    M = palette({"skin": ((0.72, 0.50, 0.38), 0, 0.5), "steel": ((0.45, 0.40, 0.34), 0.9, 0.4),
                 "steel_dark": DARKSTEEL, "bronze": BRONZE,
                 "leather": ((0.16, 0.10, 0.07), 0, 0.65), "chain": CHAIN,
                 "cloth": ((0.03, 0.24, 0.04), 0, 0.85), "cape": ((0.025, 0.19, 0.035), 0, 0.88),
                 "hair": ((0.35, 0.22, 0.10), 0, 0.8), "wood": ((0.42, 0.30, 0.16), 0, 0.6)})
    face(L, M["skin"], M["hair"], female=True, elf=True)
    hd = L["head"]; hr = 0.068 * L["H"]
    # green hood: shell + peak + rim
    ell((0, hd.y + hr * 0.42, hd.z + hr * 0.30), (hr * 1.18, hr * 1.15, hr * 1.30), M["cloth"], "head")
    cone((0, hd.y + hr * 0.75, hd.z + hr * 1.25), hr * 0.75, 0.01, hr * 1.5, M["cloth"], "head",
         rot=(0.75, 0, 0))
    torus((0, hd.y + hr * 0.30, hd.z - hr * 1.15), hr * 1.30, hr * 0.13, M["cloth"], "head",
          scale=(1, 0.9, 0.7))
    hair_cap(L, M["hair"], long_back=0.0)
    torso(L, bulk, M["leather"], female=True)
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
    skirt_panels(L, M["leather"], length=0.26)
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
    global M; L = landmarks(1.86, 0.92); bulk = 0.90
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
          (1.10, 0.175), (1.32, 0.19), (1.48, 0.13)], M["cloth"], "spine_01", sx=1.0, sy=0.78)
    torso(L, bulk, M["cloth"])
    arms(L, bulk, M["cloth"], M["cloth"], M["skin"], pauldron=None)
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
    global M; L = landmarks(1.92, 1.02); bulk = 1.05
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
    torso(L, bulk, M["steel"])
    ell((0, -0.13, 0.71 * L["H"]), (0.17, 0.08, 0.17), M["steel"], "spine_02")
    ell((0, -0.20, 0.72 * L["H"]), (0.045, 0.025, 0.065), M["trim"], "spine_02", seg=12)  # soul gem
    arms(L, bulk, M["steel"], M["steel"], M["steel_dark"], pauldron=M["steel"], spikes=True)
    for s in "LR":  # claw fingers
        wr = L[f"wr{s}"]
        for f in range(4):
            cone((wr.x + (f - 1.5) * 0.02, wr.y - 0.05, wr.z - 0.16), 0.009, 0.001, 0.09,
                 M["steel"], f"hand_{s}", rot=(0.5, 0, 0), verts=8)
    legs(L, bulk, M["steel"], M["steel"], M["steel_dark"], armored=True)
    belt(L, bulk, M["leather"], M["bronze"])
    skirt_panels(L, M["cloth"], length=0.52)
    cape(L, M["cape"], length=1.30)
    sword(L["wrR"] + Vector((0, -0.02, -0.04)), 0.86, M["steel_dark"], M["leather"], wide=0.06)
    return L

def build_valkyrie():
    global M; L = landmarks(1.82, 0.94); bulk = 0.92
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
        for i in range(5):
            cone((s * (hr + i * 0.035), hd.y + 0.02 + i * 0.012, hd.z + hr * (0.75 + i * 0.16)),
                 0.030, 0.003, 0.26 - i * 0.02, M["cloth"], "head",
                 rot=(0.25, s * -(0.9 - i * 0.14), 0), verts=8)
    torso(L, bulk, M["steel"], female=True)
    ell((0, -0.115, 0.71 * L["H"]), (0.155, 0.075, 0.16), M["steel"], "spine_02")
    bbox((0, -0.185, 0.71 * L["H"]), (0.014, 0.01, 0.24), M["trim"], "spine_02", bevel=0.003)
    arms(L, bulk, M["skin"], M["steel"], M["skin"], pauldron=M["steel"])
    legs(L, bulk, M["skin"], M["steel"], M["bronze"], armored=True)
    belt(L, bulk, M["bronze"], M["steel"])
    skirt_panels(L, M["cloth"], length=0.36)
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
    global M; L = landmarks(1.76, 0.90); bulk = 0.85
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
    arms(L, bulk, M["cloth"], M["trim"], M["skin"], pauldron=None)
    for s in "LR":
        ell(tuple(L[f"sh{s}"] + Vector((0, 0, 0.04))), (0.085, 0.085, 0.07), M["cloth"], f"clavicle_{s}")
        ell(tuple(L[f"wr{s}"] + Vector((0, 0, 0.03))), (0.045,) * 3, M["bronze"], f"forearm_{s}", seg=12)
    legs(L, bulk, M["cloth"], M["trim"], M["leather"])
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
    for eng in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE"):
        try: sc.render.engine = eng; break
        except Exception: pass
    sc.render.resolution_x, sc.render.resolution_y = 640, 800
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = "PNG"
    try: sc.eevee.taa_render_samples = 32
    except Exception: pass
    try:
        sc.view_settings.view_transform = "AgX"; sc.view_settings.look = "Medium High Contrast"
    except Exception: pass
    world = bpy.data.worlds.new("FR_world"); sc.world = world; world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.012, 0.012, 0.016, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.35
    def light(name, typ, loc, energy, color, size=2.0):
        ld = bpy.data.lights.new(name, typ); ld.energy = energy; ld.color = color
        if typ == "AREA": ld.shape = "DISK"; ld.size = size
        o = bpy.data.objects.new(name, ld); sc.collection.objects.link(o); o.location = loc
        look_at(o, (0, 0, H * 0.5)); return o
    light("Key", "AREA", (-2.6, -3.2, 3.2), 520, (1.0, 0.92, 0.82), 2.4)
    light("Fill", "AREA", (2.8, -2.4, 1.6), 170, (0.75, 0.82, 1.0), 2.4)
    light("Rim", "AREA", (1.6, 3.0, 3.0), 520, (1.0, 0.75, 0.55), 2.0)
    light("Top", "POINT", (0, -0.6, 3.6), 120, (1, 1, 1))
    bpy.ops.mesh.primitive_circle_add(vertices=48, radius=7.0, fill_type="NGON", location=(0, 0, 0))
    ground = bpy.context.object; ground.name = "Ground"
    ground.data.materials.append(make_mat("ground_dark", (0.035, 0.035, 0.04), 0.0, 0.9,
                                          noise_scale=3.0, bump=0.15))
    cam_data = bpy.data.cameras.new("Cam"); cam_data.lens = 52
    cam = bpy.data.objects.new("Cam", cam_data); sc.collection.objects.link(cam)
    sc.camera = cam
    return sc, cam

def render_views(sc, cam, name, H, outdir, arm):
    d = H * 2.35
    views = {"front": (0, -d, H * 0.54), "side": (d, 0, H * 0.54), "back": (0, d, H * 0.54)}
    if arm.animation_data: arm.animation_data.action = None
    for pb in arm.pose.bones:
        pb.rotation_euler = (0, 0, 0); pb.location = (0, 0, 0)
    paths = []
    for view, loc in views.items():
        cam.location = loc; look_at(cam, (0, 0, H * 0.50))
        sc.render.filepath = os.path.join(outdir, f"{name}_{view}.png")
        bpy.ops.render.render(write_still=True)
        paths.append(sc.render.filepath); log("rendered", sc.render.filepath)
    # debug: attack mid-slash frame (checks swing direction/sign)
    if "Attack" in bpy.data.actions:
        arm.animation_data.action = bpy.data.actions["Attack"]
        sc.frame_set(13)
        cam.location = (-d * 0.7, -d * 0.75, H * 0.6); look_at(cam, (0, 0, H * 0.5))
        sc.render.filepath = os.path.join(outdir, f"{name}_attack_debug.png")
        bpy.ops.render.render(write_still=True)
        paths.append(sc.render.filepath)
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
             "bones": [b.name for b in arm.data.bones],
             "vertex_groups": [g.name for g in body.vertex_groups],
             "actions": actions, "polygons": tris, "trim_default": trim,
             "trim_colors": list(TRIM_COLORS), "renders": renders, "fbx": fbx, "blend": blend}
    log("DEBUG", json.dumps(debug))
    return debug

def main():
    log("Forbidden Realms character skin pass v" + VERSION, "out", OUT, "chars", WANT)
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
