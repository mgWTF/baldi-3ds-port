#!/usr/bin/env python3
"""Escena TestRoom.unity (codigo 31718 en el YCTP: "THIS IS WHERE IT ALL BEGAN").

Una sala de pruebas: suelo, paredes y techo hechos con la malla Plane de
Unity y el material TITLE_BG ("Place the holder", Legacy Diffuse, _Color
0.96, filtro de punto), dos caras PlaceFace con Billboard (TestClicker, quieto,
y TestEnemy, que persigue al jugador con AgentTest) y el cielo procedural por
defecto de Unity (Default-Skybox) por los huecos. Genera:
    gfx/testroom.t3s        atlas rgb565: TITLE_BG y un texel blanco (cielo)
    gfx/testroom_face.t3s   atlas rgba5551: PlaceFace
    include/testroom_data.h quads (posicion, UV, color por vertice) y muros
"""
import math
import os
import re

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ROOT = os.path.dirname(PORT)
SCENE = os.path.join(ROOT, 'Assets', 'Scene', 'TestRoom.unity')
GFX = os.path.join(PORT, 'gfx')
OUT_DIR = os.path.join(GFX, 'testroom')
HEADER = os.path.join(PORT, 'include', 'testroom_data.h')

PLANE_MESH = 10209          # malla Plane integrada (10x10, cara hacia +Y)
TITLE_BG_GUID = 'c6bcd69ff05659444ace525cf78e0b6f'
MAT_COLOR = 0.96            # TITLE_BG.mat _Color (Legacy Diffuse, ambiente blanco)
SKY_SCALE = 400.0

# Default-Skybox (Skybox/Procedural por defecto, espacio de color gamma)
# aproximado por altura en grados: suelo gris, horizonte claro, cenit azul.
SKY_BANDS = [
    (-90.0, (0.40, 0.39, 0.37)),
    (-6.0, (0.44, 0.42, 0.40)),
    (-1.0, (0.62, 0.62, 0.62)),
    (0.0, (0.83, 0.86, 0.89)),
    (6.0, (0.72, 0.79, 0.88)),
    (20.0, (0.58, 0.69, 0.84)),
    (45.0, (0.45, 0.59, 0.79)),
    (90.0, (0.36, 0.51, 0.74)),
]
SKY_SEGMENTS = 24


def parse_scene():
    s = open(SCENE, encoding='utf-8').read()
    parts = re.split(r'^--- !u!(\d+) &(\d+).*$', s, flags=re.M)
    objs = {}
    for i in range(1, len(parts), 3):
        objs[int(parts[i + 1])] = (int(parts[i]), parts[i + 2])
    return objs


def v3(text, key):
    m = re.search(key + r': \{x: ([-\d.e]+), y: ([-\d.e]+), z: ([-\d.e]+)', text)
    return tuple(float(x) for x in m.groups())


def quat(text):
    m = re.search(r'm_LocalRotation: \{x: ([-\d.e]+), y: ([-\d.e]+), z: ([-\d.e]+), w: ([-\d.e]+)', text)
    return tuple(float(x) for x in m.groups())


