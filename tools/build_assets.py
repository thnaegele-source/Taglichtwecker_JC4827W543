#!/usr/bin/env python3
"""Erzeugt UiFonts.h (geglättete Schriften/Symbole) und Panorama.h (Hintergrundfoto).

  pip install pillow numpy
  python3 tools/build_assets.py --fonts Inter.ttf MaterialSymbolsRounded.ttf MaterialSymbolsRounded.codepoints
  python3 tools/build_assets.py --photo foto.jpg --crop 0.5 0.4 [--zoom 1.0]

Schriften: Inter (SIL OFL 1.1), Material Symbols Rounded (Apache 2.0).
"""
import argparse, io, pathlib
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ROOT = pathlib.Path(__file__).resolve().parent.parent
TEXT = "".join(map(chr, range(32, 127))) + "äöüÄÖÜß°·•–…²³„“"
ICONS = ("alarm wb_twilight bedtime nights_stay schedule calendar_month brightness_6 wifi wifi_off settings lock "
         "backspace shift arrow_back_ios_new add remove refresh lightbulb check visibility visibility_off "
         "wifi_1_bar wifi_2_bar space_bar error sunny partly_cloudy_day partly_cloudy_night cloud foggy rainy "
         "cloudy_snowing thunderstorm location_on water_drop "
         "home thermometer humidity_percentage compress air wind_power "
         "light_mode system_update_alt").split()


def carray(data):
    return ",\n".join("  " + ",".join(str(b) for b in data[i:i + 24]) for i in range(0, len(data), 24))


def make_font(name, font, chars):
    """chars: Liste aus (Zeichen im Font, Codepunkt im Sketch). 4 Bit Alpha pro Pixel."""
    bits, glyphs = bytearray(), []
    for ch, code in sorted(chars, key=lambda c: c[1]):
        # Auf sichtbare Pixel zuschneiden: getbbox() allein ist bei manchen Symbolen zu groß
        l, t, r, b = font.getbbox(ch, anchor="ls")
        if r > l and b > t:
            im = Image.new("L", (r - l + 4, b - t + 4), 0)
            ImageDraw.Draw(im).text((2 - l, 2 - t), ch, font=font, fill=255, anchor="ls")
            ink = im.getbbox()
            if ink:
                l, t, r, b = ink[0] + l - 2, ink[1] + t - 2, ink[2] + l - 2, ink[3] + t - 2
        w, h = max(0, r - l), max(0, b - t)
        off = len(bits)
        if w and h:
            im = Image.new("L", (w, h), 0)
            ImageDraw.Draw(im).text((-l, -t), ch, font=font, fill=255, anchor="ls")
            a = (np.asarray(im).astype(int).flatten() * 15 + 127) // 255
            if len(a) % 2:
                a = np.append(a, 0)
            bits += bytes((a[0::2] << 4 | a[1::2]).astype(np.uint8))
        glyphs.append(f"  {{{code}, {off}, {w}, {h}, {l}, {t}, {round(font.getlength(ch))}}}")
    print(f"{name}: {len(glyphs)} Zeichen, {len(bits)} Bytes")
    return (f"static const uint8_t {name}Bits[] PROGMEM = {{\n{carray(bits)}\n}};\n"
            f"static const UiGlyph {name}Glyphs[] PROGMEM = {{\n" + ",\n".join(glyphs) + "\n};\n"
            f"const UiFont {name} = {{{name}Bits, {name}Glyphs, {len(glyphs)}}};\n\n")


