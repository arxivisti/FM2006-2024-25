#!/usr/bin/env python3
"""
build_dynamic_era_graphics.py — Clean-room CC0 starter pack generator for
Module 54 (Dynamic Era Graphics) in Football Manager 2006 (exp/multi-era).

Generates inside <out-dir> (default: <game-dir>/data/graphics/era_overrides):
  1. Historically accurate retro & updated national flags (large 300x189 + small 18x11)
     matching FM 2006 / TCM24 geometry and subtle drop-shadow styling.
  2. Tier 1 exact year-transition manifest (era_graphics.ini) covering:
       - 15 national flag timelines (incl. 3-stage Iraq & DR Congo, 2025+ Syria, SCG 2006 + FSJ fed)
       - Verified authentic retro club & competition rebrands (incl. 3-stage La Liga,
         Championship & Atletico Madrid) sourced from local retro archives.
  3. Tier 2 pack-driven era_2005/ populated from stock FM 2006 (2005/06) clubs & comps
     (both normal + crisp 20x20 small icons with standard config.xml), plus era_1999/
     for distinct retro top-league crests and drop-in scaffolds for era_2008/ & era_2013/
     supporting ALL 4 categories: logos/, flags/, players/, kits/.
  4. README_HOW_TO_ADD_PACKS.txt documenting zero-recompile pack installation.

CC0 1.0 Universal — no copyrighted binaries or hardcoded user paths.
"""

import argparse
import hashlib
import math
import os
import re
import shutil
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter


# =============================================================================
# 1. Flag Rendering Engine (4x Supersampled -> TCM24 300x189 Large & 18x11 Small)
# =============================================================================

SS = 4
CORE_W, CORE_H = 280, 169
LARGE_W, LARGE_H = 300, 189
SMALL_W, SMALL_H = 18, 11


def star_poly(cx, cy, r_out, r_in=None, points=5, rot_deg=-90.0):
    if r_in is None:
        r_in = r_out * 0.382
    pts = []
    for i in range(points * 2):
        ang = math.radians(rot_deg + i * (180.0 / points))
        r = r_out if i % 2 == 0 else r_in
        pts.append((cx + r * math.cos(ang), cy + r * math.sin(ang)))
    return pts


