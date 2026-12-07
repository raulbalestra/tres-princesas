#!/usr/bin/env python3
"""Procedural art for World 1 - Floresta Encantada, plus shared sprites, UI, logo and fonts.

All art is original and generated here (no third-party images). One palette is shared by
every layer so the world reads as a single painted style that sits behind the painterly
character renders.

Outputs (game/data/*.png) and headers (game/source/gen/*.h):
  bg_sky, bg_glow, bg_far, bg_mid, bg_near, bg_fog, bg_rays, bg_fg   parallax layers
  tiles.png               32x32 autotiles (16 ground + 16 stone variants) + specials
  sprites.png + atlas_sprites.h   enemies, pickups, props, particles, UI icons
  boss.png + atlas_boss.h         mini-boss "Tronco Sombrio"
  logo.png, logo_en.png   title logo (Portuguese / English)
  font_ui.png/font_ui.h, font_title.png/font_title.h   bitmap fonts with outline
"""
import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

from artlib import (SS, Canvas, canopy, fbm, gradient, hexc, mix, outline, radial,
                    round4, shade_sprite, tapered_trunk)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "game", "data")
GEN = os.path.join(ROOT, "game", "source", "gen")
FONTS = os.path.join(ROOT, "assets", "fonts")

# ---------------------------------------------------------------- palette (World 1)
P = {
    "sky_top": hexc("#5fb8c9"), "sky_mid": hexc("#a9e0d2"), "sky_hor": hexc("#fbe9b0"),
    "mtn": hexc("#86b9bb"), "mtn_hi": hexc("#a8d3cd"),
    "far": hexc("#5e9f92"), "far_hi": hexc("#7fbaa3"), "far_dk": hexc("#4d8a80"),
    "mid": hexc("#3c7d5c"), "mid_hi": hexc("#5fa66a"), "mid_dk": hexc("#2c6450"), "mid_trunk": hexc("#3e5a4c"),
    "near": hexc("#1f4a3a"), "near_hi": hexc("#356f4a"), "near_dk": hexc("#163a30"), "near_trunk": hexc("#2a3b33"),
    "grass": hexc("#6cc04a"), "grass_hi": hexc("#b4ec6c"), "grass_dk": hexc("#3e8a33"),
    "dirt": hexc("#7a5034"), "dirt_dk": hexc("#4f3223"), "dirt_hi": hexc("#9a6a44"),
    "stone": hexc("#8f93a6"), "stone_dk": hexc("#5d6075"), "stone_hi": hexc("#c2c6d6"), "moss": hexc("#78b84c"),
    "gold": hexc("#f2c14e"), "gold_hi": hexc("#fff0a6"), "gold_dk": hexc("#b07a1c"),
    "pink": hexc("#f59bc3"), "pink_dk": hexc("#c8578f"), "purple": hexc("#8a4fd6"), "purple_dk": hexc("#3f2066"),
    "corrupt": hexc("#4a2a5e"), "corrupt_hi": hexc("#7b4aa0"), "eye": hexc("#ffd84a"),
    "wood": hexc("#8a5a3a"), "wood_dk": hexc("#5a3824"), "wood_hi": hexc("#b07a4e"),
    "outline": (34, 20, 44, 255), "water": hexc("#5cc6d8", 200), "water_dk": hexc("#2d7f9e", 220),
}


def save(img, name):
    os.makedirs(DATA, exist_ok=True)
    img.save(os.path.join(DATA, name), optimize=True)
    return img


# =========================================================================== backgrounds
def wrap_draw(fn, W, x, *a, **k):
    for dx in (-W, 0, W):
        fn(x + dx, *a, **k)


def bg_sky():
    save(gradient(16, 256, [(0, P["sky_top"]), (0.55, P["sky_mid"]), (1, P["sky_hor"])]), "bg_sky.png")
    save(radial(256, hexc("#fff4c8", 255), falloff=2.2), "bg_glow.png")


def bg_far():
    W, H = 512, 208
    c = Canvas(W, H)
    rng = random.Random(1)
    # distant mountains
    pts = [(0, H)]
    for i in range(0, W + 1, 16):
        y = 70 + 30 * math.sin(i / W * 2 * math.pi * 2) + 18 * math.sin(i / W * 2 * math.pi * 5 + 1)
        pts.append((i, y))
    pts.append((W, H))
    c.poly(pts, P["mtn"])
    for i in range(0, W, 128):
        c.poly([(i + 20, 60), (i + 64, 30), (i + 110, 64)], P["mtn_hi"])
    c.blur(0.6)
    # far canopy band
    for i in range(30):
        x = i * W / 30 + rng.uniform(-6, 6)
        r = rng.uniform(22, 38)
        wrap_draw(lambda xx: c.circle(xx, 128 + rng.uniform(-10, 10), r, P["far"]), W, x)
    for i in range(18):
        x = rng.uniform(0, W)
        wrap_draw(lambda xx: c.circle(xx, 110 + rng.uniform(-8, 8), rng.uniform(10, 18), P["far_hi"]), W, x)
    c.rect(0, 140, W, H, P["far"])
    img = c.result()
    save(img, "bg_far.png")


def bg_mid():
    W, H = 512, 288
    c = Canvas(W, H)
    rng = random.Random(7)
    xs = [i * W / 7 + rng.uniform(-20, 20) for i in range(7)]
    for i, x in enumerate(xs):
        def tree(xx, i=i):
            tapered_trunk(c, xx, H, 70, 26, 12, P["mid_trunk"], bend=rng.uniform(-8, 8), seed=i)
            canopy(c, xx, 80 + rng.uniform(-14, 14), 70, 52, P["mid"], P["mid_hi"], P["mid_dk"], seed=i * 3 + 1, blobs=24)
        wrap_draw(tree, W, x)
    # undergrowth
    for i in range(40):
        x = rng.uniform(0, W)
        wrap_draw(lambda xx: c.circle(xx, H - rng.uniform(10, 30), rng.uniform(14, 26), P["mid_dk"]), W, x)
    img = c.result()
    save(img, "bg_mid.png")


def bg_near():
    W, H = 512, 360
    c = Canvas(W, H)
    rng = random.Random(21)
    for i, x in enumerate([60, 300]):
        def tree(xx, i=i):
            tapered_trunk(c, xx, H, 0, 64, 40, P["near_trunk"], bend=rng.uniform(-10, 10), seed=40 + i)
            # bark highlights
            for k in range(6):
                y = rng.uniform(40, H - 20)
                c.line([(xx - 20 + k * 6, y), (xx - 18 + k * 6, y + 40)], hexc("#3c5246"), 2)
            # hanging vines
            for k in range(4):
                vx = xx + rng.uniform(-60, 60)
                ln = rng.uniform(60, 160)
                c.line([(vx, 0), (vx + 6, ln * 0.5), (vx - 2, ln)], hexc("#2f6a3e"), 2.5)
                for t in range(5):
                    c.ellipse(vx - 4, ln * t / 5, vx + 6, ln * t / 5 + 6, hexc("#4e9a4c"))
        wrap_draw(tree, W, x)
    for i in range(10):
        x = rng.uniform(0, W)
        wrap_draw(lambda xx: canopy(c, xx, rng.uniform(-10, 30), 70, 40, P["near"], P["near_hi"], P["near_dk"], seed=60 + i, blobs=18), W, x)
    img = c.result()
    save(img, "bg_near.png")


