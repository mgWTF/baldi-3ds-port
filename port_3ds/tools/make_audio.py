#!/usr/bin/env python3
"""Convierte el audio del original para el port 3DS.

Toma SOLO los AudioClip que el juego referencia (campos de scripts y
AudioSource de School.unity, GameOver.unity y los prefabs MathGame,
AlarmClockDrop y BSODA_Spray), los mezcla a mono, los remuestrea a como mucho
22050 Hz y los guarda como PCM16 en romfs/audio/<nombre>.pcm:

    'BBAU'  u32 sampleRate  u32 numSamples  int16[numSamples]

Genera tambien include/audio_clips.h con un enum CLIP_* y la ruta de cada
clip. Los clips se cargan bajo demanda desde el romfs (no van en RAM).
"""
import array
import os
import re
import struct
import sys
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import export_geometry as g  # noqa: E402

AUDIO_DIR = os.path.join(g.ROOT, 'Assets', 'AudioClip')
OUT_DIR = os.path.join(g.ROOT, 'port_3ds', 'romfs', 'audio')
HEADER = os.path.join(g.ROOT, 'port_3ds', 'include', 'audio_clips.h')
MAX_RATE = 22050
AMBIENCE_RATE = 11025

SOURCES = [
    g.SCENE,
    os.path.join(g.ROOT, 'Assets', 'Scene', 'GameOver.unity'),
    os.path.join(g.ROOT, 'Assets', 'Scene', 'MainMenu.unity'),
    os.path.join(g.ROOT, 'Assets', 'Scene', 'Results.unity'),
    os.path.join(g.ROOT, 'Assets', 'Scene', 'Secret.unity'),
    os.path.join(g.ROOT, 'Assets', 'Scene', 'TestRoom.unity'),
    os.path.join(g.ROOT, 'Assets', 'PrefabInstance', 'MathGame.prefab'),
    os.path.join(g.ROOT, 'Assets', 'PrefabInstance', 'ItemDrop', 'AlarmClockDrop.prefab'),
    os.path.join(g.ROOT, 'Assets', 'PrefabInstance', 'ItemDrop', 'BSODA_Spray.prefab'),
]


def clip_name(rel):
    base = os.path.splitext(os.path.basename(rel))[0]
    return re.sub(r'[^A-Za-z0-9]+', '_', base).strip('_').upper()


def max_rate_for(src):
    # Los ambientes de fondo y los ruidos de la final (largos: el bucle de la
    # cafeteria dura 72 s, 'Loud noise 3' 113 s) a la mitad: en la 3DS
    # original la memoria lineal no da para todo a 22 kHz.
    rel = os.path.relpath(src, AUDIO_DIR).replace('\\', '/')
    return AMBIENCE_RATE if rel.startswith(('Sounds/Ambiences/', 'Sounds/FinalMode/')) else MAX_RATE


def convert(src, dst):
    w = wave.open(src)
    ch, sw, rate, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
    raw = w.readframes(n)
    w.close()
    if sw != 2:
        raise ValueError('%s: solo PCM16' % src)
    data = array.array('h')
    data.frombytes(raw)
    if sys.byteorder != 'little':
        data.byteswap()
    # Mezcla a mono.
    if ch > 1:
        mono = array.array('h', [0]) * n
        for i in range(n):
            s = 0
            for c in range(ch):
                s += data[i * ch + c]
            mono[i] = int(s / ch)
        data = mono
    # Remuestreo lineal a como mucho 22050 Hz.
    limit = max_rate_for(src)
    out_rate = rate if rate <= limit else limit
    if out_rate != rate:
        m = int(n * out_rate / rate)
        res = array.array('h', [0]) * m
        step = rate / out_rate
        for i in range(m):
            pos = i * step
            j = int(pos)
            f = pos - j
            a = data[j] if j < n else 0
            b = data[j + 1] if j + 1 < n else a
            res[i] = int(a + (b - a) * f)
        data = res
    with open(dst, 'wb') as fh:
        fh.write(b'BBAU')
        fh.write(struct.pack('<II', out_rate, len(data)))
        if sys.byteorder != 'little':
            data.byteswap()
        fh.write(data.tobytes())
    return out_rate, len(data)


def main():
    by_guid = {}
    for root, _, files in os.walk(AUDIO_DIR):
        for f in files:
            if f.endswith('.wav.meta'):
                by_guid[g.guid_from_meta(os.path.join(root, f))] = os.path.join(root, f[:-5])
    used = set()
    for path in SOURCES:
        text = open(path, encoding='utf-8', errors='replace').read()
        for gu in re.findall(r'guid: ([0-9a-f]{32})', text):
            if gu in by_guid:
                used.add(by_guid[gu])

    os.makedirs(OUT_DIR, exist_ok=True)
    # Fuera los .pcm de clips que ya no se usan (inflaban el romfs).
    for f in os.listdir(OUT_DIR):
        if f.endswith('.pcm'):
            os.remove(os.path.join(OUT_DIR, f))
    entries = []
    seen = set()
    total = 0
    for src in sorted(used, key=lambda p: os.path.relpath(p, AUDIO_DIR).lower()):
        name = clip_name(src)
        while name in seen:
            name += '_2'
        seen.add(name)
        rate, n = convert(src, os.path.join(OUT_DIR, name.lower() + '.pcm'))
        total += n * 2
        entries.append((name, os.path.relpath(src, AUDIO_DIR).replace('\\', '/'), rate, n))

    with open(HEADER, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('#pragma once\n\n')
        fh.write('// Generado por tools/make_audio.py. NO EDITAR A MANO.\n')
        fh.write('// %d clips referenciados por el juego, PCM16 mono en romfs:/audio/.\n\n' % len(entries))
        fh.write('namespace bb {\n\nenum ClipId {\n')
        for name, rel, rate, n in entries:
            fh.write('\tCLIP_%s, // %s (%d Hz, %.1f s)\n' % (name, rel, rate, n / float(rate)))
        fh.write('\tCLIP_COUNT\n};\n\n')
        fh.write('static const char* const kClipFiles[CLIP_COUNT] = {\n')
        for name, rel, rate, n in entries:
            fh.write('\t"romfs:/audio/%s.pcm",\n' % name.lower())
        fh.write('};\n\n} // namespace bb\n')
    print('Clips:', len(entries), 'romfs: %.1f MB' % (total / 1048576.0))


if __name__ == '__main__':
    main()
