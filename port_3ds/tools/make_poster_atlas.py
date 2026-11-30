#!/usr/bin/env python3
"""Posteres de la escuela a mas resolucion (atlas aparte: gfx/posters.t3s).

Todas las texturas de la escuela van en un unico atlas de 1024x1024 (el maximo
de la GPU) y make_school_textures.ps1 las reduce a 128 px. Los posteres
originales miden 256x256 y su texto no se leia (primera critica). A 256 no
caben los 21 en otro atlas de 1024 (solo 16), asi que van a 200x200: 5x5
huecos, 1.56 veces la resolucion de antes, en RGB565 (2 MB).

  - gfx/posters/NN_nombre.png: cada poster a POSTER_SIZE, aplanado sobre blanco.
  - gfx/school_tex/NN_nombre.png: el mismo poster a 8x8 (solo para no cambiar
    los indices del atlas de la escuela; no se ve).
  - gfx/posters.t3s y include/poster_data.h: kPosterOfTex[i] = indice en el
    atlas de posteres de la textura i de la escuela, o -1.

main.cpp lleva el atlas de posteres en la unidad de textura 1: cada vertice
elige textura con su alfa (1 = escuela, 0 = posteres).

Ejecutar despues de make_school_textures.ps1 (que vuelve a poner los posteres
a 128 en school_tex).

    python tools/make_poster_atlas.py [carpeta_de_salida]

La carpeta de salida (por defecto port_3ds/) tiene la misma estructura que
port_3ds: gfx/..., include/....
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ROOT = os.path.dirname(PORT)
POSTER_SIZE = 200
PLACEHOLDER = 8


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else PORT
    rows = [l.rstrip('\n').split('\t') for l in open(os.path.join(HERE, 'school_textures.tsv'), encoding='utf-8')]
    os.makedirs(os.path.join(out, 'gfx', 'posters'), exist_ok=True)
    os.makedirs(os.path.join(out, 'gfx', 'school_tex'), exist_ok=True)
    os.makedirs(os.path.join(out, 'include'), exist_ok=True)

    mapping = [-1] * len(rows)
    names = []
    for idx, src, png, mode in rows:
        idx = int(idx)
        if '/Posters/' not in src:
            continue
        im = Image.open(os.path.join(ROOT, src)).convert('RGBA')
        flat = Image.new('RGBA', im.size, (255, 255, 255, 255))
        flat.alpha_composite(im)
        flat = flat.convert('RGB')
        flat.resize((POSTER_SIZE, POSTER_SIZE), Image.LANCZOS).save(os.path.join(out, 'gfx', 'posters', png))
        flat.resize((PLACEHOLDER, PLACEHOLDER), Image.LANCZOS).save(os.path.join(out, 'gfx', 'school_tex', png))
        mapping[idx] = len(names)
        names.append(png)

    with open(os.path.join(out, 'gfx', 'posters.t3s'), 'w', newline='\n') as f:
        f.write('--atlas -f rgb565 -z none\n')
        for png in names:
            f.write('posters/%s\n' % png)
    with open(os.path.join(out, 'include', 'poster_data.h'), 'w', newline='\n') as f:
        f.write('#pragma once\n\n')
        f.write('// Generado por tools/make_poster_atlas.py. NO EDITAR A MANO.\n\n')
        f.write('// Indice en posters.t3x de cada textura de la escuela (school.t3x), o -1.\n')
        f.write('static const int kPosterCount = %d;\n' % len(names))
        f.write('static const signed char kPosterOfTex[%d] = {\n\t' % len(rows))
        f.write(', '.join('%d' % m for m in mapping))
        f.write('\n};\n')
    print('posteres: %d a %dx%d' % (len(names), POSTER_SIZE, POSTER_SIZE))


if __name__ == '__main__':
    main()
