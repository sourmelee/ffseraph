#!/usr/bin/env python3
"""Draw the placeholder PS3, PS4, Vita and Wii U launcher images from the game's own window style.

They stand in until the project has artwork. Requires Pillow. Run it from the
repository root and commit the results; the package builds only copy them.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONT = ROOT / "third_party/pixelmplus/PixelMplus12-Regular.ttf"
TOP, BOTTOM = (32, 60, 116), (10, 20, 52)
FRAME, EDGE, TITLE, INK = (178, 199, 218), (13, 24, 48), (255, 227, 153), (240, 245, 255)


def text(value, scale, color):
    """PixelMplus12 is a 12 px bitmap design, so enlarge it by whole pixels only."""
    font = ImageFont.truetype(str(FONT), 12)
    box = font.getbbox(value)
    glyphs = Image.new("1", (box[2], box[3]))
    ImageDraw.Draw(glyphs).text((0, 0), value, fill=1, font=font)
    glyphs = glyphs.crop(glyphs.getbbox())
    glyphs = glyphs.resize((glyphs.width * scale, glyphs.height * scale), Image.Resampling.NEAREST)
    result = Image.new("RGBA", glyphs.size)
    result.paste(color + (255,), (0, 0), glyphs)
    return result


def window(width, height, border, lines):
    image = Image.new("RGB", (width, height))
    draw = ImageDraw.Draw(image)
    for y in range(height):
        draw.line((0, y, width, y), tuple(a + (b - a) * y // (height - 1) for a, b in zip(TOP, BOTTOM)))
    draw.rectangle((0, 0, width - 1, height - 1), outline=FRAME, width=border)
    draw.rectangle((border, border, width - 1 - border, height - 1 - border), outline=EDGE, width=border)
    drawn = [text(*line) for line in lines]
    gap = max(border * 6, 6)
    y = (height - sum(line.height for line in drawn) - gap * (len(drawn) - 1)) // 2
    for line in drawn:
        image.paste(line, ((width - line.width) // 2, y), line)
        y += line.height + gap
    return image


def indexed(image, path):
    # The Vita installer accepts only 8-bit palette images.
    image.quantize(256, dither=Image.Dither.NONE).save(path)


window(512, 512, 4, [("FF", 16, TITLE), ("Seraph", 9, INK)]).save(ROOT / "packaging/ps4/icon0.png")
indexed(window(128, 128, 1, [("FF", 4, TITLE), ("Seraph", 2, INK)]), ROOT / "packaging/vita/icon0.png")
indexed(window(840, 500, 3, [("FFSeraph", 9, TITLE)]), ROOT / "packaging/vita/bg.png")
indexed(window(280, 158, 2, [("FFSeraph", 4, INK)]), ROOT / "packaging/vita/startup.png")
indexed(window(128, 128, 1, [("FF", 4, TITLE), ("Seraph", 2, INK)]), ROOT / "packaging/wiiu/icon.png")
indexed(window(1280, 720, 4, [("FFSeraph", 14, TITLE)]), ROOT / "packaging/wiiu/tv.png")
indexed(window(854, 480, 3, [("FFSeraph", 9, TITLE)]), ROOT / "packaging/wiiu/gamepad.png")
window(320, 176, 2, [("FFSeraph", 4, TITLE)]).save(ROOT / "packaging/ps3/ICON0.PNG", format="PNG")
