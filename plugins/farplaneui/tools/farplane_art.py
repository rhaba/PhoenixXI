"""The Farplane pictures in the Flower field and Moonlit lake dock themes, cut from tools/farplane_ui_source/ (Farplane's
own artwork). gen_flowerfield_dock.py and gen_moonlitlake_dock.py call write(). Standard library only.
"""

import colorsys
import math
import os
import re

import gen_whitegate_dock as wg
from gen_metalworks_dock import ROOT, mix, recoloured, rgb, write_theme
from gen_modern_dock import read_png

SOURCE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "farplane_ui_source")
OWN = ("dock_painting", "band_mark", "party_art", "spark", "minimap_plate")  # the pieces Ember has no counterpart for

NIGHT, DEEP, INK = 0x0B1020, 0x060A16, 0x050811  # the panels, their wells, the bars' troughs
RING = (294.0, 294.0, 255.0)  # the burning ring in emblem.png: its centre and radius


def constant(header, name):
    """A constant of the plugin's that a picture must agree with."""
    with open(os.path.join(ROOT, "..", "src", header), encoding="utf-8") as f:
        return float(re.search(name + r"[ {=]+([\d.]+)", f.read())[1])


def clamp(v):
    return max(0.0, min(1.0, v))


def smooth(t):
    t = clamp(t)
    return t * t * (3 - 2 * t)


class Picture:
    """A source picture, sampled between its pixels."""

    def __init__(self, name):
        self.w, self.h, self.rows = read_png(os.path.join(SOURCE, name + ".png"))

    def at(self, x, y):
        x, y = max(0.0, min(self.w - 1.001, x - 0.5)), max(0.0, min(self.h - 1.001, y - 0.5))
        ix, iy = int(x), int(y)
        fx, fy = x - ix, y - iy
        a, b, i = self.rows[iy], self.rows[iy + 1], ix * 4
        return tuple((a[i + c] * (1 - fx) + a[i + 4 + c] * fx) * (1 - fy) + (b[i + c] * (1 - fx) + b[i + 4 + c] * fx) * fy for c in range(3))


def rows_of(w, h, pixel):
    """(w, h, rows) from pixel(x, y) -> (colour, alpha), at the middle of each pixel."""
    out = []
    for y in range(h):
        line = bytearray()
        for x in range(w):
            colour, alpha = pixel(x + 0.5, y + 0.5)
            line += bytes((*(max(0, min(255, round(c))) for c in colour), round(255 * clamp(alpha))))
        out.append(line)
    return w, h, out


def painting(tone, light):
    """The landscape that rises out of the top of the dock, 2048 x 256: it fades out above, and ends below in a thread of
    `light` with a few embers on it, under which the dock shows. The plugin draws it as wide as its true shape and mirrors
    it past its ends (tileband::Mirrored), so the thread is level there."""
    above, inside = constant("tileband.hpp", "kPaintingAbove"), constant("tileband.hpp", "kPaintingInside")
    aspect = constant("tileband.hpp", "kPaintingAspect")
    picture, w, h = Picture("landscape"), 2048, 256
    tall = above + inside
    px, py = tall * aspect / w, tall / h  # one pixel of the texture, in 1080p px
    top = 8.0  # the moon just under the upper edge
    turn = 2 * math.pi
    thread = [above + 11 + 5 * math.cos(turn * u) + 2 * math.cos(3 * turn * u) for u in ((x + 0.5) / w for x in range(w))]
    motes = [(u * w * px, thread[int(u * w)], r) for u, r in ((0.11, 1.9), (0.29, 1.4), (0.52, 2.1), (0.68, 1.3), (0.87, 1.8))]

    def pixel(x, y):
        line = thread[int(x)]
        ax, ay = x * px, y * py
        off = ay - line
        colour = tone(*picture.at(x / w * picture.w, top + y / h * picture.w / aspect))
        colour = mix(colour, NIGHT, 0.85 * smooth((off + 34) / 34))  # dark where it meets the dock
        alpha = smooth(ay / (above * 0.42)) * clamp(0.5 - off / py)
        glow = 0.95 * clamp(1.15 - abs(off)) + 0.30 * math.exp(-(off / 3.2) ** 2)
        for mx, my, r in motes:
            d = math.hypot(ax - mx, ay - my)
            if d < 16:
                glow = max(glow, clamp(r - d + 0.5), 0.75 * math.exp(-(d / (r * 2.4)) ** 2))
        glow = clamp(glow)
        out = glow + alpha * (1 - glow)
        return (mix(colour, light, glow / out) if out else rgb(light)), out
    return rows_of(w, h, pixel)


def party(tone):
    """The moon over the lake, along the top of the party's panel, 1024 x 256: a view six times as wide as tall, of which
    the plugin shows the middle. It melts into the panel below."""
    picture, w, h = Picture("landscape"), 1024, 256
    aspect = constant("tileband.hpp", "kPartyAspect")
    tall = 236.0
    left, top = 995 - tall * aspect / 2, 8.0

    def pixel(x, y):
        colour = tone(*picture.at(left + x / w * tall * aspect, top + y / h * tall))
        return colour, 1 - smooth((y / h - 0.62) / 0.38)
    return rows_of(w, h, pixel)


