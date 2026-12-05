#!/usr/bin/env python3
"""You Can Think Pad repartido en las dos pantallas (gfx/yctp_bg.t3s,
include/yctp_layout.h).

  Pantalla alta: el YCTP antiguo (YCTP.webp en la raiz del proyecto, el de
  Old/YCTP.png: sin la tapa del teclado), con el titulo azul del YCTP actual
  en lugar del morado con TM. Por sus huecos se ven las marcas, el enunciado,
  Baldi y la respuesta, que dibuja hud.cpp. De su parte baja sale un cable.
  Pantalla baja: el teclado, en un panel con la textura de la tapa del YCTP
  actual (YCTP2_NoButtons.png); el cable entra por arriba. Las dos pantallas
  estan centradas una sobre otra en la consola, asi que el cable (en x = 200
  arriba y x = 160 abajo) se ve continuo.

    python tools/make_yctp_split.py [carpeta_de_salida]   (por defecto port_3ds/)
"""
import os
import sys

import cv2
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ROOT = os.path.dirname(PORT)
OLD = os.path.join(ROOT, 'YCTP.webp')
NEW = os.path.join(ROOT, 'Assets', 'Texture2D', 'YCTPTextures', 'YCTP2_NoButtons.png')

TOP_H = 200.0          # alto del aparato en la pantalla alta (deja sitio al cable)
TOP_Y = 5.0            # su borde de arriba
CABLE_X_TOP = 200.0    # el cable baja por el centro de la pantalla alta
PANEL = (10, 30, 300, 204)   # panel del teclado en la pantalla baja (x, y, w, h)


def nearest_fill(rgb, fill, sources):
    """Pinta 'fill' con el color del pixel de 'sources' mas cercano (suavizado)."""
    mask = (~sources).astype(np.uint8)
    _, labels = cv2.distanceTransformWithLabels(mask, cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL)
    sy, sx = np.where(mask == 0)
    lut_y = np.zeros(labels.max() + 1, int)
    lut_x = np.zeros(labels.max() + 1, int)
    lut_y[labels[sy, sx]] = sy
    lut_x[labels[sy, sx]] = sx
    out = rgb.copy()
    out[fill] = rgb[lut_y[labels][fill], lut_x[labels][fill]]
    blur = cv2.GaussianBlur(out.astype(np.uint8), (5, 5), 0).astype(int)
    out[fill] = blur[fill]
    return out


def new_title():
    """El titulo azul 'You Can Think Pad' del YCTP actual, con su alfa."""
    im = np.array(Image.open(NEW).convert('RGBA')).astype(int)
    r, g, b, a = [im[..., i] for i in range(4)]
    box = (340, 180, 665, 230)
    sub = im[box[1]:box[3], box[0]:box[2]]
    r, g, b, a = [sub[..., i] for i in range(4)]
    blue = np.clip((b - np.maximum(r, g) - 20) * 3, 0, 255)       # cuanto azul hay
    rgba = np.dstack([np.zeros_like(r), np.zeros_like(g), np.full_like(b, 200), blue]).astype(np.uint8)
    t = Image.fromarray(rgba, 'RGBA')
    return t.crop(t.getchannel('A').getbbox())


