#!/usr/bin/env python3
"""Draws three original chibi princess concept sheets (Lara, Estela, Flora) procedurally, plus poses.json.

These are the default characters of the public version. To play with your own characters, replace
assets/characters/<name>.png with your own sheet and fix the crop boxes in poses.json
(see ASSET_PIPELINE.md). Sheets drawn here have a transparent background, so tools/build_characters.py
skips the background-removal step for them.

Usage: python tools/make_placeholder_sheets.py [out_dir]  -> assets/characters/{lara,estela,flora}.png + poses.json
"""
import json
import math
import os
import sys

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "characters")

SS = 3                 # supersampling
U = 4.0                # sheet pixels per figure unit (figure is ~100 units tall)
CW, CH = 120, 104      # pose canvas in units (x from -10, y from -2)
OX, OY = 10, 2

PALETTES = {
    "lara": dict(dress=(86, 156, 238), dress_dk=(46, 96, 186), trim=(255, 236, 120), hair=(122, 72, 40),
                 hair_dk=(84, 46, 24), skin=(250, 214, 184), shoe=(40, 70, 150), style="ponytail",
                 bg=((150, 200, 255), (60, 110, 200))),
    "estela": dict(dress=(168, 118, 230), dress_dk=(112, 70, 178), trim=(255, 240, 170), hair=(236, 196, 96),
                   hair_dk=(186, 140, 50), skin=(246, 206, 172), shoe=(92, 56, 150), style="long",
                   bg=((210, 180, 255), (100, 70, 170))),
    "flora": dict(dress=(250, 140, 188), dress_dk=(198, 84, 136), trim=(140, 210, 110), hair=(70, 44, 32),
                  hair_dk=(40, 24, 16), skin=(226, 176, 140), shoe=(170, 60, 110), style="pigtails",
                  bg=((255, 196, 220), (190, 90, 140))),
}
INK = (52, 34, 48)

# limb keyframes: hips/knees/feet and shoulders/hands, in figure units (y down, feet at 100)
POSES = {
    "side":   dict(back_leg=[(47, 74), (46.5, 86), (46, 96)], front_leg=[(53, 74), (53.5, 86), (54, 96)],
                   back_arm=[(47, 42), (45, 51), (45, 60)], front_arm=[(54, 42), (56, 51), (57, 60)], lean=0),
    "run":    dict(back_leg=[(48, 74), (41, 84), (33, 89)], front_leg=[(52, 74), (61, 82), (64, 95)],
                   back_arm=[(47, 42), (41, 48), (37, 55)], front_arm=[(54, 42), (60, 47), (66, 50)], lean=3),
    "jump":   dict(back_leg=[(48, 72), (43, 82), (37, 85)], front_leg=[(52, 72), (60, 78), (56, 89)],
                   back_arm=[(47, 41), (38, 36), (30, 30)], front_arm=[(54, 41), (63, 36), (71, 30)], lean=1),
    "attack": dict(back_leg=[(47, 74), (42, 85), (38, 96)], front_leg=[(53, 74), (58, 85), (63, 96)],
                   back_arm=[(47, 42), (43, 50), (41, 57)], front_arm=[(54, 42), (65, 43), (77, 44)], lean=2),
    "power":  dict(back_leg=[(47, 74), (46.5, 86), (46, 96)], front_leg=[(53, 74), (53.5, 86), (54, 96)],
                   back_arm=[(47, 41), (37, 34), (29, 25)], front_arm=[(54, 41), (64, 34), (72, 25)], lean=0),
    "front":  dict(back_leg=[(46, 74), (45.5, 86), (45, 96)], front_leg=[(54, 74), (54.5, 86), (55, 96)],
                   back_arm=[(42, 42), (38, 52), (36, 61)], front_arm=[(58, 42), (62, 52), (64, 61)], lean=0),
}


