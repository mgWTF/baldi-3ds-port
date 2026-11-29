#!/usr/bin/env python3
"""Modelo del banner 3D del menu HOME (cia/banner.gltf; luego convert_banner.py).

Entrada: "banner model/scene.gltf" (carpeta junto a Assets).
    "Baldi's Basics - Baldi" por funrecreations, CC-BY-4.0:
    https://sketchfab.com/3d-models/baldis-basics-baldi-c6dcdd0f36db4d3e9735262e92a8fc15

El modelo viene con esqueleto y en pose de T. Cada vertice depende de un solo
hueso (peso 1), asi que la pose se "hornea" aqui en una malla rigida, sin
huesos ni pesos: con skinning el menu HOME de la consola se cuelga.

Estructura de banner extendido de la guia "How to Make a 3D Banner Like an
Official Nintendo 3DS Game" (GBAtemp) y del banner de ClouDS Music FA, que
esta probado en consola:

    COMMON          raiz de la escena
    |-- world       lo que gira el menu HOME (sin animacion propia)
    |   `-- Baldi   malla rigida, material opaco
    `-- name        el titulo (cia/title.svg): cartel con recorte por alfa (MASK 0.5),
                    transform identidad y la posicion ya en los vertices.
                    tools/convert_banner.py lo pone en billboard YAxial (5)
                    para que mire siempre a la camara.

Pose: la de T del modelo (ARM_DOWN_DEG = 0; 90 = brazos pegados al cuerpo).
La camara del menu HOME (tools/pycgfx/banner-camera.gltf) esta en
(0, 1, 44.786) mirando a -Z con 30 grados de campo vertical: en z = 0 se ven
unas 24 unidades de alto (y de -11 a 13).

Salida: cia/banner.gltf + cia/banner.bin + cia/banner_tex.png (colores de
Baldi, 16x16) + cia/banner_logo.png.

    python tools/make_banner_model.py
    python tools/convert_banner.py          (pycgfx + parches -> cia/banner.cgfx)
"""
import json
import os

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
SRC = os.path.join(os.path.dirname(PORT), 'banner model')
OUT = os.path.join(PORT, 'cia')

ARM_DOWN_DEG = 0.0      # 0 = pose de T; 90 = pegados al cuerpo
HEIGHT = 13.0           # altura final de Baldi en unidades del banner
FEET_Y = -11.0          # pies (deja sitio arriba para el logo)

# Logo: cia/title.svg (el titulo en vectores, fondo transparente). Se exporta
# a cia/title.png con Inkscape (si esta instalado y el PNG falta o es mas
# viejo que el SVG) y se reduce a la textura.
TITLE_SVG = os.path.join(OUT, 'title.svg')
TITLE_PNG = os.path.join(OUT, 'title.png')
INKSCAPE = r'C:\Program Files\Inkscape\bin\inkscape.exe'
LOGO_TEX = (256, 64)    # textura del logo (RGBA4 en el CGFX; pycgfx no pasa de 256)
LOGO_W = 26.0           # ancho del cartel en unidades del banner
LOGO_CENTRE = (0.0, 6.0, 0.0)   # mas arriba lo corta la informacion del menu HOME


def load(path):
    g = json.load(open(os.path.join(path, 'scene.gltf')))
    b = open(os.path.join(path, g['buffers'][0]['uri']), 'rb').read()

    def acc(i):
        a = g['accessors'][i]
        v = g['bufferViews'][a['bufferView']]
        n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
        dt = {5126: np.float32, 5125: np.uint32, 5123: np.uint16, 5121: np.uint8}[a['componentType']]
        off = v.get('byteOffset', 0) + a.get('byteOffset', 0)
        size = np.dtype(dt).itemsize * n
        stride = v.get('byteStride', size)
        rows = [np.frombuffer(b, dt, n, off + k * stride) for k in range(a['count'])]
        return np.array(rows).reshape(a['count'], n)
    return g, acc


def quat(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def rot_z(deg):
    c, s = np.cos(np.radians(deg)), np.sin(np.radians(deg))
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])


