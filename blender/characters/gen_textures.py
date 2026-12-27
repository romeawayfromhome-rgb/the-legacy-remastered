#!/usr/bin/env python3
"""Forbidden Realms v0.3.0 - procedural detail textures (tileable, luminance-led).
Author/vision: Alexander "Legendary Godking" Lerbakken. Coordinator/co-author: Clifford.
Generated detail maps multiplied over hero base colors in Blender (box projection),
also used as bump. Classes: steel, chain, leather, cloth, fur, skin, wood, stone.
Usage: python3 gen_textures.py <outdir>
"""
import os, sys, math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

S = 1024
random.seed(2703); np.random.seed(2703)

def periodic_fbm(octaves=(2, 4, 8, 16, 32, 64), weights=None):
    """Tileable fbm from integer-frequency sinusoids."""
    y, x = np.mgrid[0:S, 0:S].astype(np.float32)
    out = np.zeros((S, S), np.float32); tot = 0.0
    weights = weights or [1.0 / (i + 1) for i in range(len(octaves))]
    for f, w in zip(octaves, weights):
        for _ in range(3):
            fx = random.randint(-f, f); fy = random.randint(-f, f)
            if fx == 0 and fy == 0: fy = f
            ph = random.uniform(0, 2 * math.pi)
            out += w * np.sin(2 * math.pi * (fx * x + fy * y) / S + ph)
            tot += w
    out /= max(tot, 1e-6)
    return 0.5 + 0.5 * out / (np.abs(out).max() + 1e-6)

def to_img(arr):
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGB")

def wrap_draw(img, fn):
    """Draw fn(draw, dx, dy) at 9 offsets so strokes tile."""
    d = ImageDraw.Draw(img, "RGBA")
    for dx in (-S, 0, S):
        for dy in (-S, 0, S):
            fn(d, dx, dy)
    return img