class Pen:
    def __init__(self, scale):
        self.k = scale * SS
        self.im = Image.new("RGBA", (round(CW * self.k), round(CH * self.k)), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.im)

    def p(self, x, y):
        return ((x + OX) * self.k, (y + OY) * self.k)

    def w(self, v):
        return max(1, round(v * self.k))

    def circle(self, c, r, fill, ink=True):
        x, y = self.p(*c)
        rr = r * self.k
        self.d.ellipse((x - rr, y - rr, x + rr, y + rr), fill=fill, outline=INK if ink else None,
                       width=self.w(1.1) if ink else 0)

    def ellipse(self, box, fill, ink=True):
        (x0, y0), (x1, y1) = self.p(box[0], box[1]), self.p(box[2], box[3])
        self.d.ellipse((x0, y0, x1, y1), fill=fill, outline=INK if ink else None, width=self.w(1.1) if ink else 0)

    def poly(self, pts, fill, ink=True):
        self.d.polygon([self.p(*q) for q in pts], fill=fill, outline=INK if ink else None,
                       width=self.w(1.1) if ink else 0)

    def limb(self, pts, width, fill):
        # ink pass then colour pass, round joints
        for col, extra in ((INK, 2.2), (fill, 0)):
            wpx = self.w(width + extra)
            self.d.line([self.p(*q) for q in pts], fill=col, width=wpx, joint="curve")
            for q in (pts[0], pts[-1]):
                x, y = self.p(*q)
                r = wpx / 2
                self.d.ellipse((x - r, y - r, x + r, y + r), fill=col)

    def done(self, out_scale):
        w, h = self.im.size
        return self.im.resize((round(w / SS), round(h / SS)), Image.LANCZOS)


def star(cx, cy, r, n=5, inner=0.45, rot=-90):
    pts = []
    for i in range(n * 2):
        a = math.radians(rot + i * 180 / n)
        rr = r if i % 2 == 0 else r * inner
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
    return pts


