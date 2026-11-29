#!/usr/bin/env python3
"""Pone la version del titulo de una CIA (TMD y ticket).

makerom 0.19 no deja fijar el "minor": -minor cae en otro campo y -ver lo
borra (1.4.3 sale como 1.0.3). Se escribe a mano en la TMD y en el ticket;
la firma de una CIA homebrew (-target t) no es valida de todos modos, y la
version no entra en ningun hash.

    python set_cia_version.py baldi3ds.cia 1.4.3
"""
import struct
import sys

SIG_SIZES = {0x10000: 0x240, 0x10001: 0x140, 0x10002: 0x80,
             0x10003: 0x240, 0x10004: 0x140, 0x10005: 0x80}


def align(x):
    return (x + 63) & ~63


def main():
    path, ver = sys.argv[1], sys.argv[2]
    major, minor, micro = (int(v) for v in ver.split('.'))
    assert major < 64 and minor < 64 and micro < 16
    value = struct.pack('>H', (major << 10) | (minor << 4) | micro)
    with open(path, 'r+b') as f:
        hdr_size, _, _, cert_size, tik_size = struct.unpack('<IHHII', f.read(16))
        tik = align(hdr_size) + align(cert_size)
        tmd = tik + align(tik_size)
        for base, off in ((tik, 0xA6), (tmd, 0x9C)):
            f.seek(base)
            sig = struct.unpack('>I', f.read(4))[0]
            f.seek(base + SIG_SIZES[sig] + off)
            f.write(value)
    print('%s: version %d.%d.%d' % (path, major, minor, micro))


if __name__ == '__main__':
    main()
