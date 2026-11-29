#!/usr/bin/env python3
"""Exporta los sprites decorativos de School.unity (Billboard.cs) al port 3DS.

En el original son SpriteRenderer con el script Billboard, que en LateUpdate
hace transform.LookAt(pos + camRot * forward): el sprite queda siempre
paralelo al plano de la camara. Aqui solo se exportan los decorados (plantas,
globos, libretas, lapices, papeles, bandejas de comida, carteles de salida).
Los que pertenecen a entidades o se pueden usar (NPC, cuadernos, items,
telefono, radiocasete) quedan fuera: los gestionara su propio modulo.

Genera:
  * include/billboard_data.h    - centro, tamano y textura de cada sprite
  * gfx/billboards.t3s          - atlas (RGBA5551, alfa recortado)
  * tools/billboard_textures.tsv - manifiesto para make_billboard_textures.ps1
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import export_geometry as g  # noqa: E402

OUT = os.path.join(g.ROOT, 'port_3ds', 'include', 'billboard_data.h')
T3S = os.path.join(g.ROOT, 'port_3ds', 'gfx', 'billboards.t3s')
MANIFEST = os.path.join(g.ROOT, 'port_3ds', 'tools', 'billboard_textures.tsv')
ITEM_OUT = os.path.join(g.ROOT, 'port_3ds', 'include', 'item_data.h')
UI_T3S = os.path.join(g.ROOT, 'port_3ds', 'gfx', 'items_ui.t3s')
UI_MANIFEST = os.path.join(g.ROOT, 'port_3ds', 'tools', 'items_ui_textures.tsv')

# PickupScript.cs: el nombre del objeto decide el item (GameControllerScript
# itemNames / itemTextures usan el mismo indice).
PICKUP_ITEMS = {
    'Pickup_EnergyFlavoredZestyBar': 1, 'Pickup_YellowDoorLock': 2,
    'Pickup_Key': 3, 'Pickup_BSODA': 4, 'Pickup_Quarter': 5, 'Pickup_Tape': 6,
    'Pickup_AlarmClock': 7, 'Pickup_WD-3D': 8, 'Pickup_SafetyScissors': 9,
    'Pickup_BigBoots': 10, 'Pickup_Teleporter': 11,
}
# Moneda (item 5) usada sobre una maquina: GameControllerScript.UseItem().
VENDING_ITEMS = {'BSODAMachine': 4, 'ZestyMachine': 1}

# Scripts que convierten un sprite en algo "vivo" o usable (se excluyen).
GAMEPLAY_SCRIPTS = {
    'PickupScript', 'PickupAnimationScript', 'NotebookScript',
    'TapePlayerScript', 'FirstPrizeSpriteScript',
}


def main():
    scripts_by_guid = {}
    for root, _, files in os.walk(os.path.join(g.ROOT, 'Assets', 'Scripts')):
        for f in files:
            if f.endswith('.cs.meta'):
                scripts_by_guid[g.guid_from_meta(os.path.join(root, f))] = f[:-8]
    textures_by_guid = g.load_textures_by_guid()

    blocks = list(g.blocks(g.SCENE))
    lines_by_id = dict(blocks)
    cls = {b: re.search(r'!u!(\d+)', l[0]).group(1) for b, l in blocks}
    names = {b: g.field(l, 'm_Name') for b, l in blocks if cls[b] == '1'}
    active = {b: g.field(l, 'm_IsActive', '1') == '1' for b, l in blocks if cls[b] == '1'}
    comps = {b: [g.fid(x) for x in l if '- component:' in x]
             for b, l in blocks if cls[b] == '1'}
    transforms = {}
    for b, l in blocks:
        if cls[b] == '4':
            transforms[b] = {
                'go': g.fid(g.field(l, 'm_GameObject')),
                'pos': g.vec3(g.field(l, 'm_LocalPosition')),
                'rot': g.quat(g.field(l, 'm_LocalRotation')),
                'scale': g.vec3(g.field(l, 'm_LocalScale')),
                'father': g.fid(g.field(l, 'm_Father')),
            }
    go2t = {t['go']: tid for tid, t in transforms.items()}

    def chain(go):
        out = []
        tid = go2t.get(go)
        while tid:
            out.append(transforms[tid]['go'])
            tid = transforms[tid]['father']
        return out  # [go, padre, abuelo, ...]

    def scripts_of(go):
        return [scripts_by_guid.get(g.guid(g.field(lines_by_id[c], 'm_Script')), '?')
                for c in comps.get(go, []) if cls.get(c) == '114']

    def world_matrix(go):
        m = [[1.0 if i == j else 0.0 for j in range(4)] for i in range(4)]
        for anc in reversed(chain(go)):
            t = transforms[go2t[anc]]
            m = g.mat_mul(m, g.trs(t['pos'], t['rot'], t['scale']))
        return m

    # Salidas (EntranceScript, orden entrance_0..3): sus sprites (cartel EXIT,
    # planta) bajan y suben con ellas.
    gc_l = next(l for b, l in blocks if cls[b] == '114' and
                scripts_by_guid.get(g.guid(g.field(l, 'm_Script'))) == 'GameControllerScript')
    mono_go = {b: g.fid(g.field(l, 'm_GameObject')) for b, l in blocks if cls[b] == '114'}
    entrance_gos = [mono_go[g.fid(g.field(gc_l, 'entrance_%d' % i))] for i in range(4)]

    sprites = []
    skipped = {}
    for b, l in blocks:
        if cls[b] != '212' or g.field(l, 'm_Enabled', '1') != '1':
            continue
        go = g.fid(g.field(l, 'm_GameObject'))
        anc = chain(go)
        name = re.sub(r'\s*\(\d+\)$', '', names.get(go, ''))
        if not all(active.get(a, True) for a in anc):
            continue
        if 'Billboard' not in scripts_of(go):
            continue
        path = [names.get(a, '') for a in reversed(anc)]
        gameplay = set(scripts_of(go)) | (set(scripts_of(anc[1])) if len(anc) > 1 else set())
        if path[0] == 'NPC' or gameplay & GAMEPLAY_SCRIPTS:
            skipped[name] = skipped.get(name, 0) + 1
            continue
        tex = textures_by_guid.get(g.guid(g.field(l, 'm_Sprite')))
        if not tex:
            print('Aviso: sprite sin textura:', name)
            continue
        size = re.search(r'x:\s*([-\d.eE+]+).*?y:\s*([-\d.eE+]+)', g.field(l, 'm_Size') or '')
        sw, sh = (float(size.group(1)), float(size.group(2))) if size else (1.0, 1.0)
        m = world_matrix(go)
        center = g.transform_point(m, (0.0, 0.0, 0.0))
        # Escala del mundo en X/Y del sprite (longitud de los ejes de la matriz).
        sx = (m[0][0] ** 2 + m[1][0] ** 2 + m[2][0] ** 2) ** 0.5
        sy = (m[0][1] ** 2 + m[1][1] ** 2 + m[2][1] ** 2) ** 0.5
        flip_x = g.field(l, 'm_FlipX', '0') == '1'
        sprites.append({
            'name': name, 'tex': tex, 'center': center,
            'half': (sw * sx * 0.5, sh * sy * 0.5), 'flip': flip_x,
            'entrance': next((entrance_gos.index(a) for a in anc if a in entrance_gos), -1),
        })

    sprites.sort(key=lambda s: (s['name'], s['center']))

    # --- Cuadernos (NotebookScript) ------------------------------------------
    # Objeto padre: posicion, openingDistance y CapsuleCollider trigger (el
    # objetivo del raycast). Hijo _nbSprite: sprite con Billboard y
    # PickupAnimationScript (flota en localPosition.y = sin(frame)/2 + 1).
    # El tamano sale del PNG / spritePixelsToUnits: el m_Size guardado en la
    # escena es un resto de otro sprite (2.26x2.85, igual que el de Baldi).
    notebooks = []
    for go, name in names.items():
        if 'NotebookScript' not in scripts_of(go) or not active.get(go, True):
            continue
        anc = chain(go)
        if not all(active.get(a, True) for a in anc):
            continue
        script = next(lines_by_id[c] for c in comps[go] if cls.get(c) == '114' and
                      scripts_by_guid.get(g.guid(g.field(lines_by_id[c], 'm_Script'))) == 'NotebookScript')
        capsule = next((lines_by_id[c] for c in comps[go] if cls.get(c) == '136'), None)
        radius = float(g.field(capsule, 'm_Radius', '1.5')) if capsule else 1.5
        m = world_matrix(go)
        pos = g.transform_point(m, (0.0, 0.0, 0.0))
        sprite_go = next((transforms[t]['go'] for t in transforms
                          if transforms[t]['father'] == go2t[go] and
                          any(cls.get(c) == '212' for c in comps.get(transforms[t]['go'], []))), None)
        if sprite_go is None:
            continue
        srend = next(lines_by_id[c] for c in comps[sprite_go] if cls.get(c) == '212')
        stex = textures_by_guid.get(g.guid(g.field(srend, 'm_Sprite')))
        meta = open(stex + '.meta', encoding='utf-8', errors='replace').read()
        ppu = float(re.search(r'spritePixelsToUnits:\s*([\d.]+)', meta).group(1))
        with open(stex, 'rb') as fh:
            head = fh.read(24)
        pw = int.from_bytes(head[16:20], 'big')
        ph = int.from_bytes(head[20:24], 'big')
        sm = world_matrix(sprite_go)
        sx = (sm[0][0] ** 2 + sm[1][0] ** 2 + sm[2][0] ** 2) ** 0.5
        sy = (sm[0][1] ** 2 + sm[1][1] ** 2 + sm[2][1] ** 2) ** 0.5
        notebooks.append({
            'name': name, 'pos': pos, 'tex': stex,
            'half': (pw / ppu * sx * 0.5, ph / ppu * sy * 0.5),
            'openingDistance': float(g.field(script, 'openingDistance', '10')),
            'radius': radius,
        })
    notebooks.sort(key=lambda n: n['name'])

    # --- Pickups (PickupScript + PickupAnimationScript) ------------------------
    # Incluye los inactivos: el Pickup_Quarter inactivo es el premio del primer
    # cuaderno (GameControllerScript.quarter.SetActive(true)).
    gc_lines = next(l for b, l in blocks if cls[b] == '114' and
                    scripts_by_guid.get(g.guid(g.field(l, 'm_Script'))) == 'GameControllerScript')
    reward_go = g.fid(g.field(gc_lines, 'quarter'))
    pickups = []
    for go, name in names.items():
        if name not in PICKUP_ITEMS:
            continue
        anc = chain(go)
        if not all(active.get(a, True) for a in anc[1:]):
            continue
        is_reward = go == reward_go
        if not active.get(go, True) and not is_reward:
            continue
        sprite_go = next((transforms[t]['go'] for t in transforms
                          if transforms[t]['father'] == go2t[go] and
                          any(cls.get(c) == '212' for c in comps.get(transforms[t]['go'], []))), None)
        if sprite_go is None:
            continue
        srend = next(lines_by_id[c] for c in comps[sprite_go] if cls.get(c) == '212')
        stex = textures_by_guid.get(g.guid(g.field(srend, 'm_Sprite')))
        meta = open(stex + '.meta', encoding='utf-8', errors='replace').read()
        ppu = float(re.search(r'spritePixelsToUnits:\s*([\d.]+)', meta).group(1))
        with open(stex, 'rb') as fh:
            head = fh.read(24)
        pw = int.from_bytes(head[16:20], 'big')
        ph = int.from_bytes(head[20:24], 'big')
        sm = world_matrix(sprite_go)
        sx = (sm[0][0] ** 2 + sm[1][0] ** 2 + sm[2][0] ** 2) ** 0.5
        sy = (sm[0][1] ** 2 + sm[1][1] ** 2 + sm[2][1] ** 2) ** 0.5
        capsule = next((lines_by_id[c] for c in comps[go] if cls.get(c) == '136'), None)
        pickups.append({
            'name': name, 'item': PICKUP_ITEMS[name], 'tex': stex,
            'pos': g.transform_point(world_matrix(go), (0.0, 0.0, 0.0)),
            'half': (pw / ppu * sx * 0.5, ph / ppu * sy * 0.5),
            'radius': float(g.field(capsule, 'm_Radius', '1.5')) if capsule else 1.5,
            'active': active.get(go, True),
            'reward': is_reward,
            'random': 'QuarterSpawnScript' in scripts_of(go),
        })
    pickups.sort(key=lambda q: (q['item'], q['pos']))

    # Puntos de QuarterSpawnScript: AILocationSelectorScript.newLocation; la
    # moneda va a newLocation[RoundToInt(Random.Range(1f, 15f))] + 4 en Y.
    selector = next(l for b, l in blocks if cls[b] == '114' and
                    scripts_by_guid.get(g.guid(g.field(l, 'm_Script'))) == 'AILocationSelectorScript')
    sel_txt = '\n'.join(selector)
    m = re.search(r'newLocation:\n((?:\s*- \{fileID: -?\d+\}\n?)+)', sel_txt)
    spawn_points = []
    for line in m.group(1).strip().split('\n'):
        tid = g.fid(line)
        spawn_points.append(g.transform_point(world_matrix(transforms[tid]['go']), (0.0, 0.0, 0.0)))

    # --- Maquinas expendedoras: AABB del BoxCollider en el mundo --------------
    machines = []
    for go, name in names.items():
        if name not in VENDING_ITEMS or not all(active.get(a, True) for a in chain(go)):
            continue
        box = next((lines_by_id[c] for c in comps[go] if cls.get(c) == '65'), None)
        if box is None:
            continue
        center = g.vec3(g.field(box, 'm_Center'))
        size = g.vec3(g.field(box, 'm_Size'))
        mw = world_matrix(go)
        corners = [g.transform_point(mw, (center[0] + sx_ * size[0] * 0.5,
                                          center[1] + sy_ * size[1] * 0.5,
                                          center[2] + sz_ * size[2] * 0.5))
                   for sx_ in (-1, 1) for sy_ in (-1, 1) for sz_ in (-1, 1)]
        machines.append({
            'name': name, 'item': VENDING_ITEMS[name],
            'pos': g.transform_point(mw, (0.0, 0.0, 0.0)),
            'box': (min(c[0] for c in corners), max(c[0] for c in corners),
                    min(c[2] for c in corners), max(c[2] for c in corners)),
        })
    machines.sort(key=lambda q: (q['name'], q['pos']))

    # --- Aparatos con TapePlayerScript (radiocasete y telefono publico) ------
    # Play(): sprite = closedSprite (el mismo TapePlayerClosed en los dos) y
    # Baldi.ActivateAntiHearing(30).
    def png_half(path, sm):
        meta = open(path + '.meta', encoding='utf-8', errors='replace').read()
        ppu = float(re.search(r'spritePixelsToUnits:\s*([\d.]+)', meta).group(1))
        with open(path, 'rb') as fh:
            head = fh.read(24)
        pw = int.from_bytes(head[16:20], 'big')
        ph = int.from_bytes(head[20:24], 'big')
        sx = (sm[0][0] ** 2 + sm[1][0] ** 2 + sm[2][0] ** 2) ** 0.5
        sy = (sm[0][1] ** 2 + sm[1][1] ** 2 + sm[2][1] ** 2) ** 0.5
        return (pw / ppu * sx * 0.5, ph / ppu * sy * 0.5)

    devices = []
    for go, name in names.items():
        if name not in ('TapePlayer', 'PayPhone') or not all(active.get(a, True) for a in chain(go)):
            continue
        script = next(lines_by_id[c] for c in comps[go] if cls.get(c) == '114' and
                      scripts_by_guid.get(g.guid(g.field(lines_by_id[c], 'm_Script'))) == 'TapePlayerScript')
        closed_tex = textures_by_guid.get(g.guid(g.field(script, 'closedSprite')))
        sprite_go = next(transforms[t]['go'] for t in transforms
                         if transforms[t]['father'] == go2t[go] and
                         any(cls.get(c) == '212' for c in comps.get(transforms[t]['go'], [])))
        srend = next(lines_by_id[c] for c in comps[sprite_go] if cls.get(c) == '212')
        open_tex = textures_by_guid.get(g.guid(g.field(srend, 'm_Sprite')))
        sm = world_matrix(sprite_go)
        capsule = next((lines_by_id[c] for c in comps[go] if cls.get(c) == '136'), None)
        devices.append({
            'name': name, 'pos': g.transform_point(world_matrix(go), (0.0, 0.0, 0.0)),
            'sprite': g.transform_point(sm, (0.0, 0.0, 0.0)),
            'half': png_half(open_tex, sm), 'closedHalf': png_half(closed_tex, sm),
            'open': open_tex, 'closed': closed_tex,
            'radius': float(g.field(capsule, 'm_Radius', '1.5')) if capsule else 1.5,
        })
    devices.sort(key=lambda d: d['name'])

    # Prefabs que se instancian al usar items (BSODA_Spray, AlarmClockDrop).
    drop_dir = os.path.join(g.ROOT, 'Assets', 'Texture2D', 'SchoolHouse', 'PickUps', 'ItemDrop')
    spray_png = os.path.join(drop_dir, 'BSODA_Spray.png')
    alarm_png = os.path.join(drop_dir, 'AlarmClockDrop.png')
    boots_png = os.path.join(drop_dir, 'boots.png')
    # NPC 'Its a Bully' (BullySprite: bully_final.png 256 px, escala 4).
    bully_png = os.path.join(g.ROOT, 'Assets', 'Texture2D', 'CharacterSprites', 'bully_final.png')

    # --- Arts and Crafters (CraftersScript + 8 CraftersTriggerScript) --------
    def script_block(go, sname):
        return next(lines_by_id[c] for c in comps[go] if cls.get(c) == '114' and
                    scripts_by_guid.get(g.guid(g.field(lines_by_id[c], 'm_Script'))) == sname)

    def go_of_transform(tid):
        return transforms[tid]['go'] if tid in transforms else None

    def world_pos(go):
        return g.transform_point(world_matrix(go), (0.0, 0.0, 0.0))

    crafters_go = next(go for go in names if 'CraftersScript' in scripts_of(go))
    cscript = script_block(crafters_go, 'CraftersScript')
    agent = next(lines_by_id[c] for c in comps[crafters_go] if cls.get(c) == '195')
    csprite_go = g.fid(g.field(cscript, 'sprite'))
    csrend = next(lines_by_id[c] for c in comps[csprite_go] if cls.get(c) == '212')
    crafters_normal = textures_by_guid.get(g.guid(g.field(csrend, 'm_Sprite')))
    crafters_angry = textures_by_guid.get(g.guid(g.field(cscript, 'angrySprite')))
    csm = world_matrix(csprite_go)
    crafters = {
        'pos': world_pos(crafters_go), 'sprite': g.transform_point(csm, (0.0, 0.0, 0.0)),
        'half': png_half(crafters_normal, csm), 'angryHalf': png_half(crafters_angry, csm),
        'speed': float(g.field(agent, 'm_Speed')),
    }
    warp = {}
    for go, name in names.items():
        if name in ('Baldi_WarpPoint', 'Player_WarpPoint'):
            warp[name] = world_pos(go)
    crafter_triggers = []
    for go, name in names.items():
        if 'CraftersTriggerScript' not in scripts_of(go) or not all(active.get(a, True) for a in chain(go)):
            continue
        ts = script_block(go, 'CraftersTriggerScript')
        box = next(lines_by_id[c] for c in comps[go] if cls.get(c) == '65')
        m = world_matrix(go)
        center = g.vec3(g.field(box, 'm_Center'))
        size = g.vec3(g.field(box, 'm_Size'))
        pts = [g.transform_point(m, (center[0] + a * size[0] * 0.5, 0.0, center[2] + b * size[2] * 0.5))
               for a in (-1, 1) for b in (-1, 1)]
        crafter_triggers.append({
            'name': name,
            'box': (min(p[0] for p in pts), max(p[0] for p in pts), min(p[2] for p in pts), max(p[2] for p in pts)),
            'go': world_pos(go_of_transform(g.fid(g.field(ts, 'goTarget')))),
            'flee': world_pos(go_of_transform(g.fid(g.field(ts, 'fleeTarget')))),
        })
    crafter_triggers.sort(key=lambda q: q['name'])

    # --- Gotta Sweep (SweepScript) ---------------------------------------------
    sweep_go = next(go for go in names if 'SweepScript' in scripts_of(go))
    sweep_agent = next(lines_by_id[c] for c in comps[sweep_go] if cls.get(c) == '195')
    sweep_capsule = next(lines_by_id[c] for c in comps[sweep_go] if cls.get(c) == '136')
    sweep_sprite_go = next(transforms[t]['go'] for t in transforms
                           if transforms[t]['father'] == go2t[sweep_go] and
                           any(cls.get(c) == '212' for c in comps.get(transforms[t]['go'], [])))
    ssrend = next(lines_by_id[c] for c in comps[sweep_sprite_go] if cls.get(c) == '212')
    sweep_png = textures_by_guid.get(g.guid(g.field(ssrend, 'm_Sprite')))
    ssm = world_matrix(sweep_sprite_go)
    sweep_scale = g.vec3(g.field(lines_by_id[go2t[sweep_go]], 'm_LocalScale'))[0]
    sweep = {
        'pos': world_pos(sweep_go), 'sprite': g.transform_point(ssm, (0.0, 0.0, 0.0)),
        'half': png_half(sweep_png, ssm), 'speed': float(g.field(sweep_agent, 'm_Speed')),
        'radius': float(g.field(sweep_capsule, 'm_Radius')) * sweep_scale,
    }

    # --- Playtime (PlaytimeScript + JumpRopeScript) ----------------------------
    # PlaytimeSprite (Billboard) con el Animator 'Sprite': Playtime.anim (7
    # claves cada 1/12 s, bucle de 0.5167 s) y PlaytimeSad (disappointed).
    pt_go = next(go for go in names if 'PlaytimeScript' in scripts_of(go))
    pt_capsule = next(lines_by_id[c] for c in comps[pt_go] if cls.get(c) == '136')
    pt_sprite_go = next(transforms[t]['go'] for t in transforms
                        if transforms[t]['father'] == go2t[pt_go] and
                        any(cls.get(c) == '212' for c in comps.get(transforms[t]['go'], [])))
    ptsm = world_matrix(pt_sprite_go)
    pt_scale = g.vec3(g.field(lines_by_id[go2t[pt_go]], 'm_LocalScale'))[0]

    def anim_sprites(name):
        txt = open(os.path.join(g.ROOT, 'Assets', 'AnimationClip', name), encoding='utf-8').read()
        pp = txt.split('m_PPtrCurves:')[1].split('m_SampleRate')[0]
        return [textures_by_guid.get(gu) for gu in
                re.findall(r'value: \{fileID: \d+, guid: ([0-9a-f]{32})', pp)]
    pt_frames = anim_sprites('Playtime.anim')
    pt_sad = anim_sprites('PlaytimeSad.anim')[0]
    playtime = {
        'pos': world_pos(pt_go), 'sprite': g.transform_point(ptsm, (0.0, 0.0, 0.0)),
        'half': png_half(pt_frames[0], ptsm),
        'radius': float(g.field(pt_capsule, 'm_Radius')) * pt_scale,
    }

    # --- 1st Prize (FirstPrizeScript + FirstPrizeSpriteScript) ---------------
    # PrizeSprite (Billboard) elige uno de 16 sprites (cada 22.5 grados) segun
    # el angulo entre la camara y el cuerpo. Trigger: BoxCollider 2.5x2x2.5.
    fp_go = next(go for go in names if 'FirstPrizeScript' in scripts_of(go))
    fp_script = script_block(fp_go, 'FirstPrizeScript')
    fp_agent = next(lines_by_id[c] for c in comps[fp_go] if cls.get(c) == '195')
    fp_box = next(lines_by_id[c] for c in comps[fp_go] if cls.get(c) == '65')
    fp_sprite_go = next(transforms[t]['go'] for t in transforms
                        if transforms[t]['father'] == go2t[fp_go] and
                        any(cls.get(c) == '212' for c in comps.get(transforms[t]['go'], [])))
    fpsm = world_matrix(fp_sprite_go)
    fp_scale = g.vec3(g.field(lines_by_id[go2t[fp_go]], 'm_LocalScale'))[0]
    fp_ss = script_block(fp_sprite_go, 'FirstPrizeSpriteScript')
    fp_txt = '\n'.join(fp_ss)
    fp_frames = [textures_by_guid.get(gu) for gu in
                 re.findall(r'guid: ([0-9a-f]{32})', fp_txt.split('sprites:')[1])]
    fp_size = g.vec3(g.field(fp_box, 'm_Size'))
    prize = {
        'pos': world_pos(fp_go), 'sprite': g.transform_point(fpsm, (0.0, 0.0, 0.0)),
        'half': png_half(fp_frames[0], fpsm),
        'boxHalf': fp_size[0] * fp_scale * 0.5,
        'turn': float(g.field(fp_script, 'turnSpeed')),
        'norm': float(g.field(fp_script, 'normSpeed')),
        'run': float(g.field(fp_script, 'runSpeed')),
        'accel': float(g.field(fp_agent, 'm_Acceleration')),
    }

    # --- Principal of the Thing (PrincipalScript) -----------------------------
    # Su despacho (Office Trigger), las zonas de profesores (FacultyTrigger:
    # culpa "faculty") y los WarpPoint de la detencion.
    pr_go = next(go for go in names if 'PrincipalScript' in scripts_of(go))
    pr_script = script_block(pr_go, 'PrincipalScript')
    pr_agent = next(lines_by_id[c] for c in comps[pr_go] if cls.get(c) == '195')
    pr_capsule = next(lines_by_id[c] for c in comps[pr_go] if cls.get(c) == '136')
    pr_sprite_go = next(transforms[t]['go'] for t in transforms
                        if transforms[t]['father'] == go2t[pr_go] and
                        any(cls.get(c) == '212' for c in comps.get(transforms[t]['go'], [])))
    prsrend = next(lines_by_id[c] for c in comps[pr_sprite_go] if cls.get(c) == '212')
    pr_png = textures_by_guid.get(g.guid(g.field(prsrend, 'm_Sprite')))
    prsm = world_matrix(pr_sprite_go)
    pr_scale = g.vec3(g.field(lines_by_id[go2t[pr_go]], 'm_LocalScale'))[0]

    def box_xz(go):
        box = next(lines_by_id[c] for c in comps[go] if cls.get(c) == '65')
        m = world_matrix(go)
        center = g.vec3(g.field(box, 'm_Center'))
        size = g.vec3(g.field(box, 'm_Size'))
        pts = [g.transform_point(m, (center[0] + a * size[0] * 0.5, 0.0, center[2] + b * size[2] * 0.5))
               for a in (-1, 1) for b in (-1, 1)]
        return (min(q[0] for q in pts), max(q[0] for q in pts), min(q[2] for q in pts), max(q[2] for q in pts))

    office_go = next(go for go, name in names.items() if name == 'Office Trigger')
    faculty = sorted(box_xz(go) for go in names
                     if 'FacultyTriggerScript' in scripts_of(go) and all(active.get(a, True) for a in chain(go)))
    pr_door_go = go_of_transform(g.fid(g.field(pr_script, 'officeDoor'))) if g.fid(g.field(pr_script, 'officeDoor')) in transforms \
        else next(go for go in names if any(c == g.fid(g.field(pr_script, 'officeDoor')) for c in comps.get(go, [])))
    principal = {
        'pos': world_pos(pr_go), 'sprite': g.transform_point(prsm, (0.0, 0.0, 0.0)),
        'half': png_half(pr_png, prsm), 'speed': float(g.field(pr_agent, 'm_Speed')),
        'radius': float(g.field(pr_capsule, 'm_Radius')) * pr_scale,
        'office': box_xz(office_go), 'door': world_pos(pr_door_go),
        'prDet': world_pos(go_of_transform(g.fid(g.field(pr_script, 'principalDetentionPoint')))),
        'plDet': world_pos(go_of_transform(g.fid(g.field(pr_script, 'playerDetentionPoint')))),
    }

    # Iconos del inventario: GameControllerScript.itemTextures (0 = Blank).
    gc_txt = '\n'.join(gc_lines)
    m = re.search(r'itemTextures:\n((?:\s*- \{.*\}\n?)+)', gc_txt)
    item_icons = [textures_by_guid.get(g.guid(line)) for line in m.group(1).strip().split('\n')]
    slots_png = os.path.join(g.ROOT, 'Assets', 'Texture2D', 'HudTextures', 'ItemSlots.png')

    texture_keys = sorted({s['tex'] for s in sprites} | {n['tex'] for n in notebooks} |
                          {q['tex'] for q in pickups} |
                          {d['open'] for d in devices} | {d['closed'] for d in devices} |
                          {spray_png, alarm_png, bully_png, crafters_normal, crafters_angry, sweep_png, pt_sad} |
                          set(pt_frames) | set(fp_frames) | {pr_png},
                          key=lambda p: os.path.basename(p).lower())
    tex_index = {k: i for i, k in enumerate(texture_keys)}

    with open(MANIFEST, 'w', encoding='utf-8', newline='\n') as fh:
        for i, key in enumerate(texture_keys):
            fh.write('%d\t%s\tbb_%02d_%s\tcutout\n' % (
                i, os.path.relpath(key, g.ROOT).replace('\\', '/'), i,
                os.path.basename(key).replace(" ", "_")))
    with open(T3S, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('--atlas -f rgba5551 -z none\n')
        for i, key in enumerate(texture_keys):
            fh.write('school_tex/bb_%02d_%s\n' % (i, os.path.basename(key).replace(" ", "_")))

    with open(OUT, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/export_billboards.py desde School.unity. NO EDITAR A MANO.\n')
        fh.write('// Sprites decorativos con Billboard.cs: siempre paralelos al plano de la camara.\n\n')
        fh.write('struct BillboardDef {\n')
        fh.write('\tfloat x, y, z;        // centro en el mundo (pivot 0.5, 0.5)\n')
        fh.write('\tfloat halfW, halfH;   // medio tamano en unidades (m_Size * escala)\n')
        fh.write('\tint   tex;            // subtextura de billboards.t3x\n')
        fh.write('\tbool  flipX;\n')
        fh.write('\tint   entrance;       // salida a la que pertenece (se mueve con ella), -1 = ninguna\n')
        fh.write('};\n\n')
        fh.write('static const int kBillboardTextures_count = %d;\n' % len(texture_keys))
        fh.write('static const int kBillboards_count = %d;\n' % len(sprites))
        fh.write('static const BillboardDef kBillboards[%d] = {\n' % max(1, len(sprites)))
        for s in sprites:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %d, %s, %d }, // %s\n' % (
                s['center'][0], s['center'][1], s['center'][2],
                s['half'][0], s['half'][1], tex_index[s['tex']],
                'true' if s['flip'] else 'false', s['entrance'], s['name']))
        if not sprites:
            fh.write('\t{ 0, 0, 0, 0, 0, 0, false, -1 },\n')
        fh.write('};\n\n')

        fh.write('// Cuadernos (NotebookScript). (x,y,z) = objeto padre; el sprite flota\n')
        fh.write('// en y + 1 + sin(frame)/2 (PickupAnimationScript).\n')
        fh.write('struct NotebookDef {\n')
        fh.write('\tfloat x, y, z;\n')
        fh.write('\tfloat halfW, halfH;\n')
        fh.write('\tint   tex;\n')
        fh.write('\tfloat openingDistance;  // NotebookScript.openingDistance\n')
        fh.write('\tfloat radius;           // CapsuleCollider (trigger) que golpea el raycast\n')
        fh.write('};\n\n')
        fh.write('static const int kNotebooks_count = %d;\n' % len(notebooks))
        fh.write('static const NotebookDef kNotebooks[%d] = {\n' % max(1, len(notebooks)))
        for n in notebooks:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %d, %.1ff, %.2ff }, // %s\n' % (
                n['pos'][0], n['pos'][1], n['pos'][2], n['half'][0], n['half'][1],
                tex_index[n['tex']], n['openingDistance'], n['radius'], n['name']))
        if not notebooks:
            fh.write('\t{ 0, 0, 0, 0, 0, 0, 0, 0 },\n')
        fh.write('};\n')

    with open(ITEM_OUT, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/export_billboards.py desde School.unity. NO EDITAR A MANO.\n\n')
        fh.write('// Pickups (PickupScript): el sprite flota como los cuadernos.\n')
        fh.write('struct PickupDef {\n')
        fh.write('\tfloat x, y, z;\n')
        fh.write('\tfloat halfW, halfH;\n')
        fh.write('\tint   tex;          // subtextura de billboards.t3x\n')
        fh.write('\tint   item;         // ITEM_* (indice de itemNames/itemTextures)\n')
        fh.write('\tfloat radius;       // CapsuleCollider trigger\n')
        fh.write('\tbool  active;       // activo al empezar\n')
        fh.write('\tbool  reward;       // gc.quarter: aparece tras el 1er cuaderno sin fallos\n')
        fh.write('\tbool  randomSpawn;  // QuarterSpawnScript: posicion aleatoria al empezar\n')
        fh.write('};\n\n')
        fh.write('static const int kPickups_count = %d;\n' % len(pickups))
        fh.write('static const PickupDef kPickups[%d] = {\n' % max(1, len(pickups)))
        for q in pickups:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %d, %d, %.2ff, %s, %s, %s }, // %s\n' % (
                q['pos'][0], q['pos'][1], q['pos'][2], q['half'][0], q['half'][1],
                tex_index[q['tex']], q['item'], q['radius'],
                'true' if q['active'] else 'false', 'true' if q['reward'] else 'false',
                'true' if q['random'] else 'false', q['name']))
        fh.write('};\n\n')
        fh.write('// AILocationSelectorScript.newLocation (Y del suelo).\n')
        fh.write('static const int kWanderPoints_count = %d;\n' % len(spawn_points))
        fh.write('static const float kWanderPoints[%d][2] = {\n' % len(spawn_points))
        for pt in spawn_points:
            fh.write('\t{ %.3ff, %.3ff },\n' % (pt[0], pt[2]))
        fh.write('};\n\n')
        fh.write('// Maquinas expendedoras: AABB XZ del BoxCollider (lo que golpea el raycast).\n')
        fh.write('struct VendingDef {\n')
        fh.write('\tfloat x, z;                    // transform.position\n')
        fh.write('\tfloat minX, maxX, minZ, maxZ;\n')
        fh.write('\tint   item;                    // 4 = BSODA, 1 = Zesty Bar\n')
        fh.write('};\n\n')
        fh.write('static const int kVending_count = %d;\n' % len(machines))
        fh.write('static const VendingDef kVending[%d] = {\n' % max(1, len(machines)))
        for q in machines:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %d }, // %s\n' % (
                q['pos'][0], q['pos'][2], q['box'][0], q['box'][1], q['box'][2], q['box'][3],
                q['item'], q['name']))
        fh.write('};\n\n')
        fh.write('// Aparatos con TapePlayerScript: la cinta (radiocasete) o la moneda\n')
        fh.write('// (telefono) los activan -> Baldi no oye nada durante 30 s.\n')
        fh.write('struct DeviceDef {\n')
        fh.write('\tfloat x, z;              // transform (centro de la capsula)\n')
        fh.write('\tfloat sx, sy, sz;        // centro del sprite\n')
        fh.write('\tfloat halfW, halfH;      // sprite abierto\n')
        fh.write('\tfloat closedHalfW, closedHalfH;\n')
        fh.write('\tint   texOpen, texClosed;\n')
        fh.write('\tfloat radius;\n')
        fh.write('\tint   usedBy;            // ITEM_* que lo activa\n')
        fh.write('};\n\n')
        fh.write('static const int kDevices_count = %d;\n' % len(devices))
        fh.write('static const DeviceDef kDevices[%d] = {\n' % max(1, len(devices)))
        for d in devices:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %d, %d, %.2ff, %d }, // %s\n' % (
                d['pos'][0], d['pos'][2], d['sprite'][0], d['sprite'][1], d['sprite'][2],
                d['half'][0], d['half'][1], d['closedHalf'][0], d['closedHalf'][1],
                tex_index[d['open']], tex_index[d['closed']], d['radius'],
                6 if d['name'] == 'TapePlayer' else 5, d['name']))
        fh.write('};\n\n')
        fh.write('// BSODA_Spray.prefab: trigger esferico r=5, speed 20, 30 s, sprite escala 10.\n')
        fh.write('static const int   kSprayTex = %d;\n' % tex_index[spray_png])
        fh.write('static const float kSprayHalf = %.3ff;\n' % (64 / 100.0 * 10 * 0.5))
        fh.write('static const float kSprayRadius = 5.0f;\n')
        fh.write('static const float kSpraySpeed = 20.0f;\n')
        fh.write('// AlarmClockDrop.prefab: Billboard, sprite 128 px a escala 10.\n')
        fh.write('static const int   kAlarmTex = %d;\n' % tex_index[alarm_png])
        fh.write('static const float kAlarmHalf = %.3ff;\n\n' % (128 / 100.0 * 10 * 0.5))
        fh.write('// Its a Bully: BullySprite (Billboard, 256 px a escala 4, centrado en\n')
        fh.write('// wanderTarget + 5 en Y), trigger BoxCollider 10x10x10 y BullyBlocker\n')
        fh.write('// (BoxCollider 0.9 a escala 9, solido: corta el paso al jugador).\n')
        fh.write('static const int   kBullyTex = %d;\n' % tex_index[bully_png])
        fh.write('static const float kBullyHalf = %.3ff;\n' % (256 / 100.0 * 4 * 0.5))
        fh.write('static const float kBullyY = 5.0f;\n')
        fh.write('static const float kBullyTriggerHalf = 5.0f;\n')
        fh.write('static const float kBullyBlockerHalf = %.3ff;\n\n' % (0.9 * 9 * 0.5))
        fh.write('// Arts and Crafters (CraftersScript): NavMeshAgent speed %.0f, sprite\n' % crafters['speed'])
        fh.write('// normal / enfadado (Billboard) y los 8 CraftersTrigger (AABB XZ con el\n')
        fh.write('// destino al entrar y el de huida al salir).\n')
        fh.write('static const float kCraftersX = %.3ff, kCraftersZ = %.3ff;\n' % (crafters['pos'][0], crafters['pos'][2]))
        fh.write('static const float kCraftersSpeed = %.1ff;\n' % crafters['speed'])
        fh.write('static const float kCraftersSpriteY = %.3ff;\n' % crafters['sprite'][1])
        fh.write('static const int   kCraftersTex = %d, kCraftersAngryTex = %d;\n' % (
            tex_index[crafters_normal], tex_index[crafters_angry]))
        fh.write('static const float kCraftersHalfW = %.3ff, kCraftersHalfH = %.3ff;\n' % crafters['half'])
        fh.write('static const float kCraftersAngryHalfW = %.3ff, kCraftersAngryHalfH = %.3ff;\n' % crafters['angryHalf'])
        fh.write('static const float kPlayerWarpX = %.3ff, kPlayerWarpZ = %.3ff;   // Player_WarpPoint\n' % (
            warp['Player_WarpPoint'][0], warp['Player_WarpPoint'][2]))
        fh.write('static const float kBaldiWarpX = %.3ff, kBaldiWarpZ = %.3ff;     // Baldi_WarpPoint\n' % (
            warp['Baldi_WarpPoint'][0], warp['Baldi_WarpPoint'][2]))
        fh.write('// Gotta Sweep (SweepScript): armario (origin), NavMeshAgent y trigger.\n')
        fh.write('static const float kSweepX = %.3ff, kSweepZ = %.3ff;\n' % (sweep['pos'][0], sweep['pos'][2]))
        fh.write('static const float kSweepSpeed = %.1ff;\n' % sweep['speed'])
        fh.write('static const float kSweepRadius = %.2ff;   // CapsuleCollider trigger (escala incluida)\n' % sweep['radius'])
        fh.write('static const float kSweepSpriteY = %.3ff;\n' % sweep['sprite'][1])
        fh.write('static const int   kSweepTex = %d;\n' % tex_index[sweep_png])
        fh.write('static const float kSweepHalfW = %.3ff, kSweepHalfH = %.3ff;\n' % sweep['half'])
        fh.write('// Playtime (PlaytimeScript): origen, trigger y sprite animado (Playtime.anim:\n')
        fh.write('// clave k a los k/12 s, bucle de 0.5167 s; PlaytimeSad = disappointed).\n')
        fh.write('static const float kPlaytimeX = %.3ff, kPlaytimeZ = %.3ff;\n' % (playtime['pos'][0], playtime['pos'][2]))
        fh.write('static const float kPlaytimeRadius = %.2ff;   // CapsuleCollider trigger (escala incluida)\n' % playtime['radius'])
        fh.write('static const float kPlaytimeSpriteY = %.3ff;\n' % playtime['sprite'][1])
        fh.write('static const float kPlaytimeHalfW = %.3ff, kPlaytimeHalfH = %.3ff;\n' % playtime['half'])
        fh.write('static const int   kPlaytimeFrames_count = %d;\n' % len(pt_frames))
        fh.write('static const int   kPlaytimeTex[%d] = { %s };\n' % (
            len(pt_frames), ', '.join(str(tex_index[f]) for f in pt_frames)))
        fh.write('static const int   kPlaytimeSadTex = %d;\n' % tex_index[pt_sad])
        fh.write('// 1st Prize (FirstPrizeScript): origen, NavMeshAgent (aceleracion), velocidades,\n')
        fh.write('// giro (grados/s), trigger BoxCollider (medio lado, escala incluida) y los 16\n')
        fh.write('// sprites de FirstPrizeSpriteScript (indice = angulo / 22.5).\n')
        fh.write('static const float kPrizeX = %.3ff, kPrizeZ = %.3ff;\n' % (prize['pos'][0], prize['pos'][2]))
        fh.write('static const float kPrizeAccel = %.1ff, kPrizeTurnSpeed = %.1ff;\n' % (prize['accel'], prize['turn']))
        fh.write('static const float kPrizeNormSpeed = %.1ff, kPrizeRunSpeed = %.1ff;\n' % (prize['norm'], prize['run']))
        fh.write('static const float kPrizeBoxHalf = %.2ff;\n' % prize['boxHalf'])
        fh.write('static const float kPrizeSpriteY = %.3ff;\n' % prize['sprite'][1])
        fh.write('static const float kPrizeHalfW = %.3ff, kPrizeHalfH = %.3ff;\n' % prize['half'])
        fh.write('// Principal of the Thing (PrincipalScript): origen, NavMeshAgent, trigger,\n')
        fh.write('// sprite, despacho (Office Trigger), puerta del despacho y WarpPoint.\n')
        fh.write('static const float kPrincipalX = %.3ff, kPrincipalZ = %.3ff;\n' % (principal['pos'][0], principal['pos'][2]))
        fh.write('static const float kPrincipalSpeed = %.1ff;\n' % principal['speed'])
        fh.write('static const float kPrincipalRadius = %.2ff;   // CapsuleCollider trigger (escala incluida)\n' % principal['radius'])
        fh.write('static const float kPrincipalSpriteY = %.3ff;\n' % principal['sprite'][1])
        fh.write('static const int   kPrincipalTex = %d;\n' % tex_index[pr_png])
        fh.write('static const float kPrincipalHalfW = %.3ff, kPrincipalHalfH = %.3ff;\n' % principal['half'])
        fh.write('static const float kOfficeBox[4] = { %.3ff, %.3ff, %.3ff, %.3ff };   // minX, maxX, minZ, maxZ\n' % principal['office'])
        fh.write('static const float kOfficeDoorX = %.3ff, kOfficeDoorZ = %.3ff;   // officeDoor (DoorScript)\n' % (
            principal['door'][0], principal['door'][2]))
        fh.write('static const float kPrincipalDetentionX = %.3ff, kPrincipalDetentionZ = %.3ff;\n' % (
            principal['prDet'][0], principal['prDet'][2]))
        fh.write('static const float kPlayerDetentionX = %.3ff, kPlayerDetentionZ = %.3ff;\n' % (
            principal['plDet'][0], principal['plDet'][2]))
        fh.write('// FacultyTriggerScript: estar dentro da culpa "faculty" (1 s).\n')
        fh.write('static const int   kFacultyBoxes_count = %d;\n' % len(faculty))
        fh.write('static const float kFacultyBoxes[%d][4] = {\n' % max(1, len(faculty)))
        for b in faculty:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff },\n' % b)
        fh.write('};\n')
        fh.write('static const int   kPrizeTex[%d] = { %s };\n' % (
            len(fp_frames), ', '.join(str(tex_index[f]) for f in fp_frames)))
        fh.write('struct CrafterTriggerDef {\n')
        fh.write('\tfloat minX, maxX, minZ, maxZ;\n')
        fh.write('\tfloat goX, goZ;        // goTarget (OnTriggerEnter)\n')
        fh.write('\tfloat fleeX, fleeZ;    // fleeTarget (OnTriggerExit, forceShowTime 3)\n')
        fh.write('};\n')
        fh.write('static const int kCrafterTriggers_count = %d;\n' % len(crafter_triggers))
        fh.write('static const CrafterTriggerDef kCrafterTriggers[%d] = {\n' % max(1, len(crafter_triggers)))
        for q in crafter_triggers:
            fh.write('\t{ %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff }, // %s\n' % (
                q['box'] + (q['go'][0], q['go'][2], q['flee'][0], q['flee'][2], q['name'])))
        fh.write('};\n\n')
        fh.write('// items_ui.t3x: icono de cada item (0 = Blank), marco ItemSlots y botas.\n')
        fh.write('static const int kItemIcons_count = %d;\n' % len(item_icons))
        fh.write('static const int kItemSlotsFrameTex = %d;\n' % len(item_icons))
        fh.write('static const int kBootsUiTex = %d;\n' % (len(item_icons) + 1))

    ui_files = item_icons + [slots_png, boots_png]
    with open(UI_MANIFEST, 'w', encoding='utf-8', newline='\n') as fh:
        for i, key in enumerate(ui_files):
            fh.write('%d\t%s\tui_%02d_%s\tcutout\n' % (
                i, os.path.relpath(key, g.ROOT).replace('\\', '/'), i, os.path.basename(key)))
    with open(UI_T3S, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('--atlas -f rgba5551 -z none\n')
        for i, key in enumerate(ui_files):
            fh.write('school_tex/ui_%02d_%s\n' % (i, os.path.basename(key)))

    print('Pickups:', len(pickups), [(q['name'], 'premio' if q['reward'] else 'aleatoria' if q['random'] else 'fija') for q in pickups if q['item'] == 5])
    print('Aparatos:', [(d['name'], os.path.basename(d['open']), os.path.basename(d['closed'])) for d in devices])
    print('Maquinas:', [(q['name'], [round(v, 1) for v in q['box']]) for q in machines])
    print('Puntos de aparicion de la moneda:', len(spawn_points))

    counts = {}
    for s in sprites:
        counts[s['name']] = counts.get(s['name'], 0) + 1
    print('Billboards decorativos:', len(sprites), counts)
    print('Excluidos (entidades/usables):', skipped)
    print('Cuadernos:', len(notebooks), [n['name'] for n in notebooks])
    print('Texturas:', len(texture_keys))


if __name__ == '__main__':
    main()
