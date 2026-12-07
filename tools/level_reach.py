#!/usr/bin/env python3
"""Rough reachability check for a level file (assets/levels/<name>.txt).

Models a conservative princess (the weakest one, no double jump, no powers):
  * running jump: 1 tile up -> 6 sideways, 2 up -> 5, 3 up -> 4 (cell to cell)
  * fall: any depth, sideways up to 6 + depth/2 tiles
  * mushroom (u): up to 7 tiles straight-ish up (holding jump), 3 sideways
  * moving platforms: H spans +-4 tiles around its marker, V spans its row .. 2 rows below
  * deep water (:): every water cell is a spot; swimming moves 2 cells in any direction, and from the
    surface row a leap reaches 2 tiles above it; bubble currents (c) lift to the surface
Water/thorn tiles are not standable. Secret walls (X) are passable.
Prints every shard/seal/checkpoint/portal that cannot be reached from P.

Usage: tools/level_reach.py forest2 [--show]
"""
import os
import sys
from collections import deque

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_levels as bl  # noqa: E402

SOLID = set("#=")
STAND_ON = set("#=-b")


def analyse(name, show=False):
    grid, _, _ = bl.parse(os.path.join(bl.LEVELS, f"{name}.txt"))
    H, W = len(grid), len(grid[0])
    g = lambda x, y: grid[y][x] if 0 <= x < W and 0 <= y < H else ("#" if not (0 <= x < W) else ".")
    solid = lambda x, y: g(x, y) in SOLID
    # standable cells: the cell (and the one above) free, a surface below
    stand = set()
    for y in range(H - 1):
        for x in range(W):
            if not solid(x, y) and not solid(x, y - 1) and g(x, y + 1) in STAND_ON and g(x, y) not in "~^":
                stand.add((x, y))
    # deep water: the converter turns markers inside water into water too
    swim = set()
    for y in range(H):
        for x in range(W):
            c = g(x, y)
            if c == ":" or (c not in SOLID and c != "." and (":" in (g(x - 1, y), g(x + 1, y), g(x, y - 1)))):
                swim.add((x, y))
    for _ in range(3):
        for y in range(H):
            for x in range(W):
                if g(x, y) not in SOLID and g(x, y) not in ".:" and ((x - 1, y) in swim or (x + 1, y) in swim or (x, y - 1) in swim):
                    swim.add((x, y))
    stand |= swim
    springs = {(x, y) for y in range(H) for x in range(W) if g(x, y) == "u"}
    for (x, y) in list(springs):
        stand.add((x, y))
    # moving platforms add standable spots
    for y in range(H):
        for x in range(W):
            c = g(x, y)
            if c == "M":
                for dx in range(-4, 5):
                    if 0 <= x + dx < W:
                        stand.add((x + dx, y - 1))
            elif c == "V":
                for dy in range(0, 3):
                    for dx in range(-1, 3):
                        if 0 <= x + dx < W:
                            stand.add((x + dx, y - 1 + dy))
            elif c == "w":
                for dx in range(-1, 2):
                    stand.add((x + dx, y))

    def clear_column(x, y0, y1):
        lo, hi = min(y0, y1), max(y0, y1)
        return all(not solid(x, yy) for yy in range(lo, hi + 1))

    start = next((x, y) for y in range(H) for x in range(W) if g(x, y) == "P")
    seen = {start}
    q = deque([start])
    while q:
        x, y = q.popleft()
        up = 7 if (x, y) in springs else 3
        side_up = 3 if (x, y) in springs else 4
        for (nx, ny) in stand:
            if (nx, ny) in seen:
                continue
            dy = y - ny  # >0 means target is higher
            dx = abs(nx - x)
            ok = False
            if (x, y) in swim and (nx, ny) in swim:
                ok = dx <= 2 and abs(dy) <= 2
            elif (x, y) in swim:
                # leaving the water: a leap from the surface (the cell above is air) reaches ~2 tiles higher
                surface = (x, y - 1) not in swim and not solid(x, y - 1)
                ok = (surface and 0 < dy <= 3 and dx <= 4) or (dy <= 0 and dx <= 3)
            elif (x, y) in springs:
                ok = 0 < dy <= up and dx <= side_up or (dy <= 0 and dx <= 5 + (-dy) // 2)
            elif dy > 0:
                ok = dy <= up and dx <= {1: 6, 2: 5, 3: 4}[dy]
            else:
                ok = dx <= 6 + (-dy) // 2
            if ok:
                # head room: the column above the start must be free for the rise
                if dy > 0 and not clear_column(x, y - 1, ny - 1) and not clear_column(nx, ny, y):
                    continue
                seen.add((nx, ny))
                q.append((nx, ny))
    # anything collectable within 2 tiles of a reachable standing spot (jump height) counts as reached
    missing = []
    for y in range(H):
        for x in range(W):
            c = g(x, y)
            if c in "oSCGHB":
                near = any((x + dx, y + dy) in seen for dx in range(-2, 3) for dy in range(0, 6)) or \
                    any((x + dx, y + dy) in seen and (x + dx, y + dy) in springs for dx in range(-2, 3) for dy in range(0, 9))
                if not near:
                    missing.append((c, x, y))
    if show:
        for y in range(H):
            print("".join("*" if (x, y) in seen and grid[y][x] == "." else grid[y][x] for x in range(W)))
    names = {"o": "shard", "S": "SEAL", "C": "checkpoint", "G": "PORTAL", "H": "heart", "B": "boss"}
    for c, x, y in missing:
        print(f"[reach] {name}: unreachable {names[c]} at col {x}, row {y}")
    print(f"[reach] {name}: {len(seen)} standing spots reached, {len(missing)} unreachable items")
    return missing


if __name__ == "__main__":
    show = "--show" in sys.argv
    names = [a for a in sys.argv[1:] if not a.startswith("--")]
    bad = sum(len(analyse(n, show)) for n in names)
    sys.exit(1 if bad else 0)