def bg_fog():
    W, H = 256, 64
    n = fbm(W, H, period=4, octaves=3, seed=5)
    y = np.linspace(0, 1, H)[:, None]
    a = (np.sin(y * math.pi) ** 1.5) * (0.45 + 0.55 * n) * 200
    arr = np.zeros((H, W, 4), np.uint8)
    arr[..., :3] = (240, 252, 240)
    arr[..., 3] = a.clip(0, 255).astype(np.uint8)
    save(Image.fromarray(arr, "RGBA"), "bg_fog.png")


def bg_rays():
    W, H = 64, 256
    x = np.linspace(-1, 1, W)[None, :]
    y = np.linspace(0, 1, H)[:, None]
    a = np.clip(1 - np.abs(x) ** 1.2, 0, 1) * (1 - y) ** 1.3 * 150
    arr = np.zeros((H, W, 4), np.uint8)
    arr[..., :3] = (255, 246, 200)
    arr[..., 3] = a.clip(0, 255).astype(np.uint8)
    save(Image.fromarray(arr, "RGBA"), "bg_rays.png")


def bg_fg():
    W, H = 512, 96
    c = Canvas(W, H)
    rng = random.Random(33)
    for i in range(90):
        x = rng.uniform(0, W)
        h = rng.uniform(30, 90)
        lean = rng.uniform(-14, 14)
        col = mix(hexc("#0f2a20"), hexc("#1d4a32"), rng.random())
        wrap_draw(lambda xx: c.poly([(xx - 4, H), (xx + lean, H - h), (xx + 4, H)], col), W, x)
    for i in range(10):
        x = rng.uniform(0, W)
        wrap_draw(lambda xx: c.ellipse(xx - 40, H - 30, xx + 40, H + 30, hexc("#123425")), W, x)
    save(c.result(), "bg_fg.png")


# =========================================================================== tiles
T = 32


def ground_tile(mask, kind="ground"):
    """mask bits: 1=up 2=right 4=down 8=left neighbour is solid."""
    up, right, down, left = (mask & 1), (mask & 2), (mask & 4), (mask & 8)
    S = T * SS
    if kind == "ground":
        base, dk, hi = P["dirt"], P["dirt_dk"], P["dirt_hi"]
    else:
        base, dk, hi = P["stone"], P["stone_dk"], P["stone_hi"]
    n = fbm(T, T, period=2, octaves=4, seed=11 if kind == "ground" else 23)
    arr = np.zeros((T, T, 4), np.float32)
    b = np.array(base, np.float32); d = np.array(dk, np.float32); h = np.array(hi, np.float32)
    t = n[..., None]
    arr[:] = b * (1 - np.clip((t - 0.5) * 1.6, 0, 1)) + d * np.clip((t - 0.5) * 1.6, 0, 1)
    arr[n < 0.38] = arr[n < 0.38] * 0.6 + h * 0.4
    im = Image.fromarray(arr.clip(0, 255).astype(np.uint8), "RGBA")
    c = Canvas(T, T)
    c.im.paste(im.resize((S, S), Image.NEAREST))
    rng = random.Random(mask + (100 if kind != "ground" else 0))
    if kind == "ground":
        for _ in range(4):  # pebbles
            x, y = rng.uniform(4, 28), rng.uniform(10, 28)
            r = rng.uniform(1.2, 2.4)
            c.ellipse(x - r, y - r * 0.7, x + r, y + r * 0.7, hexc("#a88a6e"))
            c.ellipse(x - r * 0.5, y - r * 0.6, x + r * 0.3, y - r * 0.1, hexc("#d2b896"))
    else:  # bricks
        c.line([(0, 16), (32, 16)], dk, 1.2)
        off = 0 if (mask & 1) else 8
        c.line([(10 + off, 0), (10 + off, 16)], dk, 1.2)
        c.line([(26 - off, 16), (26 - off, 32)], dk, 1.2)
        c.line([(0, 1), (32, 1)], hi, 0.8)
        c.line([(0, 17), (32, 17)], hi, 0.8)
    # edge shading
    if not left:
        c.rect(0, 0, 3, T, dk); c.rect(3, 0, 4, T, mix(dk, base, 0.5))
    if not right:
        c.rect(T - 3, 0, T, T, dk)
    if not down:
        c.rect(0, T - 4, T, T, dk)
        if kind == "ground":
            for _ in range(3):
                x = rng.uniform(4, 28)
                c.line([(x, T - 4), (x + rng.uniform(-2, 2), T + 0.5)], hexc("#6b4a2a"), 1)
    if not up:
        if kind == "ground":
            # grass cap with overhanging blades
            c.rect(0, 0, T, 9, P["grass"])
            c.rect(0, 0, T, 3, P["grass_hi"])
            for i in range(9):
                x = i * 4 + rng.uniform(-1, 1)
                ln = rng.uniform(3, 7)
                c.poly([(x - 2, 8), (x + 2, 8), (x + rng.uniform(-1, 1), 8 + ln)], P["grass_dk"])
                c.poly([(x - 1.6, 7), (x + 1.6, 7), (x, 7 + ln * 0.7)], P["grass"])
            for i in range(5):
                x = rng.uniform(2, 30)
                c.poly([(x - 1.5, 2), (x + 1.5, 2), (x + rng.uniform(-1, 1), -3)], P["grass_hi"])
            if not left:
                c.ellipse(-3, -1, 6, 11, P["grass"]); c.ellipse(-2, -1, 4, 4, P["grass_hi"])
            if not right:
                c.ellipse(T - 6, -1, T + 3, 11, P["grass"])
        else:
            c.rect(0, 0, T, 4, P["moss"])
            for i in range(6):
                x = rng.uniform(0, 32)
                c.ellipse(x - 3, 2, x + 3, 7 + rng.uniform(0, 3), P["moss"])
    return c.result()


