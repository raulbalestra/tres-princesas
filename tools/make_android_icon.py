#!/usr/bin/env python3
"""Android launcher icons + macOS iconset (mipmap-*/ic_launcher.png) from the game's generated art: sky, forest and a crown
shard. The princesses' art is deliberately not used (personal images)."""
import os
import re

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(ROOT, "game", "data")
RES = os.path.join(ROOT, "platform", "android", "app", "src", "main", "res")
SIZES = {"mdpi": 48, "hdpi": 72, "xhdpi": 96, "xxhdpi": 144, "xxxhdpi": 192}


def sprite(name):
    sheet = Image.open(os.path.join(D, "sprites.png")).convert("RGBA")
    h = open(os.path.join(ROOT, "game", "source", "gen", "atlas_sprites.h")).read()
    x, y, w, hh = map(int, re.search(r"\{(\d+),(\d+),(\d+),(\d+)\}, /\* " + name + r" \*/", h).groups())
    return sheet.crop((x, y, x + w, y + hh))


def main():
    S = 512
    icon = Image.open(os.path.join(D, "bg_sky.png")).convert("RGBA").resize((S, S))
    mid = Image.open(os.path.join(D, "bg_mid.png")).convert("RGBA")
    mid = mid.resize((S * 2, int(mid.height * S * 2 / mid.width)))
    icon.alpha_composite(mid.crop((0, 0, S, min(S, mid.height))), (0, S - min(S, mid.height) + 60))
    glow = sprite("p_glow").resize((420, 420))
    tint = Image.new("RGBA", glow.size, (255, 230, 160, 0))
    tint.putalpha(glow.getchannel("A").point(lambda a: a * 3 // 4))
    icon.alpha_composite(tint, ((S - 420) // 2, (S - 420) // 2))
    shard = sprite("shard")
    shard = shard.resize((int(shard.width * 300 / shard.height), 300), Image.LANCZOS)
    icon.alpha_composite(shard, ((S - shard.width) // 2, (S - 300) // 2))
    # rounded mask
    mask = Image.new("L", (S, S), 0)
    from PIL import ImageDraw
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, S - 1, S - 1), radius=96, fill=255)
    icon.putalpha(mask)
    for k, px in SIZES.items():
        d = os.path.join(RES, f"mipmap-{k}")
        os.makedirs(d, exist_ok=True)
        icon.resize((px, px), Image.LANCZOS).save(os.path.join(d, "ic_launcher.png"))
    print("[icon] android launcher icons written")
    # macOS: build/mac_icon.iconset (scripts/package-mac.sh turns it into .icns with iconutil)
    iset = os.path.join(ROOT, "build", "mac_icon.iconset")
    os.makedirs(iset, exist_ok=True)
    for px in (16, 32, 128, 256, 512):
        icon.resize((px, px), Image.LANCZOS).save(os.path.join(iset, f"icon_{px}x{px}.png"))
        icon.resize((px * 2, px * 2), Image.LANCZOS).save(os.path.join(iset, f"icon_{px}x{px}@2x.png"))


if __name__ == "__main__":
    main()