def top_device():
    im = np.array(Image.open(OLD).convert('RGBA')).astype(int)
    r, g, b, a = [im[..., i] for i in range(4)]
    H, W = a.shape
    op = a > 128
    green = op & (g > r + 15) & (g > b + 15)
    # Fuera el titulo morado (con su borde suavizado): se rellena de marco.
    Y, X = np.mgrid[0:H, 0:W]
    zone = (Y > 360) & (Y < 405) & (X > 375) & (X < 625)
    purple = zone & op & ~green
    purple = cv2.dilate(purple.astype(np.uint8), np.ones((3, 3), np.uint8)).astype(bool) & zone
    rgb = nearest_fill(im[..., :3], purple, green & ~purple)
    dev = Image.fromarray(np.dstack([rgb, a]).astype(np.uint8), 'RGBA')
    # Titulo nuevo, centrado donde estaba el viejo (sin el TM, un poco mas ancho).
    t = new_title()
    tw = 220
    t = t.resize((tw, round(t.height * tw / t.width)), Image.LANCZOS)
    dev.alpha_composite(t, (500 - tw // 2, 384 - t.height // 2))

    # Huecos (transparentes dentro del marco).
    n0, lab0, st0, _ = cv2.connectedComponentsWithStats(green.astype(np.uint8), 8)
    frame = lab0 == 1 + np.argmax(st0[1:, cv2.CC_STAT_AREA])     # el marco
    ys, xs = np.where(frame)
    hull = cv2.convexHull(np.stack([xs, ys], 1).astype(np.int32))
    body = np.zeros((H, W), np.uint8)
    cv2.fillPoly(body, [hull], 1)
    holes = ((a <= 128) & (body > 0)).astype(np.uint8)
    n, lab, st, _ = cv2.connectedComponentsWithStats(holes, 4)
    rects = sorted([tuple(st[k][:4]) for k in range(1, n) if st[k][4] > 500], key=lambda q: (q[1] // 60, q[0]))
    assert len(rects) == 6, rects
    results = sorted([q for q in rects if q[2] < 120], key=lambda q: q[1])
    big = [q for q in rects if q[2] >= 120]
    text = max(big, key=lambda q: q[2] * q[3] if q[1] < 640 else 0)
    bottom = sorted([q for q in big if q is not text], key=lambda q: q[0])
    feed, answer = bottom

    # Escala a la pantalla alta: el centro del borde de abajo del marco en x = 200.
    oy0 = int(np.where(op.any(1))[0].min())
    oy1 = int(np.where(op.any(1))[0].max())
    ox0 = int(np.where(op.any(0))[0].min())
    ox1 = int(np.where(op.any(0))[0].max())
    s = TOP_H / (oy1 - oy0 + 1)
    frame_bottom = ys.max()
    bottom_cx = xs[ys > frame_bottom - 6].mean()
    offx = CABLE_X_TOP - bottom_cx * s
    offy = TOP_Y - oy0 * s
    crop = dev.crop((ox0, oy0, ox1 + 1, oy1 + 1))
    w, h = round(crop.width * s), round(crop.height * s)
    small = crop.resize((w, h), Image.LANCZOS)
    small.putalpha(small.getchannel('A').point(lambda v: 255 if v >= 128 else 0))
    dx, dy = offx + ox0 * s, offy + oy0 * s

    def scr(q):
        x, y, w_, h_ = q
        return (offx + x * s, offy + y * s, w_ * s, h_ * s)
    layout = {
        'device': (dx, dy, float(w), float(h)),
        'results': [scr(q) for q in results],
        'text': scr(text), 'feed': scr(feed), 'answer': scr(answer),
        'cable_top': offy + frame_bottom * s,
    }
    return small, layout


def key_panel():
    """Panel del teclado: la textura de la tapa del YCTP actual, con borde."""
    im = Image.open(NEW).convert('RGB')
    flap = im.crop((785, 235, 945, 590))           # cara plana de la tapa
    x, y, w, h = PANEL
    face = flap.resize((w, h), Image.LANCZOS)
    panel = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    mask = Image.new('L', (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), radius=18, fill=255)
    panel.paste(face, (0, 0), mask)
    d = ImageDraw.Draw(panel)
    d.rounded_rectangle((0, 0, w - 1, h - 1), radius=18, outline=(33, 95, 0, 255), width=4)
    d.rounded_rectangle((4, 4, w - 5, h - 5), radius=15, outline=(68, 203, 0, 255), width=2)
    return panel


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else PORT
    os.makedirs(os.path.join(out, 'gfx', 'yctp'), exist_ok=True)
    os.makedirs(os.path.join(out, 'include'), exist_ok=True)
    dev, L = top_device()
    dev.save(os.path.join(out, 'gfx', 'yctp', 'top.png'))
    key_panel().save(os.path.join(out, 'gfx', 'yctp', 'keypanel.png'))
    with open(os.path.join(out, 'gfx', 'yctp_bg.t3s'), 'w', newline='\n') as f:
        f.write('--atlas -f rgba5551 -z none\nyctp/top.png\nyctp/keypanel.png\n')
    rect = lambda q: '{ %.1ff, %.1ff, %.1ff, %.1ff }' % q
    with open(os.path.join(out, 'include', 'yctp_layout.h'), 'w', newline='\n') as f:
        f.write('#pragma once\n\n// Generado por tools/make_yctp_split.py. NO EDITAR A MANO.\n\n')
        f.write('// yctp_bg.t3x: 0 = aparato (pantalla alta), 1 = panel del teclado (baja).\n')
        f.write('// Rectangulos { x, y, w, h } en pixeles de su pantalla.\n')
        f.write('struct YctpRect { float x, y, w, h; };\n')
        f.write('static const YctpRect kYctpDevice = %s;\n' % rect(L['device']))
        f.write('static const YctpRect kYctpResultHoles[3] = { %s };\n' % ', '.join(rect(q) for q in L['results']))
        f.write('static const YctpRect kYctpTextHole = %s;\n' % rect(L['text']))
        f.write('static const YctpRect kYctpFeedHole = %s;\n' % rect(L['feed']))
        f.write('static const YctpRect kYctpAnswerHole = %s;\n' % rect(L['answer']))
        f.write('static const float kYctpCableTopY = %.1ff;   // donde sale el cable (x = 200)\n' % L['cable_top'])
        f.write('static const YctpRect kYctpKeyPanel = { %d.0f, %d.0f, %d.0f, %d.0f };\n' % PANEL)
    print('yctp: aparato %s, cable desde y=%.1f' % (tuple(round(v, 1) for v in L['device']), L['cable_top']))


if __name__ == '__main__':
    main()
