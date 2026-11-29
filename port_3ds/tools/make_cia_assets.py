#!/usr/bin/env python3
"""Recursos de la CIA (icono, banner y sonido del banner del menu HOME).

    Icono   Assets/Texture2D/Miscellaneous/GameIcon.png (icono del juego en
            Windows, 64x64) -> 48x48 (bannertool genera el de 24x24).
    Banner  Assets/Texture2D/MenuTextures/title_final.png (portada del menu
            principal, 640x480) recortada a 2:1 -> 256x128.
    Sonido  cia/wow.mp3: Baldi diciendo "wow" (de otra version del juego; no
            esta en el decompilado de la 1.4.3). Se corta la cola sin sonido
            (lo que queda por debajo del 6 % del pico), con un fundido corto,
            y se normaliza. Necesita el paquete miniaudio para leer el MP3.
            Va en ESTEREO a 44100 Hz, como el banner de FBI: en mono el menu
            HOME de la consola solo daba un pitido estridente.

Salida en cia/: icon.png, banner.png, banner.wav.
"""
import array
import os
import wave

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ASSETS = os.path.join(os.path.dirname(PORT), 'Assets')
OUT = os.path.join(PORT, 'cia')

BANNER_CROP = (0, 0, 640, 320)      # logo y Baldi (2:1)
AUDIO_MAX_SECONDS = 3.0     # limite del sonido del banner
AUDIO_FADE = 0.15
AUDIO_RATE = 44100
AUDIO_PEAK = 30000          # normalizado a ~-0.8 dBFS


def main():
    os.makedirs(OUT, exist_ok=True)

    icon = Image.open(os.path.join(ASSETS, 'Texture2D', 'Miscellaneous', 'GameIcon.png')).convert('RGBA')
    icon.resize((48, 48), Image.LANCZOS).save(os.path.join(OUT, 'icon.png'))

    title = Image.open(os.path.join(ASSETS, 'Texture2D', 'MenuTextures', 'title_final.png')).convert('RGB')
    title.crop(BANNER_CROP).resize((256, 128), Image.LANCZOS).save(os.path.join(OUT, 'banner.png'))

    import miniaudio
    dec = miniaudio.decode_file(os.path.join(OUT, 'wow.mp3'),
                                output_format=miniaudio.SampleFormat.SIGNED16)
    ch, rate = dec.nchannels, dec.sample_rate
    raw = array.array('h', dec.samples)
    src = [sum(raw[i:i + ch]) / ch for i in range(0, len(raw), ch)]
    # Fin del sonido: ultimo bloque de 10 ms por encima del 6 % del pico (la
    # cola del MP3 es un ruido de fondo del ~2 % hasta los 3 s).
    peak = max(abs(v) for v in src)
    blk = rate // 100
    last = 0
    for i in range(0, len(src), blk):
        if max(abs(v) for v in src[i:i + blk]) > peak * 0.06:
            last = i + blk
    seconds = min(AUDIO_MAX_SECONDS, last / rate + AUDIO_FADE)
    gain = AUDIO_PEAK / peak
    n = int(seconds * AUDIO_RATE)
    fade = int(AUDIO_FADE * AUDIO_RATE)
    out = array.array('h')
    for i in range(n):
        p = i * rate / AUDIO_RATE           # remuestreo lineal
        j = int(p)
        a = src[j] if j < len(src) else 0
        b = src[j + 1] if j + 1 < len(src) else 0
        v = (a + (b - a) * (p - j)) * gain
        if i >= n - fade:
            v *= (n - i) / fade
        v = max(-32768, min(32767, int(round(v))))
        out.append(v)
        out.append(v)                       # estereo: el mismo en los dos canales
    with wave.open(os.path.join(OUT, 'banner.wav'), 'wb') as o:
        o.setnchannels(2)
        o.setsampwidth(2)
        o.setframerate(AUDIO_RATE)
        o.writeframes(out.tobytes())
    print('cia/: icon.png 48x48, banner.png 256x128, banner.wav %.2fs' % seconds)


if __name__ == '__main__':
    main()
