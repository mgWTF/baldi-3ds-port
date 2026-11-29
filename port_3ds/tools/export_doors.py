#!/usr/bin/env python3
"""Exporta las puertas de School.unity a datos estaticos para el port 3DS.

 Genera:
   * include/door_data.h        - 2 caras (inside/outside) por estado + defs
   * gfx/doors.t3s              - atlas con las texturas de las puertas
   * tools/door_textures.tsv    - manifiesto para make_door_textures.ps1

 Solo exporta GameObjects con DoorScript o SwingingDoorScript. La puerta
 amarilla (SwingDoor*) se abre al acercarse; el resto requiere Interact.
"""
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from export_geometry import (  # noqa: E402
    ROOT, SCENE, BUILTIN_QUAD_GUID, FLAT_WHITE,
    blocks, field, fid, guid, vec3, rgba,
    guid_from_meta, load_textures_by_guid, load_materials,
    mat_mul, trs, transform_point, det3,
)

OUT = os.path.join(ROOT, 'port_3ds', 'include', 'door_data.h')
T3S = os.path.join(ROOT, 'port_3ds', 'gfx', 'doors.t3s')
MANIFEST = os.path.join(ROOT, 'port_3ds', 'tools', 'door_textures.tsv')

DOOR_SCRIPT_GUID = '3e03bb9b92817464d9b3c48091b4270e'
SWING_SCRIPT_GUID = 'da30cc40ac6707b4596c8a5319ef16e8'
DOOR_NAMES = ('_DoorOut', '_DoorIn')


def local_transform(lines):
    return {
        'go': fid(field(lines, 'm_GameObject')),
        'pos': vec3(field(lines, 'm_LocalPosition')),
        'rot': vec3(field(lines, 'm_LocalRotation')) if False else None,
    }


def quat_from_lines(lines):
    s = field(lines, 'm_LocalRotation') or ''
    import re
    m = re.search(r'x:\s*([-\d.eE+]+).*?y:\s*([-\d.eE+]+).*?z:\s*([-\d.eE+]+).*?w:\s*([-\d.eE+]+)', s)
    return tuple(float(x) for x in m.groups()) if m else (0.0, 0.0, 0.0, 1.0)


