#!/usr/bin/env python3
"""Paginas del menu que no existen en el original (o que se rehacen para la 3DS).

Todo con la fuente del juego (Assets/Font/COMIC.ttf), en gris (atlas l4):

    Titulos de seccion para la pantalla alta (MENU, HOW TO PLAY, OPTIONS,
    CONTROLS, CREDITS): negro sobre blanco, grandes.
    Credits: el texto de Credits_0.png reescrito para la pantalla baja
    (blanco sobre negro) y una segunda pagina con los creditos del port.
    Controls: dos paginas con los botones de la 3DS (solo consulta).
        ->  gfx/menu_pages/*.png, gfx/menu_pages.t3s, include/menu_pages.h

Ademas, el boton CONTROLS del menu (normal y _Selected) imitando a
ButtonTextures/Credits.png: COMIC 30 px en un PNG de 256x128 centrado como el
original y, el _Selected, subrayado de 3 px 5 px por debajo (Credits_Selected).
    ->  gfx/menu_src/Controls.png, Controls_Selected.png (los lee
        make_menu_assets.py como un boton mas). Ejecutar este script antes.
"""
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ROOT = os.path.dirname(PORT)
FONT = os.path.join(ROOT, 'Assets', 'Font', 'COMIC.ttf')
OUT_DIR = os.path.join(PORT, 'gfx', 'menu_pages')
SRC_DIR = os.path.join(PORT, 'gfx', 'menu_src')
HEADER = os.path.join(PORT, 'include', 'menu_pages.h')

PAGE_W, PAGE_H = 320, 196        # pantalla baja sin la franja del boton Back
TITLE_W, TITLE_H = 400, 96

WHITE, BLACK, GREY = 255, 0, 110


def font(size):
    return ImageFont.truetype(FONT, size)


def text_w(f, s):
    b = f.getbbox(s)
    return b[2] - b[0]


# --- Boton CONTROLS -------------------------------------------------------------

