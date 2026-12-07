#!/usr/bin/env python3
"""Level converter: assets/levels/*.txt (sectioned ASCII) -> game/source/gen/level_<name>.h

The text format is documented at the top of each level file. The converter:
  * validates section heights/widths and entity counts
  * computes autotile variants (4-neighbour mask) for ground and stone
  * scatters decorations deterministically on exposed grass
  * emits tile collision types, visual tile ids, entities and decor as const C arrays
  * optionally renders a preview PNG (--preview) for layout review
"""
import os
import random
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LEVELS = os.path.join(ROOT, "assets", "levels")
GEN = os.path.join(ROOT, "game", "source", "gen")
H = 18  # default section height; a level may use another height (all its sections must match)

# collision types (keep in sync with game/source/level.h)
T_EMPTY, T_GROUND, T_STONE, T_ONEWAY, T_BRIDGE, T_THORNS, T_WATER, T_SECRET, T_SWIM = range(9)
# "~" shallow hazard water (bubble back to safety), ":" deep water to swim in
TILE_CHARS = {"#": T_GROUND, "=": T_STONE, "-": T_ONEWAY, "b": T_BRIDGE, "^": T_THORNS, "~": T_WATER, "X": T_SECRET,
              ":": T_SWIM}
# entity types (keep in sync with game/source/entity.h)
ENT_CHARS = {"P": "PLAYER", "C": "CHECKPOINT", "G": "PORTAL", "o": "SHARD", "S": "SEAL", "H": "HEART",
             "e": "BEETLE", "f": "BAT", "t": "PLANT", "M": "PLATFORM_H", "V": "PLATFORM_V", "B": "BOSS",
             "[": "GATE_L", "]": "GATE_R", "!": "SIGN", "L": "LANTERN", "*": "FLOWERS",
             "u": "SPRING", "w": "LILY", "p": "FISH", "j": "JELLY", "c": "CURRENT"}
THEMES = {"day": 0, "night": 1, "lake": 2}
MUSIC = {"forest": "MUS_FOREST", "boss": "MUS_BOSS", "lake": "MUS_LAKE"}
VIS_ONEWAY, VIS_THORNS, VIS_WATER_S, VIS_WATER_B, VIS_BRIDGE = 32, 33, 34, 35, 36
DECO = ["tuft0", "tuft1", "tuft2", "flower0", "flower1", "flower2", "mushroom", "bush", "fern"]
DECO_LAKE = ["coral0", "coral1", "weed0", "weed1", "weed0"]


def parse(path):
    sections, cur, meta = [], None, {}
    for raw in open(path, encoding="utf-8"):
        line = raw.rstrip("\n")
        if line.startswith("%") and not cur:
            k, _, v = line[1:].partition("=")
            meta[k.strip()] = v.strip()
            continue
        if line.startswith("#") and not cur:
            continue
        if line.startswith("@"):
            cur = {"name": line[1:].strip(), "rows": []}
            sections.append(cur)
            continue
        if cur is None or line.startswith("# "):
            continue
        if line.strip() == "" and not cur["rows"]:
            continue
        cur["rows"].append(line)
    errors = []
    height = len([r for r in sections[0]["rows"] if r != ""]) if sections else H
    for s in sections:
        rows = [r for r in s["rows"] if r != ""]
        if len(rows) != height:
            errors.append(f"section '{s['name']}': {len(rows)} rows, expected {height}")
        widths = {len(r) for r in rows}
        if len(widths) != 1:
            for i, r in enumerate(rows):
                if len(r) != max(widths):
                    errors.append(f"section '{s['name']}' row {i}: width {len(r)} (others {max(widths)})")
        s["rows"] = [r.ljust(max(widths)) for r in rows]
    if errors:
        raise SystemExit("level errors:\n  " + "\n  ".join(errors))
    grid = ["".join(s["rows"][y] for s in sections) for y in range(height)]
    starts, x = [], 0
    for s in sections:
        starts.append((s["name"], x)); x += len(s["rows"][0])
    return grid, starts, meta


