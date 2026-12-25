#!/usr/bin/env python3
"""Draws the static artwork (panel, knob, footswitch) and embeds it with the font in ui/Assets.h.
Needs: pip install numpy pillow cairocffi. Run from anywhere; edit the numbers here to restyle the pedal."""
import math, pathlib, random
import numpy as np, cairocffi as cairo
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = pathlib.Path(__file__).resolve().parent.parent
W, H, S = 560, 800, 2                       # panel size in points, and pixels per point
STRIPE_STRENGTH = .42                       # 0 = plain black pedal, 1 = full orange

def surface(w, h): return cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
def to_np(s): a = np.ndarray((s.get_height(), s.get_stride() // 4, 4), np.uint8, bytes(s.get_data())).astype(np.float32); return a[..., [2, 1, 0, 3]] / 255   # premultiplied RGBA

def stripes():
    s = surface(W * S, H * S); c = cairo.Context(s); c.scale(S, S); rnd = random.Random(11)
    def stripe(side, y, length, width, drop, fork):
        def pt(t, off):                      # centre line sweeps inward and down, with a slight wave
            x = -6 + (length + 6) * t; yy = y + drop * t ** 1.4 + 5 * math.sin(t * 5 + y) + off
            return (x if side == 0 else W - x), yy
        prof = lambda t: width * .5 * (1 - t) ** .75 * (1 + .28 * math.sin(t * 9 + y * .3))
        N = 26; top = [pt(k / N, -prof(k / N)) for k in range(N + 1)]; bot = [pt(k / N, prof(k / N)) for k in range(N, -1, -1)]
        x1 = length if side == 0 else W - length; x0 = 0 if side == 0 else W
        g = cairo.LinearGradient(x0, 0, x1, 0)
        g.add_color_stop_rgba(0, 1, .49, .06, STRIPE_STRENGTH); g.add_color_stop_rgba(.45, .97, .42, .03, STRIPE_STRENGTH * .72); g.add_color_stop_rgba(1, .85, .30, .0, STRIPE_STRENGTH * .12)
        c.set_source(g); c.move_to(*top[0]); [c.line_to(*p) for p in top[1:] + bot]; c.close_path(); c.fill()
        if fork: stripe(side, y + width * 1.15, length * .52, width * .5, drop * .4 - 6, False)
    for side in (0, 1):
        y = 34 + side * 26
        while y < H - 20:
            mid = abs(y - H * .46) / H       # shorter in the middle, where the controls are
            stripe(side, y, rnd.uniform(52, 84) + 150 * mid ** 1.3, rnd.uniform(15, 24), rnd.uniform(16, 40), rnd.random() < .55)
            y += rnd.uniform(58, 80)
    return to_np(s)

def panel():
    h, w = H * S, W * S; rng = np.random.default_rng(3); yy, xx = np.mgrid[0:h, 0:w].astype(np.float32); u, v = xx / w, yy / h
    base = .070 - .030 * v + .035 * np.exp(-(((u - .5) / .55) ** 2 + ((v - .10) / .32) ** 2))
    grain = np.asarray(Image.fromarray(rng.integers(0, 255, (h, w), np.uint8)).filter(ImageFilter.GaussianBlur(1.1)), np.float32) / 255 - .5
    img = np.repeat((base + grain * .055)[..., None], 3, 2) * np.array([1, .985, .97], np.float32)
    st = stripes(); tex = 1 + grain[..., None] * .9
    img = img * (1 - st[..., 3:]) + st[..., :3] * tex * (.93 + .15 * (base[..., None] - .05) / .05 * .5)
    # title with claw cuts through the letters
    t = Image.new("L", (w, 260), 0); d = ImageDraw.Draw(t); f = ImageFont.truetype(str(R / "assets/Anton-Regular.ttf"), 150); d.text((w / 2, 130), "DRIVE TIGER", 255, font=f, anchor="mm")
    t = t.transform(t.size, Image.AFFINE, (1, .16, -.16 * 130, 0, 1, 0), Image.BICUBIC); cut = ImageDraw.Draw(t); x0, _, x1, _ = t.getbbox()
    for k in range(3):
        a = x0 + (x1 - x0) * .865 + k * 24; cut.polygon([(a + 40, 40), (a + 44, 40), (a + 4, 150), (a - 20, 215), (a, 146)], 0)
    m = np.zeros((h, w), np.float32); m[26:286] = np.asarray(t, np.float32) / 255; ramp = np.clip((yy - 100) / 110, 0, 1)[..., None]
    col = np.array([1, .70, .30], np.float32) * (1 - ramp) + np.array([.96, .42, .04], np.float32) * ramp
    sh = np.zeros_like(m); sh[5:, 3:] = m[:-5, :-3]; img = img * (1 - .75 * sh[..., None]); img = img * (1 - m[..., None]) + col * m[..., None]
    # rounded edge: light from above
    r = 26 * S; dx, dy = np.maximum(np.abs(xx - w / 2) - (w / 2 - r), 0), np.maximum(np.abs(yy - h / 2) - (h / 2 - r), 0); e = r - np.hypot(dx, dy)
    e = np.where((dx > 0) & (dy > 0), e, np.minimum.reduce([xx, yy, w - xx, h - yy])); bevel = np.exp(-(e / (3.0 * S)) ** 2)
    img += (bevel * (.20 - .24 * v))[..., None]; img *= np.clip(e / 1.5, 0, 1)[..., None]; img = np.clip(img, 0, 1)
    return Image.fromarray((img * 255 + .5).astype(np.uint8))

def disc(n):
    y, x = (np.mgrid[0:n, 0:n].astype(np.float32) - (n - 1) / 2) / (n / 2); return x, y, np.hypot(x, y), np.arctan2(y, x)
def brushed(a, r, rng, turns=150, lobes=((-2.2, .30, .42), (.95, .24, .34), (2.5, .10, .30), (-.55, .10, .28))):
    g = np.full_like(a, .60)                  # machined aluminium: bright fans of light plus fine concentric rings
    for c, amp, wd in lobes: q = np.angle(np.exp(1j * (a - c))); g += amp * np.exp(-(q / wd) ** 2)
    ring = rng.normal(0, 1, turns * 2).astype(np.float32); return g + .022 * ring[np.clip((r * turns).astype(int), 0, turns * 2 - 1)]
def cover(r, edge, n): return np.clip((edge - r) * n / 2, 0, 1)

def knob(n=360):
    """Silver knurled knob seen from above; the pointer is drawn live so the light stays put while it turns."""
    rng = np.random.default_rng(5); x, y, r, a = disc(n); out = np.zeros((n, n, 4), np.float32)
    def lay(v, m): v = np.clip(v, 0, 1)[..., None] * np.array([1, .995, .985], np.float32); out[..., :3] = out[..., :3] * (1 - m[..., None]) + v * m[..., None]; out[..., 3] = out[..., 3] + m * (1 - out[..., 3])
    lay(np.zeros_like(r), np.clip((.99 - np.hypot(x, y - .035)) / .10, 0, 1) * .60)                                       # shadow
    lay(brushed(a, r, rng) * .90 - .10 * np.clip((r - .84) / .07, 0, 1), cover(r, .91, n))                                 # flared skirt
    lay(np.full_like(r, .12), cover(np.hypot(x, y - .012), .745, n) * .75)
    k = 64; p = np.abs(((a / (2 * np.pi) * k + r * 17) % 1) - .5) * 2; q = np.abs(((a / (2 * np.pi) * k - r * 17) % 1) - .5) * 2   # crossed knurl
    light = .5 + .5 * np.cos(a + 2.2); lay(.10 + (.28 + .50 * light) * np.minimum(p, q) ** .7 * 1.35, cover(r + .012 * np.cos(a * k), .72, n))
    lay(np.full_like(r, .92) - .5 * (y / .6 + .5), cover(r, .575, n)); lay(brushed(a, r, rng, 220) + .04, cover(r, .545, n))  # polished chamfer, spun top
    return Image.fromarray((np.dstack([out[..., :3] / np.maximum(out[..., 3:], 1e-4), out[..., 3]]).clip(0, 1) * 255 + .5).astype(np.uint8), "RGBA")

def footswitch(n=240):
    rng = np.random.default_rng(6); x, y, r, a = disc(n); out = np.zeros((n, n, 4), np.float32)
    def lay(v, m): out[..., :3] = out[..., :3] * (1 - m[..., None]) + np.clip(v, 0, 1)[..., None] * m[..., None]; out[..., 3] = out[..., 3] + m * (1 - out[..., 3])
    lay(np.zeros_like(r), np.clip((.99 - np.hypot(x, y - .03)) / .10, 0, 1) * .6)
    hexr = r * np.cos((a + np.pi / 6) % (np.pi / 3) - np.pi / 6) / .87; lay(brushed(a, r, rng, 60) * .72, cover(hexr, .90, n)); lay(np.full_like(r, .10), cover(r, .66, n) * .8)
    lay(.52 - .42 * y - .1 * x, cover(r, .62, n)); lay(.80 - .30 * r - .38 * y + .35 * np.exp(-(((x + .16) / .2) ** 2 + ((y + .22) / .13) ** 2)), cover(r, .53, n))
    return Image.fromarray((np.dstack([out[..., :3] / np.maximum(out[..., 3:], 1e-4), out[..., 3]]).clip(0, 1) * 255 + .5).astype(np.uint8), "RGBA")

if __name__ == "__main__":
    panel().save(R / "assets/panel.png"); knob().save(R / "assets/knob.png"); footswitch().save(R / "assets/footswitch.png")
    with open(R / "ui/Assets.h", "w") as f:
        f.write("// generated by ui/gen_art.py\n#pragma once\n")
        for n, p in (("kPanelPng", "panel.png"), ("kKnobPng", "knob.png"), ("kFootPng", "footswitch.png"), ("kFontTtf", "BarlowCondensed-SemiBold.ttf")):
            b = (R / "assets" / p).read_bytes(); f.write(f"static const unsigned char {n}[]={{{','.join(map(str, b))}}};\n")
