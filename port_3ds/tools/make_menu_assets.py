#!/usr/bin/env python3
"""Recursos del aviso (Warning.unity) y del menu principal (MainMenu.unity).

Pantalla alta: imagenes a pantalla completa del canvas 640x480, reducidas a
320x240 (cabe entera en los 400x240 de la pantalla alta, con bandas):
    WarningScreen (el aviso original de mystman12; la escena del decompilado
    usa OpenSourceAgreement), title_final (MainMenu), Story_0 (How to play)
    y Credits_0 (Credits)  ->  gfx/menu_top.t3s (rgb565)

Pantalla baja: botones del menu (normal y _Selected, el sprite que Unity pone
al seleccionar con el mando), iconos de modo, opciones, la cabeza de la
pantalla de carga. Cada sprite se recorta a su caja con alfa; menu_data.h
guarda el recorte para colocarlo como en su RectTransform.
    ->  gfx/menu_ui.t3s (rgba4), include/menu_data.h

Menu de pausa (PauseMenu de School.unity): las cabezas de Baldi que asienten
(Bald_Nod) y niegan (Baldi_Shake), 48 claves cada 1/60 s; se guarda una de
cada dos, recortadas a la caja comun de las dos animaciones y al 75 %.
    ->  gfx/pause_heads.t3s (rgba4)
"""
import os

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ROOT = os.path.dirname(PORT)
TEX = os.path.join(ROOT, 'Assets', 'Texture2D')
OUT_DIR = os.path.join(PORT, 'gfx', 'menu')
HEADER = os.path.join(PORT, 'include', 'menu_data.h')