def convert(name, preview=False):
    grid, sections, meta = parse(os.path.join(LEVELS, f"{name}.txt"))
    H = len(grid)
    W = len(grid[0])
    assert W >= 28, f"{name}: level must be at least 28 tiles wide (screen width)"
    assert H >= 15, f"{name}: level must be at least 15 tiles tall (screen height)"
    col = [[TILE_CHARS.get(grid[y][x], T_EMPTY) for x in range(W)] for y in range(H)]
    # an entity marker drawn inside deep water is in the water too (fish, shards, currents...)
    for y in range(H):
        for x in range(W):
            if grid[y][x] in ENT_CHARS and col[y][x] == T_EMPTY:
                around = [grid[y][x + d] for d in (-1, 1) if 0 <= x + d < W] + ([grid[y - 1][x]] if y > 0 else [])
                if ":" in around:
                    col[y][x] = T_SWIM
    for _ in range(3):   # markers next to markers (e.g. "oo" in a row) take the water from their neighbours
        for y in range(H):
            for x in range(W):
                if grid[y][x] in ENT_CHARS and col[y][x] == T_EMPTY:
                    nb = [col[y][x + d] for d in (-1, 1) if 0 <= x + d < W] + ([col[y - 1][x]] if y > 0 else [])
                    if T_SWIM in nb:
                        col[y][x] = T_SWIM
    ents = []
    for y in range(H):
        for x in range(W):
            ch = grid[y][x]
            if ch in ENT_CHARS:
                ents.append((ENT_CHARS[ch], x, y))
    count = lambda t: sum(1 for e in ents if e[0] == t)
    assert count("PLAYER") == 1, "exactly one P required"
    assert count("PORTAL") == 1, "exactly one G required"
    assert count("SEAL") == 3, f"3 seals required, found {count('SEAL')}"
    if count("BOSS"):
        assert count("GATE_L") >= 1 and count("GATE_R") >= 1, "boss arena needs [ and ] gates"

    def solidish(x, y, kind):
        if x < 0 or x >= W:
            return True
        if y < 0:
            return False
        if y >= H:
            return True
        t = col[y][x]
        if kind == T_GROUND:
            return t in (T_GROUND, T_SECRET)
        return t == kind

    vis = [[255] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            t = col[y][x]
            if t in (T_GROUND, T_STONE, T_SECRET):
                kind = T_STONE if t == T_STONE else T_GROUND
                m = (1 if solidish(x, y - 1, kind) else 0) | (2 if solidish(x + 1, y, kind) else 0) | \
                    (4 if solidish(x, y + 1, kind) else 0) | (8 if solidish(x - 1, y, kind) else 0)
                vis[y][x] = (16 if kind == T_STONE else 0) + m
            elif t == T_ONEWAY:
                vis[y][x] = VIS_ONEWAY
            elif t == T_BRIDGE:
                vis[y][x] = VIS_BRIDGE
            elif t == T_THORNS:
                vis[y][x] = VIS_THORNS
            elif t == T_WATER:
                vis[y][x] = VIS_WATER_S if (y == 0 or col[y - 1][x] != T_WATER) else VIS_WATER_B
            elif t == T_SWIM:
                vis[y][x] = VIS_WATER_S if (y == 0 or col[y - 1][x] != T_SWIM) else VIS_WATER_B
    # decor on exposed grass, deterministic
    rng = random.Random(hash(name) & 0xFFFF)
    rng.seed(1)
    deco = []
    for x in range(W):
        for y in range(1, H):
            if col[y][x] == T_GROUND and col[y - 1][x] == T_EMPTY and grid[y - 1][x] not in "PCGB[]":
                r = rng.random()
                if r < 0.55:
                    kind = rng.choice(DECO[:3] if r < 0.35 else DECO[3:])
                    deco.append((kind, x * 32 + rng.randint(0, 16), y * 32))
                break
    # lake floor: coral and seaweed on every surface under deep water (own RNG: land decor stays the same)
    lrng = random.Random(5)
    for y in range(1, H):
        for x in range(W):
            if col[y][x] in (T_GROUND, T_STONE) and col[y - 1][x] == T_SWIM and grid[y - 1][x] not in ENT_CHARS:
                if lrng.random() < 0.45:
                    deco.append((lrng.choice(DECO_LAKE), x * 32 + lrng.randint(2, 14), y * 32))
    for e in ents:
        if e[0] == "FLOWERS":
            for k in range(3):
                deco.append((rng.choice(["flower0", "flower1", "flower2"]), e[1] * 32 + k * 10 - 6, (e[2] + 1) * 32))
    # emit header
    up = name.upper()
    out = [f"/* Generated by tools/build_levels.py from assets/levels/{name}.txt - do not edit. */", "#pragma once",
           '#include "level_types.h"', '#include "atlas_sprites.h"',
           f"#define {up}_W {W}", f"#define {up}_H {H}",
           f"static const unsigned char {up}_COL[{H}][{W}] = {{"]
    for y in range(H):
        out.append("  {" + ",".join(str(v) for v in col[y]) + "},")
    out.append("};")
    out.append(f"static const unsigned char {up}_VIS[{H}][{W}] = {{")
    for y in range(H):
        out.append("  {" + ",".join(str(v) for v in vis[y]) + "},")
    out.append("};")
    out.append(f"static const LevelEnt {up}_ENTS[] = {{")
    sign_i = 0
    for t, x, y in ents:
        arg = 0
        if t == "SIGN":
            arg = sign_i; sign_i += 1
        out.append(f"  {{ENT_{t}, {x}, {y}, {arg}}},")
    out.append("};")
    out.append(f"#define {up}_ENT_COUNT {len(ents)}")
    out.append(f"static const LevelDeco {up}_DECO[] = {{")
    for k, x, y in deco:
        out.append(f"  {{SPRITES_{k.upper()}, {x}, {y}}},")
    out.append("};")
    out.append(f"#define {up}_DECO_COUNT {len(deco)}")
    os.makedirs(GEN, exist_ok=True)
    open(os.path.join(GEN, f"level_{name}.h"), "w").write("\n".join(out) + "\n")
    print(f"[level] {name}: {W}x{H} tiles ({W * 32}px), {len(ents)} entities, {len(deco)} decor; sections: "
          + ", ".join(f"{n}@{x}" for n, x in sections))
    if preview:
        render_preview(name, grid, col, vis)
    return {"name": name, "W": W, "H": H, "meta": meta}


def render_preview(name, grid, col, vis):
    from PIL import Image, ImageDraw
    W = len(grid[0])
    H = len(grid)
    tiles = Image.open(os.path.join(ROOT, "game", "data", "tiles.png")).convert("RGBA")
    S = 16
    img = Image.new("RGBA", (W * S, H * S), (150, 210, 200, 255))
    d = ImageDraw.Draw(img)
    colors = {"P": "#ffffff", "C": "#ff7ab8", "G": "#b07cff", "o": "#ffd84a", "S": "#ff00ff", "H": "#ff4060",
              "e": "#40104a", "f": "#8040a0", "t": "#a02060", "M": "#8a5a3a", "V": "#8a5a3a", "B": "#000000",
              "[": "#205020", "]": "#205020", "!": "#c08040", "L": "#fff0a0", "*": "#f59bc3",
              "u": "#ff60a0", "w": "#40c040", "p": "#6a3fa0", "j": "#c090ff", "c": "#e0ffff"}
    for y in range(H):
        for x in range(W):
            v = vis[y][x]
            if v != 255:
                t = tiles.crop(((v % 8) * 32, (v // 8) * 32, (v % 8) * 32 + 32, (v // 8) * 32 + 32)).resize((S, S))
                if col[y][x] == T_SWIM:
                    t.putalpha(t.getchannel("A").point(lambda a: a * 3 // 4))
                if col[y][x] == T_SECRET:
                    t.putalpha(t.getchannel("A").point(lambda a: a // 2))
                img.alpha_composite(t, (x * S, y * S))
            ch = grid[y][x]
            if ch in colors:
                if ch in "MV":
                    d.rectangle((x * S - S, y * S + 2, x * S + 2 * S, y * S + 8), fill=colors[ch])
                else:
                    d.ellipse((x * S + 3, y * S + 3, x * S + S - 3, y * S + S - 3), fill=colors[ch], outline="black")
    for x in range(0, W, 10):
        d.text((x * S + 2, 2), str(x), fill="black")
    out = os.path.join(ROOT, "build", "assets", f"preview_{name}.png")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    img.save(out)
    print(f"[level] preview: {out}")


def cstr(v):
    return '"' + v.replace("\\", "\\\\").replace('"', '\\"') + '"'


def write_index(infos):
    """gen/levels.h: every stage in play order (world, stage) with its title, theme and music."""
    for i in infos:
        m = i["meta"]
        for k in ("world", "stage", "title", "world_name"):
            assert k in m, f"{i['name']}: missing '% {k} = ...' header"
        assert m.get("theme", "day") in THEMES, f"{i['name']}: theme must be one of {list(THEMES)}"
        assert m.get("music", "forest") in MUSIC, f"{i['name']}: music must be one of {list(MUSIC)}"
    infos.sort(key=lambda i: (int(i["meta"]["world"]), int(i["meta"]["stage"])))
    out = ["/* Generated by tools/build_levels.py - do not edit. Include from level.c only. */", "#pragma once"]
    out += [f'#include "level_{i["name"]}.h"' for i in infos]
    out.append(f"#define LEVEL_COUNT {len(infos)}")
    out.append("static const LevelDef LEVEL_DEFS[LEVEL_COUNT] = {")
    for i in infos:
        m, up = i["meta"], i["name"].upper()
        out.append(f"  {{{cstr(i['name'])}, {int(m['world'])}, {int(m['stage'])}, {cstr(m['world_name'])}, {cstr(m['title'])}, "
                   f"{THEMES[m.get('theme', 'day')]}, {MUSIC[m.get('music', 'forest')]}, {up}_W, {up}_H, "
                   f"&{up}_COL[0][0], &{up}_VIS[0][0], {up}_ENTS, {up}_ENT_COUNT, {up}_DECO, {up}_DECO_COUNT, "
                   "{" + ", ".join(cstr(m[f"sign{k}"]) if f"sign{k}" in m else "NULL" for k in range(4)) + "}, "
                   f"{cstr(m['world_name_en']) if 'world_name_en' in m else 'NULL'}, "
                   f"{cstr(m['title_en']) if 'title_en' in m else 'NULL'}, "
                   "{" + ", ".join(cstr(m[f"sign{k}_en"]) if f"sign{k}_en" in m else "NULL" for k in range(4)) + "}},")
    out.append("};")
    open(os.path.join(GEN, "levels.h"), "w").write("\n".join(out) + "\n")
    print(f"[level] index: {len(infos)} stages -> gen/levels.h")


if __name__ == "__main__":
    preview = "--preview" in sys.argv
    names = [a for a in sys.argv[1:] if not a.startswith("--")] or \
        [f[:-4] for f in sorted(os.listdir(LEVELS)) if f.endswith(".txt")]
    infos = [convert(n, preview) for n in names]
    if len(names) == len([f for f in os.listdir(LEVELS) if f.endswith(".txt")]):
        write_index(infos)
