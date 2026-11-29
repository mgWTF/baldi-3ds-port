#!/usr/bin/env python3
"""SHA-256 de los archivos de la Release (baldi3ds.cia y baldi3ds.3dsx).

Escribe port_3ds/SHA256SUMS.txt (formato de sha256sum, para subirlo a la
Release) y pone los mismos hashes en la web (docs/index.html, entre los
marcadores CHECKSUMS).

La CIA no sale igual en cada compilacion (makerom mete datos que cambian), asi
que hay que ejecutar esto con los archivos EXACTOS que se suben a la Release,
despues de la ultima compilacion. El .3dsx si es reproducible.

    python tools/make_checksums.py
"""
import hashlib
import html
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
WEB = os.path.join(os.path.dirname(PORT), 'docs', 'index.html')
FILES = ('baldi3ds.cia', 'baldi3ds.3dsx')


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def main():
    sums = [(name, sha256(os.path.join(PORT, name)), os.path.getsize(os.path.join(PORT, name)))
            for name in FILES]
    with open(os.path.join(PORT, 'SHA256SUMS.txt'), 'w', newline='\n') as f:
        for name, digest, _ in sums:
            f.write('%s  %s\n' % (digest, name))

    rows = '\n'.join(
        '        <tr><td><code>%s</code><br><small>%.1f MB</small></td><td><code class="hash">%s</code></td></tr>'
        % (html.escape(name), size / 1e6, digest) for name, digest, size in sums)
    block = ('<!-- CHECKSUMS:BEGIN (tools/make_checksums.py) -->\n'
             '      <table class="hashes">\n%s\n      </table>\n'
             '      <!-- CHECKSUMS:END -->' % rows)
    web = open(WEB, encoding='utf-8', newline='').read()
    new, n = re.subn(r'<!-- CHECKSUMS:BEGIN.*?<!-- CHECKSUMS:END -->', block, web, flags=re.S)
    assert n == 1, 'no estan los marcadores CHECKSUMS en docs/index.html'
    with open(WEB, 'w', encoding='utf-8', newline='') as f:
        f.write(new)
    for name, digest, _ in sums:
        print('%s  %s' % (digest, name))


if __name__ == '__main__':
    main()