def steel():
    base = 118 + 78 * periodic_fbm() + 26 * periodic_fbm((32, 64, 128))
    img = to_img(np.stack([base * 0.98, base, base * 1.05], -1))
    def strokes(d, dx, dy):
        for _ in range(260):  # scratches
            x, y = random.uniform(0, S), random.uniform(0, S)
            a = random.uniform(0, math.pi); ln = random.uniform(18, 190)
            c = random.choice([(225, 232, 240, 90), (40, 42, 48, 90), (170, 175, 182, 70)])
            d.line([x + dx, y + dy, x + dx + ln * math.cos(a), y + dy + ln * math.sin(a)], fill=c, width=1)
        for _ in range(900):  # rust / pitting speckle
            x, y = random.uniform(0, S), random.uniform(0, S); r = random.uniform(1, 5)
            c = random.choice([(96, 58, 34, 110), (60, 44, 30, 100), (30, 30, 34, 110)])
            d.ellipse([x + dx - r, y + dy - r, x + dx + r, y + dy + r], fill=c)
        # engraved knot-diamond lattice, faint
        step = 170
        for gy in range(-1, S // step + 1):
            for gx in range(-1, S // step + 1):
                cx, cy = gx * step + 64 + dx, gy * step + 64 + dy
                for rr in (44, 30):
                    d.polygon([(cx, cy - rr), (cx + rr, cy), (cx, cy + rr), (cx - rr, cy)],
                              outline=(52, 54, 60, 52), width=1)
                d.line([cx - 14, cy, cx + 14, cy], fill=(52, 54, 60, 44), width=1)
                d.line([cx, cy - 14, cx, cy + 14], fill=(52, 54, 60, 44), width=1)
    return wrap_draw(img, strokes).filter(ImageFilter.GaussianBlur(0.6))

def chain():
    img = Image.new("RGB", (S, S), (28, 28, 32))
    d = ImageDraw.Draw(img, "RGBA")
    rw, rh, sx, sy = 34, 26, 30, 20
    for row in range(-1, S // sy + 2):
        off = (row % 2) * sx // 2
        for col in range(-1, S // sx + 2):
            cx, cy = col * sx + off, row * sy
            tone = random.randint(-18, 22)
            d.ellipse([cx - rw/2, cy - rh/2, cx + rw/2, cy + rh/2],
                      outline=(150 + tone, 155 + tone, 165 + tone, 255), width=7)
            d.arc([cx - rw/2, cy - rh/2, cx + rw/2, cy + rh/2], 180, 330,
                  fill=(225, 232, 240, 200), width=3)
            d.arc([cx - rw/2, cy - rh/2, cx + rw/2, cy + rh/2], 10, 150,
                  fill=(35, 36, 42, 220), width=3)
    return img.filter(ImageFilter.GaussianBlur(0.5))

def leather():
    base = 128 + 62 * periodic_fbm() + 30 * periodic_fbm((48, 96, 160))
    img = to_img(np.stack([base * 1.04, base * 0.94, base * 0.82], -1))
    def strokes(d, dx, dy):
        for _ in range(150):  # cracks / creases
            x, y = random.uniform(0, S), random.uniform(0, S)
            pts = [(x + dx, y + dy)]
            a = random.uniform(0, 2 * math.pi)
            for _ in range(random.randint(3, 7)):
                a += random.uniform(-0.7, 0.7); ln = random.uniform(14, 46)
                x += ln * math.cos(a); y += ln * math.sin(a); pts.append((x + dx, y + dy))
            d.line(pts, fill=(52, 38, 26, 120), width=2)
            d.line([(p[0] + 2, p[1] + 2) for p in pts], fill=(205, 180, 150, 60), width=1)
        for _ in range(2600):  # pores
            x, y = random.uniform(0, S), random.uniform(0, S)
            d.point((x + dx, y + dy), fill=(60, 44, 30, 130))
        for _ in range(70):  # scuffs
            x, y = random.uniform(0, S), random.uniform(0, S); r = random.uniform(6, 30)
            d.ellipse([x + dx - r, y + dy - r * 0.4, x + dx + r, y + dy + r * 0.4],
                      fill=(215, 190, 155, 34))
    return wrap_draw(img, strokes).filter(ImageFilter.GaussianBlur(0.7))

def cloth():
    f = periodic_fbm()
    weave = ((np.indices((S, S)).sum(0) % 4) < 2).astype(np.float32)
    base = 112 + 66 * f + 22 * weave + 18 * periodic_fbm((64, 128))
    img = to_img(np.stack([base, base * 0.99, base * 0.96], -1))
    def strokes(d, dx, dy):
        for gy in range(0, S, 170):  # embroidered rune band rows
            for gx in range(0, S, 85):
                cx, cy = gx + 42 + dx, gy + 84 + dy
                d.polygon([(cx, cy - 30), (cx + 20, cy), (cx, cy + 30), (cx - 20, cy)],
                          outline=(228, 222, 205, 58), width=2)
                d.line([cx, cy - 18, cx, cy + 18], fill=(228, 222, 205, 50), width=2)
                d.line([cx - 10, cy - 8, cx + 10, cy + 8], fill=(228, 222, 205, 42), width=1)
        for _ in range(500):  # worn threads / dirt
            x, y = random.uniform(0, S), random.uniform(0, S)
            d.line([x + dx, y + dy, x + dx + random.uniform(-26, 26), y + dy + random.uniform(-4, 4)],
                   fill=random.choice([(60, 54, 46, 70), (220, 214, 198, 55)]), width=1)
    return wrap_draw(img, strokes).filter(ImageFilter.GaussianBlur(0.5))

def fur():
    base = 96 + 54 * periodic_fbm((4, 8, 16))
    img = to_img(np.stack([base * 1.05, base * 0.96, base * 0.84], -1))
    def strokes(d, dx, dy):
        for _ in range(5200):  # strands, mostly vertical with sway
            x, y = random.uniform(0, S), random.uniform(0, S)
            ln = random.uniform(36, 130); sway = random.uniform(-16, 16)
            tone = random.choice([(42, 32, 22), (86, 64, 42), (140, 110, 76), (196, 168, 128), (64, 48, 34)])
            pts = [(x + dx + sway * math.sin(t * 2.4), y + dy + ln * t) for t in (0, 0.35, 0.7, 1.0)]
            d.line(pts, fill=tone + (165,), width=2)
    return wrap_draw(img, strokes).filter(ImageFilter.GaussianBlur(0.6))

def skin():
    f = periodic_fbm(); f2 = periodic_fbm((32, 64, 128))
    r = 196 + 40 * (f - 0.5) + 18 * (f2 - 0.5)
    g = 158 + 34 * (f - 0.5) + 14 * (f2 - 0.5)
    b = 132 + 26 * (f - 0.5)
    img = to_img(np.stack([r, g, b], -1))
    def strokes(d, dx, dy):
        for _ in range(3200):
            x, y = random.uniform(0, S), random.uniform(0, S)
            d.point((x + dx, y + dy), fill=(120, 82, 64, 90))
        for _ in range(46):  # blotches / scars / veins
            x, y = random.uniform(0, S), random.uniform(0, S); rr = random.uniform(14, 70)
            d.ellipse([x + dx - rr, y + dy - rr * 0.6, x + dx + rr, y + dy + rr * 0.6],
                      fill=random.choice([(168, 96, 76, 20), (210, 170, 140, 20)]))
        for _ in range(26):
            x, y = random.uniform(0, S), random.uniform(0, S); a = random.uniform(0, math.pi)
            ln = random.uniform(24, 90)
            d.line([x + dx, y + dy, x + dx + ln * math.cos(a), y + dy + ln * math.sin(a)],
                   fill=(226, 196, 176, 110), width=2)
    return wrap_draw(img, strokes).filter(ImageFilter.GaussianBlur(0.8))

def wood():
    y, x = np.mgrid[0:S, 0:S].astype(np.float32)
    warp = 26 * periodic_fbm((2, 4, 8))
    grain = 0.5 + 0.5 * np.sin(2 * math.pi * (x + warp) / 68.0)
    base = 118 + 42 * grain + 30 * (periodic_fbm() - 0.5)
    img = to_img(np.stack([base * 1.08, base * 0.9, base * 0.7], -1))
    def strokes(d, dx, dy):
        for _ in range(26):
            cx, cy = random.uniform(0, S) + dx, random.uniform(0, S) + dy
            for rr in range(26, 4, -6):
                d.ellipse([cx - rr * 0.55, cy - rr, cx + rr * 0.55, cy + rr],
                          outline=(70, 48, 28, 130), width=2)
    return wrap_draw(img, strokes).filter(ImageFilter.GaussianBlur(0.6))

def stone():
    base = 92 + 70 * periodic_fbm() + 34 * periodic_fbm((32, 64, 128))
    img = to_img(np.stack([base * 0.98, base, base * 1.06], -1))
    def strokes(d, dx, dy):
        for _ in range(180):
            x, y = random.uniform(0, S), random.uniform(0, S)
            pts = [(x + dx, y + dy)]; a = random.uniform(0, 2 * math.pi)
            for _ in range(5):
                a += random.uniform(-0.8, 0.8); x += 30 * math.cos(a); y += 30 * math.sin(a)
                pts.append((x + dx, y + dy))
            d.line(pts, fill=(38, 40, 46, 120), width=2)
    return wrap_draw(img, strokes).filter(ImageFilter.GaussianBlur(0.7))

BUILDERS = {"steel": steel, "chain": chain, "leather": leather, "cloth": cloth,
            "fur": fur, "hair": fur, "skin": skin, "wood": wood, "stone": stone}

def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "textures-v2"
    os.makedirs(out, exist_ok=True)
    for name, fn in BUILDERS.items():
        p = os.path.join(out, f"detail_{name}.png")
        fn().save(p); print(p, os.path.getsize(p))

if __name__ == "__main__":
    main()
