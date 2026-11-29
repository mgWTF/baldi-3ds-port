#!/usr/bin/env python3
"""Exporta los props de School.unity (taquillas, mesas, sillas y maquinas
expendedoras) como quads para el port 3DS.

Las mallas de estos objetos no son quads builtin: estan en Assets/Mesh/*.asset
como mallas combinadas con vertices (pos, normal, tangente, uv) e indices.
Este modulo decodifica esas mallas, aplica la transformacion mundo y convierte
los pares de triangulos en quads para reutilizar GeoQuad/school.t3s.

Tambien extrae los BoxCollider de los objetos padre para la colision 2D.
"""
import os
import re
import struct

import export_geometry as g

PROP_MATERIALS = {
    '27ca52372ea607b468fc180fc63c8a1e',  # Desk (wood)
    '7737639b5e64a25419c50fba691baa47',  # Locker
    '5aff6efce99a5c6429010082bd499d44',  # Locker_Side
    '3d376423ff803ea4bba4a634d339539e',  # BSODAMachine
    '2a85bcc38434d394c9e02d34ef00d87f',  # BSODA_Side (color plano)
    '7086ede86596f0c4fb235dde86df1721',  # ZestyMachine
}

PROP_COLLIDERS = {
    'Locker', 'Chair', 'Desk', 'StudentDesk', 'LunchTable',
    'BSODAMachine', 'ZestyMachine',
}


def mesh_path_by_guid():
    result = {}
    for dirpath, _, files in os.walk(os.path.join(g.ROOT, 'Assets')):
        for f in files:
            if not f.endswith('.meta'):
                continue
            p = os.path.join(dirpath, f)
            try:
                txt = open(p, encoding='utf-8', errors='replace').read(300)
            except OSError:
                continue
            guid = g.guid(txt)
            if guid and p.endswith('.asset.meta'):
                result[guid] = p[:-5]
    return result


def _hex_field(lines, name):
    """Lee un campo hexadecimal que Unity parte en varias lineas con '\\'."""
    out = []
    for ln in lines:
        s = ln.strip()
        if not s.startswith(name + ':') and not out:
            continue
        if not out:
            v = s.split(':', 1)[1].strip()
            if v.startswith('"'):
                v = v[1:]
        else:
            v = s
        if v.endswith('\\'):
            v = v[:-1]
            more = True
        elif v.endswith('"'):
            v = v[:-1]
            more = False
        else:
            more = False
        out.append(v)
        if not more:
            break
    return ''.join(c for c in ''.join(out) if c in '0123456789abcdefABCDEF')