def emblem():
    """The F in its burning ring, 256 x 256, on a clear ground."""
    picture, n = Picture("emblem"), 256
    cx, cy, radius = RING

    def pixel(x, y):
        dx, dy = (x / n - 0.5) * 2 * 290, (y / n - 0.5) * 2 * 290
        return picture.at(cx + dx, cy + dy), 1 - smooth((math.hypot(dx, dy) - radius - 6) / 26)
    return rows_of(n, n, pixel)


def map_plate(k):
    """The burning ring around the minimap: the panel's colour with a round hole, and the emblem's ring on its edge."""
    picture, n = Picture("emblem"), 256 * k
    cx, cy, radius = RING
    hole = 256 * constant("roundmap.hpp", "kHole")
    line = hole - 1.0  # the ring's bright line, just inside the hole, so that its flames have room outside

    def pixel(x, y):
        dx, dy = x / k - 128, y / k - 128
        r = math.hypot(dx, dy)
        turn = (dx / r, dy / r) if r else (0.0, 0.0)
        # The ring is wider than the plate has room for: its flames are drawn at three quarters of their size.
        at = radius + (r - line) * radius / line / 0.75
        colour = picture.at(cx + turn[0] * at, cy + turn[1] * at)
        bright = clamp((max(colour) - 70) / 120)
        plate = clamp((r - hole) * k + 0.5)
        fire = bright * smooth((r - (line - 9)) / 7) * (1 - smooth((r - hole - 5) / 9))
        out = fire + plate * (1 - fire)
        return (mix(NIGHT, colour, fire / out) if out else rgb(NIGHT)), out
    return rows_of(n, n, pixel)


def spark(light):
    """The glowing tip of the XP bar, 32 x 32."""
    def pixel(x, y):
        d = math.hypot(x - 16, y - 16)
        core = clamp(5.5 - d)
        return mix(light, 0xFFFFFF, core * 0.7), max(core, 0.8 * math.exp(-(d / 6.5) ** 2) * clamp((16 - d) / 3))
    return rows_of(32, 32, pixel)


def root(line, soft):
    """The pieces drawn at 1x only: one flat colour, which the round map's plate must match, inside a thin line."""
    box = wg.box
    out = {"glass_panel_9slice": box(32, 32, 1, 9, NIGHT, [(mix(NIGHT, line, 0.55), 1)], alpha=0.985),
           "minimap_frame_9slice": wg.hollow(32, 32, 1, 9, [(INK, 1), (mix(NIGHT, line, 0.7), 1), (INK, 1)]),
           "slot_empty": box(36, 36, 1, 5, DEEP, [(mix(DEEP, soft, 0.28), 1)]), "slot_filled": box(36, 36, 1, 5, DEEP, [(mix(DEEP, soft, 0.6), 1)]),
           "pill_track_16": box(64, 16, 1, 8, INK, [])}
    for h in (8, 16):
        out[f"pill_fill_white_{h}"] = box(64, h, 1, h / 2, (0xFFFFFF, 0xE4E4E4), [])
    return out


def recolour(accent, metal):
    """Orange -> `accent`, brass -> `metal`, navy -> the night's. Red, green and the rest keep their meaning."""
    def one(r, g, b):
        h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
        deg = h * 360
        if s >= 0.12 and 14 <= deg <= 58:
            bright, at = (accent, 0.88) if deg < 32 and s >= 0.62 else (metal, 0.95)
            return tuple(round(min(255, c * v / at)) for c in rgb(bright))
        if s >= 0.12 and 195 <= deg <= 265 and v < 0.45:
            return tuple(round(c * 255) for c in colorsys.hsv_to_rgb(226 / 360, 0.6, min(1.0, v * 0.9)))
        return r, g, b
    return one


def write(folder, note, tone, accent, line, light):
    """The whole theme. gen_whitegate_dock's colour names must have been set to the theme's already. `accent`: buttons and
    what is selected; `line`: edges; `light`: the thread and the XP bar's tip."""
    pieces = {name: c.rows() for name, c in root(line, wg.MUTED).items()}
    for k, suffix in ((1, ""), (2, "@2x")):
        for group in (wg.config_buttons, wg.chrome, wg.rail, wg.loot, wg.tracker, wg.usability, wg.slider):
            pieces.update({name + suffix: c.rows() for name, c in group(k).items()})
        pieces["minimap_plate" + suffix] = map_plate(k)
    for k, suffix in ((1, ""), (2, "@2x")):  # sliders and the Tracker's bars fill up in the line's colour
        pieces["config/slider_grad" + suffix] = wg.box(128, 8, k, 0, (light, line), []).rows()
    pieces.update(recoloured(recolour(accent, line)))
    pieces.update({"dock_painting": painting(tone, light), "party_art": party(tone), "band_mark": emblem(), "spark": spark(light)})
    write_theme(folder, pieces, note, own=OWN)
