"""Erzeugt src/fonts.h: geglättete VLW-Schriften (DejaVu Sans) mit Umlauten und Sonderzeichen für M5GFX."""
import os, struct, sys
from PIL import Image, ImageDraw, ImageFont
from matplotlib.ft2font import FT2Font
import matplotlib

TTF = os.path.join(os.path.dirname(matplotlib.__file__), 'mpl-data/fonts/ttf')
EXTRA = [0x2013, 0x2032, 0x201E, 0x201C, 0x2082, 0x25BC, 0x26A0, 0x2699, 0x2026, 0x2212, 0x2248, 0x20AC, 0x2022, 0x2192, 0x2039, 0x203A, 0x00D7, 0x25B2, 0x25B6, 0x25C0]
VOLL = list(range(0x20, 0x7F)) + list(range(0xA0, 0x100)) + EXTRA
GROSS = list(range(0x20, 0x7F)) + [ord(c) for c in '°′–−·äöüÄÖÜß']
SCHRIFTEN = [('R9', 'DejaVuSans.ttf', 9, VOLL), ('R10', 'DejaVuSans.ttf', 10, VOLL), ('R11', 'DejaVuSans.ttf', 11, VOLL),
             ('R12', 'DejaVuSans.ttf', 12, VOLL), ('R13', 'DejaVuSans.ttf', 13, VOLL), ('R14', 'DejaVuSans.ttf', 14, VOLL), ('B12', 'DejaVuSans-Bold.ttf', 12, VOLL), ('B14', 'DejaVuSans-Bold.ttf', 14, VOLL),
             ('B18', 'DejaVuSans-Bold.ttf', 18, VOLL), ('B24', 'DejaVuSans-Bold.ttf', 24, VOLL),
             ('B34', 'DejaVuSans-Bold.ttf', 34, GROSS)]


def vlw(datei, groesse, zeichen):
    """Rendert die Zeichen einer TTF-Datei als VLW-Font (8-Bit-Alpha)."""
    pfad = os.path.join(TTF, datei)
    font, ft = ImageFont.truetype(pfad, groesse), FT2Font(pfad)
    ascent, descent = font.getmetrics()
    glyphen = []
    for cp in sorted(set(zeichen)):
        if cp != 0x20 and ft.get_char_index(cp) == 0:
            continue
        ch = chr(cp)
        adv = round(font.getlength(ch))
        x0, y0, x1, y1 = font.getbbox(ch, anchor='ls')
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        bild = b''
        if w and h:
            img = Image.new('L', (w, h), 0)
            ImageDraw.Draw(img).text((-x0, -y0), ch, font=font, fill=255, anchor='ls')
            bild = img.tobytes()
        glyphen.append((cp, h, w, adv, -y0, x0, bild))
    kopf = struct.pack('>6i', len(glyphen), 11, groesse, 0, ascent, descent)
    meta = b''.join(struct.pack('>7i', cp, h, w, adv, dy, dx, 0) for cp, h, w, adv, dy, dx, _ in glyphen)
    return kopf + meta + b''.join(g[6] for g in glyphen)


def main(ziel):
    teile = ['// Generiert von tools/vlw_fonts.py aus DejaVu Sans (freie Lizenz). Nicht von Hand ändern.\n#pragma once\n#include <stdint.h>\n']
    for name, datei, groesse, zeichen in SCHRIFTEN:
        daten = vlw(datei, groesse, zeichen)
        zeilen = ',\n'.join(','.join(str(b) for b in daten[i:i + 40]) for i in range(0, len(daten), 40))
        teile.append(f'static const uint8_t F_{name}[] = {{\n{zeilen}\n}};  // {len(daten)} Byte\n')
        print(name, len(daten), 'Byte')
    open(ziel, 'w').write('\n'.join(teile))


main(sys.argv[1])
