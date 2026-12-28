# Draws the keys of the Amiga's keyboard and the buttons of its mouse, in the places where the menus name a gamepad's buttons,
# and writes them as a C header (engine/swf/amiga_keys.h). What stands where follows amiga/input_amiga.c.
# Use: python3 amiga/pc/make_keys.py [preview.png]
import os
import sys
from PIL import Image, ImageDraw, ImageFont

K = 8
FONT = '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'
LINE, FILL, INK, HOT = (205, 205, 205, 255), (24, 24, 24, 255), (245, 245, 245, 255), (235, 170, 60, 255)


def cap(d, s, x0, y0, x1, y1, r=3.5):
    d.rounded_rectangle([round(v * s) for v in (x0, y0, x1, y1)], r * s, fill=FILL, outline=LINE, width=round(1.5 * s))


def text(d, s, w, t, size):
    f = ImageFont.truetype(FONT, round(size * s))
    b = d.textbbox((0, 0), t, font=f)
    d.text((w * s / 2 - (b[0] + b[2]) / 2, 12 * s - (b[1] + b[3]) / 2), t, font=f, fill=INK)


def key(t, size):
    def draw(d, s, w):
        cap(d, s, 1, 1, w - 1, 23)
        text(d, s, w, t, size)
    return draw


def space(d, s, w):
    cap(d, s, 1, 1, w - 1, 23)
    d.line([(6 * s, 11 * s), (6 * s, 16 * s), (18 * s, 16 * s), (18 * s, 11 * s)], fill=INK, width=round(2.2 * s), joint='curve')


def shift(d, s, w):
    cap(d, s, 1, 1, w - 1, 23)
    p = [(12, 5), (19, 12), (15, 12), (15, 18.5), (9, 18.5), (9, 12), (5, 12)]
    d.polygon([(x * s, y * s) for x, y in p], fill=INK)


def wasd(d, s, w):
    for x, y in ((8.5, 3), (1, 11.5), (8.5, 11.5), (16, 11.5)):
        d.rounded_rectangle([x * s, y * s, (x + 7) * s, (y + 7.5) * s], 1.5 * s, fill=INK)
    f = ImageFont.truetype(FONT, round(6.5 * s))
    for t, x, y in (('W', 12, 6.8), ('A', 4.5, 15.3), ('S', 12, 15.3), ('D', 19.5, 15.3)):
        b = d.textbbox((0, 0), t, font=f)
        d.text((x * s - (b[0] + b[2]) / 2, y * s - (b[1] + b[3]) / 2), t, font=f, fill=FILL)


def mouse(d, s, x, hot):
    """x = its middle; hot: 0 = moved, 1 = the left button, 2 = the right one, 3 = the wheel"""
    body = [round(v * s) for v in (x - 7.5, 1, x + 7.5, 23)]
    d.rounded_rectangle(body, 7 * s, fill=FILL)
    if hot in (1, 2):
        d.pieslice([round(v * s) for v in (x - 7.5, 1, x + 7.5, 16)], 180 if hot == 1 else 270, 270 if hot == 1 else 360, fill=HOT)
        a = (x - 7.5, x) if hot == 1 else (x, x + 7.5)
        d.rectangle([round(a[0] * s), round(8.5 * s), round(a[1] * s), round(11 * s)], fill=HOT)
    d.rounded_rectangle(body, 7 * s, outline=LINE, width=round(1.5 * s))
    d.line([((x - 7) * s, 11 * s), ((x + 7) * s, 11 * s)], fill=LINE, width=round(1.3 * s))
    d.line([(x * s, 1.5 * s), (x * s, 11 * s)], fill=LINE, width=round(1.3 * s))
    if hot == 3:
        d.rounded_rectangle([round(v * s) for v in (x - 2.6, 3, x + 2.6, 12.5)], 2.6 * s, fill=HOT, outline=FILL, width=round(0.8 * s))


def button(hot):
    return lambda d, s, w: mouse(d, s, w / 2, hot)


def look(d, s, w):
    mouse(d, s, 12, 0)
    for a in ((3.6, 9), (3.6, 15), (0.4, 12)), ((20.4, 9), (20.4, 15), (23.6, 12)):
        d.polygon([(x * s, y * s) for x, y in a], fill=INK)


def both(d, s, w):
    mouse(d, s, 14, 2)
    mouse(d, s, 34, 1)