def baked(g, acc):
    """Vertices, normales, uvs e indices en la pose de reposo, ya sin esqueleto."""
    nodes = g['nodes']

    def local(n):
        if 'matrix' in n:
            return np.array(n['matrix']).reshape(4, 4).T
        m = np.eye(4)
        m[:3, :3] = quat(n.get('rotation', [0, 0, 0, 1])) * np.array(n.get('scale', [1, 1, 1]))
        m[:3, 3] = n.get('translation', [0, 0, 0])
        return m
    parent = {c: i for i, n in enumerate(nodes) for c in n.get('children', [])}

    def world(i):
        m = local(nodes[i])
        while i in parent:
            i = parent[i]
            m = local(nodes[i]) @ m
        return m

    skin = g['skins'][0]
    ibm = acc(skin['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1)
    joints = [world(j) for j in skin['joints']]
    mats = [joints[k] @ ibm[k] for k in range(len(joints))]
    names = [nodes[j]['name'] for j in skin['joints']]

    prim = g['meshes'][0]['primitives'][0]
    at = prim['attributes']
    pos = acc(at['POSITION']).astype(np.float64)
    nrm = acc(at['NORMAL']).astype(np.float64)
    uv = acc(at['TEXCOORD_0']).astype(np.float32)
    jnt = acc(at['JOINTS_0'])[:, 0]
    wgt = acc(at['WEIGHTS_0'])
    assert np.allclose(wgt[:, 0], 1.0), 'el horneado supone un hueso por vertice'
    idx = acc(prim['indices']).reshape(-1)

    P = np.empty_like(pos)
    N = np.empty_like(nrm)
    for k, m in enumerate(mats):
        sel = jnt == k
        P[sel] = pos[sel] @ m[:3, :3].T + m[:3, 3]
        N[sel] = nrm[sel] @ m[:3, :3].T

    # Brazos: giro alrededor del hombro, en el plano frontal.
    for side in ('L', 'R'):
        bones = [i for i, n in enumerate(names)
                 if n.split('_0')[0].split('_end')[0] in
                 ('upper_arm.' + side, 'forearm.' + side, 'hand.' + side)]
        shoulder = joints[names.index(next(n for n in names if n.startswith('upper_arm.' + side)))][:3, 3]
        sign = -1.0 if shoulder[0] > 0 else 1.0
        r = rot_z(sign * ARM_DOWN_DEG)
        sel = np.isin(jnt, bones)
        P[sel] = (P[sel] - shoulder) @ r.T + shoulder
        N[sel] = N[sel] @ r.T

    # Escala y colocacion: el eje de giro (x = z = 0) pasa por el centro.
    lo, hi = P.min(0), P.max(0)
    s = HEIGHT / (hi[1] - lo[1])
    centre = np.array([(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2])
    P = (P - centre) * s + np.array([0.0, FEET_Y, 0.0])
    N /= np.linalg.norm(N, axis=1, keepdims=True)
    return P.astype(np.float32), N.astype(np.float32), uv, idx.astype(np.uint16), g


def add(blobs, views, accs, arr, kind, ctype, target=None, minmax=False):
    """Mete un array en el buffer del glTF y devuelve su accessor."""
    off = sum(len(b) for b in blobs)
    data = arr.tobytes()
    v = {'buffer': 0, 'byteOffset': off, 'byteLength': len(data)}
    if target:
        v['target'] = target
    views.append(v)
    a = {'bufferView': len(views) - 1, 'componentType': ctype, 'count': len(arr), 'type': kind}
    if minmax:
        a['min'] = arr.min(0).tolist()
        a['max'] = arr.max(0).tolist()
    accs.append(a)
    blobs.append(data + bytes((-len(data)) % 4))
    return len(accs) - 1


def title_png():
    """cia/title.png desde cia/title.svg (Inkscape, 1024 px de ancho)."""
    import shutil
    import subprocess
    fresh = os.path.exists(TITLE_PNG) and os.path.getmtime(TITLE_PNG) >= os.path.getmtime(TITLE_SVG)
    if not fresh:
        exe = shutil.which('inkscape') or (INKSCAPE if os.path.exists(INKSCAPE) else None)
        if not exe:
            raise SystemExit('hace falta Inkscape para exportar cia/title.svg a cia/title.png')
        subprocess.run([exe, TITLE_SVG, '--export-type=png', '--export-filename=' + TITLE_PNG,
                        '--export-width=1024'], check=True)
    return TITLE_PNG


def make_logo():
    """cia/banner_logo.png: el titulo reducido a LOGO_TEX, con alfa binario (lo
    que vera el recorte en 0.5)."""
    from PIL import Image
    logo = Image.open(title_png()).convert('RGBA')
    logo = logo.crop(logo.getchannel('A').getbbox())
    tw, th = LOGO_TEX
    margin = 2
    scale = min((tw - 2 * margin) / logo.width, (th - 2 * margin) / logo.height)
    w, h = max(1, round(logo.width * scale)), max(1, round(logo.height * scale))
    small = logo.resize((w, h), Image.LANCZOS)
    small.putalpha(small.getchannel('A').point(lambda v: 255 if v >= 128 else 0))
    tex = Image.new('RGBA', (tw, th), (255, 255, 255, 0))
    tex.paste(small, ((tw - w) // 2, (th - h) // 2))
    tex.save(os.path.join(OUT, 'banner_logo.png'))


def write(P, N, uv, idx, g):
    os.makedirs(OUT, exist_ok=True)
    from PIL import Image
    Image.open(os.path.join(SRC, g['images'][0]['uri'])).convert('RGB').save(
        os.path.join(OUT, 'banner_tex.png'))
    make_logo()

    # Cartel del logo, de cara a la camara (+Z), ya colocado en sus vertices.
    lw, (lx, ly, lz) = LOGO_W, LOGO_CENTRE
    lh = lw * LOGO_TEX[1] / LOGO_TEX[0]
    LP = np.array([[lx - lw / 2, ly - lh / 2, lz], [lx + lw / 2, ly - lh / 2, lz],
                   [lx + lw / 2, ly + lh / 2, lz], [lx - lw / 2, ly + lh / 2, lz]], np.float32)
    LN = np.tile(np.array([0, 0, 1], np.float32), (4, 1))
    LUV = np.array([[0, 1], [1, 1], [1, 0], [0, 0]], np.float32)
    LI = np.array([0, 1, 2, 0, 2, 3], np.uint16)

    blobs, views, accs = [], [], []
    prims = []
    for mat, (pos, nrm, tex, ind) in enumerate(((P, N, uv, idx), (LP, LN, LUV, LI))):
        prims.append({
            'attributes': {
                'POSITION': add(blobs, views, accs, pos.astype(np.float32), 'VEC3', 5126, 34962, True),
                'NORMAL': add(blobs, views, accs, nrm.astype(np.float32), 'VEC3', 5126, 34962),
                'TEXCOORD_0': add(blobs, views, accs, tex.astype(np.float32), 'VEC2', 5126, 34962)},
            'indices': add(blobs, views, accs, ind.astype(np.uint16), 'SCALAR', 5123, 34963),
            'material': mat, 'mode': 4})
    with open(os.path.join(OUT, 'banner.bin'), 'wb') as f:
        f.write(b''.join(blobs))

    # doubleSided hace que pycgfx duplique toda la malla (y se pasa de 512 KB);
    # el modelo es cerrado y solo se ve por fuera.
    baldi_mat = {'name': 'Baldi', 'doubleSided': False,
                 'pbrMetallicRoughness': {'baseColorTexture': {'index': 0},
                                          'metallicFactor': 0.0, 'roughnessFactor': 1.0}}
    logo_mat = {'name': 'Logo', 'doubleSided': False, 'alphaMode': 'MASK', 'alphaCutoff': 0.5,
                'pbrMetallicRoughness': {'baseColorTexture': {'index': 1},
                                         'metallicFactor': 0.0, 'roughnessFactor': 1.0}}
    gltf = {
        'asset': {'version': '2.0', 'copyright':
                  "Baldi's Basics - Baldi by funrecreations (CC-BY-4.0)"},
        'scene': 0,
        'scenes': [{'nodes': [0]}],
        'nodes': [{'name': 'COMMON', 'children': [1, 3]},
                  {'name': 'world', 'children': [2]},
                  {'name': 'Baldi', 'mesh': 0},
                  {'name': 'name', 'mesh': 1}],
        'meshes': [{'name': 'Baldi', 'primitives': [prims[0]]},
                   {'name': 'name', 'primitives': [prims[1]]}],
        'materials': [baldi_mat, logo_mat],
        'textures': [{'sampler': 0, 'source': 0}, {'sampler': 1, 'source': 1}],
        'samplers': [{'magFilter': 9728, 'minFilter': 9728, 'wrapS': 33071, 'wrapT': 33071},
                     {'magFilter': 9729, 'minFilter': 9729, 'wrapS': 33071, 'wrapT': 33071}],
        'images': [{'uri': 'banner_tex.png'}, {'uri': 'banner_logo.png'}],
        'buffers': [{'uri': 'banner.bin', 'byteLength': sum(len(b) for b in blobs)}],
        'bufferViews': views,
        'accessors': accs,
    }
    with open(os.path.join(OUT, 'banner.gltf'), 'w') as f:
        json.dump(gltf, f, indent=1)
    print('cia/banner.gltf: Baldi %d vertices (y %.1f..%.1f); logo y %.1f..%.1f' %
          (len(P), P[:, 1].min(), P[:, 1].max(), LP[:, 1].min(), LP[:, 1].max()))


def main():
    g, acc = load(SRC)
    write(*baked(g, acc))


if __name__ == '__main__':
    main()