def special_tiles():
    out = {}
    # one-way wooden platform (top 12px)
    c = Canvas(T, T)
    c.rect(0, 2, T, 12, P["wood"], r=2)
    c.rect(0, 2, T, 4, P["wood_hi"])
    c.line([(0, 12), (T, 12)], P["wood_dk"], 1.5)
    c.line([(16, 3), (16, 12)], P["wood_dk"], 1)
    c.rect(4, 5, 7, 8, P["gold"], r=1); c.rect(24, 5, 27, 8, P["gold"], r=1)
    out["oneway"] = c.result()
    # thorns (hazard)
    c = Canvas(T, T)
    for i in range(4):
        x = i * 8 + 4
        c.poly([(x - 5, T), (x, 10 + (i % 2) * 4), (x + 5, T)], P["corrupt"])
        c.poly([(x - 2, T), (x, 13 + (i % 2) * 4), (x + 1, T)], P["corrupt_hi"])
    c.rect(0, T - 6, T, T, hexc("#2d1a3a"))
    out["thorns"] = c.result()
    # water surface + body
    for name, surf in (("water_s", True), ("water_b", False)):
        c = Canvas(T, T)
        c.rect(0, 6 if surf else 0, T, T, P["water"])
        if surf:
            for i in range(4):
                x = i * 8
                c.ellipse(x, 3, x + 10, 10, P["water"])
            c.line([(0, 6), (8, 4.5), (16, 6), (24, 4.5), (32, 6)], hexc("#e6fbff"), 1.5)
        n = fbm(T, T, period=2, octaves=2, seed=9 if surf else 10)
        lay = np.zeros((T, T, 4), np.uint8); lay[..., :3] = 255
        lay[..., 3] = ((n > 0.62) * 70).astype(np.uint8)
        if surf: lay[:6] = 0
        out[name] = Image.alpha_composite(c.result(), Image.fromarray(lay, "RGBA"))
    # bridge plank (rope bridge)
    c = Canvas(T, T)
    c.line([(0, 3), (T, 3)], hexc("#c9a46a"), 1.5)
    c.rect(1, 4, T - 1, 12, P["wood_hi"], r=2)
    c.line([(0, 12), (T, 12)], P["wood_dk"], 1)
    out["bridge"] = c.result()
    return out


