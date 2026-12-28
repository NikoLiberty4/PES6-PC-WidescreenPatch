"""Assemble Intel-syntax 32-bit x86 with clang and return the raw .text bytes.
Only position-independent code (local labels, no absolute calls) is supported."""
import os, struct, subprocess, tempfile

def asm(src):
    with tempfile.TemporaryDirectory() as d:
        s, o = os.path.join(d, 'a.s'), os.path.join(d, 'a.o')
        open(s, 'w').write('.intel_syntax noprefix\n.text\n' + src + '\n')
        subprocess.run(['clang', '-target', 'i386-unknown-linux-gnu', '-c', s, '-o', o], check=True)
        e = open(o, 'rb').read()
    shoff, = struct.unpack_from('<I', e, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', e, 0x2e)
    secs = [struct.unpack_from('<10I', e, shoff + i * shentsize) for i in range(shnum)]
    stro = secs[shstrndx][4]
    for sh in secs:
        name = e[stro + sh[0]:].split(b'\0')[0]
        if name == b'.text':
            return e[sh[4]:sh[4] + sh[5]]
    raise ValueError('no .text')
