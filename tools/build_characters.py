#!/usr/bin/env python3
"""Character sprite pipeline: concept sheet -> clean cut-out poses -> GX-friendly atlas + C header.

Steps per pose (boxes in assets/characters/poses.json):
  1. crop the pose from the original sheet (local file, never uploaded anywhere)
  2. remove background with rembg (U^2-Net, runs locally)
  3. keep the main figure (largest alpha component), drop neighbouring poses/sparkles
  4. normalise scale across poses (per-pose 'scale' so head size matches the 'side' pose)
  5. colour-bleed into transparent pixels (prevents dark fringes with bilinear filtering)
  6. pack into one atlas per character, dimensions multiple of 4 (GX tile requirement)

Outputs:
  game/data/char_<name>.png        gameplay atlas (all poses, facing right)
  game/data/front_<name>.png       large front pose for menus / victory
  game/data/portrait_<name>.png    framed portrait card for the select screen
  game/source/gen/char_frames.h    frame rects + pivots (feet) per pose

Cached cut-outs live in build/assets/cutout_*.png so re-runs are fast (delete to redo).
"""
import json
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CFG = os.path.join(ROOT, "assets", "characters", "poses.json")
OUT_DATA = os.path.join(ROOT, "game", "data")
OUT_GEN = os.path.join(ROOT, "game", "source", "gen")
CACHE = os.path.join(ROOT, "build", "assets")

CHAR_ORDER = ["lara", "estela", "flora"]
POSE_ORDER = ["side", "run", "jump", "attack", "power"]  # engine pose ids, in this order
STORE = 1.25           # store sprites 1.25x their on-screen size for crisper scaling
PAD = 2

_session = None


def cutout(name, pose, img, box):
    os.makedirs(CACHE, exist_ok=True)
    cache = os.path.join(CACHE, f"cutout_{name}_{pose}.png")
    if os.path.exists(cache):
        return Image.open(cache).convert("RGBA")
    if img.mode == "RGBA" and img.getchannel("A").getextrema()[0] == 0:
        out = keep_main(img.crop(box))       # sheet already has a transparent background
        out.save(cache)
        return out
    global _session
    from rembg import new_session, remove
    if _session is None:
        _session = new_session("isnet-general-use")
    crop = img.crop(box).convert("RGB")
    out = remove(crop, session=_session, post_process_mask=True)
    out = keep_main(out)
    out.save(cache)
    return out


def keep_main(im):
    a = np.array(im)
    alpha = a[..., 3]
    mask = alpha > 40
    # connect hair strands / cape tips before labelling
    lab, n = ndimage.label(ndimage.binary_dilation(mask, iterations=4))
    if n > 1:
        sizes = ndimage.sum(mask, lab, range(1, n + 1))
        keep = 1 + int(np.argmax(sizes))
        a[..., 3] = np.where(lab == keep, alpha, 0)
    a[..., 3] = np.where(a[..., 3] < 12, 0, a[..., 3])
    return Image.fromarray(a, "RGBA")


def trim(im):
    bb = im.getchannel("A").point(lambda v: 255 if v > 8 else 0).getbbox()
    return im.crop(bb) if bb else im


def bleed(im, iters=6):
    """Extend edge colours into fully transparent pixels (keeps alpha)."""
    a = np.array(im).astype(np.float32)
    rgb, alpha = a[..., :3], a[..., 3]
    known = alpha > 0
    for _ in range(iters):
        grown = ndimage.binary_dilation(known)
        ring = grown & ~known
        if not ring.any():
            break
        acc = np.zeros_like(rgb)
        cnt = np.zeros(alpha.shape, np.float32)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                sh_known = np.roll(np.roll(known, dy, 0), dx, 1)
                sh_rgb = np.roll(np.roll(rgb, dy, 0), dx, 1)
                acc += sh_rgb * sh_known[..., None]
                cnt += sh_known
        rgb[ring] = acc[ring] / np.maximum(cnt[ring], 1)[..., None]
        known = grown
    out = np.dstack([rgb, alpha]).clip(0, 255).astype(np.uint8)
    return Image.fromarray(out, "RGBA")


def round4(v):
    return (v + 3) & ~3


def pack(frames, width=512):
    """Shelf packer. frames: list of (key, Image). Returns atlas, rects{key:(x,y,w,h)}."""
    order = sorted(frames, key=lambda kv: -kv[1].height)
    x = y = shelf = 0
    rects = {}
    for key, im in order:
        w, h = im.width + PAD * 2, im.height + PAD * 2
        if x + w > width:
            x, y, shelf = 0, y + shelf, 0
        rects[key] = (x + PAD, y + PAD, im.width, im.height)
        x += w
        shelf = max(shelf, h)
    H = round4(y + shelf)
    atlas = Image.new("RGBA", (width, H), (0, 0, 0, 0))
    for key, im in frames:
        rx, ry, _, _ = rects[key]
        atlas.paste(im, (rx, ry))
    return atlas, rects


