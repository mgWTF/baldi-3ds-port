#!/usr/bin/env python3
"""Exporta la escuela de School.unity a headers C++ para el port 3DS.

Genera:
  * include/school_geometry.h  - quads con posicion, UVs, color e indice de textura
  * gfx/school.t3s             - atlas de las texturas usadas por esos quads
  * tools/school_textures.tsv  - manifiesto para make_school_textures.ps1

Los materiales con _MainTex scale>1 se dividen en teselas para que cada
subquad cubra exactamente una repeticion de la textura dentro del atlas.
Las puertas y demas entidades no se exportan todavia.
"""
import math
import os
import re

import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
# --scene Secret: el nivel del final secreto (Secret.unity) con sus propios
# ficheros (secret_*.h, gfx/secret.t3s), simbolos kSecret* y texturas sc_*.
_args = sys.argv[1:]
LEVEL = _args[_args.index('--scene') + 1] if '--scene' in _args else 'School'
SECRET = LEVEL != 'School'
SCENE = os.path.join(ROOT, 'Assets', 'Scene', LEVEL + '.unity')
OUT = os.path.join(ROOT, 'port_3ds', 'include', 'secret_geometry.h' if SECRET else 'school_geometry.h')
COLL_OUT = os.path.join(ROOT, 'port_3ds', 'include', 'secret_collision.h' if SECRET else 'collision_data.h')
DOOR_DATA_H = None if SECRET else os.path.join(ROOT, 'port_3ds', 'include', 'door_data.h')
T3S = os.path.join(ROOT, 'port_3ds', 'gfx', 'secret.t3s' if SECRET else 'school.t3s')
MANIFEST = os.path.join(ROOT, 'port_3ds', 'tools', 'secret_textures.tsv' if SECRET else 'school_textures.tsv')
TEXPFX = 'sc_' if SECRET else ''

BUILTIN_QUAD_GUID = '0000000000000000e000000000000000'
FLAT_WHITE = '__FLAT_WHITE__'


# ---------------------------------------------------------------------------
# Parseo basico del YAML de Unity
# ---------------------------------------------------------------------------

def blocks(path):
    cur_id = None
    cur_lines = []
    with open(path, encoding='utf-8', errors='replace') as fh:
        for line in fh:
            m = re.match(r'^--- !u!(\d+) &(-?\d+)\s*$', line.rstrip('\r\n'))
            if m:
                if cur_id is not None:
                    yield cur_id, cur_lines
                cur_id = int(m.group(2))
                cur_lines = [line.rstrip('\r\n')]
            elif cur_id is not None:
                cur_lines.append(line.rstrip('\r\n'))
    if cur_id is not None:
        yield cur_id, cur_lines


def field(lines, name, default=None):
    for ln in lines:
        if ln.strip().startswith(name + ':'):
            return ln.split(':', 1)[1].strip()
    return default


def vec3(s):
    m = re.search(r'x:\s*([-\d.eE+]+).*?y:\s*([-\d.eE+]+).*?z:\s*([-\d.eE+]+)', s or '')
    return tuple(float(x) for x in m.groups()) if m else (0.0, 0.0, 0.0)


def quat(s):
    m = re.search(r'x:\s*([-\d.eE+]+).*?y:\s*([-\d.eE+]+).*?z:\s*([-\d.eE+]+).*?w:\s*([-\d.eE+]+)', s or '')
    return tuple(float(x) for x in m.groups()) if m else (0.0, 0.0, 0.0, 1.0)


def rgba(s):
    m = re.search(r'r:\s*([-\d.eE+]+).*?g:\s*([-\d.eE+]+).*?b:\s*([-\d.eE+]+).*?a:\s*([-\d.eE+]+)', s or '', re.S)
    return tuple(float(x) for x in m.groups()) if m else (0.8, 0.8, 0.8, 1.0)


def fid(s):
    m = re.search(r'fileID:\s*(-?\d+)', s or '')
    return int(m.group(1)) if m else 0


def guid(s):
    m = re.search(r'guid:\s*([0-9a-f]+)', s or '')
    return m.group(1) if m else ''


def guid_from_meta(path):
    with open(path, encoding='utf-8', errors='replace') as fh:
        for line in fh:
            if line.startswith('guid:'):
                return line.split(':', 1)[1].strip()
    return ''


def mat_mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def trs(pos, rot, scale):
    x, y, z, w = rot
    xx, yy, zz = x * x, y * y, z * z
    xy, xz, yz = x * y, x * z, y * z
    wx, wy, wz = w * x, w * y, w * z
    r = [
        [1 - 2 * (yy + zz), 2 * (xy - wz),     2 * (xz + wy),     0],
        [2 * (xy + wz),     1 - 2 * (xx + zz), 2 * (yz - wx),     0],
        [2 * (xz - wy),     2 * (yz + wx),     1 - 2 * (xx + yy), 0],
        [0,                 0,                 0,                 1],
    ]
    for i in range(3):
        for j in range(3):
            r[i][j] *= scale[j]
    r[0][3], r[1][3], r[2][3] = pos
    return r


def transform_point(m, p):
    return tuple(sum(m[i][j] * p[j] for j in range(3)) + m[i][3] for i in range(3))


# ---------------------------------------------------------------------------
# Materiales y texturas
def det3(m):
    return (m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
            - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
            + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]))


def normal_matrix(m):
    """Cofactores del 3x3 (= det * inversa traspuesta): transforma normales
    sin deformarlas con escalas no uniformes; el factor det mantiene el
    sentido correcto tambien con escalas negativas."""
    c = [[0.0] * 3 for _ in range(3)]
    for i in range(3):
        for j in range(3):
            r = [k for k in range(3) if k != i]
            s = [k for k in range(3) if k != j]
            minor = m[r[0]][s[0]] * m[r[1]][s[1]] - m[r[0]][s[1]] * m[r[1]][s[0]]
            c[i][j] = minor * (-1 if (i + j) % 2 else 1)
    return c