def make_button():
    os.makedirs(SRC_DIR, exist_ok=True)
    f = font(30)
    for selected in (False, True):
        im = Image.new('RGBA', (256, 128), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        b = f.getbbox('CONTROLS')
        w, h = b[2] - b[0], b[3] - b[1]
        # Credits.png: tinta en y 53..76 y centrada en x.
        x = (256 - w) // 2 - b[0]
        y = 53 - b[1]
        d.text((x, y), 'CONTROLS', font=f, fill=(0, 0, 0, 255))
        if selected:
            d.rectangle(((256 - w) // 2 - 1, 81, (256 - w) // 2 + w, 83), fill=(0, 0, 0, 255))
        # Alfa binario como los botones originales.
        a = im.getchannel('A').point(lambda v: 255 if v >= 128 else 0)
        im.putalpha(a)
        im.save(os.path.join(SRC_DIR, 'Controls_Selected.png' if selected else 'Controls.png'))


# --- Titulos ----------------------------------------------------------------------

TITLES = [('MENU', 'MENU'), ('HOW', 'HOW TO PLAY'), ('OPTIONS', 'OPTIONS'),
          ('CONTROLS', 'CONTROLS'), ('CREDITS', 'CREDITS')]


TITLE_PIXEL = 3      # cada pixel del titulo ocupa 3x3 en la pantalla alta


def make_title(text):
    """Titulo pixelado como el resto del juego: se dibuja a 1/TITLE_PIXEL del
    tamano, con tinta binaria (sin suavizado, como los botones originales), y
    se amplia sin filtrar."""
    w, h = TITLE_W // TITLE_PIXEL, TITLE_H // TITLE_PIXEL
    size = 40
    while text_w(font(size), text) > w - 8 or font(size).getbbox(text)[3] - font(size).getbbox(text)[1] > h - 4:
        size -= 1
    f = font(size)
    im = Image.new('L', (w, h), WHITE)
    d = ImageDraw.Draw(im)
    d.fontmode = '1'                 # sin antialiasing
    b = f.getbbox(text)
    d.text(((w - (b[2] - b[0])) // 2 - b[0], (h - (b[3] - b[1])) // 2 - b[1]),
           text, font=f, fill=BLACK)
    big = im.resize((w * TITLE_PIXEL, h * TITLE_PIXEL), Image.NEAREST)
    out = Image.new('L', (TITLE_W, TITLE_H), WHITE)
    out.paste(big, ((TITLE_W - big.width) // 2, (TITLE_H - big.height) // 2))
    return out


# --- Paginas de texto -------------------------------------------------------------

def centred_page(lines, fg, bg):
    """lines: (texto, tamano) o (None, hueco en px). Bloque centrado en vertical."""
    def wrap(s, f):
        out, cur = [], ''
        for word in s.split(' '):
            t = (cur + ' ' + word).strip()
            if text_w(f, t) > PAGE_W - 12 and cur:
                out.append(cur)
                cur = word
            else:
                cur = t
        out.append(cur)
        return out
    rows = []
    for s, v in lines:
        if s is None:
            rows.append((None, v))
            continue
        f = font(v)
        for part in wrap(s, f):
            rows.append((part, v))
    total = sum(int(v * 1.22) if s is not None else v for s, v in rows)
    im = Image.new('L', (PAGE_W, PAGE_H), bg)
    d = ImageDraw.Draw(im)
    y = max(2, (PAGE_H - total) // 2)
    for s, v in rows:
        if s is None:
            y += v
            continue
        f = font(v)
        d.text(((PAGE_W - text_w(f, s)) // 2 - f.getbbox(s)[0], y), s, font=f, fill=fg)
        y += int(v * 1.22)
    assert y <= PAGE_H + 2, 'la pagina no cabe (%d px)' % y
    return im


# Credits_0.png, linea a linea (con su "orignally").
CREDITS_GAME = [
    ('Game, music, and voices by', 13), ('Micah McGonigal (@mystman12)', 13), (None, 5),
    ('Billboarding script from the Unity Wiki', 12), (None, 4),
    ('Zesty name and WD-NoSquee item by Joshua Valent', 12), (None, 4),
    ('Special thanks to my siblings, Cady and Ethan.', 12), (None, 4),
    ('Game orignally created for the 2018 Meta Game Jam.', 12), (None, 5),
    ('Created with Unity', 12),
    ('"Unity" is a trademark or registered trademark of Unity Technologies '
     'or its affiliates in the U.S. and elsewhere."', 9), (None, 5),
    ('Thanks for playing!', 14),
]
CREDITS_PORT = [
    ('Nintendo 3DS fan port', 16), (None, 6),
    ("Baldi's Basics Classic 1.4.3", 13), ('© 2018-2019 Basically Games', 13), (None, 10),
    ('3D banner model: "Baldi\'s Basics - Baldi"', 12),
    ('by funrecreations (Sketchfab), CC BY 4.0', 12), (None, 6),
    ('Banner converted with pycgfx by Floogle', 12), (None, 6),
    ('Made with devkitPro: libctru, citro3d and citro2d', 12),
    ('CIA built with makerom (3DSGuy) and bannertool (Steveice10)', 12), (None, 10),
    ('Unofficial. Not affiliated with Basically Games or Nintendo.', 11),
]


# --- Paginas de controles ---------------------------------------------------------

def icon(d, kind, x, cy):
    """Dibuja el icono de un control con su borde izquierdo en x; devuelve el ancho."""
    f = font(11)
    if kind in ('A', 'B', 'X', 'Y'):
        r = 8
        d.ellipse((x, cy - r, x + 2 * r, cy + r), fill=60)
        d.text((x + r - text_w(f, kind) / 2 - f.getbbox(kind)[0], cy - 8), kind, font=f, fill=WHITE)
        return 2 * r
    if kind in ('L', 'R', 'ZL', 'ZR', 'START', 'SELECT'):
        w = max(22, text_w(f, kind) + 10)
        d.rounded_rectangle((x, cy - 7, x + w, cy + 7), radius=5, fill=60)
        d.text((x + (w - text_w(f, kind)) / 2 - f.getbbox(kind)[0], cy - 8), kind, font=f, fill=WHITE)
        return w
    if kind in ('PAD', 'CSTICK'):
        r = 8 if kind == 'PAD' else 6
        d.ellipse((x, cy - r, x + 2 * r, cy + r), fill=160, outline=60, width=2)
        d.ellipse((x + r - 3, cy - 3, x + r + 3, cy + 3), fill=60)
        return 2 * r
    if kind.startswith('DPAD'):
        # Cruceta de 17 px con los brazos usados en negro y el resto en gris.
        arms = kind[4:]        # 'UD', 'LR' o ''
        s, t = 17, 6
        x0, y0 = x, cy - s // 2
        d.rectangle((x0 + (s - t) // 2, y0, x0 + (s + t) // 2, y0 + s), fill=170)
        d.rectangle((x0, y0 + (s - t) // 2, x0 + s, y0 + (s + t) // 2), fill=170)
        if 'U' in arms:
            d.rectangle((x0 + (s - t) // 2, y0, x0 + (s + t) // 2, y0 + (s - t) // 2), fill=40)
        if 'D' in arms:
            d.rectangle((x0 + (s - t) // 2, y0 + (s + t) // 2, x0 + (s + t) // 2, y0 + s), fill=40)
        if 'L' in arms:
            d.rectangle((x0, y0 + (s - t) // 2, x0 + (s - t) // 2, y0 + (s + t) // 2), fill=40)
        if 'R' in arms:
            d.rectangle((x0 + (s + t) // 2, y0 + (s - t) // 2, x0 + s, y0 + (s + t) // 2), fill=40)
        if not arms:
            for box in ((x0 + (s - t) // 2, y0, x0 + (s + t) // 2, y0 + s),
                        (x0, y0 + (s - t) // 2, x0 + s, y0 + (s + t) // 2)):
                d.rectangle(box, fill=40)
        return s
    if kind == 'TOUCH':
        d.rounded_rectangle((x, cy - 7, x + 20, cy + 7), radius=2, fill=WHITE, outline=60, width=2)
        d.line((x + 13, cy + 1, x + 22, cy + 10), fill=40, width=2)     # estilete
        return 22
    if kind == '+':
        d.text((x, cy - 9), '+', font=font(13), fill=GREY)
        return text_w(font(13), '+')
    if kind == '/':
        d.text((x, cy - 9), '/', font=font(13), fill=GREY)
        return text_w(font(13), '/')
    raise ValueError(kind)


ICONS = ('A', 'B', 'X', 'Y', 'L', 'R', 'ZL', 'ZR', 'START', 'SELECT', 'PAD', 'CSTICK',
         'DPAD', 'DPADUD', 'DPADLR', 'TOUCH', '+', '/')


def controls_page(title, rows):
    """rows: ('head', texto) o lista de piezas: iconos (ICONS), '	' (salta a la
    columna del texto) o texto."""
    im = Image.new('L', (PAGE_W, PAGE_H), WHITE)
    d = ImageDraw.Draw(im)
    ft, fh, fb = font(15), font(12), font(12)
    d.text(((PAGE_W - text_w(ft, title)) // 2 - ft.getbbox(title)[0], 2), title, font=ft, fill=BLACK)
    y = 22
    for row in rows:
        if row[0] == 'head':
            d.text((10, y), row[1], font=fh, fill=GREY)
            y += 15
            continue
        cy = y + 8
        x = 12
        for k in row:
            if k == '	':
                x = max(x + 4, 104)
            elif k in ICONS:
                x += icon(d, k, x, cy) + 3
            else:
                d.text((x, cy - 9), k, font=fb, fill=BLACK)
                x += text_w(fb, k) + 10
        assert x <= PAGE_W, row
        y += 17
    assert y <= PAGE_H, '%s: la pagina no cabe (%d px)' % (title, y)
    return im


CONTROLS_SCHOOL = [
    ['PAD', '	', 'Move'],
    ['DPADUD', '	', 'Walk forward / back'],
    ['L', 'R', '	', 'Turn left / right'],
    ['B', '	', 'Run (hold)'],
    ['Y', '	', 'Look behind (hold)'],
    ['A', '	', 'Interact / jump rope'],
    ['X', '	', 'Use item'],
    ['DPADLR', '	', 'Change item slot'],
    ['TOUCH', '	', 'Choose item slot'],
    ['START', '	', 'Pause'],
]
CONTROLS_OTHER = [
    ('head', 'Math notebook (or touch the keys):'),
    ['A', 'OK', 'B', 'C', 'X', '-', 'Y', '0'],
    ('head', 'Pause:'),
    ['Y', 'Quit', 'B', 'Keep playing'],
    ('head', 'Menus:'),
    ['TOUCH', '/', 'PAD', '+', 'A', '	', 'Point and click'],
    ['DPAD', '+', 'A', '	', 'Select', 'B', 'Back'],
    ('head', 'New 3DS:'),
    ['ZR', 'Run', 'ZL', 'Look behind', 'CSTICK', 'Turn'],
]


def make_pages():
    os.makedirs(OUT_DIR, exist_ok=True)
    for f in os.listdir(OUT_DIR):
        os.remove(os.path.join(OUT_DIR, f))
    items = []
    for name, text in TITLES:
        im = make_title(text)
        if name == 'CREDITS':
            # Credits va en blanco sobre negro en las dos pantallas.
            im = im.point(lambda v: 255 - v)
        items.append(('TITLE_' + name, im))
    items.append(('CREDITS_1', centred_page(CREDITS_GAME, WHITE, BLACK)))
    items.append(('CREDITS_2', centred_page(CREDITS_PORT, WHITE, BLACK)))
    items.append(('CONTROLS_1', controls_page('In the school', CONTROLS_SCHOOL)))
    items.append(('CONTROLS_2', controls_page('Notebook, pause and menus', CONTROLS_OTHER)))
    for name, im in items:
        im.convert('RGB').save(os.path.join(OUT_DIR, name.lower() + '.png'))
    with open(os.path.join(PORT, 'gfx', 'menu_pages.t3s'), 'w', newline='\n') as fh:
        fh.write('--atlas -f l4 -z none\n')
        for name, _ in items:
            fh.write('menu_pages/%s.png\n' % name.lower())
    with open(HEADER, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/make_menu_pages.py. NO EDITAR A MANO.\n\n')
        fh.write('namespace bb {\n\n')
        fh.write('// menu_pages.t3x (l4). Titulos %dx%d; paginas %dx%d.\n' % (TITLE_W, TITLE_H, PAGE_W, PAGE_H))
        fh.write('enum MenuPageImage { %s, MP_COUNT };\n' % ', '.join(
            'MP_%s = %d' % (n, i) for i, (n, _) in enumerate(items)))
        fh.write('static const float kTitleW = %d.0f, kTitleH = %d.0f;\n' % (TITLE_W, TITLE_H))
        fh.write('static const float kPageW = %d.0f, kPageH = %d.0f;\n' % (PAGE_W, PAGE_H))
        fh.write('\n} // namespace bb\n')
    print('menu_pages:', len(items))


def main():
    make_button()
    make_pages()


if __name__ == '__main__':
    main()