def main():
    textures_by_guid = load_textures_by_guid()
    materials = load_materials(textures_by_guid)

    gameobjects = {}
    components = {}
    transforms = {}
    mesh_filters = {}
    renderer_go = {}
    scripts = []

    for bid, lines in blocks(SCENE):
        text = '\n'.join(lines)
        name = field(lines, 'm_Name')
        if 'm_Component:' in text and name is not None:
            gameobjects[bid] = name
            components[bid] = [fid(x) for x in lines if x.strip().startswith('- component:')]
        elif 'm_LocalPosition:' in text:
            transforms[bid] = {
                'go': fid(field(lines, 'm_GameObject')),
                'pos': vec3(field(lines, 'm_LocalPosition')),
                'rot': quat_from_lines(lines),
                'scale': vec3(field(lines, 'm_LocalScale')),
                'father': fid(field(lines, 'm_Father')),
            }
        elif 'm_Mesh:' in text:
            mesh_filters[bid] = (fid(field(lines, 'm_GameObject')),
                                 fid(field(lines, 'm_Mesh')),
                                 guid(field(lines, 'm_Mesh')))
        elif 'm_Materials:' in text:
            renderer_go[bid] = fid(field(lines, 'm_GameObject'))
        elif 'm_Script:' in text:
            sguid = guid(field(lines, 'm_Script'))
            if sguid in (DOOR_SCRIPT_GUID, SWING_SCRIPT_GUID):
                scripts.append({
                    'go': fid(field(lines, 'm_GameObject')),
                    'swinging': sguid == SWING_SCRIPT_GUID,
                    'closed': guid(field(lines, 'closed')),
                    'open': guid(field(lines, 'open')),
                    'locked': guid(field(lines, 'locked')),
                    'closedOutside': guid(field(lines, 'closedOutside')),
                    'openOutside': guid(field(lines, 'openOutside')),
                    'lockedOutside': guid(field(lines, 'lockedOutside')),
                    'inside': fid(field(lines, 'inside')),
                    'outside': fid(field(lines, 'outside')),
                    'openingDistance': float(field(lines, 'openingDistance', '0') or 0),
                })

    go_to_transform = {}
    for tid, t in transforms.items():
        go_to_transform.setdefault(t['go'], tid)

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

    doors = []
    for s in scripts:
        go = s['go']
        name = gameobjects.get(go, '')
        if name not in DOOR_NAMES:
            continue
        tid = go_to_transform.get(go)
        if tid is None:
            continue
        if not any(mgo == go and mfid == 10210 and mguid == BUILTIN_QUAD_GUID
                   for mgo, mfid, mguid in mesh_filters.values()):
            continue
        closed = materials.get(s['closed'])
        opened = materials.get(s['open'])
        locked = materials.get(s['locked']) if s['swinging'] else None
        if closed is None or opened is None or (s['swinging'] and locked is None):
            print('Aviso: materiales no encontrados para', go, name)
            continue

        # Las dos caras reales de la puerta (DoorScript.inside/outside): dos
        # quads espalda con espalda con la misma textura, asi que el pomo y el
        # letrero se ven igual por delante y por detras. Antes solo se
        # exportaba uno y se dibujaba por las dos caras (espejado por detras).
        def face_quad(go_id):
            ftid = go_to_transform.get(go_id)
            if ftid is None:
                return None
            fm = world_matrix(ftid)
            fpts = [transform_point(fm, c) for c in
                    [(-0.5, -0.5, 0), (0.5, -0.5, 0),
                     (0.5, 0.5, 0), (-0.5, 0.5, 0)]]
            fuv = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
            if det3(fm) < 0.0:
                # Convenio de export_geometry: cara frontal hacia
                # -cross(p1-p0, p2-p0); con escala negativa se invierte.
                fpts = [fpts[0], fpts[3], fpts[2], fpts[1]]
                fuv = [fuv[0], fuv[3], fuv[2], fuv[1]]
            return fpts, fuv

        faces = []
        for side, rid in (('in', s['inside']), ('out', s['outside'])):
            fq = face_quad(renderer_go.get(rid, 0))
            if fq is not None:
                faces.append((side, fq))
        if len(faces) != 2:
            print('Aviso: puerta sin sus dos caras:', go, name)
            continue

        def side_mat(side, state, s=s):
            key = state if side == 'in' else state + 'Outside'
            return materials.get(s[key]) or materials.get(s[state])

        m = world_matrix(tid)
        pts = [transform_point(m, c) for c in
               [(-0.5, -0.5, 0), (0.5, -0.5, 0),
                (0.5, 0.5, 0), (-0.5, 0.5, 0)]]
        cx = sum(p[0] for p in pts) / 4.0
        cz = sum(p[2] for p in pts) / 4.0
        rx, rz = pts[1][0] - pts[0][0], pts[1][2] - pts[0][2]
        rlen = math.hypot(rx, rz)
        if rlen < 1e-6:
            continue
        right = (rx / rlen, rz / rlen)
        normal = (right[1], -right[0])

        doors.append({
            'x': cx, 'z': cz,
            'right': right,
            'normal': normal,
            'halfWidth': rlen / 2.0,
            'openingDistance': s['openingDistance'] if not s['swinging'] else 0.0,
            'swinging': s['swinging'],
            'closed': closed,
            'open': opened,
            'locked': locked,
            'pts': pts,
            'name': name,
            'faces': faces,
            'side_mat': side_mat,
        })

    # Orden determinista por posicion: el indice de quad es door*2 + estado.
    doors.sort(key=lambda d: (d['x'], d['z'], d['name']))

    texture_keys = []
    def door_states(d):
        return ['closed', 'open'] + (['locked'] if d['swinging'] else [])

    for d in doors:
        for state in door_states(d):
            for side, _ in d['faces']:
                mat = d['side_mat'](side, state)
                key = mat['texture'] or FLAT_WHITE
                if key not in texture_keys:
                    texture_keys.append(key)
    texture_keys.sort(key=lambda p: (p != FLAT_WHITE,
                                     os.path.basename(p).lower(), p))
    tex_index = {key: i for i, key in enumerate(texture_keys)}

    def mat_index(mat):
        return tex_index[mat['texture'] or FLAT_WHITE]

    # --- manifiesto y t3s ----------------------------------------------------
    with open(MANIFEST, 'w', encoding='utf-8', newline='\n') as fh:
        for i, key in enumerate(texture_keys):
            name = 'flat_white.png' if key == FLAT_WHITE else \
                '%02d_%s' % (i, os.path.basename(key))
            source = FLAT_WHITE if key == FLAT_WHITE else \
                os.path.relpath(key, ROOT).replace('\\', '/')
            fh.write('%d\t%s\t%s\n' % (i, source, name))

    with open(T3S, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('--atlas -f rgba5551 -z none\n')
        for i, key in enumerate(texture_keys):
            name = 'flat_white.png' if key == FLAT_WHITE else \
                '%02d_%s' % (i, os.path.basename(key))
            fh.write('school_tex/%s\n' % name)

    # --- door_data.h ---------------------------------------------------------
    # Cada estado ocupa 2 quads consecutivos (cara inside + cara outside).
    quad_count = sum(len(door_states(d)) * 2 for d in doors)
    qi = 0
    for d in doors:
        d['closedQuad'] = qi; qi += 2
        d['openQuad'] = qi; qi += 2
        if d['swinging']:
            d['lockedQuad'] = qi; qi += 2
        else:
            d['lockedQuad'] = d['closedQuad']

    with open(OUT, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/export_doors.py desde School.unity. NO EDITAR A MANO.\n')
        fh.write('// %d puertas (%d normales + %d amarillas), %d quads.\n' %
                 (len(doors), sum(not d['swinging'] for d in doors),
                  sum(d['swinging'] for d in doors), quad_count))
        fh.write('// %d subtexturas en doors.t3s.\n\n' % len(texture_keys))
        fh.write('struct DoorQuad {\n')
        fh.write('\tfloat v[4][3];\n')
        fh.write('\tfloat uv[4][2];\n')
        fh.write('\tfloat color[4];\n')
        fh.write('\tint tex;\n')
        fh.write('};\n\n')
        fh.write('struct DoorEntry {\n')
        fh.write('\tfloat x, z;          // centro de la puerta en XZ\n')
        fh.write('\tfloat right[2];      // direccion del ancho de la puerta\n')
        fh.write('\tfloat normal[2];     // normal horizontal\n')
        fh.write('\tfloat halfWidth;\n')
        fh.write('\tfloat openingDistance;\n')
        fh.write('\tbool  swinging;      // puerta amarilla: se abre al acercarse\n')
        fh.write('\tint   closedQuad;    // primer quad en kDoorQuads (2 caras seguidas)\n')
        fh.write('\tint   openQuad;\n')
        fh.write('\tint   lockedQuad;    // solo amarillas; normales = closedQuad\n')
        fh.write('};\n\n')
        fh.write('static const int kDoorTextures_count = %d;\n' % len(texture_keys))
        fh.write('static const int kDoors_count = %d;\n' % len(doors))
        fh.write('static const int kDoorQuads_count = %d;\n' % quad_count)
        fh.write('static const int kDoorFacesPerState = 2; // inside + outside\n\n')

        fh.write('static const DoorEntry kDoorEntries[kDoors_count] = {\n')
        for d in doors:
            fh.write('\t{ %.3ff, %.3ff, { %.5ff, %.5ff }, { %.5ff, %.5ff }, '
                     '%.3ff, %.1ff, %s, %d, %d, %d },\n' %
                     (d['x'], d['z'], d['right'][0], d['right'][1],
                      d['normal'][0], d['normal'][1], d['halfWidth'],
                      d['openingDistance'], 'true' if d['swinging'] else 'false',
                      d['closedQuad'], d['openQuad'], d['lockedQuad']))
        fh.write('};\n\n')

        fh.write('static const DoorQuad kDoorQuads[kDoorQuads_count] = {\n')
        for d in doors:
            for state in door_states(d):
                for side, (fpts, fuv) in d['faces']:
                    mat = d['side_mat'](side, state)
                    color = mat['color']
                    fh.write('\t{ { ')
                    fh.write(', '.join('{%.3ff, %.3ff, %.3ff}' % p for p in fpts))
                    fh.write(' }, { ')
                    fh.write(', '.join('{%.4ff, %.4ff}' % t for t in fuv))
                    fh.write(' }, { %.3ff, %.3ff, %.3ff, %.3ff }, %d }, // %s %s %s\n' %
                             (color + (mat_index(mat), d['name'], state, side)))
        fh.write('};\n')

    print('Puertas exportadas:', len(doors),
          '(normales:', sum(not d['swinging'] for d in doors),
          'amarillas:', sum(d['swinging'] for d in doors), ')')
    print('Texturas:', len(texture_keys))
    print('Salidas:', OUT, T3S, MANIFEST, sep='\n  ')


if __name__ == '__main__':
    main()