def fonts(inter, symbols, codepoints):
    def ui(size, weight):
        f = ImageFont.truetype(inter, size)
        f.set_variation_by_axes([min(32, max(14, size)), weight])  # opsz, wght
        return f

    def sym(size):
        f = ImageFont.truetype(symbols, size)
        f.set_variation_by_axes([1, 0, min(48, max(20, size)), 500])  # FILL, GRAD, opsz, wght
        return f

    cp = dict(line.split() for line in open(codepoints))
    text = [(c, ord(c)) for c in TEXT]
    icons = [(chr(int(cp[n], 16)), i + 1) for i, n in enumerate(ICONS)]
    out = ("// Automatisch erzeugt von tools/build_assets.py - nicht von Hand ändern.\n"
           "// Schrift: Inter (SIL OFL 1.1), Symbole: Material Symbols Rounded (Apache 2.0)\n"
           "// Nur in Ui.cpp einbinden.\n#pragma once\n#include \"Ui.h\"\n\n")
    out += make_font("fontSmall", ui(14, 500), text)
    out += make_font("fontBody", ui(18, 500), text)
    out += make_font("fontTitle", ui(22, 600), text)
    out += make_font("fontValue", ui(46, 500), [(c, ord(c)) for c in "0123456789:-,°–"])
    out += make_font("fontClock", ui(104, 300), [(c, ord(c)) for c in "0123456789:"])
    out += make_font("iconSmall", sym(20), icons)
    out += make_font("iconBody", sym(28), icons)
    out += make_font("iconLarge", sym(42), icons)
    (ROOT / "UiFonts.h").write_text(out)
    enum = "".join(f"  ICON_{n.upper()} = {i + 1},\n" for i, n in enumerate(ICONS))
    (ROOT / "UiIcons.h").write_text("// Automatisch erzeugt von tools/build_assets.py\n#pragma once\n"
                                    "enum UiIcon {\n" + enum + "};\n")


def photo(path, cx, cy, zoom, quality, source):
    im = Image.open(path).convert("RGB")
    w, h = im.size
    cw = min(w, h * 480 / 272) / zoom
    ch = cw * 272 / 480
    x, y = (w - cw) * cx, (h - ch) * cy
    im = im.resize((480, 272), Image.LANCZOS, box=(x, y, x + cw, y + ch))
    im = im.filter(ImageFilter.UnsharpMask(1, 40, 2))
    # Horizontlinie je Spalte (für Sterne): Himmel ist blau, Wolken sind hell und nicht gelblich
    p = np.asarray(im.filter(ImageFilter.GaussianBlur(1))).astype(int)
    blue = p[..., 2] - p[..., 0]
    is_sky = (blue > 25) | ((p.mean(axis=2) > 120) & (blue > 4))
    sky = [int(next((y for y in range(150) if not is_sky[y:y + 3, c].any()), 150)) for c in range(480)]
    sky = [max(0, min(sky[max(0, c - 2):c + 3]) - 2) for c in range(480)]
    buf = io.BytesIO()
    im.save(buf, "JPEG", quality=quality, progressive=False, optimize=False, subsampling=0)
    data = buf.getvalue()
    im.save(ROOT / "tools" / "panorama_480x272.png")
    (ROOT / "Panorama.h").write_text(
        "// Automatisch erzeugt von tools/build_assets.py - nicht von Hand ändern.\n"
        f"// Foto: {source}\n#pragma once\n#include <Arduino.h>\n\n"
        f"static const uint8_t panoramaSkyline[480] PROGMEM = {{\n{carray(sky)}\n}};\n"
        f"static const uint8_t panoramaJpg[] PROGMEM = {{\n{carray(data)}\n}};\n")
    print(f"Panorama: {len(data)} Bytes JPEG, Horizont {min(sky)}-{max(sky)}")


p = argparse.ArgumentParser()
p.add_argument("--fonts", nargs=3)
p.add_argument("--photo")
p.add_argument("--crop", nargs=2, type=float, default=[0.5, 0.5])
p.add_argument("--zoom", type=float, default=1.0)
p.add_argument("--quality", type=int, default=90)
p.add_argument("--source", default="unbekannt")
a = p.parse_args()
if a.fonts:
    fonts(*a.fonts)
if a.photo:
    photo(a.photo, *a.crop, a.zoom, a.quality, a.source)
