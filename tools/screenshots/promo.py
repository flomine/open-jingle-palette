#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Builds the presentation pictures (README, website, GitHub social preview).

Usage: promo.py DARK_CLEAN.png LIGHT_CLEAN.png OUTPUT_DIR [fr|es|pt]

The two inputs are the "overview-clean.png" pictures that openjp_screenshots writes when
OJP_SCREENSHOT_CLEAN=1 is set, rendered at twice the size (QT_SCALE_FACTOR=2), one with
OJP_SCREENSHOT_SCHEME=light. With "fr", "es" or "pt" the tagline is in French, Spanish or Portuguese and the files end with .fr.png, .es.png or .pt.png
(no social preview then). Needs Pillow.
"""
import sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

FONTS = "/usr/share/fonts/truetype/noto/NotoSans-%s.ttf"
THEMES = {
    "dark": ((13, 20, 32), (32, 62, 104), (242, 245, 249), (157, 180, 211)),
    "light": ((226, 235, 247), (176, 203, 238), (20, 32, 47), (59, 83, 111)),
}
TAGLINES = {"en": "Every sound, one touch away", "fr": "Chaque son à portée de doigt",
            "es": "Cada sonido, a un toque",
            "pt": "Cada som a um toque de distância"}


def background(size, c1, c2):
    width, height = size
    image = Image.new("RGB", size)
    draw = ImageDraw.Draw(image)
    for y in range(height):
        t = y / (height - 1)
        draw.line([(0, y), (width, y)], fill=tuple(int(c1[i] + (c2[i] - c1[i]) * t) for i in range(3)))
    glow = Image.new("L", size, 0)
    ImageDraw.Draw(glow).ellipse((width * 0.15, height * 0.25, width * 0.85, height * 1.05), fill=70)
    glow = glow.filter(ImageFilter.GaussianBlur(width / 12))
    bright = Image.new("RGB", size, tuple(min(255, int(c2[i] * 1.5 + 30)) for i in range(3)))
    return Image.composite(bright, image, glow)


def window(path, width, radius):
    app = Image.open(path).convert("RGB")
    height = int(app.height * width / app.width)
    app = app.resize((width, height), Image.LANCZOS)
    mask = Image.new("L", (width * 2, height * 2), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, width * 2 - 1, height * 2 - 1), radius * 2, fill=255)
    return app, mask.resize((width, height), Image.LANCZOS)


def place(canvas, app, mask, x, y, radius, strength, blur):
    shadow = Image.new("L", canvas.size, 0)
    ImageDraw.Draw(shadow).rounded_rectangle((x, y + blur // 1.3, x + app.width, y + app.height + blur // 1.3),
                                             radius, fill=strength)
    shadow = shadow.filter(ImageFilter.GaussianBlur(blur))
    canvas.paste(Image.new("RGB", canvas.size, (0, 0, 0)), (0, 0), shadow)
    canvas.paste(app, (x, y), mask)


def main():
    dark, light, out = sys.argv[1:4]
    lang = sys.argv[4] if len(sys.argv) > 4 else "en"
    suffix = "" if lang == "en" else "." + lang
    for name, source in (("dark", dark), ("light", light)):
        c1, c2, text, sub = THEMES[name]
        # The wide picture: title above the window.
        canvas = background((2560, 1600), c1, c2)
        app, mask = window(source, 1960, 26)
        place(canvas, app, mask, (2560 - app.width) // 2, 1600 - app.height - 90, 26, 150 if name == "dark" else 90, 46)
        draw = ImageDraw.Draw(canvas)
        title, small = ImageFont.truetype(FONTS % "Bold", 92), ImageFont.truetype(FONTS % "Regular", 40)
        for line, font, y, fill in (("Open Jingle Palette", title, 70, text), (TAGLINES[lang], small, 190, sub)):
            draw.text(((2560 - draw.textlength(line, font=font)) / 2, y), line, font=font, fill=fill)
        canvas.save(f"{out}/screenshot-{name}{suffix}.png", optimize=True)

    if lang != "en":
        return
    # The social preview of the repository (1280 x 640): the dark picture, text on the left.
    c1, c2, text, sub = THEMES["dark"]
    canvas = background((1280, 640), c1, c2)
    app, mask = window(dark, 820, 14)
    place(canvas, app, mask, 1280 - 820 + 120, (640 - app.height) // 2 + 30, 14, 160, 26)
    draw = ImageDraw.Draw(canvas)
    draw.text((64, 190), "Open Jingle\nPalette", font=ImageFont.truetype(FONTS % "Bold", 76), fill=text, spacing=6)
    draw.text((66, 375), "Instant jingle player\nfor radio and theatre", font=ImageFont.truetype(FONTS % "Regular", 30),
              fill=sub, spacing=8)
    canvas.save(f"{out}/social-preview.png", optimize=True)


main()
