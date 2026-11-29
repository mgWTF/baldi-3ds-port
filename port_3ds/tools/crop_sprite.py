#!/usr/bin/env python3
"""Recorta un PNG a su caja alfa y lo deja listo para tex3ds.

Los sprites de Baldi tienen mucho padding transparente y, ademas, los pixeles
transparentes guardan colores de degradado. Si se mapea el PNG completo en un
billboard, ese degradado se ve como un rectangulo. Este script recorta a la
caja de pixeles opacos (con un margen small) y reescribe el archivo de salida.

Uso:
    python port_3ds/tools/crop_sprite.py <entrada.png> <salida.png> [margen]
"""
import struct
import sys
import zlib


def read_png(path):
    data = open(path, 'rb').read()
    assert data[:8] == b'\x89PNG\r\n\x1a\n', 'no es PNG'
    pos = 8
    idat = bytearray()
    w = h = depth = ctype = None
    while pos < len(data):
        length = struct.unpack('>I', data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b'IHDR':
            w, h, depth, ctype, _, _, _ = struct.unpack('>IIBBBBB', chunk)
        elif kind == b'IDAT':
            idat += chunk
        elif kind == b'IEND':
            break
    assert depth == 8, 'solo PNG de 8 bits'
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ctype]
    raw = zlib.decompress(bytes(idat))
    stride = w * channels
    rows = []
    prev = bytearray(stride)
    off = 0
    for _ in range(h):
        filt = raw[off]
        off += 1
        row = bytearray(raw[off:off + stride])
        off += stride
        for i in range(stride):
            a = row[i - channels] if i >= channels else 0
            b = prev[i]
            c = prev[i - channels] if i >= channels else 0
            if filt == 1:
                row[i] = (row[i] + a) & 0xFF
            elif filt == 2:
                row[i] = (row[i] + b) & 0xFF
            elif filt == 3:
                row[i] = (row[i] + ((a + b) // 2)) & 0xFF
            elif filt == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                row[i] = (row[i] + pr) & 0xFF
        rows.append(row)
        prev = row
    return w, h, channels, rows


def chunk(kind, payload):
    return (struct.pack('>I', len(payload)) + kind + payload
            + struct.pack('>I', zlib.crc32(kind + payload) & 0xFFFFFFFF))


def write_png(path, w, h, rows):
    raw = bytearray()
    for row in rows:
        raw.append(0)
        raw += row
    out = b'\x89PNG\r\n\x1a\n'
    out += chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
    out += chunk(b'IDAT', zlib.compress(bytes(raw), 9))
    out += chunk(b'IEND', b'')
    open(path, 'wb').write(out)


def main():
    src, dst = sys.argv[1], sys.argv[2]
    margin = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    w, h, ch, rows = read_png(src)
    alpha_idx = 3 if ch == 4 else 1 if ch == 2 else None
    if alpha_idx is None:
        raise SystemExit('el PNG no tiene canal alfa')
    xs, ys = [], []
    for y, row in enumerate(rows):
        for x in range(w):
            if row[x * ch + alpha_idx] > 0:
                xs.append(x)
                ys.append(y)
    if not xs:
        raise SystemExit('el PNG es totalmente transparente')
    x0 = max(0, min(xs) - margin)
    x1 = min(w - 1, max(xs) + margin)
    y0 = max(0, min(ys) - margin)
    y1 = min(h - 1, max(ys) + margin)
    nw, nh = x1 - x0 + 1, y1 - y0 + 1
    cropped = [bytearray(row[x0 * ch:(x1 + 1) * ch]) for row in rows[y0:y1 + 1]]
    # Forzar RGB=0 donde alpha=0 para evitar franjas de color al filtrar.
    for row in cropped:
        for x in range(nw):
            if row[x * 4 + 3] == 0:
                row[x * 4:x * 4 + 3] = b'\x00\x00\x00'
    write_png(dst, nw, nh, cropped)
    print('%s: %dx%d -> %dx%d (bbox %d,%d %d,%d)' %
          (src, w, h, nw, nh, x0, y0, x1, y1))


if __name__ == '__main__':
    main()
