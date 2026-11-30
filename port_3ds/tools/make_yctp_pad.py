#!/usr/bin/env python3
"""El aparato del You Can Think Pad, sin antena ni altavoz, para la pantalla
baja entera (gfx/yctp/pad.png, gfx/yctp_bg.t3s, include/yctp_pad.h).

Parte de YCTP2_NoButtons.png (1024x768 = el canvas de 800x600 a x1.28):
  - Quita el altavoz morado y la antena (todo lo que no es el verde del
    aparato ni el azul del titulo).
  - Donde tapaban el marco, lo rellena con el color del pixel del marco mas
    cercano (suavizado). La esquina superior izquierda, que el altavoz tapaba
    entera, se rehace redondeada como las demas.
  - Recorta el cuerpo del aparato (su caja) y lo guarda a PAD_W de ancho.
    hud.cpp lo estira a 320x240 y coloca paneles, textos y teclas con la misma
    transformacion (kPadCrop* en yctp_pad.h).

Los huecos de los paneles siguen transparentes: por ellos se ven los paneles
blancos y el fondo negro, como en el original.

    python tools/make_yctp_pad.py [carpeta_de_salida]   (por defecto port_3ds/)
"""
import os
import sys

import cv2
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ROOT = os.path.dirname(PORT)
SRC = os.path.join(ROOT, 'Assets', 'Texture2D', 'YCTPTextures', 'YCTP2_NoButtons.png')
PAD_W = 512


def clean(src):
    im = np.array(Image.open(src).convert('RGBA')).astype(int)
    r, g, b, a = [im[..., i] for i in range(4)]
    H, W = a.shape
    opaque = a > 128
    green = opaque & (g > r + 15) & (g > b + 15)
    blue_text = (b > r + 60) & (b > g + 20)
    gray = opaque & (np.abs(r - g) < 35) & (np.abs(g - b) < 35) & (g > 80)
    extra = ((a > 0) & ~green & ~blue_text) | gray          # altavoz, antena y su base

    # Silueta: casco convexo del bloque verde grande + esquina redondeada.
    n, lab, stats, _ = cv2.connectedComponentsWithStats(green.astype(np.uint8), 8)
    big = 1 + np.argmax(stats[1:, cv2.CC_STAT_AREA])
    ys, xs = np.where(lab == big)
    hull = cv2.convexHull(np.stack([xs, ys], 1).astype(np.int32))
    body = np.zeros((H, W), np.uint8)
    cv2.fillPoly(body, [hull], 1)
    body = body.astype(bool)
    Y, X = np.mgrid[0:H, 0:W]
    left = 147.0 - (Y - 200) * 0.14            # borde izquierdo medido
    top = 189.0 - (X - 150) * 0.0833           # borde superior medido
    cx0, cy0, R = 147, 189, 55                 # radio como el de las otras esquinas
    region = (X >= left) & (Y >= top) & (X <= 300) & (Y <= 330)
    corner = (X < cx0 + R) & (Y < cy0 + R) & (((X - (cx0 + R)) ** 2 + (Y - (cy0 + R)) ** 2) > R * R)
    newcorner = region & ~corner
    body |= newcorner

    fill = (body & extra) | (newcorner & (a <= 128))
    # Un hueco de panel esta cerrado por el marco: no toca el borde del aparato.
    holes = (a <= 128) & ~extra
    inner = cv2.erode(body.astype(np.uint8), np.ones((7, 7), np.uint8)).astype(bool)
    n2, lab2, st2, _ = cv2.connectedComponentsWithStats((holes & body).astype(np.uint8), 4)
    for k in range(1, n2):
        comp = lab2 == k
        if comp.sum() > 300 and (comp & ~inner).sum() == 0:
            fill[comp] = False

    # Color del pixel del marco mas cercano (los ceros de 'mask' son fuentes).
    src_ok = green & ~fill
    mask = (~src_ok).astype(np.uint8)
    _, labels = cv2.distanceTransformWithLabels(mask, cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL)
    sy, sx = np.where(mask == 0)
    lut_y = np.zeros(labels.max() + 1, int)
    lut_x = np.zeros(labels.max() + 1, int)
    lut_y[labels[sy, sx]] = sy
    lut_x[labels[sy, sx]] = sx
    iy, ix = lut_y[labels], lut_x[labels]
    rgb = im[..., :3].copy()
    rgb[fill] = im[iy[fill], ix[fill], :3]
    blur = cv2.GaussianBlur(rgb.astype(np.uint8), (7, 7), 0).astype(int)
    rgb[fill] = blur[fill]
    alpha = np.where(body, a, 0)
    alpha[fill] = 255
    res = np.dstack([rgb, alpha]).astype(np.uint8)
    x0, y0, w, h = cv2.boundingRect(np.stack(np.where(alpha > 0)[::-1], 1).astype(np.int32))
    return res, (x0, y0, w, h), (W, H)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else PORT
    res, (x0, y0, w, h), (W, H) = clean(SRC)
    pad = Image.fromarray(res, 'RGBA').crop((x0, y0, x0 + w, y0 + h))
    ph = round(h * PAD_W / w)
    pad = pad.resize((PAD_W, ph), Image.LANCZOS)
    a = pad.getchannel('A').point(lambda v: 255 if v >= 128 else 0)   # rgba5551: 1 bit
    pad.putalpha(a)
    os.makedirs(os.path.join(out, 'gfx', 'yctp'), exist_ok=True)
    os.makedirs(os.path.join(out, 'include'), exist_ok=True)
    pad.save(os.path.join(out, 'gfx', 'yctp', 'pad.png'))
    with open(os.path.join(out, 'gfx', 'yctp_bg.t3s'), 'w', newline='\n') as f:
        f.write('-f rgba5551 -z none\nyctp/pad.png\n')
    with open(os.path.join(out, 'include', 'yctp_pad.h'), 'w', newline='\n') as f:
        f.write('#pragma once\n\n')
        f.write('// Generado por tools/make_yctp_pad.py. NO EDITAR A MANO.\n\n')
        f.write('// Caja del aparato (sin antena ni altavoz) dentro de YCTP2_NoButtons.png\n')
        f.write('// (%dx%d px = el canvas de 800x600 a x%.2f). hud.cpp la estira a 320x240.\n' % (W, H, W / 800.0))
        f.write('static const float kPadImageW = %d.0f, kPadImageH = %d.0f;\n' % (W, H))
        f.write('static const float kPadCropX = %d.0f, kPadCropY = %d.0f;\n' % (x0, y0))
        f.write('static const float kPadCropW = %d.0f, kPadCropH = %d.0f;\n' % (w, h))
    print('yctp/pad.png %dx%d (caja %d,%d %dx%d de %dx%d)' % (PAD_W, ph, x0, y0, w, h, W, H))


if __name__ == '__main__':
    main()
