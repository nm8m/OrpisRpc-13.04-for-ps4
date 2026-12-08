#!/usr/bin/env python3
"""gen_brand.py - draw the package artwork for this copy of the app.

Everything the console shows is generated here instead of being hand-drawn, so
the look can be changed in one place and rebuilt:

    installer/sce_sys/icon0.png   512x512   home-screen icon
    installer/sce_sys/pic1.png    1920x1080 background behind the icon
    installer/assets/logo.png     1024x1024 in-app header logo (transparent)

The build converts logo.png to a 32-bit BMP (scripts/gfx2bmp.py); icon0 and
pic1 are packaged as PNG because the system reads those directly.

    python3 scripts/gen_brand.py [--name G7eem] [--tagline "Discord presence for PS4"]

Requires Pillow. No console access, no network.
"""
import argparse
import os
import sys

try:
    from PIL import Image, ImageDraw, ImageFilter, ImageFont
except ImportError:
    sys.exit("Pillow is required: pip install Pillow")

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# PlayStation-adjacent palette, kept to four colours so the card and the package
# read as one thing.
NAVY_TOP = (6, 14, 24)
NAVY_BOT = (14, 42, 74)
BLUE = (0, 112, 209)
BLUE_LIGHT = (0, 166, 255)
WHITE = (245, 249, 255)
MUTED = (150, 180, 210)

FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
FONT_REG = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"


def font(path, size):
    try:
        return ImageFont.truetype(path, size)
    except OSError:
        return ImageFont.load_default()


def gradient(size, top, bot):
    w, h = size
    img = Image.new("RGB", (1, h))
    px = img.load()
    for y in range(h):
        t = y / max(1, h - 1)
        px[0, y] = (
            int(top[0] + (bot[0] - top[0]) * t),
            int(top[1] + (bot[1] - top[1]) * t),
            int(top[2] + (bot[2] - top[2]) * t),
        )
    return img.resize((w, h), Image.BILINEAR)


def glow(size, centre, radius, colour):
    """Soft radial light, drawn small and blurred up: cheap and smooth."""
    w, h = size
    small = (w // 8, h // 8)
    layer = Image.new("RGB", small, (0, 0, 0))
    d = ImageDraw.Draw(layer)
    cx, cy = centre[0] // 8, centre[1] // 8
    r = radius // 8
    for i in range(r, 0, -1):
        t = i / max(1, r)
        f = (1.0 - t) ** 2
        d.ellipse([cx - i, cy - i, cx + i, cy + i],
                  fill=(int(colour[0] * f), int(colour[1] * f), int(colour[2] * f)))
    return layer.filter(ImageFilter.GaussianBlur(6)).resize((w, h), Image.BILINEAR)


def add(base, layer, opacity=1.0):
    """Additive blend of an RGB layer onto an RGB base (ImageChops, no numpy)."""
    from PIL import ImageChops

    if opacity < 1.0:
        layer = layer.point(lambda v: int(v * opacity))
    return ImageChops.add(base, layer)


def shapes(draw, box, colour, width, alpha_layer=None):
    """The four PlayStation glyphs, as outlines, in a row."""
    x, y, s = box
    gap = s * 0.55
    # triangle
    draw.line([(x, y + s), (x + s / 2, y), (x + s, y + s), (x, y + s)],
              fill=colour, width=width, joint="curve")
    x += s + gap
    # circle
    draw.ellipse([x, y, x + s, y + s], outline=colour, width=width)
    x += s + gap
    # cross
    draw.line([(x, y), (x + s, y + s)], fill=colour, width=width)
    draw.line([(x + s, y), (x, y + s)], fill=colour, width=width)
    x += s + gap
    # square
    draw.rectangle([x, y, x + s, y + s], outline=colour, width=width)


def fit_text(draw, text, path, max_width, start, min_size=10):
    """Largest size of `text` that fits max_width."""
    size = start
    while size > min_size:
        f = font(path, size)
        if draw.textlength(text, font=f) <= max_width:
            return f
        size -= 2
    return font(path, min_size)


def rounded_mask(size, radius):
    m = Image.new("L", size, 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, size[0] - 1, size[1] - 1],
                                        radius=radius, fill=255)
    return m


