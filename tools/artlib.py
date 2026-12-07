"""Small painting toolkit for procedural, stylised game art (numpy + Pillow).

Everything is drawn supersampled (SS x) and downsampled with LANCZOS for clean
anti-aliased edges. Noise is tileable so textures wrap seamlessly.
"""
import math
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SS = 4


def hexc(h, a=255):
    h = h.lstrip("#")
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), a)


def lerp(a, b, t):
    return a + (b - a) * t


def mix(c1, c2, t):
    return tuple(int(round(lerp(c1[i], c2[i], t))) for i in range(len(c1)))


# ----------------------------------------------------------------------------- noise
def value_noise(w, h, period, seed=0):
    """Tileable value noise in [0,1], `period` cells across width (height uses same cell size)."""
    rng = np.random.default_rng(seed)
    cell = w / period
    ph = max(1, int(round(h / cell)))
    grid = rng.random((ph + 1, period + 1))
    grid[:, -1] = grid[:, 0]
    grid[-1, :] = grid[0, :]
    ys = np.linspace(0, ph, h, endpoint=False)
    xs = np.linspace(0, period, w, endpoint=False)
    x0 = xs.astype(int); y0 = ys.astype(int)
    fx = xs - x0; fy = ys - y0
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy)
    g00 = grid[y0][:, x0]; g10 = grid[y0][:, x0 + 1]
    g01 = grid[y0 + 1][:, x0]; g11 = grid[y0 + 1][:, x0 + 1]
    top = g00 + (g10 - g00) * fx[None, :]
    bot = g01 + (g11 - g01) * fx[None, :]
    return top + (bot - top) * fy[:, None]


def fbm(w, h, period=4, octaves=4, seed=0, gain=0.5):
    out = np.zeros((h, w)); amp = 1.0; tot = 0.0
    for o in range(octaves):
        out += amp * value_noise(w, h, period * (2 ** o), seed + o * 101)
        tot += amp; amp *= gain
    return out / tot


# ----------------------------------------------------------------------------- canvas
class Canvas:
    """Supersampled RGBA canvas. Coordinates are in FINAL pixels."""

    def __init__(self, w, h, bg=(0, 0, 0, 0)):
        self.w, self.h = w, h
        self.im = Image.new("RGBA", (w * SS, h * SS), bg)
        self.d = ImageDraw.Draw(self.im)

    def _s(self, pts):
        return [(x * SS, y * SS) for x, y in pts]

    def poly(self, pts, fill):
        self.d.polygon(self._s(pts), fill=fill)

    def ellipse(self, x0, y0, x1, y1, fill, outline=None, width=0):
        self.d.ellipse((x0 * SS, y0 * SS, x1 * SS, y1 * SS), fill=fill, outline=outline, width=int(width * SS))

    def circle(self, cx, cy, r, fill, **kw):
        self.ellipse(cx - r, cy - r, cx + r, cy + r, fill, **kw)

    def rect(self, x0, y0, x1, y1, fill, r=0):
        if r:
            self.d.rounded_rectangle((x0 * SS, y0 * SS, x1 * SS, y1 * SS), radius=r * SS, fill=fill)
        else:
            self.d.rectangle((x0 * SS, y0 * SS, x1 * SS, y1 * SS), fill=fill)

    def line(self, pts, fill, width=1):
        self.d.line(self._s(pts), fill=fill, width=max(1, int(width * SS)), joint="curve")

    def layer(self):
        """A fresh transparent canvas of the same size (for compositing)."""
        return Canvas(self.w, self.h)

    def paste(self, other, alpha=1.0):
        im = other.im
        if alpha < 1.0:
            a = im.getchannel("A").point(lambda v: int(v * alpha))
            im = im.copy(); im.putalpha(a)
        self.im.alpha_composite(im)

    def blur(self, r):
        self.im = self.im.filter(ImageFilter.GaussianBlur(r * SS))
        self.d = ImageDraw.Draw(self.im)

    def result(self):
        return self.im.resize((self.w, self.h), Image.LANCZOS)


