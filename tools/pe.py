"""Small PE helper for the PC PES executables: VA<->file offset, imports, xrefs, disassembly."""
import struct, sys
import capstone

class PE:
    def __init__(self, path):
        self.d = d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        n = struct.unpack_from('<H', d, pe + 6)[0]
        opt = pe + 24
        osz = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, opt + 28)[0]
        self.secs = []
        for i in range(n):
            name, vs, va, rs, ro = struct.unpack_from('<8sIIII', d, opt + osz + 40 * i)
            self.secs.append((name.rstrip(b'\0'), va, vs, ro, rs))
        self.dirs = [struct.unpack_from('<II', d, opt + 96 + 8 * i) for i in range(16)]
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def off(self, va):
        rva = va - self.base
        for name, sva, vs, ro, rs in self.secs:
            if sva <= rva < sva + max(vs, rs):
                o = rva - sva
                return ro + o if o < rs else None
        return None

    def va(self, off):
        for name, sva, vs, ro, rs in self.secs:
            if ro <= off < ro + rs:
                return self.base + sva + off - ro
        return None

    def read(self, va, n):
        o = self.off(va)
        return self.d[o:o + n]

    def u32(self, va): return struct.unpack('<I', self.read(va, 4))[0]
    def f32(self, va): return struct.unpack('<f', self.read(va, 4))[0]

    def text(self):
        name, sva, vs, ro, rs = self.secs[0]
        return self.base + sva, self.d[ro:ro + min(vs, rs)]

    def imports(self):
        rva, size = self.dirs[1]
        out = {}
        p = self.base + rva
        while True:
            oft, ts, fc, nm, ft = struct.unpack('<5I', self.read(p, 20))
            if not nm: break
            dll = self.read(self.base + nm, 64).split(b'\0')[0].decode()
            t = oft or ft; i = 0
            while True:
                e = self.u32(self.base + t + 4 * i)
                if not e: break
                name = ('#%d' % (e & 0xffff)) if e & 0x80000000 else self.read(self.base + e + 2, 80).split(b'\0')[0].decode()
                out[self.base + ft + 4 * i] = (dll, name)
                i += 1
            p += 20
        return out

    def find(self, pat):
        res = []; i = self.d.find(pat)
        while i >= 0:
            v = self.va(i)
            if v: res.append(v)
            i = self.d.find(pat, i + 1)
        return res

    def xrefs(self, target):
        """Code locations whose bytes contain the absolute address target."""
        tb, code = self.text()
        pat = struct.pack('<I', target); res = []; i = code.find(pat)
        while i >= 0:
            res.append(tb + i); i = code.find(pat, i + 1)
        return res

    def calls_to(self, target):
        tb, code = self.text(); res = []
        for i in range(len(code) - 5):
            if code[i] in (0xe8, 0xe9) and (tb + i + 5 + struct.unpack_from('<i', code, i + 1)[0]) & 0xffffffff == target:
                res.append(tb + i)
        return res

    def dis(self, va, n=40, nbytes=None):
        code = self.read(va, nbytes or n * 8)
        out = []
        for ins in self.md.disasm(code, va):
            out.append('%08X  %-24s %s %s' % (ins.address, ins.bytes.hex(), ins.mnemonic, ins.op_str))
            if len(out) >= n: break
        return '\n'.join(out)

    def func_start(self, va, limit=0x4000):
        """Walk back to a likely function start (after CC/C3 padding or push ebp; mov ebp,esp)."""
        for a in range(va, va - limit, -1):
            b = self.read(a - 1, 1)
            if b in (b'\xcc', b'\x90') and self.read(a, 1) not in (b'\xcc', b'\x90'):
                return a
        return None

if __name__ == '__main__':
    p = PE(sys.argv[1])
    print(hex(p.base)); [print(s) for s in p.secs]