def make_icon(name, path_out, size=512):
    bg = gradient((size, size), NAVY_TOP, (10, 30, 56))
    bg = add(bg, glow((size, size), (size // 2, int(size * 0.42)),
                      int(size * 0.55), (0, 70, 140)), 0.85)

    layer = Image.new("RGB", (size, size), (0, 0, 0))
    d = ImageDraw.Draw(layer)
    # Glyph strip along the bottom, quiet enough not to fight the wordmark.
    gs = int(size * 0.055)
    total = gs * 4 + gs * 0.55 * 3
    shapes(d, ((size - total) / 2, size * 0.775, gs), (28, 74, 128), max(2, size // 160))
    bg = add(bg, layer, 1.0)

    d = ImageDraw.Draw(bg)
    f = fit_text(d, name, FONT_BOLD, size * 0.80, int(size * 0.26))
    tw = d.textlength(name, font=f)
    th = f.size
    x = (size - tw) / 2
    y = size * 0.46 - th / 2
    # drop shadow, then the wordmark
    d.text((x + size * 0.012, y + size * 0.016), name, font=f, fill=(0, 0, 0))
    d.text((x, y), name, font=f, fill=WHITE)

    # Blue rule under the wordmark
    d.rectangle([size * 0.30, size * 0.60, size * 0.70, size * 0.60 + size * 0.012],
                fill=BLUE_LIGHT)

    small = font(FONT_REG, int(size * 0.062))
    sub = "PS4  -  DISCORD"
    sw = d.textlength(sub, font=small)
    d.text(((size - sw) / 2, size * 0.655), sub, font=small, fill=MUTED)

    # Opaque on purpose: the home screen draws icon0 full-bleed, so a
    # transparent rounded corner would show whatever is behind it.
    bg.save(path_out)
    return path_out


def make_pic1(name, tagline, path_out, w=1920, h=1080):
    bg = gradient((w, h), NAVY_TOP, (8, 26, 48))
    bg = add(bg, glow((w, h), (int(w * 0.78), int(h * 0.42)),
                      int(w * 0.42), (0, 66, 130)), 0.9)
    bg = add(bg, glow((w, h), (int(w * 0.12), int(h * 0.9)),
                      int(w * 0.30), (0, 40, 90)), 0.7)

    d = ImageDraw.Draw(bg)
    # Big, very faint glyph cluster on the right: texture, not a logo.
    faint = Image.new("RGB", (w, h), (0, 0, 0))
    fd = ImageDraw.Draw(faint)
    shapes(fd, (int(w * 0.60), int(h * 0.30), int(h * 0.115)), (26, 70, 122),
           max(3, h // 240))
    bg = add(bg, faint, 0.55)
    d = ImageDraw.Draw(bg)

    left = int(w * 0.085)
    f = fit_text(d, name, FONT_BOLD, int(w * 0.46), int(h * 0.20))
    d.text((left, int(h * 0.30)), name, font=f, fill=WHITE)

    tf = font(FONT_REG, int(h * 0.045))
    d.text((left, int(h * 0.30) + f.size + int(h * 0.03)), tagline, font=tf,
           fill=(170, 200, 228))

    # Rule
    d.rectangle([left, int(h * 0.615), left + int(w * 0.30), int(h * 0.615) + 6],
                fill=BLUE)

    lines = [
        "Real game names and cover art, straight off the console",
        "Presence you control: what shows, and how it reads",
        "No PC and no server - the payload runs on the PS4",
    ]
    bf = font(FONT_REG, int(h * 0.033))
    y = int(h * 0.665)
    for line in lines:
        d.rectangle([left, y + int(h * 0.008), left + 14, y + int(h * 0.022)],
                    fill=BLUE_LIGHT)
        d.text((left + 34, y), line, font=bf, fill=(206, 224, 240))
        y += int(h * 0.058)

    # Small honest credit, deliberately quiet.
    cf = font(FONT_REG, int(h * 0.019))
    credit = "built on orbisRPC by SirHumza and CyberMask367"
    d.text((left, h - int(h * 0.055)), credit, font=cf, fill=(96, 122, 150))

    bg.save(path_out)
    return path_out


def make_logo(name, path_out, size=1024):
    """Transparent header logo for the setup app (drawn at 200x200)."""
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    f = fit_text(d, name, FONT_BOLD, size * 0.96, int(size * 0.34))
    tw = d.textlength(name, font=f)
    d.text(((size - tw) / 2, size * 0.34 - f.size / 2), name, font=f, fill=WHITE)
    d.rectangle([size * 0.24, size * 0.50, size * 0.76, size * 0.525], fill=BLUE_LIGHT)
    small = font(FONT_REG, int(size * 0.095))
    sub = "PS4 - DISCORD"
    sw = d.textlength(sub, font=small)
    d.text(((size - sw) / 2, size * 0.565), sub, font=small, fill=(170, 200, 228))
    img.save(path_out)
    return path_out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--name", default="G7eem")
    ap.add_argument("--tagline", default="Discord presence, straight from the PS4")
    ap.add_argument("--out-dir", default=ROOT)
    a = ap.parse_args()

    sce = os.path.join(a.out_dir, "installer", "sce_sys")
    assets = os.path.join(a.out_dir, "installer", "assets")
    artwork = os.path.join(a.out_dir, "installer", "artwork")
    for p in (sce, assets, artwork):
        os.makedirs(p, exist_ok=True)

    for p in (
        make_icon(a.name, os.path.join(sce, "icon0.png")),
        make_pic1(a.name, a.tagline, os.path.join(sce, "pic1.png")),
        make_logo(a.name, os.path.join(assets, "logo.png")),
    ):
        print("wrote", os.path.relpath(p, a.out_dir))

    # artwork/logo.png is the same mark for the in-app artwork directory.
    src = Image.open(os.path.join(assets, "logo.png"))
    src.save(os.path.join(artwork, "logo.png"))
    print("wrote installer/artwork/logo.png")


if __name__ == "__main__":
    main()
