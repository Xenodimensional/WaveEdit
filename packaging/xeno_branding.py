#!/usr/bin/env python3
"""Regenerate Xenodimensional Audio branding for WaveEdit.

Usage: python packaging/xeno_branding.py "<path to XA-Icon-256.png>" "<path to XA.ico>"
Writes logo-light.png / logo-dark.png (menu-bar wordmark, rendered at 3x so it
stays sharp when scaled), logo.ico (Windows exe/window icon) and logo.icns.
Requires Pillow. Text uses fonts/Inter-Regular.ttf (SIL OFL, shipped with the app).
"""
import pathlib, shutil, sys
from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
TEXT = "XENODIMENSIONAL AUDIO"
HEIGHT = 54          # 3x the upstream 18 px slot
TRACKING = 0.06      # letter spacing as a fraction of font size
FONT_SIZE = 40       # caps fill ~55% of the height so the text reads at menu-bar size
STROKE = 1           # thickens Inter Regular, which is too thin when scaled down


def wordmark(icon, colour):
    font = ImageFont.truetype(str(ROOT / "fonts" / "Inter-Regular.ttf"), FONT_SIZE)
    spacing = round(font.size * TRACKING)
    widths = [font.getlength(c) + STROKE * 2 for c in TEXT]
    text_w = int(sum(widths) + spacing * (len(TEXT) - 1))
    icon_img = icon.copy()
    icon_img.thumbnail((HEIGHT, HEIGHT), Image.LANCZOS)
    gap = 10
    out = Image.new("RGBA", (icon_img.width + gap + text_w + 2 * STROKE + 2, HEIGHT), (0, 0, 0, 0))
    out.alpha_composite(icon_img, (0, (HEIGHT - icon_img.height) // 2))
    draw = ImageDraw.Draw(out)
    ascent, descent = font.getmetrics()
    cap = font.getbbox("X")
    y = (HEIGHT - (cap[3] - cap[1])) / 2 - cap[1]
    x = icon_img.width + gap
    for c, w in zip(TEXT, widths):
        draw.text((x + STROKE, y), c, font=font, fill=colour,
                  stroke_width=STROKE, stroke_fill=colour)
        x += w + spacing
    return out


def main():
    png, ico = map(pathlib.Path, sys.argv[1:3])
    icon = Image.open(png).convert("RGBA")
    icon = icon.crop(icon.getbbox())
    # Near-white text for dark themes, near-black for light themes.
    wordmark(icon, (226, 226, 222, 255)).save(ROOT / "logo-light.png")
    wordmark(icon, (16, 15, 13, 255)).save(ROOT / "logo-dark.png")
    shutil.copyfile(ico, ROOT / "logo.ico")
    square = Image.open(png).convert("RGBA").resize((512, 512), Image.LANCZOS)
    square.save(ROOT / "logo.icns")
    print("Wrote logo-light.png, logo-dark.png, logo.ico, logo.icns")


if __name__ == "__main__":
    main()