def rotate(q, p):
    x, y, z, w = q
    r = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
         [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
         [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    return tuple(sum(r[i][j] * p[j] for j in range(3)) for i in range(3))


def sub(a, b):
    return tuple(a[i] - b[i] for i in range(3))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return sum(a[i] * b[i] for i in range(3))


def planes(objs):
    """Planes de 'Environment' (todos son hijos directos sin rotacion del padre)."""
    out = []
    for fid, (cls, text) in sorted(objs.items()):
        if cls != 1:
            continue
        name = re.search(r'm_Name: (.*)', text).group(1).strip()
        comps = [int(c) for c in re.findall(r'component: \{fileID: (\d+)\}', text)]
        mesh = [c for c in comps if objs[c][0] == 33]
        rend = [c for c in comps if objs[c][0] == 23]
        if not mesh or not rend or 'fileID: %d,' % PLANE_MESH not in objs[mesh[0]][1]:
            continue
        rtext = objs[rend[0]][1]
        if 'm_Enabled: 1' not in rtext or TITLE_BG_GUID not in rtext:
            continue
        tr = [c for c in comps if objs[c][0] == 4][0]
        ttext = objs[tr][1]
        father = int(re.search(r'm_Father: \{fileID: (\d+)\}', ttext).group(1))
        ftext = objs[father][1]
        assert v3(ftext, 'm_LocalPosition') == (0.0, 0.0, 0.0) and quat(ftext)[3] == 1.0
        out.append((name, v3(ttext, 'm_LocalPosition'), quat(ttext), v3(ttext, 'm_LocalScale')))
    return out


def main():
    objs = parse_scene()
    os.makedirs(OUT_DIR, exist_ok=True)

    # --- texturas ------------------------------------------------------------
    bg = Image.open(os.path.join(ROOT, 'Assets', 'Texture2D', 'TITLE_BG.png')).convert('RGB')
    # 640x480 -> 512x384 (la 3DS no pasa de 1024 y asi cabe en 512x512).
    bg.resize((512, 384), Image.BOX).save(os.path.join(OUT_DIR, 'bg.png'))
    Image.new('RGB', (8, 8), (255, 255, 255)).save(os.path.join(OUT_DIR, 'white.png'))
    face = Image.open(os.path.join(ROOT, 'Assets', 'Texture2D', 'CharacterSprites', 'PlaceFace.png')).convert('RGBA')
    px = face.load()
    for y in range(face.height):
        for x in range(face.width):
            r, g, b, a = px[x, y]
            px[x, y] = (r, g, b, 255) if a >= 128 else (0, 0, 0, 0)
    face.save(os.path.join(OUT_DIR, 'face.png'))
    with open(os.path.join(GFX, 'testroom.t3s'), 'w', newline='\n') as fh:
        fh.write('--atlas -f rgb565 -z none\ntestroom/bg.png\ntestroom/white.png\n')
    with open(os.path.join(GFX, 'testroom_face.t3s'), 'w', newline='\n') as fh:
        fh.write('--atlas -f rgba5551 -z none\ntestroom/face.png\n')

    # --- geometria -------------------------------------------------------------
    quads = []      # (pts[4], uv[4], color[4][3], tex)
    walls = []      # muros verticales: (x0, z0, x1, z1, nx, nz)
    c = MAT_COLOR
    for name, pos, q, sc in planes(objs):
        normal = rotate(q, (0.0, 1.0 if sc[1] >= 0 else -1.0, 0.0))
        for ci in range(10):
            for cj in range(10):
                x0, x1 = -5.0 + ci, -4.0 + ci
                z0, z1 = -5.0 + cj, -4.0 + cj
                local = [(x0, 0.0, z0), (x1, 0.0, z0), (x1, 0.0, z1), (x0, 0.0, z1)]
                pts = []
                for lp in local:
                    r = rotate(q, (lp[0] * sc[0], lp[1] * sc[1], lp[2] * sc[2]))
                    pts.append(tuple(r[k] + pos[k] for k in range(3)))
                uv = [((5.0 - lp[0]) / 10.0, (5.0 - lp[2]) / 10.0) for lp in local]
                # Convenio del port: cara frontal hacia -cross(p1-p0, p2-p0).
                if dot(cross(sub(pts[1], pts[0]), sub(pts[2], pts[0])), normal) > 0.0:
                    pts = [pts[0], pts[3], pts[2], pts[1]]
                    uv = [uv[0], uv[3], uv[2], uv[1]]
                quads.append((pts, uv, [(c, c, c)] * 4, 0))
        if abs(normal[1]) < 0.5:
            xs = [rotate(q, (lx * sc[0], 0.0, lz * sc[2])) for lx, lz in ((-5, -5), (5, 5))]
            a = (xs[0][0] + pos[0], xs[0][2] + pos[2])
            b = (xs[1][0] + pos[0], xs[1][2] + pos[2])
            walls.append((a[0], a[1], b[0], b[1], round(normal[0], 4), round(normal[2], 4), name))

    sky = []
    for bi in range(len(SKY_BANDS) - 1):
        e0, c0 = SKY_BANDS[bi]
        e1, c1 = SKY_BANDS[bi + 1]
        for s in range(SKY_SEGMENTS):
            a0 = 2 * math.pi * s / SKY_SEGMENTS
            a1 = 2 * math.pi * (s + 1) / SKY_SEGMENTS

            def p(e, a):
                er = math.radians(e)
                return (math.cos(er) * math.sin(a), math.sin(er), math.cos(er) * math.cos(a))
            pts = [p(e0, a0), p(e0, a1), p(e1, a1), p(e1, a0)]
            sky.append((pts, [(0.5, 0.5)] * 4, [c0, c0, c1, c1], 1))

    def fmt_quad(qd, scale=1.0):
        pts, uv, cols, tex = qd
        return '\t{ { %s }, { %s }, { %s }, %d },\n' % (
            ', '.join('{ %.4ff, %.4ff, %.4ff }' % tuple(v * scale for v in p) for p in pts),
            ', '.join('{ %.4ff, %.4ff }' % t for t in uv),
            ', '.join('{ %.3ff, %.3ff, %.3ff }' % t for t in cols), tex)

    with open(HEADER, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n// Generado por tools/make_testroom_assets.py. NO EDITAR A MANO.\n')
        fh.write('// TestRoom.unity: Planes con TITLE_BG (_Color 0.96) y cielo por defecto.\n\n')
        fh.write('namespace bb {\n\n')
        fh.write('struct TestRoomQuad {\n\tfloat v[4][3];\n\tfloat uv[4][2];\n\tfloat color[4][3];\n'
                 '\tint   tex;    // 0 = TITLE_BG, 1 = blanco\n};\n\n')
        fh.write('// Cielo: esfera unidad (se escala al dibujar), bandas por altura.\n')
        fh.write('static const int kTestRoomSkyQuads_count = %d;\n' % len(sky))
        fh.write('static const TestRoomQuad kTestRoomSkyQuads[%d] = {\n' % len(sky))
        for qd in sky:
            fh.write(fmt_quad(qd))
        fh.write('};\n\n')
        fh.write('// Planes de la sala (la malla Plane de Unity: rejilla de 10x10).\n')
        fh.write('static const int kTestRoomQuads_count = %d;\n' % len(quads))
        fh.write('static const TestRoomQuad kTestRoomQuads[%d] = {\n' % len(quads))
        for qd in quads:
            fh.write(fmt_quad(qd))
        fh.write('};\n\n')
        fh.write('// Planes verticales (MeshCollider): extremos en XZ y normal de la cara\n'
                 '// visible. Las mallas solo detienen un Raycast por su cara frontal.\n')
        fh.write('struct TestRoomWall { float x0, z0, x1, z1, nx, nz; };\n')
        fh.write('static const int kTestRoomWalls_count = %d;\n' % len(walls))
        fh.write('static const TestRoomWall kTestRoomWalls[%d] = {\n' % len(walls))
        for w in walls:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.1ff, %.1ff }, // %s\n' % w)
        fh.write('};\n\n} // namespace bb\n')
    print('quads', len(quads), 'sky', len(sky), 'walls', len(walls))
    for w in walls:
        print('  ', w)


if __name__ == '__main__':
    main()
