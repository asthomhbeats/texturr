#!/usr/bin/env python3
"""Genera las imagenes de los instaladores (logo a franjas). Necesita Pillow."""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSerif-BoldItalic.ttf"
BEIGE, INK = (239, 231, 214), (58, 51, 42)
STRIPES = [(94, 189, 62), (252, 184, 39), (247, 130, 27), (224, 58, 62), (150, 61, 151), (0, 157, 220)]


def logo(width):
    font = ImageFont.truetype(FONT, 200)
    box = font.getbbox("texturr", stroke_width=4)
    size = (box[2] - box[0], box[3] - box[1])
    origin = (-box[0], -box[1])
    mask = Image.new("L", size, 0)
    ImageDraw.Draw(mask).text(origin, "texturr", font=font, fill=255)
    outline = Image.new("L", size, 0)
    ImageDraw.Draw(outline).text(origin, "texturr", font=font, fill=255, stroke_width=4, stroke_fill=255)
    bands = Image.new("RGB", size)
    draw = ImageDraw.Draw(bands)
    first = size[1] * 0.31
    band = (size[1] - first) / 5
    for i, colour in enumerate(STRIPES):
        top = 0 if i == 0 else first + (i - 1) * band
        draw.rectangle([0, top, size[0], top + (first if i == 0 else band)], fill=colour)
    out = Image.new("RGBA", size, (0, 0, 0, 0))
    out.paste(Image.new("RGBA", size, INK + (160,)), (0, 0), outline)
    out.paste(bands, (0, 0), mask)
    return out.resize((width, round(width * size[1] / size[0])), Image.LANCZOS)


def card(w, h, logo_width, vertical=False, byline=True, background=BEIGE):
    img = Image.new("RGBA", (w, h), background + (255,) if background else (0, 0, 0, 0))
    mark = logo(logo_width)
    if vertical:
        mark = mark.rotate(90, expand=True)
    x, y = (w - mark.width) // 2, (h - mark.height) // 2
    img.alpha_composite(mark, (x, y))
    if byline:
        draw = ImageDraw.Draw(img)
        font = ImageFont.truetype(FONT, max(10, w // 14))
        text = "By AsthomHB"
        draw.text(((w - draw.textlength(text, font=font)) / 2, h - font.size * 2), text, font=font, fill=INK)
    return img


art = os.path.join(HERE, "art")
os.makedirs(art, exist_ok=True)
# Windows: lateral del asistente (proporcion 164x314) y esquina superior
card(410, 785, 640, vertical=True).convert("RGB").save(os.path.join(art, "wizard.bmp"))
card(147, 147, 136, byline=False).convert("RGB").save(os.path.join(art, "wizard_small.bmp"))
# macOS: se coloca abajo a la izquierda de la ventana, tras el texto
card(140, 230, 180, vertical=True).save(os.path.join(art, "background.png"))