def draw_figure(name, pose, scale=U):
    pal = PALETTES[name]
    k = POSES[pose]
    front = pose == "front"
    pen = Pen(scale)
    lean = k["lean"]
    hx, hy = 50 + lean, 22          # head centre
    style = pal["style"]

    # hair behind the head (and tails)
    if style == "long":
        pen.poly([(hx - 15, hy - 4), (hx + 13, hy - 4), (hx + 14, hy + 30), (hx - 18, hy + 32)], pal["hair_dk"])
    elif style == "ponytail" and not front:
        pen.poly([(hx - 12, hy - 8), (hx - 30, hy + 2), (hx - 26, hy + 22), (hx - 14, hy + 8)], pal["hair_dk"])
    elif style == "ponytail" and front:
        pen.poly([(hx - 14, hy - 2), (hx + 14, hy - 2), (hx + 12, hy + 16), (hx - 12, hy + 16)], pal["hair_dk"])
    elif style == "pigtails":
        for sx in ((-1, 1) if front else (-1,)):
            cx = hx + sx * 17
            pen.ellipse((cx - 6, hy - 2, cx + 6, hy + 20), pal["hair_dk"])

    # back limbs
    pen.limb(k["back_leg"], 5.5, pal["skin"])
    pen.ellipse((k["back_leg"][2][0] - 4, k["back_leg"][2][1] - 2.5, k["back_leg"][2][0] + 4.5, k["back_leg"][2][1] + 3),
                pal["shoe"])
    pen.limb(k["back_arm"], 4.4, pal["skin"])
    sx, sy = k["back_arm"][0]
    pen.circle((sx, sy + 1), 4.2, pal["dress_dk"])

    # dress: skirt + bodice
    bx = 50 + lean * 0.6
    pen.poly([(bx - 9, 53), (bx + 9, 53), (bx + 20, 78), (bx - 20, 78)], pal["dress"])
    pen.poly([(bx - 20, 78), (bx + 20, 78), (bx + 19, 75), (bx - 19, 75)], pal["trim"], ink=False)
    pen.poly([(bx - 8, 38), (bx + 8, 38), (bx + 9, 55), (bx - 9, 55)], pal["dress"])
    pen.poly([(bx - 9, 52), (bx + 9, 52), (bx + 9, 55.5), (bx - 9, 55.5)], pal["dress_dk"], ink=False)

    # front leg (over the skirt edge only below the hem)
    pen.limb(k["front_leg"], 5.5, pal["skin"])
    fx, fy = k["front_leg"][2]
    pen.ellipse((fx - 4, fy - 2.5, fx + 4.5, fy + 3), pal["shoe"])
    # re-cover the hips with the skirt so the legs come out from under it
    pen.poly([(bx - 14, 66), (bx + 14, 66), (bx + 20, 78), (bx - 20, 78)], pal["dress"], ink=False)
    pen.poly([(bx - 20, 78), (bx + 20, 78), (bx + 19, 75), (bx - 19, 75)], pal["trim"], ink=False)
    pen.d.line([pen.p(bx - 20, 78), pen.p(bx + 20, 78)], fill=INK, width=pen.w(1.1))
    pen.d.line([pen.p(bx - 20, 78), pen.p(bx - 9, 53)], fill=INK, width=pen.w(1.1))
    pen.d.line([pen.p(bx + 20, 78), pen.p(bx + 9, 53)], fill=INK, width=pen.w(1.1))

    # head
    pen.circle((hx, hy + 17), 3, pal["skin"])          # neck
    pen.circle((hx, hy), 15.5, pal["skin"])
    # face
    if front:
        for ex in (-5.5, 5.5):
            pen.ellipse((hx + ex - 1.8, hy + 1, hx + ex + 1.8, hy + 6), INK, ink=False)
            pen.circle((hx + ex + 0.6, hy + 2.3), 0.7, (255, 255, 255), ink=False)
            pen.circle((hx + ex * 1.45, hy + 8), 2.2, (255, 160, 160, 255), ink=False)
        pen.d.arc([*pen.p(hx - 2.5, hy + 7.5), *pen.p(hx + 2.5, hy + 11)], 10, 170, fill=INK, width=pen.w(0.9))
    else:
        ex = hx + 8
        pen.ellipse((ex - 1.8, hy + 1, ex + 1.8, hy + 6), INK, ink=False)
        pen.circle((ex + 0.6, hy + 2.3), 0.7, (255, 255, 255), ink=False)
        pen.circle((hx + 11, hy + 8.5), 2.2, (255, 160, 160, 255), ink=False)
        pen.d.arc([*pen.p(hx + 7, hy + 8), *pen.p(hx + 12, hy + 11.5)], 10, 160, fill=INK, width=pen.w(0.9))
    # hair on top (bangs)
    if front:
        pen.poly([(hx - 16, hy + 2), (hx - 15, hy - 9), (hx - 6, hy - 16), (hx + 6, hy - 16), (hx + 15, hy - 9),
                  (hx + 16, hy + 2), (hx + 9, hy - 4), (hx + 3, hy - 1), (hx - 3, hy - 4), (hx - 9, hy - 1)], pal["hair"])
    else:
        pen.poly([(hx - 16, hy + 6), (hx - 15, hy - 9), (hx - 4, hy - 16), (hx + 8, hy - 15), (hx + 15, hy - 7),
                  (hx + 13, hy - 2), (hx + 6, hy - 6), (hx + 1, hy - 2), (hx - 5, hy - 5), (hx - 8, hy + 8)], pal["hair"])
    # crown / accessory
    if name == "flora":
        for i, ang in enumerate(range(-150, -20, 26)):
            a = math.radians(ang)
            cx, cy = hx + math.cos(a) * 15, hy + math.sin(a) * 15
            pen.circle((cx, cy), 2.6, (255, 255, 255) if i % 2 else (255, 214, 90))
    else:
        cx = hx + (0 if front else -1)
        pen.poly([(cx - 7, hy - 13), (cx - 8, hy - 21), (cx - 3.5, hy - 17), (cx, hy - 23), (cx + 3.5, hy - 17),
                  (cx + 8, hy - 21), (cx + 7, hy - 13)], (255, 214, 90))
    if name == "estela":
        pen.poly(star(hx + (12 if not front else 11), hy - 6, 4.2), pal["trim"])
    if name == "lara":
        pen.poly([(hx - 14, hy - 6), (hx - 9, hy - 9), (hx - 11, hy - 4)], pal["trim"])

    # front arm on top
    pen.limb(k["front_arm"], 4.4, pal["skin"])
    sx, sy = k["front_arm"][0]
    pen.circle((sx, sy + 1), 4.2, pal["dress_dk"])
    # sash / emblem on the bodice
    if name == "lara":
        pen.poly([(bx - 2, 43), (bx + 2.5, 43), (bx, 47), (bx + 3, 47), (bx - 2.5, 52), (bx - 0.5, 48), (bx - 3, 48)],
                 pal["trim"], ink=False)
    elif name == "estela":
        pen.poly(star(bx, 46, 3), pal["trim"], ink=False)
    else:
        pen.circle((bx, 46), 2.4, pal["trim"], ink=False)
    return pen.done(scale)