KEYS = [('A', key('E', 16), 24), ('B', key('Esc', 9.5), 24), ('X', key('R', 16), 24), ('Y', space, 24),
        ('LB', button(2), 24), ('RB', button(1), 24), ('LT', shift, 24), ('RT', key('X', 16), 24),
        ('L3', key('C', 16), 24), ('R3', key('F', 16), 24), ('LS', wasd, 24), ('RS', look, 24),
        ('Back', key('Tab', 14), 48), ('Start', key('Esc', 14), 48), ('LBRB', both, 48), ('LTRT', both, 48)]


def pointer(d, s, w):
    """the map's (ui/ui_swf_map.c): its tip is at (4, 2)"""
    p = [(4, 2), (4, 19), (8.2, 15.4), (11, 21.5), (14, 20.2), (11.2, 14.2), (16.6, 13.8)]
    d.polygon([(x * s, y * s) for x, y in p], fill=(245, 240, 225, 255))
    d.line([(x * s, y * s) for x, y in p + p[:2]], fill=(20, 18, 14, 255), width=round(1.5 * s), joint='curve')


# what the menus' movies have no picture of (Amiga: keys one can choose, what works on the map), and the pointer; below the others in the big sheet
OWN = [('Del', key('Del', 10)), ('Help', key('Help', 8.5)), ('Wheel', button(3)), ('Click', button(1)), ('Pointer', pointer)]


def cell(draw, w, h):
    s = h / 24 * K
    i = Image.new('RGBA', (round(w * s), h * K), (205, 205, 205, 0))
    draw(ImageDraw.Draw(i), s, w)
    return i.resize((w * h // 24, h), Image.LANCZOS)


def main():
    small, big = Image.new('RGBA', (512, 24)), Image.new('RGBA', (512, 256))
    rows, x, bx, by = [], 0, 2, 2
    for name, draw, w in KEYS:
        if name == 'LTRT':
            rows.append(('LTRT',) + rows[-1][1:])
            continue
        if bx + 2 * w > 510:
            bx, by = 2, by + 64
        small.paste(cell(draw, w, 24), (x, 0))
        big.paste(cell(draw, w, 48), (bx, by))
        rows.append((name, x, w, bx, by))
        x, bx = x + w, bx + 2 * w + 4
    own = []
    for i, (name, draw) in enumerate(OWN):
        big.paste(cell(draw, 24, 48), (2 + 52 * i, 130))
        own.append((name, 2 + 52 * i, 130))
    out = ['/* Made by amiga/pc/make_keys.py: keys and mouse buttons where the menus name a gamepad\'s. k_btn24: for hud.osk / racemenu.osk;',
           ' * k_btn48: the bytes of the sheet for the menu movies. */', '#pragma once', '#include <osk/types.h>',
           '#define OUYA_BTN_COUNT %d' % len(rows), '#define BTN24_W 512u', '#define BTN48_W 512', '#define BTN48_H 256',
           'static const struct { const char *name; u16 u24, w24, u48, v48; } k_btn[OUYA_BTN_COUNT] = {']
    out += ['    {"PS3_%s", %d, %d, %d, %d},' % r for r in rows] + ['};',
            '/* more of the big sheet, 48 x 48: keys the movies have no picture of, by the names the control list gives them (keys_amiga.c), and a pointer */',
            'enum { BTN48_POINTER = %d };' % (len(own) - 1),
            'static const struct { const char *name; u16 u48, v48; } k_btn_own[%d] = {' % len(own)]
    out += ['    {"Ami%s", %d, %d},' % r for r in own] + ['};', '#ifdef OUYA_BTN_PIXELS']
    b = small.tobytes()
    v = [int.from_bytes(b[i:i + 4], 'little') if b[i + 3] else 0 for i in range(0, len(b), 4)]
    out.append('static const u32 k_btn24[%d] = {' % len(v))
    out += [','.join(hex(c) if c else '0' for c in v[i:i + 24]) + ',' for i in range(0, len(v), 24)] + ['};']
    b = big.tobytes()
    out.append('static const u8 k_btn48[%d] = {' % len(b))
    out += [','.join(map(str, b[i:i + 64])) + ',' for i in range(0, len(b), 64)] + ['};', '#endif']
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, '../../android/app/src/main/cpp/opensk/engine/swf/amiga_keys.h'), 'w', newline='\n') as f:
        f.write('\n'.join(out) + '\n')
    if len(sys.argv) > 1:
        p = Image.new('RGBA', (1024, 560), (70, 70, 70, 255))
        p.alpha_composite(small.resize((1024, 48), Image.LANCZOS), (0, 5))
        p.alpha_composite(small, (0, 520))
        p.alpha_composite(big.resize((896, 448), Image.LANCZOS), (0, 60))
        p.save(sys.argv[1])


main()
