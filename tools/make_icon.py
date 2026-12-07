#!/usr/bin/env python3
"""Builds the 128x48 Homebrew Channel icon from the game's own generated art."""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(ROOT, "game", "data")


def main(out):
    W, H = 128, 48
    icon = Image.open(os.path.join(D, "bg_sky.png")).convert("RGBA").resize((W, H))
    mid = Image.open(os.path.join(D, "bg_mid.png")).convert("RGBA")
    mid = mid.resize((W * 2, int(mid.height * W * 2 / mid.width)))
    icon.alpha_composite(mid.crop((0, 0, W, H)), (0, 10))
    for i, n in enumerate(["lara", "estela", "flora"]):
        f = Image.open(os.path.join(D, f"front_{n}.png")).convert("RGBA")
        h = 44 if n != "flora" else 36
        f = f.resize((max(1, int(f.width * h / f.height)), h), Image.LANCZOS)
        icon.alpha_composite(f, (4 + i * 18 - f.width // 2 + 8, H - h))
    logo = Image.open(os.path.join(D, "logo.png")).convert("RGBA")
    logo = logo.resize((74, int(logo.height * 74 / logo.width)), Image.LANCZOS)
    icon.alpha_composite(logo, (W - 76, (H - logo.height) // 2))
    icon.save(out)
    print(f"[icon] {out}")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "icon.png")