def portrait(name, size=(400, 520)):
    pal = PALETTES[name]
    W, H = size
    top, bot = pal["bg"]
    bg = Image.new("RGBA", size)
    for y in range(H):
        t = y / (H - 1)
        bg.paste(tuple(round(top[i] * (1 - t) + bot[i] * t) for i in range(3)) + (255,), (0, y, W, y + 1))
    d = ImageDraw.Draw(bg)
    for i in range(14):                       # soft sparkles
        x, y = (i * 97 + 31) % W, (i * 61 + 17) % (H // 2)
        d.polygon(star(x, y, 7 + i % 3 * 3), fill=(255, 255, 255, 140))
    fig = draw_figure(name, "front", scale=9.0)
    # head centre (50, 22) units -> (W/2, 205) px
    k = 9.0
    hx, hy = (50 + OX) * k, (22 + OY) * k
    bg.alpha_composite(fig, (round(W / 2 - hx), round(205 - hy)))
    return bg


def main():
    global OUT
    if len(sys.argv) > 1:
        OUT = sys.argv[1]
    os.makedirs(OUT, exist_ok=True)
    pw, ph = round(CW * U), round(CH * U)
    cfg = {"_comment": "Crop boxes [x0,y0,x1,y1] in sheet pixels. All gameplay poses face RIGHT. 'scale' = per-pose "
                       "size correction (1.0 = drawn at the same scale as 'side'). 'portrait' is used only by menus. "
                       "'alias' maps an engine pose to another cut-out. Sheets made by tools/make_placeholder_sheets.py."}
    heights = {"lara": 86, "estela": 80, "flora": 64}
    for name in PALETTES:
        sheet = Image.new("RGBA", (pw * 4, ph * 2 + 120), (0, 0, 0, 0))
        boxes = {}
        layout = {"side": (0, 0), "front": (pw, 0), "run": (0, ph + 120), "jump": (pw, ph + 120),
                  "attack": (pw * 2, ph + 120)}
        if name != "flora":
            layout["power"] = (pw * 3, ph + 120)
        for pose, (x, y) in layout.items():
            sheet.alpha_composite(draw_figure(name, pose), (x, y))
            boxes[pose] = [x, y, x + pw, y + ph]
        por = portrait(name)
        px0 = pw * 2 + 40
        sheet.alpha_composite(por, (px0, 0))
        boxes["portrait"] = [px0, 0, px0 + por.width, por.height]
        sheet.save(os.path.join(OUT, f"{name}.png"), optimize=True)
        entry = {"sheet": f"{name}.png", "poses": boxes,
                 "scale": {p: 1.0 for p in layout}, "height": heights[name]}
        if name == "flora":
            entry["alias"] = {"power": "front"}
        cfg[name] = entry
        print(f"[placeholder] {name}.png {sheet.size}")
    json.dump(cfg, open(os.path.join(OUT, "poses.json"), "w"), indent=2)
    print("[placeholder] poses.json")


if __name__ == "__main__":
    main()
