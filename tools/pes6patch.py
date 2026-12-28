"""Build a widescreen-patched PES6.exe (PC 1.00, decrypted exe SHA1 87d7c7cc...).

usage: pes6patch.py <in PES6.exe> <out exe>
Each patch is (name, va, original bytes, new bytes); original bytes are checked before writing.
"""
import sys, struct, hashlib
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from pe import PE
from asm import asm

# x' = 3x/4 + 0x2000, then the mode's own rounding; y and z as in the original.
SQX_NORM = 'lea {r},[{r}+{r}*2]\nsar {r},2\nadd {r},0x1ff8\nmovzx {r},{r16}'
SQX_POINT = 'lea {r},[{r}+{r}*2]\nsar {r},2\nadd {r},0x2000\nand {r},0xfff0\ndec {r}\nmovzx {r},{r16}'
Y_NORM, Y_POINT = 'sub eax,8', 'and eax,-16\ndec eax'
def single(sqx, y):
    return asm(f'''mov ecx,[esp+4]
mov edx,[ecx+8]
mov eax,[ecx+4]
{y}
shl eax,16
mov ecx,[ecx]
{sqx.format(r='ecx', r16='cx')}
or eax,ecx
ret''')
def loop(sqx, y):
    return asm(f'''push esi
push edi
mov ecx,[esp+0xc]
mov esi,[esp+0x10]
mov edi,[esp+0x14]
test edi,edi
je 2f
1: mov edx,[ecx+8]
mov [esi+4],edx
mov eax,[ecx+4]
{y}
shl eax,16
mov edx,[ecx]
{sqx.format(r='edx', r16='dx')}
or eax,edx
mov [esi],eax
add ecx,16
add esi,8
dec edi
jne 1b
2: pop edi
pop esi
ret''')
CONV = {'point1': single(SQX_POINT, Y_POINT), 'pointn': loop(SQX_POINT, Y_POINT),
        'norm1': single(SQX_NORM, Y_NORM), 'normn': loop(SQX_NORM, Y_NORM)}
SLOT = {0x95E830: 0x140}

def rel32(src, dst): return struct.pack('<i', dst - (src + 5))

M00 = 0xF84260      # projection matrix _11 (horizontal scale)
K075 = 0xB8B8A8     # existing .rdata float 0.75
K1_16, K3_64 = 0xB84970, 0xBB5ED0   # .rdata floats 0.0625 and 0.046875
K2048, K1536 = 0xB8AE90, 0xB8B720   # .rdata floats 2048.0 and 1536.0
CAVE1 = 0x4099D1
CAVE2 = 0x95E830    # 0x140 bytes of dead PS2 converter code
PROJ = 0xF840E0     # D3D projection matrix    # 15 bytes of int3 padding

PATCHES = [
    # 1.1 Hor+ 3D: projection _11 *= 0.75 (4:3 -> 16:9 wider view)
    ('hor+ cave', CAVE1, b'\xcc' * 13,
        b'\xd8\x0d' + struct.pack('<I', K075) +           # fmul dword [0.75]
        b'\xd9\x1d' + struct.pack('<I', M00) + b'\xc3'),  # fstp dword [_11]; ret
    ('hor+ hook', 0x40D04C, b'\xd9\x1d' + struct.pack('<I', M00),
        b'\xe8' + rel32(0x40D04C, CAVE1) + b'\x90'),
    # 2.1 2D squeeze: menus/HUD are DrawPrimitiveUP sprites (95CEE1, 95E106, ...) whose x comes from the
    # GS->pixel helper 87AEB0: W*((x&0xffff)/16 - 2048 + 256)/512 (W = render target, 2048).
    # Point its two constants at x0.75 versions: x/16*0.75 - 1536 = 0.75*(x/16 - 2048).
    ('2D x/16', 0x87AED0, b'\xd8\x0d' + struct.pack('<I', K1_16), b'\xd8\x0d' + struct.pack('<I', K3_64)),
    ('2D -2048', 0x87AED6, b'\xd8\x25' + struct.pack('<I', K2048), b'\xd8\x25' + struct.pack('<I', K1536)),
    # 2.8 Edit screen model: done in d3d8.dll (its box is squeezed for 3D, which also places it);
    # the earlier x * 0.75 hook at 8ADBD0 was removed (it moved the model twice).
]

def main(src, dst):
    p = PE(src)
    assert hashlib.sha1(p.d).hexdigest().startswith('87d7c7cc'), 'unexpected PES6.exe'
    for a, v in ((K075, .75), (K1_16, .0625), (K3_64, .046875), (K2048, 2048.), (K1536, 1536.)):
        assert struct.unpack('<f', p.read(a, 4))[0] == v, hex(a)
    d = bytearray(p.d)
    for name, va, old, new in PATCHES:
        o = p.off(va)
        if old is None:   # whole-function rewrite inside its slot, padded with int3
            assert len(new) <= SLOT[va], (name, len(new))
            new = new + b'\xcc' * (SLOT[va] - len(new))
            old = bytes(d[o:o + len(new)])
        assert d[o:o + len(old)] == old, (name, d[o:o + len(old)].hex())
        assert len(new) == len(old), name
        d[o:o + len(new)] = new
        print('%-10s %08X  %s -> %s' % (name, va, old.hex(), new.hex()))
    open(dst, 'wb').write(d)

if __name__ == '__main__':
    main(*sys.argv[1:3])