TOP = [
    ('WARNING', 'Screens/Warnings/WarningScreen.png'),
    ('TITLE', 'MenuTextures/title_final.png'),
    ('HOW', 'MenuTextures/Story_0.png'),
    ('CREDITS', 'MenuTextures/Credits_0.png'),
    ('WIN', 'Screens/win.png'),          # Results.unity (WOW)
]
B = 'MenuTextures/ButtonTextures/'
O = 'MenuTextures/OptionsTextures/'
UI = [
    ('START', B + 'Start.png'), ('START_SEL', B + 'Start_Selected.png'),
    ('MENU', B + 'Menu.png'), ('MENU_SEL', B + 'Menu_Selected.png'),
    ('HOW', B + 'How.png'), ('HOW_SEL', B + 'How_Selected.png'),
    ('OPTIONS', O + 'Buttons/Options.png'), ('OPTIONS_SEL', O + 'Buttons/Options_Selected.png'),
    ('CREDITS', B + 'Credits.png'), ('CREDITS_SEL', B + 'Credits_Selected.png'),
    ('BACK', B + 'Back.png'), ('BACK_SEL', B + 'Back_Selected.png'),
    ('BACK_WHITE', B + 'Back_White.png'), ('BACK_WHITE_SEL', B + 'Back_White_Selected.png'),
    ('EXIT', B + 'ExitButton/Exit.png'), ('EXIT_SEL', B + 'ExitButton/Exit_Selected.png'),
    ('STORY', B + 'ModeIcons/Story.png'), ('STORY_SEL', B + 'ModeIcons/Story_Selected.png'),
    ('ENDLESS', B + 'ModeIcons/Endless.png'), ('ENDLESS_SEL', B + 'ModeIcons/Endless_Selected.png'),
    ('TURN', O + 'Buttons/Turn.png'),
    ('ANALOG', O + 'Buttons/Analog.png'), ('ANALOG_SEL', O + 'Buttons/Analog_Selected.png'),
    ('STICK', O + 'Stick.png'),
    ('CHECK', 'YCTPTextures/Check.png'),
    ('HEAD', 'MenuTextures/LoadingHead/HeadSpin0000.png'),
    # PlayerSettings.defaultCursor (64x64, hotspot 10,2): la mano de Baldi.
    ('CURSOR', 'Miscellaneous/CursorSprite.png'),
    # Fondo de la pantalla baja en la pausa: la pared de ladrillo del colegio.
    ('BRICK', 'SchoolHouse/WallTextures/WhiteBrickWall.png'),
    # Boton nuevo del port (no existe en el original): lo dibuja
    # tools/make_menu_pages.py imitando a Credits.png. Ejecutarlo antes.
    ('CONTROLS', os.path.join(PORT, 'gfx', 'menu_src', 'Controls.png')),
    ('CONTROLS_SEL', os.path.join(PORT, 'gfx', 'menu_src', 'Controls_Selected.png')),
]


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    for f in os.listdir(OUT_DIR):
        os.remove(os.path.join(OUT_DIR, f))
    top_names = []
    for name, rel in TOP:
        im = Image.open(os.path.join(TEX, rel)).convert('RGB').resize((320, 240), Image.LANCZOS)
        fn = 'top_%s.png' % name.lower()
        im.save(os.path.join(OUT_DIR, fn))
        top_names.append(fn)
    with open(os.path.join(PORT, 'gfx', 'menu_top.t3s'), 'w', newline='\n') as fh:
        fh.write('--atlas -f rgb565 -z none\n')
        for fn in top_names:
            fh.write('menu/%s\n' % fn)

    ui = []
    for name, rel in UI:
        im = Image.open(os.path.join(TEX, rel)).convert('RGBA')
        w, h = im.size
        box = im.getchannel('A').point(lambda a: 255 if a > 8 else 0).getbbox() or (0, 0, w, h)
        if name == 'BRICK':
            box = (0, 0, w, h)   # textura de mosaico: entera
        fn = 'ui_%s.png' % name.lower()
        im.crop(box).save(os.path.join(OUT_DIR, fn))
        ui.append((name, fn, w, h, box))
    with open(os.path.join(PORT, 'gfx', 'menu_ui.t3s'), 'w', newline='\n') as fh:
        fh.write('--atlas -f rgba4 -z none\n')
        for _, fn, _, _, _ in ui:
            fh.write('menu/%s\n' % fn)

    # Cabezas del menu de pausa.
    heads = []
    head_box = None
    for prefix in ('HudTextures/PauseHead/Nod%04d.png', 'HudTextures/PauseHead/Shake/HeadShake%04d.png'):
        frames = [Image.open(os.path.join(TEX, prefix % k)).convert('RGBA') for k in range(0, 48, 2)]
        for im in frames:
            b = im.getchannel('A').point(lambda a: 255 if a > 8 else 0).getbbox()
            head_box = b if head_box is None else (min(head_box[0], b[0]), min(head_box[1], b[1]),
                                                   max(head_box[2], b[2]), max(head_box[3], b[3]))
        heads.append(frames)
    hw = int(round((head_box[2] - head_box[0]) * 0.75))
    hh = int(round((head_box[3] - head_box[1]) * 0.75))
    names = []
    for a, frames in enumerate(heads):
        for k, im in enumerate(frames):
            fn = 'head_%d_%02d.png' % (a, k)
            im.crop(head_box).resize((hw, hh), Image.LANCZOS).save(os.path.join(OUT_DIR, fn))
            names.append(fn)
    with open(os.path.join(PORT, 'gfx', 'pause_heads.t3s'), 'w', newline='\n') as fh:
        fh.write('--atlas -f rgba4 -z none\n')
        for fn in names:
            fh.write('menu/%s\n' % fn)

    with open(HEADER, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/make_menu_assets.py. NO EDITAR A MANO.\n\n')
        fh.write('namespace bb {\n\n')
        fh.write('// menu_top.t3x: imagenes a pantalla completa (320x240).\n')
        fh.write('enum MenuTopImage { %s };\n\n' % ', '.join('MTOP_%s = %d' % (n, i) for i, (n, _) in enumerate(TOP)))
        fh.write('// menu_ui.t3x: sprite recortado. (x, y, w, h) = recorte dentro del PNG\n')
        fh.write('// original de (srcW x srcH) pixeles, con Y hacia abajo.\n')
        fh.write('struct MenuSprite { short srcW, srcH, x, y, w, h; };\n')
        fh.write('enum MenuUiImage { %s, MUI_COUNT };\n' % ', '.join('MUI_%s = %d' % (n, i) for i, (n, _, _, _, _) in enumerate(ui)))
        fh.write('static const MenuSprite kMenuSprites[MUI_COUNT] = {\n')
        for name, _, w, h, box in ui:
            fh.write('\t{ %d, %d, %d, %d, %d, %d }, // %s\n' % (w, h, box[0], box[1], box[2] - box[0], box[3] - box[1], name))
        fh.write('};\n\n')
        fh.write('// pause_heads.t3x: %d fotogramas de asentir y otros tantos de negar,\n' % len(heads[0]))
        fh.write('// uno cada 2/60 s (bucle de 0.8 s). Recorte comun (x, y, w, h) de los PNG\n')
        fh.write('// de 128 px, guardado al 75 % (kPauseHeadW x kPauseHeadH).\n')
        fh.write('static const int kPauseHeadFrames = %d;\n' % len(heads[0]))
        fh.write('static const MenuSprite kPauseHead = { 128, 128, %d, %d, %d, %d };\n' % (
            head_box[0], head_box[1], head_box[2] - head_box[0], head_box[3] - head_box[1]))
        fh.write('static const int kPauseHeadW = %d, kPauseHeadH = %d;\n' % (hw, hh))
        fh.write('\n} // namespace bb\n')
    print('top', len(top_names), 'ui', len(ui))


if __name__ == '__main__':
    main()