def draw_flag_canvas(draw_fn):
    """Draw flag on 4x supersampled core, return (large_300x189, small_18x11)."""
    w, h = CORE_W * SS, CORE_H * SS
    hi = Image.new("RGBA", (w, h), (255, 255, 255, 255))
    d = ImageDraw.Draw(hi)
    draw_fn(d, w, h)

    core = hi.resize((CORE_W, CORE_H), Image.Resampling.LANCZOS)

    # Apply ultra-subtle top-to-bottom natural lighting sheen (matches TCM24 flags)
    grad = Image.new("RGBA", (CORE_W, CORE_H), (0, 0, 0, 0))
    gpix = grad.load()
    for y in range(CORE_H):
        t = y / max(1, CORE_H - 1)
        if t < 0.5:
            a = int((0.5 - t) * 14)
            col = (255, 255, 255, a)
        else:
            a = int((t - 0.5) * 20)
            col = (0, 0, 0, a)
        for x in range(CORE_W):
            gpix[x, y] = col
    core_lit = Image.alpha_composite(core, grad)

    # Large 300x189 with soft drop shadow matching exact (10,10)..(289,178) opaque box
    large = Image.new("RGBA", (LARGE_W, LARGE_H), (0, 0, 0, 0))
    shadow = Image.new("RGBA", (LARGE_W, LARGE_H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(shadow)
    sd.rectangle([10, 11, 289, 179], fill=(0, 0, 0, 110))
    shadow = shadow.filter(ImageFilter.GaussianBlur(radius=4.0))
    large.alpha_composite(shadow)
    large.paste(core_lit, (10, 10))

    # Small 18x11 with opaque 16x9 core at (1,1)..(16,9) + crisp 1px dark border
    small = Image.new("RGBA", (SMALL_W, SMALL_H), (0, 0, 0, 0))
    sd2 = ImageDraw.Draw(small)
    sd2.rectangle([0, 0, SMALL_W - 1, SMALL_H - 1], fill=(20, 22, 28, 225))
    sm_core = hi.resize((16, 9), Image.Resampling.LANCZOS)
    small.paste(sm_core, (1, 1))
    return large, small


# --- Individual Historically Accurate Flag Drawers ---

def flag_georgia_1990(d, w, h):
    # 1990-2004: Dark wine-red/maroon with black-over-white canton (40% W, 50% H)
    d.rectangle([0, 0, w, h], fill=(153, 20, 43))
    cw, ch = int(w * 0.40), int(h * 0.50)
    d.rectangle([0, 0, cw, ch // 2], fill=(15, 15, 18))
    d.rectangle([0, ch // 2, cw, ch], fill=(250, 250, 250))


def flag_scg_1992(d, w, h):
    # 1992-2006 FR Yugoslavia / Serbia & Montenegro: horizontal blue-white-red tricolor
    b = h // 3
    d.rectangle([0, 0, w, b], fill=(0, 56, 147))
    d.rectangle([0, b, w, 2 * b], fill=(250, 250, 250))
    d.rectangle([0, 2 * b, w, h], fill=(222, 0, 0))


def flag_libya_1977(d, w, h):
    # 1977-2011: Solid emerald green
    d.rectangle([0, 0, w, h], fill=(0, 122, 61))


def flag_myanmar_1974(d, w, h):
    # 1974-2010: Red field, dark blue canton with white cogwheel, rice stalks, 14 white stars
    d.rectangle([0, 0, w, h], fill=(234, 40, 57))
    cw, ch = int(w * 0.46), int(h * 0.52)
    d.rectangle([0, 0, cw, ch], fill=(0, 32, 91))
    cx, cy = cw * 0.50, ch * 0.50
    r_gear = min(cw, ch) * 0.27
    # 14 gear teeth
    for i in range(14):
        a0 = math.radians(i * (360.0 / 14.0) - 6.0)
        a1 = math.radians(i * (360.0 / 14.0) + 6.0)
        pts = [
            (cx + r_gear * 0.72 * math.cos(a0), cy + r_gear * 0.72 * math.sin(a0)),
            (cx + r_gear * 1.15 * math.cos(a0), cy + r_gear * 1.15 * math.sin(a0)),
            (cx + r_gear * 1.15 * math.cos(a1), cy + r_gear * 1.15 * math.sin(a1)),
            (cx + r_gear * 0.72 * math.cos(a1), cy + r_gear * 0.72 * math.sin(a1)),
        ]
        d.polygon(pts, fill=(250, 250, 250))
    d.ellipse([cx - r_gear * 0.85, cy - r_gear * 0.85, cx + r_gear * 0.85, cy + r_gear * 0.85], fill=(250, 250, 250))
    d.ellipse([cx - r_gear * 0.55, cy - r_gear * 0.55, cx + r_gear * 0.55, cy + r_gear * 0.55], fill=(0, 32, 91))
    # Stylized white rice stalk silhouette in center
    d.rectangle([cx - r_gear * 0.08, cy - r_gear * 0.45, cx + r_gear * 0.08, cy + r_gear * 0.45], fill=(250, 250, 250))
    for k in range(-3, 4):
        yy = cy + k * r_gear * 0.12
        d.ellipse([cx - r_gear * 0.28, yy - r_gear * 0.05, cx - r_gear * 0.05, yy + r_gear * 0.05], fill=(250, 250, 250))
        d.ellipse([cx + r_gear * 0.05, yy - r_gear * 0.05, cx + r_gear * 0.28, yy + r_gear * 0.05], fill=(250, 250, 250))
    # Ring of 14 five-pointed white stars
    r_ring = min(cw, ch) * 0.40
    r_st = min(cw, ch) * 0.055
    for i in range(14):
        ang = math.radians(-90.0 + i * (360.0 / 14.0))
        d.polygon(star_poly(cx + r_ring * math.cos(ang), cy + r_ring * math.sin(ang), r_st), fill=(250, 250, 250))


def flag_mauritania_1959(d, w, h):
    # 1959-2017: Green field with golden upward crescent and star (NO red stripes)
    d.rectangle([0, 0, w, h], fill=(0, 98, 51))
    cx, cy = w * 0.50, h * 0.48
    r_out = h * 0.30
    d.ellipse([cx - r_out, cy - r_out, cx + r_out, cy + r_out], fill=(255, 205, 0))
    r_in = h * 0.285
    cy_in = cy - h * 0.105
    d.ellipse([cx - r_in, cy_in - r_in, cx + r_in, cy_in + r_in], fill=(0, 98, 51))
    d.polygon(star_poly(cx, cy - h * 0.12, h * 0.105), fill=(255, 205, 0))


def _draw_iraq_base(d, w, h, kufic=False):
    b = h // 3
    d.rectangle([0, 0, w, b], fill=(206, 17, 38))
    d.rectangle([0, b, w, 2 * b], fill=(250, 250, 250))
    d.rectangle([0, 2 * b, w, h], fill=(12, 12, 15))
    cy = h * 0.50
    green = (0, 122, 61)
    r_st = b * 0.32
    # 3 green five-pointed stars across white band
    for fx in (0.24, 0.50, 0.76):
        d.polygon(star_poly(w * fx, cy, r_st), fill=green)
    # Stylized Arabic Takbir ("Allahu Akbar") between stars:
    # 1991-2004: flowing handwritten style vs 2004-2008: upright geometric Kufic style
    if not kufic:
        th = max(3, int(b * 0.065))
        # Left group ("Allahu"): slanted baseline + rising verticals + rounded ha loop
        lx = w * 0.37
        d.line([(lx - w * 0.052, cy + b * 0.14), (lx + w * 0.052, cy + b * 0.10)], fill=green, width=th)
        d.line([(lx + w * 0.044, cy + b * 0.12), (lx + w * 0.036, cy - b * 0.19)], fill=green, width=th)
        d.line([(lx + w * 0.015, cy + b * 0.12), (lx + w * 0.008, cy - b * 0.17)], fill=green, width=th)
        d.line([(lx - w * 0.012, cy + b * 0.13), (lx - w * 0.018, cy - b * 0.14)], fill=green, width=th)
        d.ellipse([lx - w * 0.054, cy - b * 0.03, lx - w * 0.024, cy + b * 0.16], outline=green, width=th)
        # Right group ("Akbar"): slanted alif + kaf stroke + curving ra tail
        rx = w * 0.63
        d.line([(rx + w * 0.046, cy + b * 0.12), (rx + w * 0.038, cy - b * 0.19)], fill=green, width=th)
        d.line([(rx - w * 0.042, cy + b * 0.13), (rx + w * 0.024, cy + b * 0.11)], fill=green, width=th)
        d.line([(rx + w * 0.018, cy + b * 0.11), (rx - w * 0.004, cy - b * 0.13)], fill=green, width=th)
        d.line([(rx - w * 0.004, cy - b * 0.13), (rx + w * 0.024, cy - b * 0.21)], fill=green, width=th)
        d.line([(rx - w * 0.042, cy + b * 0.13), (rx - w * 0.058, cy + b * 0.22)], fill=green, width=th)
    else:
        th = max(3, int(b * 0.068))
        # Left group ("Allahu") in crisp geometric Kufic
        lx = w * 0.37
        d.rectangle([lx - w * 0.048, cy + b * 0.08, lx + w * 0.026, cy + b * 0.08 + th], fill=green)
        d.rectangle([lx + w * 0.038, cy - b * 0.19, lx + w * 0.038 + th, cy + b * 0.14], fill=green)
        d.rectangle([lx + w * 0.014, cy - b * 0.19, lx + w * 0.014 + th, cy + b * 0.14], fill=green)
        d.rectangle([lx - w * 0.010, cy - b * 0.19, lx - w * 0.010 + th, cy + b * 0.14], fill=green)
        d.rectangle([lx - w * 0.048, cy - b * 0.07, lx - w * 0.048 + th, cy + b * 0.14], fill=green)
        d.rectangle([lx - w * 0.048, cy - b * 0.07, lx - w * 0.022, cy - b * 0.07 + th], fill=green)
        # Right group ("Akbar") in crisp geometric Kufic
        rx = w * 0.63
        d.rectangle([rx + w * 0.040, cy - b * 0.19, rx + w * 0.040 + th, cy + b * 0.14], fill=green)
        d.rectangle([rx - w * 0.036, cy + b * 0.08, rx + w * 0.026, cy + b * 0.08 + th], fill=green)
        d.rectangle([rx + w * 0.014, cy - b * 0.14, rx + w * 0.014 + th, cy + b * 0.14], fill=green)
        d.rectangle([rx - w * 0.010, cy - b * 0.14, rx + w * 0.022, cy - b * 0.14 + th], fill=green)
        d.rectangle([rx - w * 0.036, cy - b * 0.02, rx - w * 0.036 + th, cy + b * 0.19], fill=green)
        d.rectangle([rx - w * 0.056, cy + b * 0.13, rx - w * 0.028, cy + b * 0.13 + th], fill=green)


def flag_iraq_1991(d, w, h):
    _draw_iraq_base(d, w, h, kufic=False)


def flag_iraq_2004(d, w, h):
    _draw_iraq_base(d, w, h, kufic=True)


def flag_rwanda_1962(d, w, h):
    # 1962-2001: Vertical red-yellow-green tricolor with bold black 'R' in center
    s = w // 3
    d.rectangle([0, 0, s, h], fill=(206, 17, 38))
    d.rectangle([s, 0, 2 * s, h], fill=(252, 209, 22))
    d.rectangle([2 * s, 0, w, h], fill=(0, 122, 61))
    # Draw crisp geometric bold black 'R' in middle band
    cx, cy = w * 0.50, h * 0.50
    rw, rh = w * 0.14, h * 0.44
    th = max(6, int(w * 0.028))
    x0, y0 = cx - rw * 0.5, cy - rh * 0.5
    x1, y1 = cx + rw * 0.5, cy + rh * 0.5
    bowl_h = rh * 0.54
    ym = y0 + bowl_h
    blk = (12, 12, 14)
    yel = (252, 209, 22)
    # Outer bowl + straight top/middle bars
    bowl_w = min(bowl_h, rw)
    d.ellipse([x1 - bowl_w, y0, x1, ym], fill=blk)
    d.rectangle([x0, y0, x1 - bowl_w * 0.5, ym], fill=blk)
    # Punch inner bowl cleanly in yellow
    d.ellipse([x1 - bowl_w + th, y0 + th, x1 - th, ym - th], fill=yel)
    d.rectangle([x0 + th, y0 + th, x1 - bowl_w * 0.5, ym - th], fill=yel)
    # Vertical stem
    d.rectangle([x0, y0, x0 + th, y1], fill=blk)
    # Crisp diagonal leg from middle-right of bowl to bottom-right
    d.polygon([
        (cx - th * 0.25, ym - th * 0.2),
        (cx + th * 0.85, ym - th * 0.2),
        (x1 + th * 0.15, y1),
        (x1 - th * 0.95, y1),
    ], fill=blk)


def _draw_drc_stars(d, w, h, bg_col):
    d.rectangle([0, 0, w, h], fill=bg_col)
    gold = (247, 214, 24)
    # 6 small stars stacked vertically on hoist
    for i in range(6):
        sy = h * (0.14 + i * 0.144)
        d.polygon(star_poly(w * 0.11, sy, h * 0.055), fill=gold)
    # 1 large central star
    d.polygon(star_poly(w * 0.55, h * 0.50, h * 0.25), fill=gold)


def flag_drc_1997(d, w, h):
    _draw_drc_stars(d, w, h, (0, 43, 127))


def flag_drc_2003(d, w, h):
    _draw_drc_stars(d, w, h, (0, 127, 255))


def flag_lesotho_1987(d, w, h):
    # 1987-2006: Diagonal white (top-left), blue diagonal stripe, green (bottom-right) + brown shield
    d.rectangle([0, 0, w, h], fill=(250, 250, 250))
    d.polygon([(0, h), (w, 0), (w, h)], fill=(0, 149, 67))
    bw = int(h * 0.13)
    d.polygon([(0, h - bw), (w - bw, 0), (w, 0), (w, bw), (bw, h), (0, h)], fill=(0, 32, 159))
    # Brown Basotho shield & crossed spear/club in upper-left canton
    cx, cy = w * 0.21, h * 0.28
    brown = (128, 72, 28)
    d.line([(cx - w * 0.09, cy + h * 0.16), (cx + w * 0.09, cy - h * 0.16)], fill=brown, width=max(3, int(w * 0.012)))
    d.line([(cx - w * 0.09, cy - h * 0.16), (cx + w * 0.09, cy + h * 0.16)], fill=brown, width=max(3, int(w * 0.012)))
    d.ellipse([cx - w * 0.065, cy - h * 0.13, cx + w * 0.065, cy + h * 0.13], fill=brown)
    d.ellipse([cx - w * 0.03, cy - h * 0.06, cx + w * 0.03, cy + h * 0.06], fill=(250, 250, 250))


def flag_venezuela_1954(d, w, h):
    # 1954-2006: Yellow-Blue-Red tricolor with arc of 7 white stars
    b = h // 3
    d.rectangle([0, 0, w, b], fill=(255, 204, 0))
    d.rectangle([0, b, w, 2 * b], fill=(0, 36, 125))
    d.rectangle([0, 2 * b, w, h], fill=(207, 20, 43))
    cx, cy = w * 0.50, h * 0.67
    r_arc = h * 0.26
    r_st = h * 0.042
    for i in range(7):
        ang = math.radians(-150.0 + i * (120.0 / 6.0))
        d.polygon(star_poly(cx + r_arc * math.cos(ang), cy + r_arc * math.sin(ang), r_st), fill=(250, 250, 250))


def flag_honduras_1949(d, w, h):
    # 1949-2022: Dark navy blue stripes & 5 stars (pre-turquoise)
    b = h // 3
    navy = (0, 40, 104)
    d.rectangle([0, 0, w, b], fill=navy)
    d.rectangle([0, b, w, 2 * b], fill=(250, 250, 250))
    d.rectangle([0, 2 * b, w, h], fill=navy)
    r_st = h * 0.055
    for fx, fy in [(0.36, 0.41), (0.36, 0.59), (0.50, 0.50), (0.64, 0.41), (0.64, 0.59)]:
        d.polygon(star_poly(w * fx, h * fy, r_st), fill=navy)


def flag_syria_1980(d, w, h):
    # 1980-2024: Red-White-Black + 2 green stars
    b = h // 3
    d.rectangle([0, 0, w, b], fill=(206, 17, 38))
    d.rectangle([0, b, w, 2 * b], fill=(250, 250, 250))
    d.rectangle([0, 2 * b, w, h], fill=(12, 12, 15))
    r_st = b * 0.34
    for fx in (0.33, 0.67):
        d.polygon(star_poly(w * fx, h * 0.50, r_st), fill=(0, 122, 61))


def flag_syria_2025(d, w, h):
    # Dec 2024 / 2025+: Green-White-Black + 3 red stars
    b = h // 3
    d.rectangle([0, 0, w, b], fill=(0, 122, 61))
    d.rectangle([0, b, w, 2 * b], fill=(250, 250, 250))
    d.rectangle([0, 2 * b, w, h], fill=(12, 12, 15))
    r_st = b * 0.34
    for fx in (0.26, 0.50, 0.74):
        d.polygon(star_poly(w * fx, h * 0.50, r_st), fill=(206, 17, 38))


def flag_comoros_1996(d, w, h):
    # 1996-2001: Solid green with white crescent + 4 white stars
    d.rectangle([0, 0, w, h], fill=(0, 150, 57))
    cx, cy = w * 0.48, h * 0.50
    r_out = h * 0.28
    d.ellipse([cx - r_out, cy - r_out, cx + r_out, cy + r_out], fill=(250, 250, 250))
    r_in = h * 0.25
    d.ellipse([cx + h * 0.08 - r_in, cy - r_in, cx + h * 0.08 + r_in, cy + r_in], fill=(0, 150, 57))
    for i in range(4):
        sy = cy + (-0.15 + i * 0.10) * h
        d.polygon(star_poly(cx + h * 0.11, sy, h * 0.042), fill=(250, 250, 250))


def flag_malawi_2010(d, w, h):
    # 2010-2012: Red-Black-Green horizontal tricolor with full centered white sun
    b = h // 3
    d.rectangle([0, 0, w, b], fill=(206, 17, 38))
    d.rectangle([0, b, w, 2 * b], fill=(12, 12, 15))
    d.rectangle([0, 2 * b, w, h], fill=(51, 158, 53))
    cx, cy = w * 0.50, h * 0.50
    r_core = h * 0.14
    r_ray = h * 0.24
    for i in range(36):
        ang = math.radians(i * 10.0)
        d.line([(cx, cy), (cx + r_ray * math.cos(ang), cy + r_ray * math.sin(ang))], fill=(250, 250, 250), width=max(3, int(w * 0.008)))
    d.ellipse([cx - r_core, cy - r_core, cx + r_core, cy + r_core], fill=(250, 250, 250))


def flag_afghanistan_1992(d, w, h):
    # 1992-2001: Green-White-Black horizontal tricolor with golden state emblem in center
    b = h // 3
    d.rectangle([0, 0, w, b], fill=(0, 122, 61))
    d.rectangle([0, b, w, 2 * b], fill=(250, 250, 250))
    d.rectangle([0, 2 * b, w, h], fill=(12, 12, 15))
    cx, cy = w * 0.50, h * 0.50
    r = h * 0.22
    gold = (212, 175, 55)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=gold, width=max(4, int(w * 0.015)))
    d.rectangle([cx - r * 0.45, cy - r * 0.35, cx + r * 0.45, cy + r * 0.40], fill=gold)
    d.ellipse([cx - r * 0.30, cy - r * 0.55, cx + r * 0.30, cy - r * 0.10], fill=gold)


FLAG_SPECS = [
    # (uid, name, stages: list of (from_yr, to_yr, key_or_MODERN, draw_fn_or_None))
    (770,    "Georgia",             [(1900, 2003, "geo_1990_2003", flag_georgia_1990),
                                     (2004, 9999, "MODERN", None)]),
    (802,    "Serbia & Montenegro", [(1900, 2005, "scg_1992_2006", flag_scg_1992),
                                     (2006, 9999, "MODERN", None)]),
    (28,     "Libya",               [(1900, 2010, "lby_1977_2010", flag_libya_1977),
                                     (2011, 9999, "MODERN", None)]),
    (127,    "Myanmar",             [(1900, 2009, "mya_1974_2009", flag_myanmar_1974),
                                     (2010, 9999, "MODERN", None)]),
    (32,     "Mauritania",          [(1900, 2016, "mtn_1959_2016", flag_mauritania_1959),
                                     (2017, 9999, "MODERN", None)]),
    (115,    "Iraq",                [(1900, 2003, "irq_1991_2003", flag_iraq_1991),
                                     (2004, 2007, "irq_2004_2007", flag_iraq_2004),
                                     (2008, 9999, "MODERN", None)]),
    (39,     "Rwanda",              [(1900, 2001, "rwa_1962_2001", flag_rwanda_1962),
                                     (2002, 9999, "MODERN", None)]),
    (53,     "DR Congo",            [(1900, 2002, "cod_1997_2002", flag_drc_1997),
                                     (2003, 2005, "cod_2003_2005", flag_drc_2003),
                                     (2006, 9999, "MODERN", None)]),
    (26,     "Lesotho",             [(1900, 2005, "les_1987_2005", flag_lesotho_1987),
                                     (2006, 9999, "MODERN", None)]),
    (1658,   "Venezuela",           [(1900, 2005, "ven_1954_2005", flag_venezuela_1954),
                                     (2006, 9999, "MODERN", None)]),
    (376,    "Honduras",            [(1900, 2021, "hon_1949_2021", flag_honduras_1949),
                                     (2022, 9999, "MODERN", None)]),
    (137,    "Syria",               [(1900, 2024, "syr_1980_2024", flag_syria_1980),
                                     (2025, 9999, "syr_2025_plus", flag_syria_2025)]),
    (919586, "Comoros",             [(1900, 2001, "com_1996_2001", flag_comoros_1996),
                                     (2002, 9999, "MODERN", None)]),
    (30,     "Malawi",              [(1900, 2009, "MODERN", None),
                                     (2010, 2011, "mwi_2010_2011", flag_malawi_2010),
                                     (2012, 9999, "MODERN", None)]),
    (106,    "Afghanistan",         [(1900, 2001, "afg_1992_2001", flag_afghanistan_1992),
                                     (2002, 9999, "MODERN", None)]),
]


# =============================================================================
# 2. Helpers for Indexing Local Retro Packs & Generating Crisp Small Icons
# =============================================================================

def index_config_logos(root: Path, skip_subpaths=()):
    """Returns dict[(cat, uid, slot)] -> Path."""
    out = {}
    if not root or not root.is_dir():
        return out
    pat = re.compile(
        r'from="([^"]+)"\s+to="graphics/pictures/(club|comp|nation)/(\d+)/(logo|icon|flag|fed_icon)"',
        re.I,
    )
    skip_low = tuple(s.lower().replace("/", os.sep) for s in skip_subpaths)
    for dp, dns, fns in os.walk(root):
        rel_dp = os.path.relpath(dp, root).lower()
        if any(rel_dp.startswith(sk) for sk in skip_low):
            dns[:] = []
            continue
        cfg_name = next((f for f in fns if f.lower() == "config.xml"), None)
        if not cfg_name:
            continue
        txt = (Path(dp) / cfg_name).read_text(encoding="utf-8", errors="replace")
        for m in pat.finditer(txt):
            frm, cat, uid, slot = m.group(1), m.group(2).lower(), int(m.group(3)), m.group(4).lower()
            if frm.upper() == "FILENAME":
                continue
            cand = Path(dp) / (frm.replace("/", os.sep) + ".png")
            if cand.is_file():
                out[(cat, uid, slot)] = cand
    return out


def normalize_logo_png(src_rgba: Image.Image, canvas_size: int, inner_size: int, dst_path: Path):
    """Trim transparent margins, fit proportionally into inner_size (never upscaling),
    center on a canvas_size x canvas_size transparent RGBA canvas, and save as a clean
    3-chunk PNG (IHDR + IDAT + IEND, stripping any Adobe XMP iTXt/pHYs/cHRM bloat)."""
    im = src_rgba
    bbox = im.getbbox()
    if bbox:
        im = im.crop(bbox)
    w, h = im.size
    if w > 0 and h > 0:
        scale = min(1.0, inner_size / float(w), inner_size / float(h))
        nw = max(1, int(round(w * scale)))
        nh = max(1, int(round(h * scale)))
        if (nw, nh) != (w, h):
            im = im.resize((nw, nh), Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", (canvas_size, canvas_size), (0, 0, 0, 0))
    canvas.paste(im, ((canvas_size - im.width) // 2, (canvas_size - im.height) // 2), im)
    dst_path.parent.mkdir(parents=True, exist_ok=True)
    canvas.save(dst_path, format="PNG", optimize=True)


def copy_logo_pair(src_normal: Path, src_small: Path | None, dst_normal: Path, dst_small: Path):
    # Derive BOTH normal (54x54 canvas, content <= 50x50 -> 2px clean margin matching modern
    # Megapack 200x200 logos after Module 6 54x54 auto-scaling) AND small (20x20 canvas,
    # content <= 18x18 -> 1px clean margin) directly from the verified retro src_normal.
    # This eliminates top/bottom header clipping, fixes mismatched modern icons in 1999_00/small/,
    # and strips all 15 KB Adobe XMP iTXt/pHYs/cHRM chunks for fast, clean FM 2006 libpng decoding.
    _ = src_small
    with Image.open(src_normal) as raw:
        src_rgba = raw.convert("RGBA")
    normalize_logo_png(src_rgba, 54, 50, dst_normal)
    normalize_logo_png(src_rgba, 20, 18, dst_small)


def file_sha12(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()[:12]


def write_fm_config_xml(xml_path: Path, mappings: list[tuple[str, str]]):
    lines = [
        "<record>",
        '    <boolean id="preload" value="false"/>',
        '    <boolean id="amap" value="false"/>',
        '    <list id="maps">',
    ]
    for frm, to in sorted(mappings, key=lambda x: x[0]):
        lines.append(f'        <record from="{frm}" to="{to}"/>')
    lines.extend(["    </list>", "</record>", ""])
    xml_path.parent.mkdir(parents=True, exist_ok=True)
    xml_path.write_text("\n".join(lines), encoding="utf-8")


# =============================================================================
# 3. Main Builder
# =============================================================================

def main():
    ap = argparse.ArgumentParser(description="Build Dynamic Era Graphics starter pack (CC0).")
    ap.add_argument("--game-dir", required=True, help="Target FM2006sg game directory")
    ap.add_argument("--stock-logos-dir", default="", help="Optional stock FM 2006 (2005/06) logos directory")
    ap.add_argument("--retro99-logos-dir", default="", help="Optional 1999/00 retro logos directory")
    ap.add_argument("--out-dir", default="", help="Override output directory (default: <game-dir>/data/graphics/era_overrides)")
    args = ap.parse_args()

    game_dir = Path(args.game_dir)
    out_dir = Path(args.out_dir) if args.out_dir else (game_dir / "data" / "graphics" / "era_overrides")
    retro99_dir = Path(args.retro99_logos_dir) if args.retro99_logos_dir else (game_dir / "data" / "graphics_eras" / "1999_00" / "logos")
    stock05_dir = Path(args.stock_logos_dir) if args.stock_logos_dir else None

    # Create clean 4-category scaffold for all 4 standard eras + flags + custom
    for era in ("era_1999", "era_2005", "era_2008", "era_2013"):
        for cat_sub in ("logos", "flags", "players", "kits"):
            (out_dir / era / cat_sub).mkdir(parents=True, exist_ok=True)
    for sub in ("flags/large", "flags/small", "custom/clubs/normal", "custom/clubs/small",
                "custom/comps/normal", "custom/comps/small", "custom/feds/normal", "custom/feds/small"):
        (out_dir / sub).mkdir(parents=True, exist_ok=True)

    ini_lines = [
        "; =============================================================================",
        "; Dynamic Era Graphics (Module 54) - User Configuration & Year-Transition Rules",
        "; =============================================================================",
        "; EN - QUICK GUIDE (no DLL rebuild needed - edit this file & restart FM 2006):",
        ";   1) [EraCutoffs] sets the last season year each drop-in folder (era_YYYY/)",
        ";      stays active before switching to the next era (or modern Megapack).",
        ";      Example: era_2005_until=2007 -> era_2005/ applies in 2005-2007, then stops.",
        ";   2) [Rules] overrides any single UID with exact transition years (1 line each!):",
        ";        category,uid,slot,from_year,to_year,rel_path",
        ";        category : club | comp | nation_flag | nation_fed | person | kit",
        ";        uid      : FM numeric Unique ID",
        ";        slot     : * (all) | logo | icon | flag | fed_icon | portrait | home | away | third",
        ";        years    : inclusive season start years (auto-rollover on July 1, zero cache stick!)",
        ";        rel_path : path under data/graphics/era_overrides/ (without .png), OR",
        ";                   MODERN to stop Tier 2 fallback and use your modern Megapack.",
        ";      1-line examples:",
        ";        club,679,*,1900,2015,custom/clubs/679_pre2016       ; Man City retro crest until 2015/16",
        ";        club,679,*,2016,9999,MODERN                         ; modern crest from 2016/17+",
        ";        comp,11,*,1900,2015,custom/comps/11_pre2016         ; Premier League shield until 2015/16",
        ";        nation_flag,770,*,1900,2003,flags/geo_1990_2003     ; Georgia old flag until 2003/04",
        ";        kit,679,*,1999,2007,custom/kits/679_classic         ; loads _home, _away, _third PNGs",
        ";        kit,679,home,2008,2015,custom/kits/679_08_home      ; single home kit slot only",
        ";        person,7458500,portrait,1999,2006,custom/players/7458500_young ; young player face",
        ";",
        "; RU - КРАТКАЯ ИНСТРУКЦИЯ (без пересборки DLL - правка файла и перезапуск игры):",
        ";   1) Секция [EraCutoffs] задает последний сезон (год поворота), до которого",
        ";      действует каждая общая папка эпохи (era_YYYY/). После этого года движок",
        ";      переходит к следующей эпохе или современному мегапаку.",
        ";      Пример: era_2005_until=2007 -> папка era_2005/ работает в 2005-2007 гг.",
        ";   2) Секция [Rules] (высший приоритет) позволяет в 1 строку задать свой год",
        ";      поворота для любого клуба, турнира, флага, формы (kit) или лица (person):",
        ";        категория,uid,слот,от_года,до_года,путь_без_png (или MODERN)",
        ";      Переключение происходит автоматически 1 июля каждого сезона, а в таблицах",
        ";      истории (Карьера игрока / История турниров) логотипы берутся по году строки!",
        ";      Примеры (в 1 строку, расскомментируйте и положите PNG в нужную папку):",
        ";        club,1895,*,1900,2006,custom/clubs/1895_old         ; старый герб клуба до 2006/07",
        ";        club,1895,*,2007,9999,MODERN                        ; новый герб с 2007/08+",
        ";        comp,11,*,1900,2015,custom/comps/11_pre2016         ; старый логотип лиги до 2015/16",
        ";        nation_flag,137,*,2025,9999,flags/syr_2025_plus     ; новый флаг страны с 2025+",
        ";        kit,679,*,1999,2007,custom/kits/679_classic         ; формы _home/_away/_third",
        ";        person,7458500,portrait,1999,2006,custom/players/7458500_young ; молодое фото игрока",
        "; =============================================================================",
        "",
        "[EraCutoffs]",
        "; Last inclusive season start year for each Tier 2 era_YYYY/ drop-in folder:",
        "; Последний включительный год сезона для каждой папки эпохи era_YYYY/:",
        "era_1999_until=2004",
        "era_2005_until=2007",
        "era_2008_until=2012",
        "era_2013_until=2019",
        "",
        "[Rules]",
        "",
        "# --- 1. HISTORICAL NATIONAL FLAGS (1999-2026+) ---",
    ]

    # Step A: Render all historically accurate flags (large 300x189 + small 18x11)
    flags_rendered = 0
    for uid, name, stages in FLAG_SPECS:
        ini_lines.append(f"# {name} (UID {uid})")
        for fy, ty, key, draw_fn in stages:
            if key == "MODERN":
                ini_lines.append(f"nation_flag,{uid},*,{fy},{ty},MODERN")
            else:
                large_im, small_im = draw_flag_canvas(draw_fn)
                large_im.save(out_dir / "flags" / "large" / f"{key}.png")
                small_im.save(out_dir / "flags" / "small" / f"{key}.png")
                ini_lines.append(f"nation_flag,{uid},*,{fy},{ty},flags/{key}")
                flags_rendered += 1

    # Step B: Index local retro logo packs
    idx99 = {}
    if retro99_dir.is_dir():
        for sub in (
            r"Europe\England", r"Europe\Italy", r"Europe\Spain", r"Europe\France",
            r"Europe\Germany", r"Europe\Ukraine", r"Europe\Holland", r"Europe\Netherlands",
            r"Europe\Portugal", r"Europe\Scotland", r"Others\International Competitions",
            r"Others\Internationals Competitions", r"Others\Federations",
        ):
            idx99.update(index_config_logos(retro99_dir / sub))

    # Exclude modern 2024/25 additions inside Downloads stock logos (Europe\Germany & Europe\Ukraine)
    idx05 = index_config_logos(stock05_dir, skip_subpaths=("Europe",)) if (stock05_dir and stock05_dir.is_dir()) else {}

    # Step B1: SCG / FSJ Federation Crest (UID 802, 1900..2005 -> 2006+ FSS modern)
    feds_wired = 0
    fsj_norm = idx99.get(("nation", 802, "logo"))
    fsj_sml = idx99.get(("nation", 802, "fed_icon")) or idx99.get(("nation", 802, "icon"))
    if fsj_norm and fsj_norm.is_file():
        copy_logo_pair(
            fsj_norm, fsj_sml,
            out_dir / "custom" / "feds" / "normal" / "802_fsj_1992_2005.png",
            out_dir / "custom" / "feds" / "small" / "802_fsj_1992_2005.png",
        )
        ini_lines.extend([
            "",
            "# --- 2. HISTORICAL NATIONAL FEDERATION CRESTS ---",
            "# FR Yugoslavia / Serbia & Montenegro FSJ (1992-2006) -> Serbia FSS (2006+)",
            "nation_fed,802,*,1900,2005,custom/feds/802_fsj_1992_2005",
            "nation_fed,802,*,2006,9999,MODERN",
        ])
        feds_wired += 1

    # Step C: Priority Clubs (visually verified distinct authentic retro crests ONLY!)
    club_specs = [
        (602,  "Arsenal",         [(1900, 2001, "99", "602_pre2002"), (2002, 9999, "MODERN", "")]),
        (603,  "Aston Villa",     [(1900, 2006, "99", "603_pre2007"), (2007, 9999, "MODERN", "")]),
        (630,  "Chelsea",         [(1900, 2004, "99", "630_pre2005"), (2005, 9999, "MODERN", "")]),
        (728,  "Tottenham",       [(1900, 2005, "99", "728_pre2006"), (2006, 9999, "MODERN", "")]),
        (676,  "Liverpool",       [(1900, 2011, "99", "676_pre2012"), (2012, 9999, "MODERN", "")]),
        (868,  "PSG",             [(1900, 2012, "99", "868_pre2013"), (2013, 9999, "MODERN", "")]),
        (650,  "Everton",         [(1900, 2013, "99", "650_pre2014"), (2014, 9999, "MODERN", "")]),
        (679,  "Man City",        [(1900, 2015, "99", "679_pre2016"), (2016, 9999, "MODERN", "")]),
        (735,  "West Ham",        [(1900, 2015, "99", "735_pre2016"), (2016, 9999, "MODERN", "")]),
        (1139, "Juventus",        [(1900, 2016, "99", "1139_pre2017"), (2017, 9999, "MODERN", "")]),
        (1687, "Atletico Madrid", [(1900, 2016, "99", "1687_classic"),
                                   (2017, 2023, "MODERN", ""),
                                   (2024, 9999, "99", "1687_classic")]),
        (1135, "Inter Milan",     [(1900, 2020, "99", "1135_pre2021"), (2021, 9999, "MODERN", "")]),
    ]

    ini_lines.extend(["", "# --- 3. PRIORITY CLUB REBRANDS (EXACT MULTI-STAGE YEAR TRANSITIONS) ---"])
    clubs_tier1 = 0
    for uid, name, stages in club_specs:
        copied_any = False
        stage_lines = []
        for fy, ty, src_tag, stem in stages:
            if src_tag == "MODERN":
                stage_lines.append(f"club,{uid},*,{fy},{ty},MODERN")
                continue
            src_idx = idx99 if src_tag == "99" else idx05
            sn = src_idx.get(("club", uid, "logo"))
            ss = src_idx.get(("club", uid, "icon"))
            if sn and sn.is_file():
                copy_logo_pair(
                    sn, ss,
                    out_dir / "custom" / "clubs" / "normal" / f"{stem}.png",
                    out_dir / "custom" / "clubs" / "small" / f"{stem}.png",
                )
                stage_lines.append(f"club,{uid},*,{fy},{ty},custom/clubs/{stem}")
                copied_any = True
        if copied_any:
            ini_lines.append(f"# {name} (UID {uid})")
            ini_lines.extend(stage_lines)
            clubs_tier1 += 1

    # Document optional drop-in templates for clubs without local retro PNGs (zero fake placeholders!)
    ini_lines.extend([
        "# Optional drop-in templates (uncomment after placing authentic retro PNGs in custom/clubs/normal & small):",
        "# club,1895,*,1900,2006,custom/clubs/1895_shakhtar_round",
        "# club,1895,*,2007,9999,MODERN",
        "# club,1885,*,1900,2010,custom/clubs/1885_dynamo_kyiv_round",
        "# club,1885,*,2011,9999,MODERN",
    ])

    # Step D: Priority Competitions & Leagues (incl. 3-stage La Liga & Championship!)
    comp_specs = [
        (11,      "Premier League",          [(1900, 2015, "99", "11_pre2016"), (2016, 9999, "MODERN", "")]),
        (12,      "English Championship",    [(1900, 2003, "99", "12_pre2004"),
                                              (2004, 2015, "05", "12_2004_2015"),
                                              (2016, 9999, "MODERN", "")]),
        (1301394, "UEFA Champions League",   [(1900, 2011, "99", "1301394_pre2012"), (2012, 9999, "MODERN", "")]),
        (1301396, "UEFA Cup -> Europa League", [(1900, 2008, "99", "1301396_uefa_cup"), (2009, 9999, "MODERN", "")]),
        (1301398, "Intertoto -> UECL",       [(1900, 2008, "99", "1301398_intertoto"), (2009, 9999, "MODERN", "")]),
        (32,      "Serie A",                 [(1900, 2018, "99", "32_pre2019"), (2019, 9999, "MODERN", "")]),
        (67,      "La Liga",                 [(1900, 2004, "99", "67_pre2005"),
                                              (2005, 2022, "05", "67_2005_2022_lfp"),
                                              (2023, 9999, "MODERN", "")]),
        (16,      "Ligue 1",                 [(1900, 2019, "99", "16_pre2020"), (2020, 9999, "MODERN", "")]),
        (22,      "Bundesliga",              [(1900, 2002, "99", "22_pre2003"), (2003, 9999, "MODERN", "")]),
        (5314301, "Ukrainian Premier League", [(1900, 2007, "99", "5314301_vyshcha_liha"), (2008, 9999, "MODERN", "")]),
    ]

    ini_lines.extend(["", "# --- 4. PRIORITY COMPETITIONS & LEAGUES (EXACT MULTI-STAGE REBRANDS) ---"])
    comps_tier1 = 0
    for uid, name, stages in comp_specs:
        copied_any = False
        stage_lines = []
        for fy, ty, src_tag, stem in stages:
            if src_tag == "MODERN":
                stage_lines.append(f"comp,{uid},*,{fy},{ty},MODERN")
                continue
            src_idx = idx99 if src_tag == "99" else idx05
            sn = src_idx.get(("comp", uid, "logo"))
            ss = src_idx.get(("comp", uid, "icon"))
            if sn and sn.is_file():
                copy_logo_pair(
                    sn, ss,
                    out_dir / "custom" / "comps" / "normal" / f"{stem}.png",
                    out_dir / "custom" / "comps" / "small" / f"{stem}.png",
                )
                stage_lines.append(f"comp,{uid},*,{fy},{ty},custom/comps/{stem}")
                copied_any = True
        if copied_any:
            ini_lines.append(f"# {name} (UID {uid})")
            ini_lines.extend(stage_lines)
            comps_tier1 += 1

    ini_lines.extend([
        "",
        "# --- 5. OPTIONAL PLAYER PORTRAITS (players/) & TEAM KITS (kits/) EXAMPLES ---",
        "# Uncomment & place PNGs to switch individual player faces or team kits by exact year:",
        "# person,7458500,portrait,1999,2006,custom/players/7458500_young",
        "# person,7458500,portrait,2007,9999,MODERN",
        "# kit,679,*,1999,2007,custom/kits/679_classic   ; auto-loads _home, _away, _third",
        "# kit,679,*,2008,9999,MODERN",
        "",
    ])

    (out_dir / "era_graphics.ini").write_text("\n".join(ini_lines), encoding="utf-8")

    # Step E: Populate Tier 2 era_2005/ from ALL authentic stock FM 2006 (2005/06) clubs & comps!
    e2005_clubs_norm = out_dir / "era_2005" / "logos" / "clubs" / "normal"
    e2005_clubs_sml  = out_dir / "era_2005" / "logos" / "clubs" / "small"
    e2005_comps_norm = out_dir / "era_2005" / "logos" / "comps" / "normal"
    e2005_comps_sml  = out_dir / "era_2005" / "logos" / "comps" / "small"

    c05_n_maps, c05_s_maps = [], []
    k05_n_maps, k05_s_maps = [], []
    era2005_clubs = 0
    era2005_comps = 0

    for (cat, uid, slot), src_p in sorted(idx05.items()):
        if slot != "logo":
            continue
        if cat == "club":
            copy_logo_pair(src_p, idx05.get(("club", uid, "icon")),
                           e2005_clubs_norm / f"{uid}.png",
                           e2005_clubs_sml / f"{uid}.png")
            c05_n_maps.append((str(uid), f"graphics/pictures/club/{uid}/logo"))
            c05_s_maps.append((str(uid), f"graphics/pictures/club/{uid}/icon"))
            era2005_clubs += 1
        elif cat == "comp":
            copy_logo_pair(src_p, idx05.get(("comp", uid, "icon")),
                           e2005_comps_norm / f"{uid}.png",
                           e2005_comps_sml / f"{uid}.png")
            k05_n_maps.append((str(uid), f"graphics/pictures/comp/{uid}/logo"))
            k05_s_maps.append((str(uid), f"graphics/pictures/comp/{uid}/icon"))
            era2005_comps += 1

    if c05_n_maps:
        write_fm_config_xml(e2005_clubs_norm / "config.xml", c05_n_maps)
        write_fm_config_xml(e2005_clubs_sml / "config.xml", c05_s_maps)
    if k05_n_maps:
        write_fm_config_xml(e2005_comps_norm / "config.xml", k05_n_maps)
        write_fm_config_xml(e2005_comps_sml / "config.xml", k05_s_maps)

    # Step F: Write clear user guide (README_HOW_TO_ADD_PACKS.txt)
    readme = """=============================================================================
Dynamic Era Graphics (Module 54) — How to Add Retro Packs & Year Rules
=============================================================================
No DLL recompilation is required! Toggle on/off in fm2006_speedup.ini:
  [MultiEra]
  dynamic_era_graphics=1    ; set 0 (or env FM2006_NO_DYNAMIC_ERA_GRAPHICS=1) to disable

All 4 graphics categories are supported dynamically by current in-game season year
(automatically rolling over on July 1 with zero Reload Skin and zero GDI leaks):
  1. logos/   - Club crests, Competition/League logos, National Federation crests
  2. flags/   - National flags (large 300x189 + small 18x11)
  3. players/ - Player & staff portraits (facepacks)
  4. kits/    - Club & national team 2D kits (home, away, third)

-----------------------------------------------------------------------------
TIER 1 (Highest Priority): era_graphics.ini
-----------------------------------------------------------------------------
Add exact per-UID transition years (multi-stage transitions fully supported):
  category,uid,slot,from_year,to_year,rel_path

Examples:
  nation_flag,770,*,1900,2003,flags/geo_1990_2003
  nation_flag,770,*,2004,9999,MODERN
  club,679,*,1900,2015,custom/clubs/679_pre2016
  club,679,*,2016,9999,MODERN
  person,7458500,portrait,1999,2006,custom/players/7458500_young
  person,7458500,portrait,2007,9999,MODERN
  kit,679,*,1999,2015,custom/kits/679_eagle
  kit,679,*,2016,9999,MODERN

Keyword MODERN explicitly stops Tier 2 era-folder fallback and lets your
base game graphics / external Graphics Megapack display for those years.

-----------------------------------------------------------------------------
TIER 2 (Drop-In Era Packs): era_1999/, era_2005/, era_2008/, era_2013/
-----------------------------------------------------------------------------
You can drop ANY external retro pack straight into era_YYYY/ (you can even add
new folders like era_2002/ or era_2010/ — the engine discovers them automatically!):

  era_YYYY/logos/    -> standard config.xml OR clubs/normal/<uid>.png + clubs/small/<uid>.png
                        + comps/normal/<uid>.png + comps/small/<uid>.png
  era_YYYY/flags/    -> standard config.xml OR large/<uid>.png + small/<uid>.png
  era_YYYY/players/  -> standard config.xml OR direct <uid>.png OR chunked part_001/<uid>.png
  era_YYYY/kits/     -> standard config.xml OR <uid>_home.png / <uid>_away.png / <uid>_third.png
                        (or kits/home/<uid>.png, kits/away/<uid>.png, kits/third/<uid>.png)

FM 2006's startup scanner automatically ignores era_overrides/ so standard
config.xml files inside era_YYYY/ NEVER trigger the vanilla 50/50 map collision bug.
If a UID has no retro file for the current year, the engine automatically falls
back to the nearest suitable era pack and then cleanly to your base / Megapack.
"""
    (out_dir / "README_HOW_TO_ADD_PACKS.txt").write_text(readme, encoding="utf-8")

    print(f"OUT_DIR={out_dir}")
    print(f"FLAGS_NATIONS={len(FLAG_SPECS)} FLAGS_RENDERED={flags_rendered} FEDS={feds_wired}")
    print(f"TIER1_CLUBS={clubs_tier1} TIER1_COMPS={comps_tier1}")
    print(f"TIER2_ERA2005_CLUBS={era2005_clubs} TIER2_ERA2005_COMPS={era2005_comps}")


if __name__ == "__main__":
    main()
