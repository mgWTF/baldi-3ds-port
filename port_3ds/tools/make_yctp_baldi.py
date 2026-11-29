#!/usr/bin/env python3
"""Fotogramas del BaldiFeed del YCTP (BaldiFeed.controller).

    0       Baldi_Idle  (Bald_Frown0000)
    1..24   Baldi_Talk  (Baldi_Talk0000..0023, 60 fps en bucle)
    25..95  Baldi_Frown (Bald_Frown0001..0071, 60 fps a velocidad 0.5, sin bucle)

En pantalla se dibuja a 44x44 (110x110 del prefab x 0.4), asi que se guardan
a 48x48. El alfa del original es 0/255: atlas rgba5551.
"""
import os

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
SRC = os.path.join(os.path.dirname(PORT), 'Assets', 'Texture2D', 'YCTPTextures', 'Baldi')
OUT = os.path.join(PORT, 'gfx', 'yctp_baldi')
SIZE = 48


def main():
    os.makedirs(OUT, exist_ok=True)
    frames = [os.path.join(SRC, 'Frown', 'Bald_Frown0000.png')]
    frames += [os.path.join(SRC, 'Baldi_Talk%04d.png' % i) for i in range(24)]
    frames += [os.path.join(SRC, 'Frown', 'Bald_Frown%04d.png' % i) for i in range(1, 72)]
    names = []
    for i, f in enumerate(frames):
        im = Image.open(f).convert('RGBA')
        # Premultiplicar antes de reducir para que el borde no traiga el RGB
        # de los pixeles transparentes.
        r, g, b, a = im.split()
        pm = Image.merge('RGBA', [Image.composite(c, Image.new('L', im.size, 0), a) for c in (r, g, b)] + [a])
        small = pm.resize((SIZE, SIZE), Image.LANCZOS)
        px = small.load()
        for y in range(SIZE):
            for x in range(SIZE):
                cr, cg, cb, ca = px[x, y]
                if ca >= 128:
                    px[x, y] = (min(255, cr * 255 // ca), min(255, cg * 255 // ca), min(255, cb * 255 // ca), 255)
                else:
                    px[x, y] = (0, 0, 0, 0)
        name = 'f%02d.png' % i
        small.save(os.path.join(OUT, name))
        names.append('yctp_baldi/' + name)
    with open(os.path.join(PORT, 'gfx', 'yctp_baldi.t3s'), 'w', newline='\n') as fh:
        fh.write('--atlas -f rgba5551 -z none\n')
        for n in names:
            fh.write(n + '\n')
    print(len(names), 'fotogramas')


if __name__ == '__main__':
    main()