def apply3(m, v):
    return tuple(sum(m[i][j] * v[j] for j in range(3)) for i in range(3))


def dot3(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def face_cross(pts):
    """cross(p1-p0, p2-p0). Convenio del port (igual que el quad builtin de
    Unity): la cara frontal mira hacia -face_cross."""
    a = [pts[1][k] - pts[0][k] for k in range(3)]
    b = [pts[2][k] - pts[0][k] for k in range(3)]
    return (a[1] * b[2] - a[2] * b[1],
            a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0])


# ---------------------------------------------------------------------------

def load_textures_by_guid():
    result = {}
    for dirpath, _, files in os.walk(os.path.join(ROOT, 'Assets')):
        for f in files:
            if f.endswith('.png.meta'):
                meta = os.path.join(dirpath, f)
                g = guid_from_meta(meta)
                if g:
                    result[g] = meta[:-5]
    return result


def load_materials(textures_by_guid):
    materials = {}
    for dirpath, _, files in os.walk(os.path.join(ROOT, 'Assets')):
        for f in files:
            if not f.endswith('.mat'):
                continue
            path = os.path.join(dirpath, f)
            meta = path + '.meta'
            if not os.path.exists(meta):
                continue
            g = guid_from_meta(meta)
            if not g:
                continue
            text = open(path, encoding='utf-8', errors='replace').read()
            name = os.path.splitext(f)[0]

            cm = re.search(r'- _Color:\s*\{([^}]*)\}', text, re.S)
            color = rgba(cm.group(1)) if cm else (0.8, 0.8, 0.8, 1.0)

            mt = re.search(
                r'- _MainTex:\s*\n'
                r'\s*m_Texture:\s*\{fileID:\s*(-?\d+)(?:,\s*guid:\s*([0-9a-f]+))?[^}]*\}\s*\n'
                r'\s*m_Scale:\s*\{x:\s*([-\d.eE+]+),\s*y:\s*([-\d.eE+]+)\}\s*\n'
                r'\s*m_Offset:\s*\{x:\s*([-\d.eE+]+),\s*y:\s*([-\d.eE+]+)\}',
                text)
            texture = None
            scale = (1.0, 1.0)
            offset = (0.0, 0.0)
            if mt:
                tex_file_id = int(mt.group(1))
                tex_guid = mt.group(2) or ''
                if tex_file_id != 0 and tex_guid in textures_by_guid:
                    texture = textures_by_guid[tex_guid]
                scale = (float(mt.group(3)), float(mt.group(4)))
                offset = (float(mt.group(5)), float(mt.group(6)))

            # Standard en modo Cutout (_Mode 1 / _ALPHATEST_ON): ventanas,
            # puertas abiertas y amarillas. En el resto el alfa se ignora.
            cutout = ('_ALPHATEST_ON' in text or
                      re.search(r'- _Mode:\s*1\b', text) is not None)
            materials[g] = {
                'name': name,
                'cutout': cutout,
                'color': color,
                'texture': texture,
                'scale': scale,
                'offset': offset,
            }
    return materials


# ---------------------------------------------------------------------------
# Geometria
# ---------------------------------------------------------------------------

def bilinear(pts, u, v):
    return tuple(
        pts[0][k] * (1-u) * (1-v) +
        pts[1][k] * u * (1-v) +
        pts[2][k] * u * v +
        pts[3][k] * (1-u) * v
        for k in range(3)
    )


def uv_intervals(offset, scale):
    """Divide [offset, offset+scale] en trozos de longitud <=1.

    Devuelve (g0,g1,local0,local1) donde local = g - floor(g0).
    Así cada tesela entra en una sola subtextura del atlas.
    """
    a, b = offset, offset + scale
    lo, hi = min(a, b), max(a, b)
    if hi - lo < 1e-6:
        return [(lo, hi, a - math.floor(lo), b - math.floor(lo))]
    cuts = [lo]
    first = int(math.floor(lo)) + 1
    last = int(math.ceil(hi))
    for i in range(first, last):
        if lo + 1e-6 < i < hi - 1e-6:
            cuts.append(float(i))
    cuts.append(hi)

    out = []
    for g0, g1 in zip(cuts, cuts[1:]):
        base = math.floor(g0 + 1e-6)
        out.append((g0, g1, g0 - base, g1 - base))
    return out


def emit_quad(pts, mat, tex_index, quads, stats):
    """Quad builtin de Unity (muros/suelos/techos): UV 0..1 * scale + offset."""
    scale_u, scale_v = mat['scale']
    off_u, off_v = mat['offset']
    us = uv_intervals(off_u, scale_u)
    vs = uv_intervals(off_v, scale_v)

    for gu0, gu1, lu0, lu1 in us:
        for gv0, gv1, lv0, lv1 in vs:
            if scale_u:
                tu0 = (gu0 - off_u) / scale_u
                tu1 = (gu1 - off_u) / scale_u
            else:
                tu0 = tu1 = 0.0
            if scale_v:
                tv0 = (gv0 - off_v) / scale_v
                tv1 = (gv1 - off_v) / scale_v
            else:
                tv0 = tv1 = 0.0
            sub = [
                bilinear(pts, tu0, tv0),
                bilinear(pts, tu1, tv0),
                bilinear(pts, tu1, tv1),
                bilinear(pts, tu0, tv1),
            ]
            uv = [(lu0, lv0), (lu1, lv0), (lu1, lv1), (lu0, lv1)]
            if mat.get('flip'):
                sub = [sub[0], sub[3], sub[2], sub[1]]
                uv = [uv[0], uv[3], uv[2], uv[1]]
            quads.append((sub, uv, mat['color'], tex_index, mat['name']))
            stats[mat['name']] = stats.get(mat['name'], 0) + 1