def decode_mesh(path):
    """Devuelve (vertices[(pos,uv)], indices) de un .asset de Unity."""
    file_blocks = list(g.blocks(path))
    if not file_blocks:
        return [], []
    lines = file_blocks[0][1]
    n = int(g.field(lines, 'm_VertexCount', '0'))
    data_size = int(g.field(lines, 'm_DataSize', '0'))
    if not n:
        return [], []
    stride = data_size // n
    channels = []
    for ln in lines:
        s = ln.strip()
        if s.startswith('- stream:'):
            channels.append({'offset': 0, 'dim': 0})
        elif channels and s.startswith('offset:'):
            channels[-1]['offset'] = int(s.split(':', 1)[1])
        elif channels and s.startswith('dimension:'):
            channels[-1]['dim'] = int(s.split(':', 1)[1])
    uv_offset = None
    for ch in channels:
        if ch['dim'] == 2 and ch['offset'] > 0 and uv_offset is None:
            uv_offset = ch['offset']
    if uv_offset is None:
        uv_offset = 40 if stride >= 48 else 0
    # Canal 1 = normal (float3). Sirve para orientar cada cara: Unity
    # descarta las caras traseras y el port ahora tambien.
    normal_offset = None
    if len(channels) > 1 and channels[1]['dim'] == 3:
        normal_offset = channels[1]['offset']

    raw = bytes.fromhex(_hex_field(lines, '_typelessdata'))
    verts = []
    for i in range(n):
        base = i * stride
        if base + stride > len(raw):
            break
        pos = struct.unpack_from('<3f', raw, base)
        uv = struct.unpack_from('<2f', raw, base + uv_offset)
        nrm = struct.unpack_from('<3f', raw, base + normal_offset) \
            if normal_offset is not None else None
        verts.append((pos, uv, nrm))

    idx_hex = _hex_field(lines, 'm_IndexBuffer')
    ids = struct.unpack('<%dH' % (len(idx_hex) // 4), bytes.fromhex(idx_hex)) \
        if idx_hex else ()
    return verts, ids


def mesh_quads(verts, ids):
    """Agrupa triangulos en quads (perimetro ordenado). Los triangulos que no
    forman par se devuelven con 3 indices."""
    out = []
    i = 0
    while i + 2 < len(ids):
        a, b, c = int(ids[i]), int(ids[i + 1]), int(ids[i + 2])
        if i + 5 < len(ids):
            d, e, f = int(ids[i + 3]), int(ids[i + 4]), int(ids[i + 5])
            shared = set((a, b, c)) & set((d, e, f))
            if len(shared) == 2:
                ns1 = next(x for x in (a, b, c) if x not in shared)
                s1, s2 = sorted(shared)
                ns2 = next(x for x in (d, e, f) if x not in shared)
                out.append((ns1, s1, ns2, s2))
                # El segundo triangulo ya esta dentro del quad: antes se
                # volvia a emitir y duplicaba la mitad de cada mueble.
                i += 6
                continue
        out.append((a, b, c))
        i += 3
    return out


def collect(scene_blocks, materials, textures_by_guid):
    """Devuelve (source_quads, prop_boxes).

    source_quads usa el mismo formato que export_geometry: (pts, name, mat, uv).
    """
    allblocks = {bid: ln for bid, ln in scene_blocks}
    gameobjects = {}
    go_active = {}
    transforms = {}
    mesh_filters = {}
    renderers = {}
    colliders = {}
    for bid, ln in allblocks.items():
        m = re.search(r'!u!(\d+)', ln[0])
        cls = m.group(1) if m else ''
        name = g.field(ln, 'm_Name')
        if cls == '1' and name is not None:
            gameobjects[bid] = name
            go_active[bid] = g.field(ln, 'm_IsActive', '1') == '1'
        elif cls == '4':
            transforms[bid] = {
                'go': g.fid(g.field(ln, 'm_GameObject')),
                'pos': g.vec3(g.field(ln, 'm_LocalPosition')),
                'rot': g.quat(g.field(ln, 'm_LocalRotation')),
                'scale': g.vec3(g.field(ln, 'm_LocalScale')),
                'father': g.fid(g.field(ln, 'm_Father')),
            }
        elif cls == '33':
            mesh_filters[bid] = (g.fid(g.field(ln, 'm_GameObject')),
                                 g.field(ln, 'm_Mesh'))
        elif cls == '23':
            renderers[bid] = (g.fid(g.field(ln, 'm_GameObject')),
                              [g.guid(x) for x in ln if 'guid:' in x],
                              g.field(ln, 'm_Enabled', '1') == '1')
        elif cls == '65':
            colliders[g.fid(g.field(ln, 'm_GameObject'))] = ln

    go2t = {t['go']: tid for tid, t in transforms.items()}

    def active_in_hierarchy(go):
        # Restos desactivados de School.unity (Old/PrototypeStuff,
        # CafHallwayOld, una Locker suelta...) no existen en el juego.
        tid = go2t.get(go)
        seen = set()
        while tid and tid in transforms and tid not in seen:
            seen.add(tid)
            if not go_active.get(transforms[tid]['go'], True):
                return False
            tid = transforms[tid]['father']
        return True

    def world_matrix(tid):
        chain = []
        seen = set()
        while tid and tid in transforms and tid not in seen:
            seen.add(tid)
            chain.append(transforms[tid])
            tid = transforms[tid]['father']
        m = [[1.0 if i == j else 0.0 for j in range(4)] for i in range(4)]
        for t in reversed(chain):
            m = g.mat_mul(m, g.trs(t['pos'], t['rot'], t['scale']))
        return m

    meshes = mesh_path_by_guid()
    mesh_cache = {}
    source_quads = []
    for rid, (go, guids, enabled) in renderers.items():
        mat_guid = next((x for x in guids if x in PROP_MATERIALS), None)
        if mat_guid is None:
            continue
        if not enabled or not active_in_hierarchy(go):
            continue
        mf = next((mr for mgo, mr in mesh_filters.values() if mgo == go), None)
        if mf is None:
            continue
        tid = go2t.get(go)
        if tid is None:
            continue
        mtx = world_matrix(tid)
        mat = materials.get(mat_guid, {
            'name': 'prop', 'color': (0.96, 0.96, 0.96, 1.0),
            'texture': None, 'scale': (1.0, 1.0), 'offset': (0.0, 0.0),
        })

        m = re.search(r'guid:\s*([0-9a-f]+)', mf)
        if m and m.group(1) in meshes:
            guid = m.group(1)
            if guid not in mesh_cache:
                mesh_cache[guid] = decode_mesh(meshes[guid])
            verts, ids = mesh_cache[guid]
            nmtx = g.normal_matrix(mtx)
            for indices in mesh_quads(verts, ids):
                if max(indices) >= len(verts):
                    continue
                pts = [g.transform_point(mtx, verts[i][0]) for i in indices]
                uv = [verts[i][1] for i in indices]
                if verts[indices[0]][2] is not None:
                    # Orden de vertices con el convenio del port: la cara
                    # frontal mira hacia -cross(p1-p0, p2-p0). Se decide con
                    # la normal real del vertice (transformada al mundo).
                    n = [0.0, 0.0, 0.0]
                    for i in indices:
                        wn = g.apply3(nmtx, verts[i][2])
                        n = [n[k] + wn[k] for k in range(3)]
                    if g.dot3(g.face_cross(pts), n) > 0.0:
                        pts.reverse()
                        uv.reverse()
                source_quads.append((pts, gameobjects.get(go, 'prop'), mat, uv))
        elif g.fid(mf) == g.BUILTIN_QUAD_GUID or '10210' in mf:
            # Caras frontales de las maquinas expendedoras: quad builtin.
            pts = [g.transform_point(mtx, c) for c in
                   [(-0.5, -0.5, 0), (0.5, -0.5, 0),
                    (0.5, 0.5, 0), (-0.5, 0.5, 0)]]
            uv = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
            if g.det3(mtx) < 0.0:
                # Escala negativa: Unity invierte la cara visible.
                pts.reverse()
                uv.reverse()
            source_quads.append((pts, gameobjects.get(go, 'prop'), mat, uv))

    # --- colision de los objetos con BoxCollider -----------------------------
    prop_boxes = []
    for go, name in gameobjects.items():
        # Los duplicados de Unity se llaman "Locker (27)", "Chair (3)"...
        # Antes solo entraban los nombres exactos y ~200 taquillas, sillas y
        # mesas no tenian colision.
        base = re.sub(r'\s*\(\d+\)$', '', name)
        if base not in PROP_COLLIDERS or go not in colliders:
            continue
        ln = colliders[go]
        if g.field(ln, 'm_IsTrigger', '0') != '0':
            continue
        if g.field(ln, 'm_Enabled', '1') != '1' or not active_in_hierarchy(go):
            continue
        tid = go2t.get(go)
        if tid is None:
            continue
        mtx = world_matrix(tid)
        center = g.vec3(g.field(ln, 'm_Center'))
        size = g.vec3(g.field(ln, 'm_Size'))
        corners = []
        for sx in (-0.5, 0.5):
            for sy in (-0.5, 0.5):
                for sz in (-0.5, 0.5):
                    p = (center[0] + sx * size[0],
                         center[1] + sy * size[1],
                         center[2] + sz * size[2])
                    corners.append(g.transform_point(mtx, p))
        xs = [p[0] for p in corners]
        zs = [p[2] for p in corners]
        prop_boxes.append((min(xs), max(xs), min(zs), max(zs)))

    return source_quads, prop_boxes
