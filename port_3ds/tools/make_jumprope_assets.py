#!/usr/bin/env python3
"""Recursos del minijuego de la comba de Playtime (JumpRopeScript).

La cuerda es la Image 'Rope' del canvas JumpRope (800x600, 100x100 a escala
8x6 = pantalla completa) animada por JumpRope.anim: 15 claves (Rope0031..0044
y Rope0046) cada 1/15 s. Cada PNG de 640x480 se reduce a la mitad (320x240) y
se recorta a la caja con alfa, para que el atlas quepa en poca memoria.

Genera:
    gfx/jumprope/rope_NN.png   fotograma NN recortado (no se escribe si vacio)
    gfx/jumprope.t3s           atlas rgba4 (la cuerda tiene bordes suaves)
    include/jumprope_data.h    kRopeFrames[15] = { sheet, x, y, w, h }
"""
import os
import re
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import export_geometry as g  # noqa: E402

PORT = os.path.join(g.ROOT, 'port_3ds')
ANIM = os.path.join(g.ROOT, 'Assets', 'AnimationClip', 'JumpRope.anim')
TEX_DIR = os.path.join(g.ROOT, 'Assets', 'Texture2D', 'HudTextures', 'Jumprope')
OUT_DIR = os.path.join(PORT, 'gfx', 'jumprope')
T3S = os.path.join(PORT, 'gfx', 'jumprope.t3s')
HEADER = os.path.join(PORT, 'include', 'jumprope_data.h')


def main():
    by_guid = {}
    for f in os.listdir(TEX_DIR):
        if f.endswith('.png.meta'):
            by_guid[g.guid_from_meta(os.path.join(TEX_DIR, f))] = os.path.join(TEX_DIR, f[:-5])
    text = open(ANIM, encoding='utf-8').read()
    pptr = text.split('m_PPtrCurves:')[1].split('m_SampleRate')[0]
    keys = re.findall(r'time: ([\d.]+)\s+value: \{fileID: \d+, guid: ([0-9a-f]{32})', pptr)

    os.makedirs(OUT_DIR, exist_ok=True)
    for f in os.listdir(OUT_DIR):
        os.remove(os.path.join(OUT_DIR, f))
    frames = []
    sheet = []
    for i, (t, gu) in enumerate(keys):
        im = Image.open(by_guid[gu]).convert('RGBA').resize((320, 240), Image.LANCZOS)
        box = im.getchannel('A').point(lambda a: 255 if a > 8 else 0).getbbox()
        if not box:
            frames.append((-1, 0, 0, 0, 0, float(t), os.path.basename(by_guid[gu])))
            continue
        name = 'rope_%02d.png' % i
        im.crop(box).save(os.path.join(OUT_DIR, name))
        frames.append((len(sheet), box[0], box[1], box[2] - box[0], box[3] - box[1],
                       float(t), os.path.basename(by_guid[gu])))
        sheet.append(name)

    with open(T3S, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('--atlas -f rgba4 -z none\n')
        for name in sheet:
            fh.write('jumprope/%s\n' % name)
    with open(HEADER, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/make_jumprope_assets.py. NO EDITAR A MANO.\n')
        fh.write('// JumpRope.anim: clave k en t = (k + 1) / 15 s; antes de la primera, la\n')
        fh.write('// primera. (x, y, w, h) en la imagen reducida a 320x240; sheet -1 = vacia.\n\n')
        fh.write('namespace bb {\n\n')
        fh.write('struct RopeFrame { int sheet; short x, y, w, h; };\n')
        fh.write('static const int kRopeFrames_count = %d;\n' % len(frames))
        fh.write('static const float kRopeAnimLength = %.4ff;\n' % max(f[5] for f in frames))
        fh.write('static const RopeFrame kRopeFrames[%d] = {\n' % len(frames))
        for f in frames:
            fh.write('\t{ %d, %d, %d, %d, %d }, // t %.3f %s\n' % (f[0], f[1], f[2], f[3], f[4], f[5], f[6]))
        fh.write('};\n\n} // namespace bb\n')
    print('frames', len(frames), 'en atlas', len(sheet))


if __name__ == '__main__':
    main()