def _lerp_vertex(a, b, t):
    pa, ua = a
    pb, ub = b
    return (tuple(pa[k] + (pb[k] - pa[k]) * t for k in range(3)),
            (ua[0] + (ub[0] - ua[0]) * t, ua[1] + (ub[1] - ua[1]) * t))


def _clip_half(poly, axis, k, keep_below):
    """Sutherland-Hodgman contra la recta uv[axis] = k."""
    out = []
    n = len(poly)
    for i in range(n):
        cur, nxt = poly[i], poly[(i + 1) % n]
        dc = cur[1][axis] - k
        dn = nxt[1][axis] - k
        in_c = dc <= 1e-6 if keep_below else dc >= -1e-6
        in_n = dn <= 1e-6 if keep_below else dn >= -1e-6
        if in_c:
            out.append(cur)
        if in_c != in_n and abs(dc - dn) > 1e-12:
            out.append(_lerp_vertex(cur, nxt, dc / (dc - dn)))
    return out


def _poly_area_uv(poly):
    a = 0.0
    for i in range(len(poly)):
        u0, v0 = poly[i][1]
        u1, v1 = poly[(i + 1) % len(poly)][1]
        a += u0 * v1 - u1 * v0
    return abs(a) * 0.5


def emit_prop_poly(pts, uvs, mat, tex_index, quads, stats):
    """Malla de prop (poligono convexo: quad o triangulo con UV por vertice).

    Los UV del vertice se transforman con el _MainTex scale/offset del
    material y el poligono se recorta en las lineas enteras de UV, para que
    cada trozo quepa en una sola repeticion de la textura dentro del atlas
    (el atlas no puede usar GPU_REPEAT). Cada trozo se emite como abanico de
    quads; un resto de triangulo se emite como quad degenerado (c == d).
    """
    su, sv = mat['scale']
    ou, ov = mat['offset']
    poly = [(tuple(p), (uv[0] * su + ou, uv[1] * sv + ov)) for p, uv in zip(pts, uvs)]
    pieces = [poly]
    for axis in (0, 1):
        vals = [v[1][axis] for v in poly]
        lo = int(math.floor(min(vals) + 1e-6))
        hi = int(math.ceil(max(vals) - 1e-6))
        for k in range(lo + 1, hi):
            nxt = []
            for piece in pieces:
                for keep_below in (True, False):
                    part = _clip_half(piece, axis, float(k), keep_below)
                    if len(part) >= 3:
                        nxt.append(part)
            pieces = nxt

    for piece in pieces:
        if len(piece) < 3:
            continue
        if len(pts) >= 3 and _poly_area_uv(piece) < 1e-7 and _poly_area_uv(poly) > 1e-7:
            continue
        cu = sum(v[1][0] for v in piece) / len(piece)
        cv = sum(v[1][1] for v in piece) / len(piece)
        bu, bv = math.floor(cu), math.floor(cv)

        def local(v):
            return (min(1.0, max(0.0, v[1][0] - bu)), min(1.0, max(0.0, v[1][1] - bv)))

        n = len(piece)
        i = 1
        while i + 1 < n:
            if i + 2 < n:
                idx = (0, i, i + 1, i + 2)
                i += 2
            else:
                idx = (0, i, i + 1, i + 1)
                i += 1
            sub = [piece[j][0] for j in idx]
            uv = [local(piece[j]) for j in idx]
            quads.append((sub, uv, mat['color'], tex_index, mat['name']))
            stats[mat['name']] = stats.get(mat['name'], 0) + 1


# Skybox/6 Sided de Unity: Front [+Z], Back [-Z], Left [+X], Right [-X],
# Up [+Y], Down [-Y]. Cada cara vista desde dentro: u hacia la derecha del
# observador y v hacia arriba; Up/Down comparten borde con Front (+Z).
SKY_FACES = {
    '_FrontTex': ([(-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1)],
                  [(0, 0), (1, 0), (1, 1), (0, 1)]),
    '_BackTex':  ([(1, -1, -1), (-1, -1, -1), (-1, 1, -1), (1, 1, -1)],
                  [(0, 0), (1, 0), (1, 1), (0, 1)]),
    '_LeftTex':  ([(1, -1, 1), (1, -1, -1), (1, 1, -1), (1, 1, 1)],
                  [(0, 0), (1, 0), (1, 1), (0, 1)]),
    '_RightTex': ([(-1, -1, -1), (-1, -1, 1), (-1, 1, 1), (-1, 1, -1)],
                  [(0, 0), (1, 0), (1, 1), (0, 1)]),
    '_UpTex':    ([(-1, 1, 1), (1, 1, 1), (1, 1, -1), (-1, 1, -1)],
                  [(0, 0), (1, 0), (1, 1), (0, 1)]),
    '_DownTex':  ([(-1, -1, -1), (1, -1, -1), (1, -1, 1), (-1, -1, 1)],
                  [(0, 0), (1, 0), (1, 1), (0, 1)]),
}


def load_skybox(textures_by_guid):
    """[(slot, ruta_textura)] del material de RenderSettings.m_SkyboxMaterial."""
    sky_guid = ''
    with open(SCENE, encoding='utf-8', errors='replace') as fh:
        for line in fh:
            if 'm_SkyboxMaterial:' in line:
                sky_guid = guid(line)
                break
    if not sky_guid:
        return []
    mat_path = None
    for dirpath, _, files in os.walk(os.path.join(ROOT, 'Assets')):
        for f in files:
            if f.endswith('.mat.meta') and \
                    guid_from_meta(os.path.join(dirpath, f)) == sky_guid:
                mat_path = os.path.join(dirpath, f[:-5])
    if not mat_path:
        return []
    text = open(mat_path, encoding='utf-8', errors='replace').read()
    faces = []
    for slot in SKY_FACES:
        m = re.search(r'- %s:\s*\n\s*m_Texture:\s*\{[^}]*guid:\s*([0-9a-f]+)' % slot, text)
        if m and m.group(1) in textures_by_guid:
            faces.append((slot, textures_by_guid[m.group(1)]))
    return faces