def leg_line(im):
    """Find the dress hem on the side pose: the first row below the widest part where the silhouette
    narrows to the legs. Returns (hip_y, leg centre x) in frame pixels."""
    a = np.array(im)[:, :, 3] > 40
    h = a.shape[0]
    widths = a.sum(1)
    lo, hi = int(h * 0.40), int(h * 0.85)
    widest = lo + int(np.argmax(widths[lo:hi]))
    hip = next((r for r in range(widest, hi) if widths[r] < widths[widest] * 0.55), int(h * 0.65))
    cols = np.where(a[min(h - 1, hip + 3)])[0]
    cx = int(round(cols.mean())) if len(cols) else im.width // 2
    return hip, cx


def portrait_card(img, box, size=(200, 260)):
    crop = img.crop(box).convert("RGB")
    tw, th = size
    s = max(tw / crop.width, th / crop.height)
    crop = crop.resize((round(crop.width * s), round(crop.height * s)), Image.LANCZOS)
    left = (crop.width - tw) // 2
    crop = crop.crop((left, 0, left + tw, th))
    mask = Image.new("L", size, 0)
    ImageDraw.Draw(mask).rounded_rectangle((2, 2, tw - 3, th - 3), radius=22, fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(1.2))
    card = crop.convert("RGBA")
    card.putalpha(mask)
    return card


def main():
    cfg = json.load(open(CFG))
    os.makedirs(OUT_DATA, exist_ok=True)
    os.makedirs(OUT_GEN, exist_ok=True)
    header = [
        "/* Generated by tools/build_characters.py - do not edit. */",
        "#pragma once",
        "typedef struct { short x, y, w, h, px, py; } CharFrame; /* atlas rect, pivot=feet (frame px) */",
        f"#define CHAR_STORE_SCALE {STORE}f",
        "enum { POSE_SIDE, POSE_RUN, POSE_JUMP, POSE_ATTACK, POSE_POWER, POSE_COUNT };",
        f"static const CharFrame CHAR_FRAMES[{len(CHAR_ORDER)}][POSE_COUNT] = {{",
    ]
    fronts = []
    legs = []
    for name in CHAR_ORDER:
        c = cfg[name]
        sheet = Image.open(os.path.join(ROOT, "assets", "characters", c["sheet"]))
        poses, scales = c["poses"], c.get("scale", {})
        used = set(POSE_ORDER) | {"front"}
        cut = {p: trim(cutout(name, p, sheet, b)) for p, b in poses.items()
               if p != "portrait" and (p in used and p not in c.get("alias", {}))}
        base = STORE * c["height"] / cut["side"].height
        frames = []
        alias = c.get("alias", {})
        for p in POSE_ORDER:
            src = alias.get(p, p)
            if src in cut:
                im = cut[src]
                s = base * scales.get(src, 1.0)
                im = im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS)
                frames.append((p, bleed(im)))
        legs.append(leg_line(dict(frames)["side"]))
        atlas, rects = pack(frames)
        atlas.save(os.path.join(OUT_DATA, f"char_{name}.png"), optimize=True)
        row = []
        for p in POSE_ORDER:
            key = p if p in rects else "attack"
            x, y, w, h = rects[key]
            row.append(f"{{{x},{y},{w},{h},{w // 2},{h}}}")
        header.append(f"  /* {name} */ {{ " + ", ".join(row) + " },")
        # front pose for menus: ~230 px tall, width multiple of 4
        f = cut["front"]
        fh = 236 if name != "flora" else 196
        fw = round(f.width * fh / f.height)
        fimg = Image.new("RGBA", (round4(fw + 4), round4(fh + 4)), (0, 0, 0, 0))
        fimg.paste(bleed(f.resize((fw, fh), Image.LANCZOS)), (2, 2))
        fimg.save(os.path.join(OUT_DATA, f"front_{name}.png"), optimize=True)
        fronts.append((name, fimg.size))
        portrait_card(sheet, poses["portrait"]).save(os.path.join(OUT_DATA, f"portrait_{name}.png"), optimize=True)
        print(f"[chars] {name}: atlas {atlas.size}, front {fimg.size}")
    header.append("};")
    header.append("/* walk rig: the side pose is split at the dress hem; legs below swing as two pendulums */")
    header.append("typedef struct { short hip_y, leg_cx; } CharLegs; /* frame px */")
    header.append("/* crouch: pose to show (POSE_SIDE = squash the side pose), from poses.json 'crouch' */")
    header.append(f"static const unsigned char CHAR_CROUCH_POSE[{len(CHAR_ORDER)}] = {{ " +
                  ", ".join(str(POSE_ORDER.index(cfg[n].get("crouch", "side"))) for n in CHAR_ORDER) + " };")
    header.append(f"static const CharLegs CHAR_LEGS[{len(CHAR_ORDER)}] = {{ " +
                  ", ".join(f"{{{h},{cx}}}" for h, cx in legs) + " };")
    open(os.path.join(OUT_GEN, "char_frames.h"), "w").write("\n".join(header) + "\n")
    print("[chars] wrote game/source/gen/char_frames.h")


if __name__ == "__main__":
    sys.exit(main())
