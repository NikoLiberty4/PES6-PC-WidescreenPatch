#!/usr/bin/env python3
"""Takes PES 6's own match pictures and scoreboard layouts out of YOUR OWN copy of the PC game and writes src/ws6/match_orig.bin, which
build.sh puts into the core. Nothing is downloaded and the copy is only read. The result is Konami's data: Git ignores it.

Usage: extract_match.py <game> [--out file]
       <game>: the installed game's folder, its dat folder, or an .iso of the disc. It has to be unmodified: mods replace these archives.
Needs only Python 3. See docs/assets.md.

match_orig.bin: entry 151 of e_text.afs (English) and of s_text.afs (Spanish), then the 16 layouts, entries 593..608 of 0_text.afs,
unpacked (mo_check in ws6.c)."""
import argparse, hashlib, os, struct, sys, zlib
HERE = os.path.dirname(os.path.abspath(__file__))
NAMES = ('e_text.afs', 's_text.afs', '0_text.afs')
SHA1 = '06b04067080a90c4f569b327ffeee67d0f487430'

class Part:
    """a file, or one inside a disc image: read(offset, length)"""
    def __init__(s, path, base=0): s.f = open(path, 'rb'); s.b = base
    def read(s, o, n): s.f.seek(s.b + o); return s.f.read(n)
    def entry(s, i):
        m, n = struct.unpack('<4sI', s.read(0, 8))
        if m != b'AFS\0' or i >= n: raise ValueError('not the archive expected')
        return s.read(*struct.unpack('<2I', s.read(8 + 8 * i, 8)))
def iso9660(path):
    """files of a disc image: lower case name -> offset"""
    f = open(path, 'rb'); f.seek(0x8000); v = f.read(2048); out = {}
    if v[1:6] != b'CD001': return out
    def walk(sec, size, depth):
        f.seek(sec * 2048); d = f.read(size); o = 0
        while o < len(d):
            n = d[o]
            if not n: o = (o // 2048 + 1) * 2048; continue
            at, = struct.unpack_from('<I', d, o + 2); sz, = struct.unpack_from('<I', d, o + 10); nm = d[o + 33:o + 33 + d[o + 32]]
            if d[o + 25] & 2:
                if nm not in (b'\0', b'\1') and depth < 8: walk(at, sz, depth + 1)
            else: out.setdefault(nm.split(b';')[0].decode('latin1').lower(), at * 2048)
            o += n
    walk(struct.unpack_from('<I', v, 158)[0], struct.unpack_from('<I', v, 166)[0], 0); return out
def find(src):
    if os.path.isfile(src): return {n: Part(src, o) for n, o in iso9660(src).items() if n in NAMES}
    for d in (src, os.path.join(src, 'dat')):
        got = {n.lower(): Part(os.path.join(d, n)) for n in os.listdir(d) if n.lower() in NAMES} if os.path.isdir(d) else {}
        if got: return got
    return {}

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('game'); ap.add_argument('--out', default=os.path.join(HERE, '..', 'src', 'ws6', 'match_orig.bin')); a = ap.parse_args()
    if not os.path.exists(a.game): sys.exit('Not found: ' + a.game)
    got = find(a.game); miss = [n for n in NAMES if n not in got]
    if miss: sys.exit('Missing: %s. If this is a disc image, it may hold the game packed for its installer: install it and give the game folder.' % ', '.join(miss))
    try:
        e, s, z = (got[n] for n in NAMES)
        d = e.entry(151) + s.entry(151) + b''.join(zlib.decompress(z.entry(i)[32:]) for i in range(593, 609))
    except (ValueError, struct.error, zlib.error): d = b''
    if hashlib.sha1(d).hexdigest() != SHA1: sys.exit('Not as in the original game (a mod, or another edition?). Nothing written.')
    with open(a.out, 'wb') as f: f.write(d)
    print('Written: ' + os.path.normpath(a.out))
if __name__ == '__main__': main()