def main():
    textures_by_guid = load_textures_by_guid()
    materials = load_materials(textures_by_guid)

    gameobjects = {}
    go_active = {}
    components = {}
    transforms = {}
    mesh_filters = {}
    renderers = {}

    for bid, ln in blocks(SCENE):
        name = field(ln, 'm_Name')
        if 'm_Component:' in '\n'.join(ln) and name is not None:
            gameobjects[bid] = name
            go_active[bid] = field(ln, 'm_IsActive', '1') == '1'
            components[bid] = [fid(x) for x in ln if x.strip().startswith('- component:')]
        elif 'm_LocalPosition:' in '\n'.join(ln):
            go = fid(field(ln, 'm_GameObject'))
            transforms[bid] = {
                'go': go,
                'pos': vec3(field(ln, 'm_LocalPosition')),
                'rot': quat(field(ln, 'm_LocalRotation')),
                'scale': vec3(field(ln, 'm_LocalScale')),
                'father': fid(field(ln, 'm_Father')),
            }
        elif 'm_Mesh:' in '\n'.join(ln):
            mesh_filters[bid] = (fid(field(ln, 'm_GameObject')),
                                 fid(field(ln, 'm_Mesh')),
                                 guid(field(ln, 'm_Mesh')))
        elif 'm_Materials:' in '\n'.join(ln):
            guids = [guid(x) for x in ln if 'guid:' in x]
            renderers[bid] = (fid(field(ln, 'm_GameObject')), guids,
                              field(ln, 'm_Enabled', '1') == '1')

    go_to_transform = {t['go']: tid for tid, t in transforms.items()}

    def active_in_hierarchy(go):
        # Unity no dibuja ni colisiona nada bajo un GameObject inactivo. En
        # School.unity hay restos desactivados (Old/PrototypeStuff,
        # CafHallwayOld...) con muros, suelos y taquillas que NO existen en
        # el juego; antes se exportaban y tapaban/ensuciaban pasillos.
        tid = go_to_transform.get(go)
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
            m = mat_mul(m, trs(t['pos'], t['rot'], t['scale']))
        return m

    # --- Salidas (EntranceScript) -------------------------------------------
    # Cada salida es un tramo de pasillo (suelo, techo, muros, la puerta
    # amarilla fija 'EntranceDoor' sin script y los 'WallEntrance' guardados
    # 10 u por encima del techo) que Lower()/Raise() mueven 10 u en Y. Van en
    # un grupo aparte, en el orden entrance_0..3 de GameControllerScript.
    entrance_script = {}   # go -> lineas del MonoBehaviour EntranceScript
    gc_lines = None
    for bid, ln in blocks(SCENE):
        txt = '\n'.join(ln)
        if '72abe6c9be4ef67409a0da2fa4112733' in (field(ln, 'm_Script') or ''):
            entrance_script[fid(field(ln, 'm_GameObject'))] = ln
        if 'entrance_0:' in txt:
            gc_lines = ln
    comp_go = {}
    for bid, ln in blocks(SCENE):
        g_ = field(ln, 'm_GameObject')
        if g_:
            comp_go[bid] = fid(g_)
    entrance_gos = []
    if gc_lines is not None and all(fid(field(gc_lines, 'entrance_%d' % i)) in comp_go for i in range(4)):
        entrance_gos = [comp_go[fid(field(gc_lines, 'entrance_%d' % i))] for i in range(4)]

    def entrance_of(go):
        tid = go_to_transform.get(go)
        seen = set()
        while tid and tid in transforms and tid not in seen:
            seen.add(tid)
            g_ = transforms[tid]['go']
            if g_ in entrance_gos:
                return entrance_gos.index(g_)
            tid = transforms[tid]['father']
        return -1

    # 'wall' (MeshRenderer) de cada salida: en la final, Lower() le pone 'map'.
    entrance_wall_go = []
    entrance_map = []
    for e, ego in enumerate(entrance_gos):
        ln = entrance_script[ego]
        entrance_wall_go.append(comp_go[fid(field(ln, 'wall'))])
        entrance_map.append(materials.get(guid(field(ln, 'map'))))
    entrance_src = []      # (pts, name, mat, entrance, kind: 0 comun, 1 wall, 2 map)
    secret_door = []       # (pts, mat_cerrada, mat_abierta) de _DoorIn/_DoorOut
    if SECRET:
        door_mb = None
        for bid, ln in blocks(SCENE):
            if field(ln, 'openingDistance') is not None:
                door_mb = ln
        if door_mb is not None:
            closed = materials.get(guid(field(door_mb, 'closed')))
            opened = materials.get(guid(field(door_mb, 'open')))
            # BaldiDoorOpen usa Legacy Shaders/Diffuse (opaco) con una textura
            # con alfa: Unity ignora el alfa y pinta el RGB que hay debajo
            # (ladrillos alrededor de la hoja y un blanco borroso en el hueco).
            # Se exporta asi ('raw' en el manifiesto): la puerta "buggeada".
            if opened is not None:
                opened = dict(opened, raw=True)
            for go, name in gameobjects.items():
                if name in ('_DoorIn', '_DoorOut'):
                    wm = world_matrix(go_to_transform[go])
                    pts = [transform_point(wm, c) for c in [(-0.5, -0.5, 0), (0.5, -0.5, 0),
                                                            (0.5, 0.5, 0), (-0.5, 0.5, 0)]]
                    secret_door.append((pts, closed, opened, name))
    entrance_solid = []    # (pts, entrance)
    near_exit = []         # AABB del NearTrigger (BoxCollider 1x1x1 escalado)
    exit_trigger = []      # AABB del ExitTrigger (ExitTriggerScript, junto a la puerta)
    for go, name in gameobjects.items():
        if name in ('NearTrigger', 'ExitTrigger'):
            e = entrance_of(go)
            if e >= 0:
                wm = world_matrix(go_to_transform[go])
                pts = [transform_point(wm, (x * 0.5, y * 0.5, z * 0.5))
                       for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)]
                box = (e, min(p[0] for p in pts), max(p[0] for p in pts),
                       min(p[2] for p in pts), max(p[2] for p in pts),
                       (min(p[1] for p in pts) + max(p[1] for p in pts)) * 0.5)
                (near_exit if name == 'NearTrigger' else exit_trigger).append(box)
    near_exit.sort()
    exit_trigger.sort()

    source_quads = []
    hidden_walls = []
    skipped_inactive = 0
    for go, name in gameobjects.items():
        # Grass/Fence: exterior que se ve por ventanas y salidas (la valla es
        # Standard Cutout). Los duplicados de Unity ("Wall (1)", "Wall (2)"...,
        # en Secret.unity) cuentan como el original. ChalkWall: pizarra pegada
        # a un muro (solo se dibuja).
        name = re.sub(r' \(\d+\)$', '', name)
        if name not in ('Floor', 'Ceiling', 'Wall', 'Grass', 'Fence', 'EntranceDoor', 'WallEntrance', 'ChalkWall'):
            continue
        entrance = entrance_of(go)
        if name in ('EntranceDoor', 'WallEntrance') and entrance < 0:
            continue
        if not active_in_hierarchy(go):
            skipped_inactive += 1
            continue
        tid = go_to_transform.get(go)
        if tid is None:
            continue
        mesh_ok = any(mgo == go and mfid == 10210 and mguid == BUILTIN_QUAD_GUID
                      for mid, (mgo, mfid, mguid) in mesh_filters.items())
        # Malla 'Plane' integrada (10x10 unidades en XZ, cara hacia +Y). En
        # Secret.unity hay dos techos asi, uno encima del otro: se exportan los
        # dos y se pelean por la profundidad como en el original.
        is_plane = any(mgo == go and mfid == 10209 and mguid == BUILTIN_QUAD_GUID
                       for mid, (mgo, mfid, mguid) in mesh_filters.items())
        if not mesh_ok and not is_plane:
            continue
        mat_guid = ''
        visible = False
        for rid, (rgo, guids, enabled) in renderers.items():
            if rgo == go and guids:
                mat_guid = guids[0]
                visible = enabled
                break
        if not visible:
            # Renderer desactivado: no se dibuja. Si es un muro sigue
            # contando para la colision.
            if name == 'Wall':
                pts = [transform_point(world_matrix(tid), c)
                       for c in [(-0.5, -0.5, 0), (0.5, -0.5, 0),
                                 (0.5, 0.5, 0), (-0.5, 0.5, 0)]]
                hidden_walls.append(pts)
            continue
        mat = materials.get(mat_guid)
        if mat is None:
            mat = {
                'name': 'default', 'color': (0.8, 0.8, 0.8, 1.0),
                'texture': None, 'scale': (1.0, 1.0), 'offset': (0.0, 0.0),
            }
        wm = world_matrix(tid)
        if is_plane:
            # La rejilla del Plane de Unity: 10x10 celdas de 1x1. Su UV (0,0)
            # esta en la esquina (+5, +5) y (1,1) en (-5, -5).
            # Z-fighting: los dos techos son coplanares. En Unity se mezclan por
            # la precision del z-buffer; en la 3DS (test GREATER) ganaria siempre
            # el primero. Se desplaza cada vertice unas milesimas, distinto en
            # cada plano (el mismo punto, el mismo desplazamiento: sin grietas),
            # para que se crucen a trozos como en el original.
            plane_seed = int(go) & 0xFFFF

            def jitter(lx, lz, seed=plane_seed):
                if abs(lx) > 4.99 or abs(lz) > 4.99:
                    return 0.0          # el borde, pegado a muros y techos vecinos
                h = (int(lx * 7 + 50) * 73856093) ^ (int(lz * 7 + 50) * 19349663) ^ (seed * 83492791)
                return ((h & 0xFFFF) / 65535.0 - 0.5) * 0.02
            for ci in range(10):
                for cj in range(10):
                    x0, x1 = -5.0 + ci, -4.0 + ci
                    z0, z1 = -5.0 + cj, -4.0 + cj
                    local = [(x0, jitter(x0, z0), z0), (x1, jitter(x1, z0), z0),
                             (x1, jitter(x1, z1), z1), (x0, jitter(x0, z1), z1)]
                    if det3(wm) < 0.0:
                        local = [local[0], local[3], local[2], local[1]]
                    ppts = [transform_point(wm, c) for c in local]
                    puv = [((5.0 - c[0]) / 10.0, (5.0 - c[2]) / 10.0) for c in local]
                    source_quads.append((ppts, name, mat, puv))
            continue
        pts = [transform_point(wm, c)
               for c in [(-0.5, -0.5, 0), (0.5, -0.5, 0),
                         (0.5, 0.5, 0), (-0.5, 0.5, 0)]]
        if det3(wm) < 0.0:
            # Escala negativa (p.ej. techos con scale.x = -10): Unity invierte
            # la cara visible. Se marca para emitir el quad con el orden de
            # vertices al reves sin cambiar su mapeado de textura.
            mat = dict(mat, flip=True)
        if entrance >= 0:
            if name in ('Wall', 'EntranceDoor', 'WallEntrance'):
                entrance_solid.append((pts, entrance))
            if go == entrance_wall_go[entrance]:
                entrance_src.append((pts, name, mat, entrance, 1))
                mp = entrance_map[entrance]
                if mp is not None:
                    entrance_src.append((pts, name, dict(mp, flip=mat.get('flip', False)), entrance, 2))
            else:
                entrance_src.append((pts, name, mat, entrance, 0))
            continue
        source_quads.append((pts, name, mat, None))

    # Props: taquillas, mesas, sillas y maquinas expendedoras.
    from export_props import collect as collect_props
    prop_quads, prop_boxes = collect_props(
        [(bid, ln) for bid, ln in blocks(SCENE)], materials, textures_by_guid)
    source_quads.extend(prop_quads)

    # Orden determinista de texturas del atlas. La primera entrada es blanca
    # para materiales sin textura (BlackCeiling solo usa _Color).
    texture_keys = []
    all_mats = [q[2] for q in source_quads] + [q[2] for q in entrance_src] + \
        [m for d in secret_door for m in d[1:3]]
    for mat in all_mats:
        key = mat['texture'] or FLAT_WHITE
        if key not in texture_keys:
            texture_keys.append(key)
    sky_faces = load_skybox(textures_by_guid)
    for _, tex in sky_faces:
        if tex not in texture_keys:
            texture_keys.append(tex)
    texture_keys.sort(key=lambda p: (p != FLAT_WHITE, os.path.basename(p).lower(), p))
    tex_index = {key: i for i, key in enumerate(texture_keys)}

    # Una textura es recortable (alfa 0/1 + alpha test en la GPU) si la usa
    # un material Cutout. Si tambien la usa uno opaco se avisa: en el atlas
    # solo cabe una version.
    cutout_keys = set()
    opaque_keys = set()
    for mat in all_mats:
        key = mat['texture'] or FLAT_WHITE
        (cutout_keys if mat.get('cutout') else opaque_keys).add(key)
    raw_keys = set((m['texture'] or FLAT_WHITE) for m in all_mats if m.get('raw'))
    for key in sorted(cutout_keys & opaque_keys):
        print('AVISO: textura usada como opaca y como cutout:', os.path.basename(key))

    # --- colision 2D de muros ------------------------------------------------
    # Solo los quads llamados "Wall" son solidos. Estan alineados con los ejes
    # X/Z (comprobado en School.unity), asi que basta su AABB en planta. Los
    # huecos de las puertas ya son huecos en esta lista.
    # Los huecos de las puertas ya son huecos en la lista de muros, excepto en
    # dos puertas amarillas de las afueras donde Unity dejo un muro cruzando el
    # hueco. Se lee door_data.h (generado por export_doors.py) y se descartan
    # los muros que pasen por el centro de una puerta.
    door_centers = []
    if DOOR_DATA_H and os.path.exists(DOOR_DATA_H):
        in_entries = False
        with open(DOOR_DATA_H, encoding='utf-8') as fh:
            for line in fh:
                if 'kDoorEntries' in line:
                    in_entries = True
                    continue
                if in_entries and line.startswith('};'):
                    break
                if in_entries:
                    m = re.match(r'\s*\{\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,', line)
                    if m:
                        door_centers.append((float(m.group(1)), float(m.group(2))))

    wall_boxes = []
    wall_pts = [pts for pts, name, _, _ in source_quads if name == 'Wall']
    wall_pts.extend(hidden_walls)
    for pts in wall_pts:
        xs = [p[0] for p in pts]
        zs = [p[2] for p in pts]
        min_x, max_x = min(xs), max(xs)
        min_z, max_z = min(zs), max(zs)
        if max_x - min_x < 1e-4 and max_z - min_z < 1e-4:
            continue
        # Descartar muros que crucen el centro de una puerta (hueco tapado).
        blocked = False
        for dx, dz in door_centers:
            if (min_x - 1.0 <= dx <= max_x + 1.0 and
                    min_z - 1.0 <= dz <= max_z + 1.0):
                blocked = True
                break
        if blocked:
            continue
        wall_boxes.append((min_x, max_x, min_z, max_z))

    with open(COLL_OUT, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/export_geometry.py desde School.unity. NO EDITAR A MANO.\n')
        fh.write('// %d muros solidos en planta (AABB XZ, grosor 0 en el original).\n' % len(wall_boxes))
        fh.write('// %d cajas de props: taquillas, mesas, sillas y expendedoras.\n\n' % len(prop_boxes))
        fh.write('#ifndef BB_WALLBOX_DEFINED\n#define BB_WALLBOX_DEFINED\n')
        fh.write('struct WallBox {\n')
        fh.write('\tfloat minX, maxX, minZ, maxZ;\n')
        fh.write('};\n#endif\n\n')
        fh.write('static const int kWallBoxes_count = %d;\n' % len(wall_boxes))
        fh.write('static const WallBox kWallBoxes[kWallBoxes_count] = {\n')
        for min_x, max_x, min_z, max_z in wall_boxes:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff },\n' %
                     (min_x, max_x, min_z, max_z))
        fh.write('};\n\n')
        fh.write('static const int kPropBoxes_count = %d;\n' % len(prop_boxes))
        fh.write('static const WallBox kPropBoxes[kPropBoxes_count] = {\n')
        for min_x, max_x, min_z, max_z in prop_boxes:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff },\n' %
                     (min_x, max_x, min_z, max_z))
        fh.write('};\n\n')
        # Salidas: muros solidos de cada una con su altura (centro Y) sin bajar.
        # Con la salida desplazada 'off' (0 o -10) un muro tapa el paso si su
        # centro + off queda entre 0 y 10 (el jugador y los NPC van a ras de suelo).
        fh.write('#ifndef BB_ENTRANCEBOX_DEFINED\n#define BB_ENTRANCEBOX_DEFINED\n')
        fh.write('struct EntranceBox {\n')
        fh.write('\tfloat minX, maxX, minZ, maxZ;\n')
        fh.write('\tfloat y;          // centro Y con la salida subida\n')
        fh.write('\tint   entrance;   // entrance_0..3 (South, West, North, East)\n')
        fh.write('};\n#endif\n\n')
        fh.write('static const int kEntranceBoxes_count = %d;\n' % len(entrance_solid))
        fh.write('static const EntranceBox kEntranceBoxes[%d] = {\n' % max(1, len(entrance_solid)))
        for pts, e in entrance_solid:
            xs = [p[0] for p in pts]; zs = [p[2] for p in pts]; ys = [p[1] for p in pts]
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %d },\n' %
                     (min(xs), max(xs), min(zs), max(zs), (min(ys) + max(ys)) * 0.5, e))
        fh.write('};\n\n')
        fh.write('// NearExitTriggerScript (AABB en planta y centro Y con la salida subida).\n')
        fh.write('#ifndef BB_NEAREXIT_DEFINED\n#define BB_NEAREXIT_DEFINED\n')
        fh.write('struct NearExitDef { int entrance; float minX, maxX, minZ, maxZ, y; };\n#endif\n')
        fh.write('static const int kNearExits_count = %d;\n' % len(near_exit))
        fh.write('static const NearExitDef kNearExits[%d] = {\n' % max(1, len(near_exit)))
        for q in near_exit:
            fh.write('\t{ %d, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff },\n' % q)
        fh.write('};\n\n')
        fh.write('// ExitTriggerScript: con 7 cuadernos, Results (o Secret si se fallaron los 7).\n')
        fh.write('static const int kExitTriggers_count = %d;\n' % len(exit_trigger))
        fh.write('static const NearExitDef kExitTriggers[%d] = {\n' % max(1, len(exit_trigger)))
        for q in exit_trigger:
            fh.write('\t{ %d, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff },\n' % q)
        fh.write('};\n')

    quads = []
    stats = {}
    for pts, _, mat, uv in source_quads:
        key = mat['texture'] or FLAT_WHITE
        if uv is None:
            emit_quad(pts, mat, tex_index[key], quads, stats)
        else:
            emit_prop_poly(pts, uv, mat, tex_index[key], quads, stats)

    # School.unity tiene algunos muros duplicados exactos (mismo sitio, misma
    # cara y textura). No se ven distintos, pero cuestan vertices: fuera.
    seen = set()
    unique = []
    for q in quads:
        sig = (tuple(tuple(round(c, 3) for c in p) for p in q[0]),
               tuple(tuple(round(c, 4) for c in t) for t in q[1]), q[3])
        if sig in seen:
            continue
        seen.add(sig)
        unique.append(q)
    duplicates = len(quads) - len(unique)
    quads = unique

    # Puerta del nivel secreto: [caras cerradas..., caras abiertas...].
    # Las dos caras (_DoorIn es el mismo quad girado 180) con la textura tal
    # cual, como en Unity.
    door_quads = []
    for state in (1, 2):
        for d in secret_door:
            emit_quad(d[0], d[state], tex_index[d[state]['texture'] or FLAT_WHITE], door_quads, stats)

    # Quads de las salidas, agrupados por salida: comunes, el 'wall' normal y
    # el 'wall' con el material 'map' (final).
    entrance_quads = []
    entrance_ranges = []
    for e in range(4):
        r = []
        for kind in (0, 1, 2):
            first = len(entrance_quads)
            for pts, _, mat, ee, k in entrance_src:
                if ee == e and k == kind:
                    emit_quad(pts, mat, tex_index[mat['texture'] or FLAT_WHITE], entrance_quads, stats)
            r += [first, len(entrance_quads) - first]
        entrance_ranges.append(r)

    # --- school_textures.tsv -------------------------------------------------
    with open(MANIFEST, 'w', encoding='utf-8', newline='\n') as fh:
        for i, key in enumerate(texture_keys):
            name = 'flat_white.png' if key == FLAT_WHITE else \
                TEXPFX + '%02d_%s' % (i, os.path.basename(key))
            source = FLAT_WHITE if key == FLAT_WHITE else \
                os.path.relpath(key, ROOT).replace('\\', '/')
            mode = 'cutout' if key in cutout_keys else ('raw' if key in raw_keys else 'opaque')
            fh.write('%d\t%s\t%s\t%s\n' % (i, source, name, mode))

    # --- school.t3s ----------------------------------------------------------
    with open(T3S, 'w', encoding='utf-8', newline='\n') as fh:
        # El nivel secreto, en RGB8: con 5 bits por canal el fondo de la foto
        # falsa (249,250,243 x 0.96) dejaba de coincidir con los paneles lisos
        # de White.mat (239,240,233), que en Unity son exactamente iguales.
        fh.write('--atlas -f %s -z none\n' % ('rgb8' if SECRET else 'rgba5551'))
        for i, key in enumerate(texture_keys):
            name = 'flat_white.png' if key == FLAT_WHITE else \
                TEXPFX + '%02d_%s' % (i, os.path.basename(key))
            fh.write('school_tex/%s\n' % name)

    # --- school_geometry.h ---------------------------------------------------
    with open(OUT, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/export_geometry.py desde School.unity. NO EDITAR A MANO.\n')
        fh.write('// %d quads de suelo/techo/muro (teselado segun _MainTex scale).\n' % len(quads))
        fh.write('// %d subtexturas en school.t3s (0 = blanco para materiales sin textura).\n\n' % len(texture_keys))
        fh.write('#ifndef BB_GEOQUAD_DEFINED\n#define BB_GEOQUAD_DEFINED\n')
        fh.write('struct GeoQuad {\n')
        fh.write('\tfloat v[4][3];\n')
        fh.write('\tfloat uv[4][2];\n')
        fh.write('\tfloat color[4];\n')
        fh.write('\tint tex;\n')
        fh.write('};\n#endif\n\n')
        fh.write('static const int kSchoolQuads_count = %d;\n' % len(quads))
        fh.write('static const int kSchoolTextures_count = %d;\n\n' % len(texture_keys))
        fh.write('static const GeoQuad kSchoolQuads[kSchoolQuads_count] = {\n')
        for pts, uv, color, tex, mat_name in quads:
            fh.write('\t{ { ')
            fh.write(', '.join('{%.3ff, %.3ff, %.3ff}' % p for p in pts))
            fh.write(' }, { ')
            fh.write(', '.join('{%.4ff, %.4ff}' % t for t in uv))
            fh.write(' }, { %.3ff, %.3ff, %.3ff, %.3ff }, %d }, // %s\n'
                     % (color + (tex, mat_name)))
        fh.write('};\n\n')

        if SECRET:
            xs = [p[0] for d in secret_door for p in d[0]]
            zs = [p[2] for d in secret_door for p in d[0]]
            fh.write('// DoorScript del nivel: caras cerradas y luego abiertas; caja (barrera).\n')
            fh.write('static const int kDoorQuadsPerState = %d;\n' % (len(door_quads) // 2))
            fh.write('static const GeoQuad kDoorQuads[%d] = {\n' % max(1, len(door_quads)))
            for pts, uv, color, tex, mat_name in door_quads:
                fh.write('\t{ { ' + ', '.join('{%.3ff, %.3ff, %.3ff}' % p for p in pts) + ' }, { ' +
                         ', '.join('{%.4ff, %.4ff}' % t for t in uv) +
                         ' }, { %.3ff, %.3ff, %.3ff, %.3ff }, %d }, // %s\n' % (color + (tex, mat_name)))
            fh.write('};\n')
            fh.write('static const float kDoorBox[4] = { %.3ff, %.3ff, %.3ff, %.3ff };\n\n' % (
                min(xs), max(xs), min(zs), max(zs)) if xs else 'static const float kDoorBox[4] = { 0, 0, 0, 0 };\n\n')
        fh.write('// Salidas (EntranceScript): quads que Lower()/Raise() mueven 10 u en Y.\n')
        fh.write('static const int kEntranceQuads_count = %d;\n' % len(entrance_quads))
        fh.write('static const GeoQuad kEntranceQuads[%d] = {\n' % max(1, len(entrance_quads)))
        for pts, uv, color, tex, mat_name in entrance_quads:
            fh.write('\t{ { ')
            fh.write(', '.join('{%.3ff, %.3ff, %.3ff}' % p for p in pts))
            fh.write(' }, { ')
            fh.write(', '.join('{%.4ff, %.4ff}' % t for t in uv))
            fh.write(' }, { %.3ff, %.3ff, %.3ff, %.3ff }, %d }, // %s\n'
                     % (color + (tex, mat_name)))
        fh.write('};\n')
        fh.write('// Por salida: [primero, cuantos] comunes, del muro normal y del muro con el mapa.\n')
        fh.write('static const int kEntranceRanges[4][6] = {\n')
        for r in entrance_ranges:
            fh.write('\t{ %s },\n' % ', '.join(str(v) for v in r))
        fh.write('};\n\n')

        # Skybox 6 Sided (RenderSettings.m_SkyboxMaterial): cubo unidad que
        # main.cpp dibuja centrado en la camara antes que la escuela.
        fh.write('// Skybox: %d caras de un cubo unidad centrado en la camara.\n' % len(sky_faces))
        fh.write('static const int kSkyQuads_count = %d;\n' % len(sky_faces))
        fh.write('static const GeoQuad kSkyQuads[%d] = {\n' % max(1, len(sky_faces)))
        for (pts, uv), tex in [(SKY_FACES[slot], tex) for slot, tex in sky_faces]:
            fh.write('\t{ { ')
            fh.write(', '.join('{%.1ff, %.1ff, %.1ff}' % p for p in pts))
            fh.write(' }, { ')
            fh.write(', '.join('{%.1ff, %.1ff}' % t for t in uv))
            fh.write(' }, { 1.0f, 1.0f, 1.0f, 1.0f }, %d },\n' % tex_index[tex])
        if not sky_faces:
            fh.write('\t{ {{0,0,0},{0,0,0},{0,0,0},{0,0,0}}, {{0,0},{0,0},{0,0},{0,0}}, {1,1,1,1}, 0 },\n')
        fh.write('};\n')

    if SECRET:
        # kSchoolQuads -> kSecretSchoolQuads, kWallBoxes -> kSecretWallBoxes...
        for path in (OUT, COLL_OUT):
            txt = open(path, encoding='utf-8').read()
            txt = re.sub(r'\bk([A-Z]\w*)', r'kSecret\1', txt)
            open(path, 'w', encoding='utf-8', newline='\n').write(txt)
    print('Muros/suelos/techos inactivos descartados:', skipped_inactive)
    print('Quads duplicados eliminados:', duplicates)
    print('Quads exportados:', len(quads), '(antes:', len(source_quads), ')')
    print('Muros para colision:', len(wall_boxes))
    print('Cajas de props:', len(prop_boxes))
    print('Texturas en el atlas:', len(texture_keys))
    print('Materiales mas usados:')
    for k in sorted(stats, key=lambda k: -stats[k])[:12]:
        print('  %-24s %d' % (k, stats[k]))
    print('Salidas:', OUT, T3S, MANIFEST, sep='\n  ')


if __name__ == '__main__':
    main()
