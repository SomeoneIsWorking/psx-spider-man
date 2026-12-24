"""Draws the options menu's pictures into assets/menu/ and cuts its font out of the variable Archivo of Google Fonts.

The pictures are our own, after the backdrops of the two games' menus: indigo with fine lines across it, and in the middle a red gear
round a blue oval (Spider-Man) or a web round a red one (Enter Electro). They let some of the game through.

Run: uv run --with pillow --with numpy --with fonttools python tools/art/menu_art.py [Archivo-Italic[wdth,wght].ttf]
"""
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[2] / "assets/menu"
WIDTH, HEIGHT, SS = 1280, 720, 2
CENTRE = (WIDTH * SS / 2, HEIGHT * SS * 0.5)


def layer() -> Image.Image:
    return Image.new("RGBA", (WIDTH * SS, HEIGHT * SS))


def oval(draw: ImageDraw.ImageDraw, rx: float, ry: float, **how) -> None:
    x, y = CENTRE
    draw.ellipse([x - rx * SS, y - ry * SS, x + rx * SS, y + ry * SS], **how)


def indigo(top, bottom, alpha: int) -> Image.Image:
    down = np.linspace(0, 1, HEIGHT * SS, dtype=np.float32)[:, None, None]
    color = np.array(top, np.float32) * (1 - down) + np.array(bottom, np.float32) * down
    lines = np.where(np.arange(HEIGHT * SS) % 8 < 3, 0.8, 1.0)[:, None, None]
    picture = np.broadcast_to(color * lines, (HEIGHT * SS, WIDTH * SS, 3))
    image = Image.fromarray(np.uint8(np.clip(picture, 0, 255))).convert("RGBA")
    image.putalpha(alpha)
    return image


def gear() -> Image.Image:
    image = indigo((46, 24, 116), (24, 12, 74), 226)
    wheel = layer()
    draw = ImageDraw.Draw(wheel)
    x, y = CENTRE
    outline = []
    teeth = 10
    for step in range(teeth):
        for part, radius in ((0.0, 372), (0.5, 372), (0.56, 292), (0.94, 292)):
            a = math.tau * (step + part) / teeth - 0.36
            outline.append((x + radius * SS * math.cos(a), y + radius * SS * 0.94 * math.sin(a)))
    draw.polygon(outline, fill=(92, 14, 30, 235))
    draw.line(outline + outline[:2], fill=(30, 4, 26, 255), width=5 * SS, joint="curve")
    oval(draw, 236, 236, fill=(0, 0, 0, 0))
    oval(draw, 236, 236, outline=(30, 4, 26, 255), width=5 * SS)
    image.alpha_composite(wheel)
    middle = layer()
    draw = ImageDraw.Draw(middle)
    oval(draw, 164, 214, fill=(42, 44, 156, 235))
    oval(draw, 164, 214, outline=(104, 96, 232, 255), width=7 * SS)
    oval(draw, 140, 190, outline=(70, 66, 196, 200), width=3 * SS)
    image.alpha_composite(middle)
    return image


def web() -> Image.Image:
    image = indigo((22, 24, 84), (10, 10, 44), 226)
    x, y = CENTRE
    glow = layer()
    oval(ImageDraw.Draw(glow), 236, 300, fill=(150, 8, 22, 235))
    image.alpha_composite(glow.filter(ImageFilter.GaussianBlur(26 * SS)))
    strands = layer()
    draw = ImageDraw.Draw(strands)
    spokes = 16
    angles = [math.tau * (i + 0.5) / spokes for i in range(spokes)]
    ink = (122, 128, 196, 130)
    far = WIDTH * SS
    for a in angles:
        draw.line([(x, y), (x + far * math.cos(a), y + far * math.sin(a))], fill=ink, width=2 * SS)
    for ring in range(1, 11):
        radius = (26 + 13 * ring + 4.6 * ring * ring) * SS
        points = []
        for i in range(spokes):
            a, b = angles[i], angles[i] + math.tau / spokes
            for t in range(9):
                at = a + (b - a) * t / 8
                points.append((x + radius * math.cos(at) * (1 - 0.13 * math.sin(math.pi * t / 8)),
                               y + radius * math.sin(at) * (1 - 0.13 * math.sin(math.pi * t / 8))))
        draw.line(points + points[:1], fill=ink, width=2 * SS, joint="curve")
    image.alpha_composite(strands)
    return image


def triangle(left: bool) -> Image.Image:
    size, ss = 64, 4
    image = Image.new("RGBA", (size * ss, size * ss))
    draw = ImageDraw.Draw(image)
    for points, fill in (([(7, 7), (59, 35), (7, 62)], (0, 0, 0)), ([(4, 3), (54, 30), (4, 57)], (196, 184, 255))):
        draw.polygon([((size - x if left else x) * ss, y * ss) for x, y in points], fill=(*fill, 255))
    return image.resize((size, size), Image.LANCZOS)


def font(source: str) -> None:
    from fontTools.subset import Options, Subsetter
    from fontTools.ttLib import TTFont
    from fontTools.varLib.instancer import instantiateVariableFont

    face = instantiateVariableFont(TTFont(source), {"wdth": 88, "wght": 780})
    subsetter = Subsetter(Options(layout_features=["kern"], name_IDs=[0, 1, 2, 4, 13, 14]))
    subsetter.populate(unicodes=[*range(0x20, 0x180), 0x2192])
    subsetter.subset(face)
    for record in face["name"].names:
        if record.nameID in (1, 4):
            record.string = "Archivo Slanted"
        elif record.nameID == 2:
            record.string = "Regular"
    # The one face there is, so the menu's styles ask for no weight and no slant.
    face["OS/2"].fsSelection = 0x40
    face["OS/2"].usWeightClass = 400
    face["head"].macStyle = 0
    face.save(OUT / "ArchivoItalic.ttf")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    for name, draw in (("spiderman1", gear), ("spiderman2", web)):
        draw().resize((WIDTH, HEIGHT), Image.LANCZOS).save(OUT / f"{name}.png", optimize=True)
    triangle(True).save(OUT / "arrow_left.png")
    triangle(False).save(OUT / "arrow_right.png")
    if len(sys.argv) > 1:
        font(sys.argv[1])


if __name__ == "__main__":
    main()
