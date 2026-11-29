#!/usr/bin/env python3
"""Sprites del nivel del final secreto (Secret.unity).

La geometria sale de `export_geometry.py --scene Secret`. Aqui van los
SpriteRenderer con Billboard del nivel: el platano, el Baldi quieto (su
padre esta girado y escalado 3x5x23, asi que sale deformado) y "filename2"
(que tiene el trigger y la grabacion). Genera:
    gfx/secret_sprites.t3s       atlas rgba5551
    include/secret_data.h        posicion, medio tamano y subtextura de cada
                                 sprite, el jugador, el trigger y la grabacion
"""
import math
import os
import re
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import export_geometry as g  # noqa: E402

PORT = os.path.dirname(HERE)
SCENE = os.path.join(g.ROOT, 'Assets', 'Scene', 'Secret.unity')
OUT_DIR = os.path.join(PORT, 'gfx', 'secret')
HEADER = os.path.join(PORT, 'include', 'secret_data.h')
MAX_SIZE = 256


def main():
    blocks = list(g.blocks(SCENE))
    by_id = {bid: ln for bid, ln in blocks}
    textures = g.load_textures_by_guid()
    transforms = {}
    names = {}
    for bid, ln in blocks:
        if g.field(ln, 'm_LocalPosition') is not None:
            transforms[g.fid(g.field(ln, 'm_GameObject'))] = bid
        if g.field(ln, 'm_Name') is not None and any(x.strip().startswith('- component:') for x in ln):
            names[bid] = g.field(ln, 'm_Name')

    def world(go):
        tid = transforms[go]
        chain = []
        while tid and tid in by_id:
            ln = by_id[tid]
            chain.append(g.trs(g.vec3(g.field(ln, 'm_LocalPosition')), g.quat(g.field(ln, 'm_LocalRotation')),
                               g.vec3(g.field(ln, 'm_LocalScale'))))
            tid = g.fid(g.field(ln, 'm_Father'))
        m = [[1.0 if i == j else 0.0 for j in range(4)] for i in range(4)]
        for t in reversed(chain):
            m = g.mat_mul(m, t)
        return m

    def active(go):
        tid = transforms.get(go)
        while tid and tid in by_id:
            owner = g.fid(g.field(by_id[tid], 'm_GameObject'))
            if g.field(by_id[owner], 'm_IsActive', '1') != '1':
                return False
            tid = g.fid(g.field(by_id[tid], 'm_Father'))
        return True

    def quat_mul(a, b):
        ax, ay, az, aw = a
        bx, by, bz, bw = b
        return (aw * bx + ax * bw + ay * bz - az * by,
                aw * by - ax * bz + ay * bw + az * bx,
                aw * bz + ax * by - ay * bx + az * bw,
                aw * bw - ax * bx - ay * by - az * bz)

    def quat_matrix(q):
        x, y, z, w = q
        return [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]

    def world_rotation(tid):
        # Transform.rotation: producto de las rotaciones locales (la escala no
        # uniforme no entra).
        chain = []
        while tid and tid in by_id:
            chain.append(g.quat(g.field(by_id[tid], 'm_LocalRotation')))
            tid = g.fid(g.field(by_id[tid], 'm_Father'))
        q = (0.0, 0.0, 0.0, 1.0)
        for r in reversed(chain):
            q = quat_mul(q, r)
        return q

    sprites = []
    for bid, ln in blocks:
        if 'm_Sprite:' not in '\n'.join(ln) or g.field(ln, 'm_SortingOrder') is None:
            continue
        go = g.fid(g.field(ln, 'm_GameObject'))
        if not active(go):
            continue
        tex = textures.get(g.guid(g.field(ln, 'm_Sprite')))
        if not tex:
            continue
        # Billboard.cs: rotation = la de la camara. Con un padre girado y de
        # escala no uniforme, Unity guarda localRotation = inv(padre.rotation)
        # * camara, asi que el sprite queda: matriz del padre * inv(rotacion
        # del padre) * camara * escala local. K = matriz del padre (3x3) *
        # inv(rotacion del padre); el port multiplica K por la camara.
        meta = open(tex + '.meta', encoding='utf-8', errors='replace').read()
        ppu = float(re.search(r'spritePixelsToUnits:\s*([\d.]+)', meta).group(1))
        pw, ph = Image.open(tex).size
        tl = by_id[transforms[go]]
        ls = g.vec3(g.field(tl, 'm_LocalScale'))
        father = g.fid(g.field(tl, 'm_Father'))
        if father and father in by_id:
            pm = world(g.fid(g.field(by_id[father], 'm_GameObject')))
            pr = quat_matrix(world_rotation(father))
            K = [[sum(pm[i][k] * pr[j][k] for k in range(3)) for j in range(3)] for i in range(3)]
        else:
            K = [[1.0 if i == j else 0.0 for j in range(3)] for i in range(3)]
        c = g.transform_point(world(go), (0.0, 0.0, 0.0))
        sprites.append((names.get(go, '?'), tex, c, pw / ppu * ls[0], ph / ppu * ls[1], K))
    sprites.sort(key=lambda s: s[0])

    os.makedirs(OUT_DIR, exist_ok=True)
    for f in os.listdir(OUT_DIR):
        os.remove(os.path.join(OUT_DIR, f))
    files = []
    for i, (name, tex, _, _, _, _) in enumerate(sprites):
        im = Image.open(tex).convert('RGBA')
        k = min(1.0, MAX_SIZE / float(max(im.size)))
        if k < 1.0:
            im = im.resize((max(1, int(im.width * k)), max(1, int(im.height * k))), Image.LANCZOS)
        fn = 'spr_%02d.png' % i
        im.save(os.path.join(OUT_DIR, fn))
        files.append(fn)
    with open(os.path.join(PORT, 'gfx', 'secret_sprites.t3s'), 'w', newline='\n') as fh:
        fh.write('--atlas -f rgba5551 -z none\n')
        for fn in files:
            fh.write('secret/%s\n' % fn)

    # Jugador, filename2 (trigger r 30 + grabacion) y la puerta (DoorScript).
    player = next(go for go, n in names.items() if n == 'Player')
    fn2 = next(go for go, n in names.items() if n == 'filename2')
    ppos = g.transform_point(world(player), (0.0, 0.0, 0.0))
    fpos = g.transform_point(world(fn2), (0.0, 0.0, 0.0))
    prot = g.quat(g.field(by_id[transforms[player]], 'm_LocalRotation'))

    yaw = math.atan2(2.0 * (prot[3] * prot[1] + prot[0] * prot[2]), 1.0 - 2.0 * (prot[1] ** 2 + prot[0] ** 2))
    caps = [by_id[c] for c in (g.fid(x.split('component:')[1]) for x in by_id[fn2] if 'component:' in x)
            if by_id[c][0].startswith('--- !u!136')]
    radius = float(g.field(caps[0], 'm_Radius')) if caps else 30.0
    door = next(ln for bid, ln in blocks if g.field(ln, 'openingDistance') is not None)

    with open(HEADER, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/make_secret_assets.py desde Secret.unity. NO EDITAR A MANO.\n\n')
        fh.write('namespace bb {\n\n')
        fh.write('// Billboard con padre girado y escalado: esquina (u, v, 0) del sprite (en\n')
        fh.write('// unidades, ya con su escala local) -> centro + K * Rcamara * (u, v, 0).\n')
        fh.write('struct SecretSprite { float x, y, z, w, h; float k[9]; int tex; };\n')
        fh.write('static const int kSecretSprites_count = %d;\n' % len(sprites))
        fh.write('static const SecretSprite kSecretSprites[%d] = {\n' % max(1, len(sprites)))
        for i, (name, tex, c, w, h, K) in enumerate(sprites):
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, { %s }, %d }, // %s (%s)\n' % (
                c[0], c[1], c[2], w, h, ', '.join('%.4ff' % K[r][q] for r in range(3) for q in range(3)),
                i, name, os.path.basename(tex)))
        fh.write('};\n')
        fh.write('static const float kSecretPlayerX = %.3ff, kSecretPlayerZ = %.3ff, kSecretPlayerYaw = %.4ff;\n' % (
            ppos[0], ppos[2], yaw))
        fh.write('// filename2: CapsuleCollider trigger y Script.cs (recording.wav, log 10..500).\n')
        fh.write('static const float kFilename2X = %.3ff, kFilename2Z = %.3ff, kFilename2Radius = %.1ff;\n' % (
            fpos[0], fpos[2], radius))
        fh.write('static const float kSecretDoorOpeningDistance = %.1ff;\n' % float(g.field(door, 'openingDistance')))
        fh.write('\n} // namespace bb\n')
    print('sprites', [s[0] for s in sprites])


if __name__ == '__main__':
    main()