def build_tiles():
    sheet = Image.new("RGBA", (256, 160), (0, 0, 0, 0))
    for kind, base in (("ground", 0), ("stone", 16)):
        for m in range(16):
            i = base + m
            sheet.paste(ground_tile(m, kind), ((i % 8) * T, (i // 8) * T))
    sp = special_tiles()
    for k, name in enumerate(["oneway", "thorns", "water_s", "water_b", "bridge"]):
        i = 32 + k
        sheet.paste(sp[name], ((i % 8) * T, (i // 8) * T))
    save(sheet, "tiles.png")


# =========================================================================== sprite atlas
class Atlas:
    def __init__(self, name, width=512):
        self.name, self.width, self.items = name, width, []

    def add(self, key, img):
        self.items.append((key, img))

    def build(self):
        PAD = 2
        order = sorted(self.items, key=lambda kv: -kv[1].height)
        x = y = shelf = 0
        rects = {}
        for key, im in order:
            w, h = im.width + PAD * 2, im.height + PAD * 2
            if x + w > self.width:
                x, y, shelf = 0, y + shelf, 0
            rects[key] = (x + PAD, y + PAD, im.width, im.height)
            x += w; shelf = max(shelf, h)
        H = round4(y + shelf)
        assert H <= 1024, f"{self.name} atlas too tall: {H}"
        sheet = Image.new("RGBA", (self.width, H), (0, 0, 0, 0))
        for key, im in self.items:
            sheet.paste(im, rects[key][:2])
        save(sheet, f"{self.name}.png")
        up = self.name.upper()
        lines = ["/* Generated by tools/build_art.py - do not edit. */", "#pragma once",
                 "#ifndef ATLAS_RECT_DEFINED", "#define ATLAS_RECT_DEFINED",
                 "typedef struct { short x, y, w, h; } AtlasRect;", "#endif",
                 f"enum {{"]
        for key, _ in self.items:
            lines.append(f"  {up}_{key.upper()},")
        lines.append(f"  {up}_COUNT\n}};")
        lines.append(f"static const AtlasRect {up}_RECTS[{up}_COUNT] = {{")
        for key, _ in self.items:
            r = rects[key]
            lines.append(f"  {{{r[0]},{r[1]},{r[2]},{r[3]}}}, /* {key} */")
        lines.append("};")
        os.makedirs(GEN, exist_ok=True)
        open(os.path.join(GEN, f"atlas_{self.name}.h"), "w").write("\n".join(lines) + "\n")
        print(f"[art] {self.name}.png {sheet.size} ({len(self.items)} sprites)")


def spr(w, h):
    return Canvas(w, h)


def finish(c, ol=True, shade=True):
    im = c.result()
    if shade:
        im = shade_sprite(im, strength=0.25)
    if ol:
        im = outline(im, P["outline"], 1)
    return im


def star_points(cx, cy, r1, r2, n=5, rot=-math.pi / 2):
    pts = []
    for i in range(n * 2):
        r = r1 if i % 2 == 0 else r2
        a = rot + i * math.pi / n
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    return pts


def make_shard():
    c = spr(22, 22)
    c.poly([(11, 1), (19, 9), (11, 21), (3, 9)], P["gold_dk"])
    c.poly([(11, 2), (17, 9), (11, 12)], P["gold_hi"])
    c.poly([(11, 2), (5, 9), (11, 12)], P["gold"])
    c.poly([(5, 9), (11, 12), (11, 20)], hexc("#d9962a"))
    c.poly([(17, 9), (11, 12), (11, 20)], P["gold"])
    return finish(c, shade=False)


def make_seal():
    c = spr(34, 34)
    c.circle(17, 17, 15, P["gold_dk"])
    c.circle(17, 17, 13, P["gold"])
    c.circle(17, 17, 10, hexc("#7b3fc4"))
    c.poly([(10, 21), (10, 13), (13.5, 16.5), (17, 11), (20.5, 16.5), (24, 13), (24, 21)], P["gold_hi"])
    c.ellipse(9, 7, 17, 12, (255, 255, 255, 120))
    return finish(c, shade=False)


def make_heart(kind="full"):
    c = spr(24, 22)
    col = {"full": hexc("#ff5d8a"), "empty": hexc("#4a3050"), "half": hexc("#ff5d8a")}[kind]
    shape = [(12, 21), (2, 11), (1, 6), (4, 2), (8, 1.5), (12, 5), (16, 1.5), (20, 2), (23, 6), (22, 11)]
    c.poly(shape, col)
    c.circle(6.5, 6.5, 5.5, col); c.circle(17.5, 6.5, 5.5, col)
    if kind == "half":
        c.rect(12, 0, 24, 22, (0, 0, 0, 0))
        c.d.rectangle((12 * SS, 0, 24 * SS, 22 * SS), fill=(0, 0, 0, 0))
        r = spr(24, 22); r.poly(shape, hexc("#4a3050")); r.circle(17.5, 6.5, 5.5, hexc("#4a3050"))
        r.d.rectangle((0, 0, 12 * SS, 22 * SS), fill=(0, 0, 0, 0))
        c.paste(r)
    if kind != "empty":
        c.ellipse(4, 3, 9, 7, (255, 255, 255, 170))
    return finish(c, shade=False)


def make_checkpoint(open_=False):
    c = spr(36, 72)
    c.line([(18, 72), (17, 50), (19, 30)], hexc("#3f8a3a"), 3)
    c.poly([(18, 56), (6, 48), (10, 58)], P["grass"]); c.poly([(18, 46), (31, 40), (28, 50)], P["grass"])
    if open_:
        for i in range(6):
            a = i * math.pi / 3
            c.ellipse(18 + math.cos(a) * 8 - 7, 22 + math.sin(a) * 8 - 6, 18 + math.cos(a) * 8 + 7, 22 + math.sin(a) * 8 + 6, P["pink"])
        c.circle(18, 22, 6, P["gold"]); c.circle(17, 21, 3, P["gold_hi"])
    else:
        c.ellipse(11, 12, 25, 32, P["pink_dk"])
        c.ellipse(13, 14, 21, 30, P["pink"])
        c.poly([(11, 26), (18, 34), (25, 26), (18, 30)], P["grass_dk"])
    return finish(c)


def make_portal():
    c = spr(132, 168)
    # stone arch with vines
    c.ellipse(6, 6, 126, 126, P["stone_dk"])
    c.ellipse(16, 16, 116, 116, (0, 0, 0, 0))
    c.d.ellipse((16 * SS, 16 * SS, 116 * SS, 116 * SS), fill=(0, 0, 0, 0))
    c.rect(6, 66, 24, 168, P["stone_dk"]); c.rect(108, 66, 126, 168, P["stone_dk"])
    c.rect(8, 66, 14, 168, P["stone"]); c.rect(110, 66, 116, 168, P["stone"])
    for i in range(14):
        a = math.pi + i * math.pi / 13
        x, y = 66 + math.cos(a) * 56, 66 + math.sin(a) * 56
        c.ellipse(x - 5, y - 4, x + 5, y + 4, P["grass"])
        if i % 3 == 0:
            c.circle(x, y, 3, P["pink"])
    c.poly([(54, 4), (66, -2 + 6), (78, 4), (74, 14), (58, 14)], P["gold"])
    c.circle(66, 9, 3, hexc("#b07cff"))
    return finish(c)


def make_platform():
    c = spr(96, 26)
    c.rect(2, 4, 94, 18, P["wood"], r=7)
    c.rect(4, 4, 92, 8, P["wood_hi"], r=4)
    for x in (24, 48, 72):
        c.line([(x, 6), (x, 17)], P["wood_dk"], 1)
    c.ellipse(0, 2, 18, 20, P["wood_dk"]); c.ellipse(3, 5, 15, 17, hexc("#c49a6c"))
    c.circle(9, 11, 3, P["wood_dk"])
    for x in (30, 66):
        c.poly([(x - 4, 11), (x, 7), (x + 4, 11), (x, 15)], P["gold"])
    for x in (12, 40, 60, 84):
        c.ellipse(x - 6, 15, x + 6, 24, P["grass"])
    return finish(c)


def make_mushroom():
    """Bouncy mushroom (spring): pink cap with cream spots on a short stem."""
    c = spr(48, 36)
    c.rect(18, 18, 30, 34, hexc("#f3e6cf"), r=4)
    c.rect(20, 20, 24, 33, hexc("#fff7e8"), r=2)
    c.ellipse(2, 2, 46, 26, P["pink_dk"])
    c.ellipse(4, 2, 44, 22, P["pink"])
    c.ellipse(10, 4, 30, 12, hexc("#ffd0e4"))
    for x, y, r in ((13, 13, 3.5), (25, 9, 4), (36, 14, 3), (20, 18, 2.2), (31, 19, 2)):
        c.circle(x, y, r, hexc("#fff4e0"))
    c.rect(6, 21, 42, 25, hexc("#b9467a"), r=2)
    return finish(c)


def make_lily():
    """Water-lily pad (sinks while stood on) with a small pink flower."""
    c = spr(72, 20)
    c.ellipse(1, 4, 71, 19, P["grass_dk"])
    c.ellipse(2, 2, 70, 16, P["grass"])
    c.ellipse(8, 3, 46, 9, P["grass_hi"])
    c.poly([(36, 9), (30, 2), (42, 2)], (0, 0, 0, 0))
    for a in (-0.9, -0.3, 0.3, 0.9):
        c.line([(36, 9), (36 + math.cos(a) * 28, 9 + math.sin(a) * 6)], P["grass_dk"], 1)
    c.ellipse(52, 1, 64, 9, P["pink_dk"]); c.ellipse(54, 0, 62, 7, P["pink"]); c.circle(58, 4, 1.6, P["gold"])
    return finish(c)


def make_sword():
    """Lara's Lightning Sword, pointing right; the grip is at the left end (pivot)."""
    c = spr(52, 16)
    c.rect(2, 6, 12, 10, P["wood_dk"], r=2)                      # grip
    c.rect(11, 2, 15, 14, P["gold"], r=2)                        # guard
    c.circle(13, 8, 1.6, hexc("#7fd0ff"))
    c.poly([(15, 5), (44, 5), (51, 8), (44, 11), (15, 11)], hexc("#bfe8ff"))
    c.poly([(15, 5), (44, 5), (51, 8), (15, 8)], hexc("#f2fbff"))
    c.line([(18, 8), (24, 6), (28, 10), (34, 6), (40, 9)], hexc("#4fb4ff"), 1.4)   # lightning engraving
    return finish(c, shade=False)


def make_slash():
    """Crescent of lightning thrown by the sword (drawn additive)."""
    c = spr(40, 52)
    c.ellipse(2, 2, 36, 50, hexc("#9fdcff"))
    c.ellipse(-6, 6, 26, 46, (0, 0, 0, 0))
    c.ellipse(8, 8, 32, 44, hexc("#ffffff"))
    c.ellipse(0, 10, 24, 42, (0, 0, 0, 0))
    return c.result()


def make_bow():
    """Estela's Star Bow, held vertically; the grip is in the middle."""
    c = spr(20, 52)
    c.line([(6, 2), (14, 10), (16, 26), (14, 42), (6, 50)], P["purple"], 4)
    c.line([(7, 3), (14, 11), (15, 26)], hexc("#c39bff"), 1.5)
    c.line([(6, 2), (6, 50)], hexc("#fff4d0"), 1)                 # string
    c.rect(13, 22, 18, 30, P["gold"], r=2)
    c.poly(star_points(6, 3, 3.5, 1.5), P["gold"]); c.poly(star_points(6, 49, 3.5, 1.5), P["gold"])
    return finish(c, shade=False)


def make_arrow():
    """Star arrow, flying right."""
    c = spr(34, 14)
    c.line([(3, 7), (24, 7)], P["gold_hi"], 2)
    c.poly([(2, 3), (8, 7), (2, 11), (5, 7)], hexc("#c39bff"))
    c.poly(star_points(27, 7, 6.5, 2.8, rot=0), P["gold"])
    c.poly(star_points(27, 7, 3.5, 1.5, rot=0), P["gold_hi"])
    return finish(c, shade=False)


def make_vine_leaf():
    c = spr(14, 12)
    c.ellipse(1, 2, 13, 10, P["grass_dk"]); c.ellipse(2, 2, 12, 8, P["grass"])
    c.line([(2, 6), (12, 6)], P["grass_dk"], 1)
    return finish(c, shade=False)


def make_vine_flower():
    c = spr(20, 20)
    for k in range(5):
        a = k * 2 * math.pi / 5
        c.circle(10 + math.cos(a) * 5, 10 + math.sin(a) * 5, 4.2, P["pink"])
    c.circle(10, 10, 3.5, P["gold"])
    return finish(c, shade=False)


def make_beetle(frame):
    c = spr(44, 34)
    lift = 1.5 if frame else 0
    for i, lx in enumerate((12, 20, 28)):
        off = (2 if (i + frame) % 2 else -2)
        c.line([(lx, 24), (lx + off - 3, 32)], hexc("#2a1636"), 2)
    c.ellipse(4, 6 - lift, 38, 30 - lift, P["corrupt"])
    c.ellipse(8, 7 - lift, 30, 18 - lift, P["corrupt_hi"])
    for i in range(5):  # thorns on shell
        x = 9 + i * 6
        c.poly([(x - 2.5, 10 - lift), (x, 1 - lift - (i % 2) * 2), (x + 2.5, 10 - lift)], hexc("#2d1a3a"))
    c.ellipse(30, 13 - lift, 43, 27 - lift, hexc("#3a2050"))
    c.circle(38, 18 - lift, 2.6, P["eye"]); c.circle(38.6, 17.6 - lift, 1, (255, 255, 255, 255))
    c.line([(40, 24 - lift), (44, 27 - lift)], hexc("#e8d0ff"), 1.2)
    return finish(c)


def make_bat(frame):
    c = spr(48, 36)
    wy = [4, 14, 22][frame]
    for side in (-1, 1):
        x0 = 24 + side * 6
        c.poly([(x0, 18), (24 + side * 24, wy), (24 + side * 18, wy + 10), (24 + side * 12, wy + 6), (x0, 24)], hexc("#5b3a7a"))
        c.line([(x0, 18), (24 + side * 24, wy)], hexc("#2e1a44"), 1)
    c.ellipse(15, 14, 33, 32, hexc("#6d4a8c"))
    c.ellipse(11, 4, 37, 20, hexc("#d24d6a"))  # mushroom cap
    c.ellipse(14, 5, 28, 12, hexc("#ff8aa6"))
    for x, y in ((18, 10), (27, 8), (31, 14)):
        c.circle(x, y, 1.8, hexc("#ffe6ee"))
    c.circle(20, 22, 2.2, P["eye"]); c.circle(28, 22, 2.2, P["eye"])
    return finish(c)


def make_plant(frame):
    c = spr(40, 52)
    c.line([(20, 52), (18, 40), (21, 28)], hexc("#3f7a32"), 4)
    c.poly([(19, 46), (4, 40), (8, 48)], P["grass_dk"]); c.poly([(20, 42), (36, 36), (32, 46)], P["grass_dk"])
    if frame == 0:
        c.ellipse(8, 6, 32, 32, P["corrupt"])
        c.ellipse(11, 8, 26, 20, P["corrupt_hi"])
        c.line([(9, 20), (31, 20)], hexc("#2a1436"), 1.5)
    else:
        c.poly([(6, 4), (34, 10), (22, 20)], P["corrupt"])
        c.poly([(6, 34), (34, 28), (22, 20)], P["corrupt"])
        c.ellipse(16, 13, 34, 27, hexc("#ff7a9c"))
        c.circle(28, 20, 3, hexc("#ffd84a"))
    for x, y in ((8, 10), (30, 8), (6, 28), (32, 30)):
        c.poly([(x - 2, y), (x, y - 5), (x + 2, y)], hexc("#2d1a3a"))
    return finish(c)


def make_seed():
    c = spr(14, 14)
    c.ellipse(1, 2, 13, 12, hexc("#8a3fb0")); c.ellipse(3, 3, 8, 7, hexc("#d6a0ff"))
    return finish(c, shade=False)


def make_star():
    c = spr(26, 26)
    c.poly(star_points(13, 13, 12, 5), P["gold"])
    c.poly(star_points(13, 12, 7, 3), P["gold_hi"])
    return finish(c, shade=False)


def white(img):
    arr = np.array(img); arr[..., :3] = 255
    return Image.fromarray(arr, "RGBA")


def make_particles(at):
    at.add("p_glow", radial(32, (255, 255, 255, 255), falloff=1.8))
    at.add("p_soft", radial(16, (255, 255, 255, 255), falloff=1.2))
    c = spr(20, 20)
    c.poly(star_points(10, 10, 9.5, 2.2, n=4, rot=0), (255, 255, 255, 255))
    at.add("p_spark", c.result())
    c = spr(14, 9)
    c.ellipse(0, 1, 14, 8, P["grass"]); c.line([(1, 4.5), (13, 4.5)], P["grass_dk"], 0.8)
    at.add("p_leaf", c.result())
    c = spr(10, 8)
    c.ellipse(0, 0, 10, 8, P["pink"]); c.ellipse(1, 1, 5, 4, hexc("#ffd0e4"))
    at.add("p_petal", c.result())
    s = 64
    y, x = np.mgrid[0:s, 0:s]
    d = np.sqrt((x - s / 2 + .5) ** 2 + (y - s / 2 + .5) ** 2) / (s / 2)
    a = np.clip(1 - np.abs(d - 0.85) / 0.15, 0, 1) ** 1.5
    arr = np.zeros((s, s, 4), np.uint8); arr[..., :3] = 255; arr[..., 3] = (a * 255).astype(np.uint8)
    at.add("p_ring", Image.fromarray(arr, "RGBA"))
    # bubble shield (rim + highlight), white so it can be tinted
    s = 104
    y, x = np.mgrid[0:s, 0:s]
    d = np.sqrt((x - s / 2 + .5) ** 2 + (y - s / 2 + .5) ** 2) / (s / 2)
    a = np.where(d < 1, 0.18 + 0.82 * np.clip((d - 0.7) / 0.3, 0, 1) ** 2.2, 0)
    hl = np.exp(-(((x - s * 0.33) / (s * 0.1)) ** 2 + ((y - s * 0.28) / (s * 0.07)) ** 2))
    a = np.clip(a + hl * 0.8, 0, 1) * np.clip((1 - d) * 30, 0, 1)
    arr = np.zeros((s, s, 4), np.uint8); arr[..., :3] = 255; arr[..., 3] = (a * 255).astype(np.uint8)
    at.add("p_bubble", Image.fromarray(arr, "RGBA"))
    # lightning bolt segment
    c = spr(64, 18)
    rng = random.Random(3)
    pts = [(0, 9)] + [(i * 8, 9 + rng.uniform(-6, 6)) for i in range(1, 8)] + [(64, 9)]
    c.line(pts, (255, 255, 255, 140), 5); c.line(pts, (255, 255, 255, 255), 2)
    at.add("p_bolt", c.result())
    at.add("p_shadow", radial(48, (0, 0, 0, 150), falloff=1.3).resize((48, 14), Image.LANCZOS))
    c = spr(18, 18)
    for i in range(5):
        a = i * 2 * math.pi / 5
        c.ellipse(9 + math.cos(a) * 4.5 - 4, 9 + math.sin(a) * 4.5 - 4, 9 + math.cos(a) * 4.5 + 4, 9 + math.sin(a) * 4.5 + 4, P["pink"])
    c.circle(9, 9, 3, P["gold"])
    at.add("flower_bomb", outline(c.result(), P["outline"], 1))
    c = spr(28, 14)
    c.ellipse(0, 2, 28, 12, (255, 255, 255, 255))
    at.add("p_streak", c.result().filter(ImageFilter.GaussianBlur(1.5)))


def make_deco(at):
    rng = random.Random(77)
    for i in range(3):
        c = spr(34, 26)
        for k in range(9):
            x = 4 + k * 3.2 + rng.uniform(-1, 1)
            h = rng.uniform(10, 24)
            col = mix(P["grass_dk"], P["grass_hi"], rng.random())
            c.poly([(x - 2, 26), (x + rng.uniform(-5, 5), 26 - h), (x + 2, 26)], col)
        at.add(f"tuft{i}", c.result())
    for i, (col, dk) in enumerate(((P["pink"], P["pink_dk"]), (hexc("#9fc6ff"), hexc("#5a7fd0")), (hexc("#fff07a"), hexc("#c9a72a")))):
        c = spr(20, 30)
        c.line([(10, 30), (10, 12)], P["grass_dk"], 1.5)
        c.poly([(10, 22), (3, 18), (5, 24)], P["grass"])
        for k in range(5):
            a = k * 2 * math.pi / 5 - math.pi / 2
            c.ellipse(10 + math.cos(a) * 4 - 4, 10 + math.sin(a) * 4 - 4, 10 + math.cos(a) * 4 + 4, 10 + math.sin(a) * 4 + 4, col)
        c.circle(10, 10, 2.5, dk)
        at.add(f"flower{i}", outline(c.result(), (40, 30, 30, 200), 1))
    c = spr(30, 30)  # glowing mushroom
    c.rect(12, 14, 18, 30, hexc("#f2e6d0"), r=2)
    c.ellipse(2, 4, 28, 20, hexc("#9a5cff")); c.ellipse(5, 5, 18, 12, hexc("#c9a2ff"))
    for x, y in ((9, 9), (19, 8), (22, 13)):
        c.circle(x, y, 1.7, hexc("#f4ecff"))
    at.add("mushroom", outline(c.result(), P["outline"], 1))
    c = spr(70, 42)
    canopy(c, 35, 26, 32, 16, P["mid"], P["mid_hi"], P["mid_dk"], seed=5, blobs=16)
    for x, y in ((20, 20), (44, 16), (52, 28)):
        c.circle(x, y, 2.4, P["pink"])
    at.add("bush", outline(c.result(), P["outline"], 1))
    c = spr(40, 34)
    for k in range(6):
        a = math.pi + (k + 0.5) * math.pi / 6
        c.line([(20, 34), (20 + math.cos(a) * 20, 34 + math.sin(a) * 28)], P["grass_dk"], 3)
        c.line([(20, 34), (20 + math.cos(a) * 18, 34 + math.sin(a) * 26)], P["grass"], 1.6)
    at.add("fern", c.result())
    c = spr(36, 40)  # signpost
    c.rect(16, 14, 21, 40, P["wood_dk"])
    c.poly([(2, 6), (30, 6), (35, 13), (30, 20), (2, 20)], P["wood"])
    c.poly([(2, 6), (30, 6), (31, 9), (2, 9)], P["wood_hi"])
    c.poly([(12, 10), (22, 13), (12, 16)], P["gold"])
    at.add("sign", outline(c.result(), P["outline"], 1))
    c = spr(26, 40)  # lantern post with fairy light
    c.rect(11, 10, 15, 40, P["wood_dk"])
    c.rect(5, 2, 21, 16, P["gold_dk"], r=3); c.rect(7, 4, 19, 14, hexc("#fff3b0"), r=2)
    at.add("lantern", outline(c.result(), P["outline"], 1))


# ---------------------------------------------------------------- lake (stage 1-2)
def make_fish(frame):
    """Peixe-espinho: a round grey-violet fish touched by the mist, with a spiny back fin."""
    c = spr(44, 32)
    tail = 3 if frame else -3
    c.poly([(8, 16), (0, 6 + tail), (2, 16), (0, 26 + tail)], hexc("#5a3f7e"))
    c.ellipse(6, 5, 38, 28, P["corrupt_hi"])
    c.ellipse(9, 16, 36, 28, hexc("#c9b4e6"))           # pale belly
    for i in range(4):                                  # spines
        x = 14 + i * 5
        c.poly([(x - 2.5, 8), (x, 0 + (i % 2) * 2), (x + 2.5, 8)], hexc("#2d1a3a"))
    c.poly([(20, 22), (14, 30), (24, 26)], hexc("#5a3f7e"))  # side fin
    c.circle(31, 14, 3.4, (255, 255, 255, 255)); c.circle(32, 14, 2.2, P["eye"]); c.circle(32.4, 13.4, 0.8, (40, 20, 40, 255))
    c.ellipse(36, 18, 40, 21, hexc("#2d1a3a"))         # mouth
    return finish(c)


def make_jelly(frame):
    """Agua-viva: translucent lilac bell with trailing ribbons; frame 1 = contracted (pulse)."""
    c = spr(38, 46)
    squeeze = 3 if frame else 0
    for i, x in enumerate((10, 16, 22, 28)):
        sway = (2 if (i + frame) % 2 else -2)
        c.line([(x, 20), (x + sway, 30), (x - sway, 40 - squeeze)], hexc("#c9a2ff", 200), 2)
    c.ellipse(3 + squeeze, 2 + squeeze, 35 - squeeze, 26, hexc("#9a6ad6", 225))
    c.ellipse(7 + squeeze, 4 + squeeze, 24, 14, hexc("#e2ccff", 210))
    c.rect(4 + squeeze, 20, 34 - squeeze, 25, hexc("#7a4ab8", 230), r=2)
    c.circle(14, 16, 1.8, P["eye"]); c.circle(24, 16, 1.8, P["eye"])
    return finish(c, shade=False)


def make_lake_deco(at):
    rng = random.Random(41)
    for i, (col, hi) in enumerate(((hexc("#ff8aa6"), hexc("#ffd0dc")), (hexc("#ffb35c"), hexc("#ffe2b0")))):
        c = spr(40, 36)                                  # branching coral
        def branch(x, y, ang, ln, w, depth):
            if depth == 0 or ln < 3:
                c.circle(x, y, w * 0.9, hi); return
            x2, y2 = x + math.cos(ang) * ln, y + math.sin(ang) * ln
            c.line([(x, y), (x2, y2)], col, w)
            for da in (-0.5, 0.45):
                branch(x2, y2, ang + da + rng.uniform(-0.15, 0.15), ln * 0.7, w * 0.75, depth - 1)
        branch(20, 36, -math.pi / 2, 12, 5, 4)
        at.add(f"coral{i}", outline(c.result(), P["outline"], 1))
    for i in range(2):
        c = spr(26, 52)                                  # seaweed ribbons
        for k in range(3):
            x0 = 6 + k * 7
            pts = [(x0 + math.sin(t * 0.5 + k + i) * 3, 52 - t * 4) for t in range(13 - k * 2 - i)]
            c.line(pts, mix(P["grass_dk"], hexc("#3fae8a"), 0.6), 4)
            c.line(pts, hexc("#6fd6a6"), 1.5)
        at.add(f"weed{i}", c.result())
    c = spr(16, 16)                                      # small air bubble (white, tinted at draw time)
    c.circle(8, 8, 6.5, (255, 255, 255, 70))
    c.ellipse(1.5, 1.5, 14.5, 14.5, None, outline=(255, 255, 255, 230), width=1.4)
    c.ellipse(4, 4, 8, 7, (255, 255, 255, 255))
    at.add("p_air", c.result())


def make_ui(at, font_ui_path):
    at.add("heart_full", make_heart("full"))
    at.add("heart_half", make_heart("half"))
    at.add("heart_empty", make_heart("empty"))
    # ornate panel for 9-slice (48x48, corners 16)
    c = spr(48, 48)
    c.rect(1, 1, 47, 47, hexc("#2a1840", 225), r=10)
    c.d.rounded_rectangle((2 * SS, 2 * SS, 46 * SS, 46 * SS), radius=9 * SS, outline=P["gold"], width=2 * SS)
    c.d.rounded_rectangle((5 * SS, 5 * SS, 43 * SS, 43 * SS), radius=6 * SS, outline=hexc("#b07a1c", 160), width=1 * SS)
    for x, y in ((6, 6), (42, 6), (6, 42), (42, 42)):
        c.poly([(x, y - 3), (x + 3, y), (x, y + 3), (x - 3, y)], P["gold_hi"])
    at.add("panel", c.result())
    font = ImageFont.truetype(os.path.join(FONTS, "Fredoka-Variable.ttf"), 15 * SS)
    try:
        font.set_variation_by_axes([100, 700])
    except Exception:
        pass
    for key, label, col in (("btn_a", "A", "#5c8dff"), ("btn_b", "B", "#ff6b6b"), ("btn_1", "1", "#e9e2f5"),
                            ("btn_2", "2", "#e9e2f5"), ("btn_plus", "+", "#e9e2f5")):
        c = spr(24, 24)
        c.circle(12, 12, 11, hexc("#1d1030")); c.circle(12, 12, 9.5, hexc(col))
        tc = (255, 255, 255, 255) if key in ("btn_a", "btn_b") else (40, 30, 60, 255)
        c.d.text((12 * SS, 12.5 * SS), label, font=font, fill=tc, anchor="mm")
        at.add(key, c.result())
    c = spr(20, 24)
    c.poly([(2, 2), (18, 12), (2, 22), (6, 12)], P["gold"])
    at.add("arrow", outline(c.result(), P["outline"], 1))


# =========================================================================== boss
def make_boss():
    at = Atlas("boss", 512)
    for frame in ("idle", "stomp", "charge"):
        c = spr(176, 176)
        sq = {"idle": 0, "stomp": 14, "charge": 0}[frame]
        lean = {"idle": 0, "stomp": 0, "charge": 12}[frame]
        top = 26 + sq
        # roots / legs
        for i, lx in enumerate((40, 70, 106, 136)):
            c.poly([(lx - 10, 150), (lx - 18 + (i - 1.5) * 6, 176), (lx + 6 + (i - 1.5) * 6, 176), (lx + 10, 150)], hexc("#3a2430"))
        # trunk body
        body = [(30 + lean, 158), (22 + lean, top + 40), (40 + lean, top), (136 + lean, top), (154 + lean, top + 40), (146 + lean, 158)]
        c.poly(body, hexc("#5a3a3a"))
        c.poly([(40 + lean, top + 6), (88 + lean, top + 6), (80 + lean, 150), (44 + lean, 150)], hexc("#6e4a44"))
        for k in range(7):  # bark grooves
            x = 42 + k * 15 + lean
            c.line([(x, top + 18), (x + 4, top + 70), (x - 2, 150)], hexc("#3e2628"), 2)
        # corrupted crystals growing from the top
        for k, (x, h) in enumerate(((50, 34), (74, 52), (98, 40), (122, 30))):
            xx = x + lean
            c.poly([(xx - 9, top + 8), (xx, top - h + 8), (xx + 9, top + 8)], P["purple"])
            c.poly([(xx - 3, top + 6), (xx, top - h + 14), (xx + 3, top + 6)], hexc("#d4b0ff"))
        # broken stump rim (rings)
        c.ellipse(36 + lean, top - 8, 140 + lean, top + 16, hexc("#c49a6c"))
        c.ellipse(50 + lean, top - 3, 126 + lean, top + 11, hexc("#9a7050"))
        c.ellipse(70 + lean, top + 1, 106 + lean, top + 7, hexc("#c49a6c"))
        # face hollow
        c.ellipse(52 + lean, top + 44, 128 + lean, top + 102, hexc("#1c0f1e"))
        # branch arms
        ay = top + 60 + (10 if frame == "stomp" else 0)
        c.line([(30 + lean, ay), (6 + lean, ay - 26), (0 + lean, ay - 40)], hexc("#4a2e30"), 9)
        c.line([(146 + lean, ay), (170 + lean, ay - 26), (176 + lean, ay - 40)], hexc("#4a2e30"), 9)
        for x, y in ((0, ay - 44), (176, ay - 44), (10, ay - 30), (166, ay - 30)):
            c.circle(x + lean, y, 9, P["corrupt"]); c.circle(x + lean - 2, y - 3, 4, P["corrupt_hi"])
        # mouth
        c.poly([(70 + lean, top + 84), (90 + lean, top + 92), (110 + lean, top + 84), (100 + lean, top + 96), (80 + lean, top + 96)], hexc("#3a1840"))
        im = c.result()
        im = shade_sprite(im, strength=0.3)
        at.add(f"tronco_{frame}", outline(im, P["outline"], 2))
    c = spr(64, 32)  # glowing eyes (drawn additive on top)
    c.ellipse(6, 8, 24, 24, P["eye"]); c.ellipse(40, 8, 58, 24, P["eye"])
    c.circle(15, 15, 3, (255, 255, 255, 255)); c.circle(49, 15, 3, (255, 255, 255, 255))
    at.add("eyes", c.result().filter(ImageFilter.GaussianBlur(0.6)))
    c = spr(22, 24)
    c.ellipse(2, 6, 20, 23, hexc("#a06a3a")); c.ellipse(1, 2, 21, 11, hexc("#5a3a24"))
    c.line([(11, 2), (12, -1)], hexc("#3a2414"), 2)
    at.add("acorn", outline(shade_sprite(c.result()), P["outline"], 1))
    c = spr(30, 72)
    c.poly([(2, 72), (12, 6), (17, 0), (22, 8), (28, 72)], hexc("#4a2e30"))
    c.poly([(10, 72), (15, 14), (19, 72)], hexc("#6e4a44"))
    c.poly([(6, 40), (0, 30), (10, 34)], P["corrupt"])
    at.add("root", outline(c.result(), P["outline"], 1))
    c = spr(32, 96)  # vine gate segment
    for k in range(4):
        y = k * 24
        c.ellipse(4, y, 28, y + 28, hexc("#2f6a3e")); c.ellipse(8, y + 4, 20, y + 14, hexc("#4e9a4c"))
        c.poly([(28, y + 10), (34, y + 14), (28, y + 18)], P["corrupt"])
    at.add("vinegate", outline(c.result(), P["outline"], 1))
    at.build()


# =========================================================================== logo & fonts
def make_logo(top="As Três", main="Princesas", subtitle="O Reino Perdido", fname="logo.png"):
    W, H = 512, 200
    ttf = os.path.join(FONTS, "CinzelDecorative-Bold.ttf")
    def fit(txt, size):   # shrink until the line fits the logo width
        while True:
            f = ImageFont.truetype(ttf, size * SS)
            if f.getbbox(txt)[2] - f.getbbox(txt)[0] <= (W - 24) * SS or size < 20:
                return f
            size -= 2
    big, sm = fit(main, 58), fit(top, 30)
    text = Image.new("L", (W * SS, H * SS), 0)
    d = ImageDraw.Draw(text)
    d.text((W * SS / 2, 46 * SS), top, font=sm, fill=255, anchor="mm")
    d.text((W * SS / 2, 104 * SS), main, font=big, fill=255, anchor="mm")
    sub = Image.new("L", (W * SS, H * SS), 0)
    ImageDraw.Draw(sub).text((W * SS / 2, 162 * SS), subtitle, font=fit(subtitle, 30), fill=255, anchor="mm")
    mask = Image.composite(Image.new("L", text.size, 255), text, sub)
    mask = mask.resize((W, H), Image.LANCZOS)
    grad = gradient(W, H, [(0, hexc("#fff8d0")), (0.45, hexc("#f7c948")), (0.6, hexc("#d98e1c")), (1, hexc("#ffe08a"))])
    fill = grad.copy(); fill.putalpha(mask)
    ol = mask.filter(ImageFilter.MaxFilter(7))
    glow = mask.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(8))
    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    g = Image.new("RGBA", (W, H), (190, 120, 255, 255)); g.putalpha(glow.point(lambda v: int(v * 0.8)))
    out.alpha_composite(g)
    o = Image.new("RGBA", (W, H), (52, 22, 70, 255)); o.putalpha(ol)
    out.alpha_composite(o)
    out.alpha_composite(fill)
    # sparkle accents
    sp = Canvas(W, H)
    for x, y, r in ((96, 30, 9), (420, 82, 11), (380, 30, 6), (130, 150, 7)):
        sp.poly(star_points(x, y, r, r * 0.22, n=4, rot=0), (255, 255, 240, 255))
    out.alpha_composite(sp.result())
    save(out, fname)


CHARSET = "".join(chr(c) for c in range(32, 127)) + "ÁÀÂÃÉÊÍÓÔÕÚÇáàâãéêíóôõúç•★♥—"


def make_font(name, ttf, size, ol=2, variation=None, color=(255, 255, 255), olcolor=(35, 18, 50)):
    font = ImageFont.truetype(os.path.join(FONTS, ttf), size)
    if variation:
        try:
            font.set_variation_by_axes(variation)
        except Exception:
            pass
    asc, desc = font.getmetrics()
    cell_h = asc + desc + ol * 2 + 2
    glyphs = []
    for ch in CHARSET:
        try:
            l, t, r, b = font.getbbox(ch)
        except Exception:
            continue
        adv = font.getlength(ch)
        w = max(1, int(math.ceil(r - min(l, 0)))) + ol * 2 + 2
        glyphs.append((ch, w, adv, min(l, 0)))
    W = 512
    x = y = 0
    rects = []
    for ch, w, adv, l in glyphs:
        if x + w > W:
            x, y = 0, y + cell_h
        rects.append((ch, x, y, w, adv, l))
        x += w
    H = round4(y + cell_h)
    mask = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(mask)
    for ch, gx, gy, w, adv, l in rects:
        d.text((gx + ol + 1 - l, gy + ol + 1), ch, font=font, fill=255)
    olm = mask.filter(ImageFilter.MaxFilter(ol * 2 + 1)) if ol else mask
    img = Image.new("RGBA", (W, H), olcolor + (0,))
    img.putalpha(olm)
    fill = Image.new("RGBA", (W, H), color + (255,)); fill.putalpha(mask)
    img.alpha_composite(fill)
    save(img, f"{name}.png")
    up = name.upper()
    lines = ["/* Generated by tools/build_art.py - do not edit. */", "#pragma once",
             "#ifndef FONT_GLYPH_DEFINED", "#define FONT_GLYPH_DEFINED",
             "typedef struct { unsigned short code; short x, y, w, adv; } FontGlyph;", "#endif",
             f"#define {up}_LINE_H {cell_h}", f"#define {up}_ASCENT {asc}", f"#define {up}_OUTLINE {ol}",
             f"#define {up}_COUNT {len(rects)}", f"static const FontGlyph {up}_GLYPHS[{len(rects)}] = {{"]
    for ch, gx, gy, w, adv, l in rects:
        lines.append(f"  {{{ord(ch)},{gx},{gy},{w},{int(round(adv))}}},")
    lines.append("};")
    open(os.path.join(GEN, f"{name}.h"), "w").write("\n".join(lines) + "\n")
    print(f"[art] {name}.png {img.size} ({len(rects)} glyphs)")


def main():
    os.makedirs(GEN, exist_ok=True)
    bg_sky(); bg_far(); bg_mid(); bg_near(); bg_fog(); bg_rays(); bg_fg()
    print("[art] parallax layers done")
    build_tiles(); print("[art] tiles.png done")
    at = Atlas("sprites", 512)
    at.add("shard", make_shard()); at.add("seal", make_seal())
    at.add("seal_empty", Image.fromarray((np.array(make_seal()) * np.array([0.35, 0.3, 0.45, 1.0])).astype(np.uint8), "RGBA"))
    at.add("heart_pickup", make_heart("full"))
    at.add("check_closed", make_checkpoint(False)); at.add("check_open", make_checkpoint(True))
    at.add("portal", make_portal()); at.add("platform", make_platform())
    at.add("bouncer", make_mushroom()); at.add("lily", make_lily())
    at.add("sword", make_sword()); at.add("slash", make_slash()); at.add("bow", make_bow())
    at.add("bow_arrow", make_arrow()); at.add("vine_leaf", make_vine_leaf()); at.add("vine_flower", make_vine_flower())
    at.add("beetle0", make_beetle(0)); at.add("beetle1", make_beetle(1))
    for f in range(3):
        at.add(f"bat{f}", make_bat(f))
    at.add("plant0", make_plant(0)); at.add("plant1", make_plant(1))
    at.add("seed", make_seed()); at.add("star", make_star())
    at.add("fish0", make_fish(0)); at.add("fish1", make_fish(1))
    at.add("jelly0", make_jelly(0)); at.add("jelly1", make_jelly(1))
    make_lake_deco(at)
    make_particles(at); make_deco(at); make_ui(at, None)
    at.build()
    make_boss()
    make_logo(); print("[art] logo.png done")
    make_logo("The Three", "Princesses", "The Lost Kingdom", "logo_en.png"); print("[art] logo_en.png done")
    make_font("font_ui", "Fredoka-Variable.ttf", 20, ol=2, variation=[100, 600])
    make_font("font_title", "CinzelDecorative-Bold.ttf", 30, ol=3, color=(255, 236, 170))


if __name__ == "__main__":
    main()