def tapered_trunk(c, x, ybot, ytop, wb, wt, fill, bend=0.0, seed=0):
    rng = random.Random(seed)
    n = 12
    left, right = [], []
    for i in range(n + 1):
        t = i / n
        y = lerp(ybot, ytop, t)
        w = lerp(wb, wt, t ** 0.8) / 2
        off = bend * math.sin(t * math.pi * 0.9) + rng.uniform(-0.6, 0.6)
        left.append((x + off - w, y)); right.append((x + off + w, y))
    c.poly(left + right[::-1], fill)


def canopy(c, cx, cy, rx, ry, base, light, dark, seed=0, blobs=26, rim=None):
    """Cluster of leaf blobs, lit from top-left."""
    rng = random.Random(seed)
    pts = []
    for _ in range(blobs):
        a = rng.uniform(0, 2 * math.pi); d = rng.random() ** 0.6
        pts.append((cx + math.cos(a) * rx * d, cy + math.sin(a) * ry * d * 0.85, rng.uniform(0.28, 0.5) * min(rx, ry)))
    for x, y, r in pts:  # shadow pass
        c.circle(x + r * 0.15, y + r * 0.2, r, dark)
    for x, y, r in pts:
        c.circle(x, y, r * 0.92, base)
    for x, y, r in sorted(pts, key=lambda p: p[1]):  # highlights on upper-left
        if y < cy + ry * 0.2:
            c.circle(x - r * 0.25, y - r * 0.3, r * 0.5, light)
    if rim:
        for x, y, r in pts:
            if y < cy - ry * 0.3:
                c.circle(x - r * 0.4, y - r * 0.55, r * 0.22, rim)


def gradient(w, h, stops, vertical=True):
    """stops: list of (t, rgba)."""
    arr = np.zeros((h, w, 4), np.float32)
    n = h if vertical else w
    ts = np.linspace(0, 1, n)
    col = np.zeros((n, 4), np.float32)
    for i in range(len(stops) - 1):
        t0, c0 = stops[i]; t1, c1 = stops[i + 1]
        m = (ts >= t0) & (ts <= t1)
        f = ((ts[m] - t0) / max(1e-6, t1 - t0))[:, None]
        col[m] = np.array(c0) * (1 - f) + np.array(c1) * f
    if vertical:
        arr[:] = col[:, None, :]
    else:
        arr[:] = col[None, :, :]
    return Image.fromarray(arr.clip(0, 255).astype(np.uint8), "RGBA")


def radial(size, color, falloff=2.0, inner=0.0):
    s = size
    y, x = np.mgrid[0:s, 0:s]
    d = np.sqrt((x - s / 2 + 0.5) ** 2 + (y - s / 2 + 0.5) ** 2) / (s / 2)
    a = np.clip(1 - (d - inner) / (1 - inner), 0, 1) ** falloff
    arr = np.zeros((s, s, 4), np.uint8)
    arr[..., :3] = color[:3]
    arr[..., 3] = (a * color[3]).astype(np.uint8)
    return Image.fromarray(arr, "RGBA")


def outline(im, color=(30, 18, 40, 255), width=1):
    """Add a dark outline around an RGBA sprite (stylised silhouette readability)."""
    a = im.getchannel("A")
    grown = a.filter(ImageFilter.MaxFilter(width * 2 + 1))
    base = Image.new("RGBA", im.size, color)
    base.putalpha(grown)
    base.alpha_composite(im)
    return base


def shade_sprite(im, light=(255, 255, 230), dark=(40, 20, 60), strength=0.35):
    """Top-left light / bottom-right shadow gradient multiplied over a sprite."""
    w, h = im.size
    y, x = np.mgrid[0:h, 0:w]
    t = ((x / max(1, w - 1)) * 0.4 + (y / max(1, h - 1)) * 0.6)
    arr = np.array(im).astype(np.float32)
    l = np.array(light, np.float32); d = np.array(dark, np.float32)
    tint = l[None, None, :] * (1 - t[..., None]) + d[None, None, :] * t[..., None]
    arr[..., :3] = arr[..., :3] * (1 - strength) + arr[..., :3] * (tint / 255.0) * strength * 1.6
    return Image.fromarray(arr.clip(0, 255).astype(np.uint8), "RGBA")


def round4(v):
    return (v + 3) & ~3
