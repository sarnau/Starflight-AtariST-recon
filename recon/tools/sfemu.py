#!/usr/bin/env python3
"""Run Starflight's own functions in a 68000 emulator.

The shipped STARFLT.AGO (code at 0x20028, as in Ghidra) and the relocated data image of `ghidra_sync.py --dry-run`
(data at 0x60000) are loaded into unicorn, together with the three overlays at the addresses ghidra_sync gives them
(O0 0x80000, O1 0x90000, O2 0xB0000).  Every overlay entry stub is patched to a direct `jmp`, as the overlay manager
does when it loads an overlay, so all three overlays are callable at once.  Functions and globals are found by the
reconstruction's names (build/ghidra/syms.tsv, made from the relink's symbol file).

    g = Game()
    g.call('planet_generate', ('w', orbit), ('w', number), ('l', src))   # Aztec calling convention, returns d0

GEMDOS is emulated far enough for the game to read its data files (Fopen / Fread / Fseek / Fclose on STARFLIG.HT/);
BIOS and XBIOS calls return 0.  `hook(name, fn)` replaces a function by Python (fn(game, argp) -> d0), e.g. to catch
text output.  Nothing here changes the reconstruction; it only reads its build products.
"""
import os, struct, subprocess, sys

from unicorn import Uc, UC_ARCH_M68K, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.m68k_const import (UC_M68K_REG_A4, UC_M68K_REG_A7, UC_M68K_REG_D0, UC_M68K_REG_PC,
                                UC_CPU_M68K_M68000)

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.dirname(HERE)
ROOT = os.path.dirname(RECON)
GAME = os.path.join(ROOT, 'STARFLIG.HT')
GH = os.path.join(RECON, 'build', 'ghidra')

CODEBASE, DB = 0x20028, 0x60000
A4 = DB + 0x7FFE
OVL = {1: 0x80000, 2: 0x90000, 3: 0xB0000}
STOP = 0x1FFF00            # return address of an emulated call
STACK = 0x1F0000
WORK = 0x100000            # scratch memory for records and buffers (0x100000..0x13FFFF)
HEAP = 0x140000            # bump allocator for emulated allocations (0x140000..0x1DFFFF)


class EmuError(Exception):
    pass


class Game:
    """the shipped program in a 68000 emulator, with its functions reachable by name"""

    def __init__(self, overlays=True):
        if not os.path.exists(os.path.join(GH, 'syms.tsv')):
            subprocess.check_call([sys.executable, os.path.join(HERE, 'ghidra_sync.py'), '--dry-run'])
        self.sym, self.name = {}, {}
        for l in open(os.path.join(GH, 'syms.tsv')):
            k, a, n = l.rstrip('\n').split('\t')
            self.sym[n] = int(a, 16)
            self.name.setdefault(int(a, 16), n)
        if 'gs' in self.sym:                                     # the saved-game block's members: 'gs.gal_x' ...
            import ghidra_sync
            _, layout = ghidra_sync.structs(ghidra_sync.defines()[1])
            for fn, base, ptr, dims, com, off, sz in layout['gamestate'][1]:
                self.sym['gs.' + fn] = self.sym['gs'] + off
        mu = self.mu = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
        mu.ctl_set_cpu_model(UC_CPU_M68K_M68000)       # the default model is a ColdFire
        mu.mem_map(0, 0x200000)
        ago = open(os.path.join(GAME, 'STARFLT.AGO'), 'rb').read()
        size = struct.unpack('>I', ago[0x14:0x18])[0] * 4
        mu.mem_write(CODEBASE, ago[0x28:0x28 + size])
        for l in open(os.path.join(GH, 'codepatch.tsv')):
            a, v = l.split()
            mu.mem_write(int(a, 16), struct.pack('>I', int(v, 16)))
        mu.mem_write(DB, open(os.path.join(GH, 'data.bin'), 'rb').read())
        if overlays:
            for n, base in OVL.items():
                mu.mem_write(base, open(os.path.join(GH, 'o%d.bin' % (n - 1)), 'rb').read())
            for l in open(os.path.join(GH, 'thunks.tsv')):
                f = l.split()
                if f[0] == 'S':                          # entry stub -> jmp target, as the overlay manager patches it
                    mu.mem_write(int(f[1], 16), b'\x4e\xf9' + struct.pack('>I', int(f[2], 16)))
        mu.mem_write(STOP, b'\x4e\x71')                    # nop at the stop address
        self.hooks = {}
        self.hooked = set()
        self.files = {}
        self.heap = HEAP
        self.log = []
        self.hook('gemdos', Game._gemdos)
        self.hook('bios', lambda g, p: 0)
        self.hook('xbios', lambda g, p: 0)

    # ------------------------------------------------------------ memory
    def w8(self, a, v): self.mu.mem_write(a, bytes([v & 0xff]))
    def w16(self, a, v): self.mu.mem_write(a, struct.pack('>H', v & 0xffff))
    def w32(self, a, v): self.mu.mem_write(a, struct.pack('>I', v & 0xffffffff))
    def rd(self, a, n): return bytes(self.mu.mem_read(a, n))
    def r8(self, a): return self.rd(a, 1)[0]
    def r16(self, a): return struct.unpack('>H', self.rd(a, 2))[0]
    def s16(self, a): return struct.unpack('>h', self.rd(a, 2))[0]
    def r32(self, a): return struct.unpack('>I', self.rd(a, 4))[0]

    def cstr(self, a, n=256):
        b = self.rd(a, n)
        return b[:b.index(0)].decode('latin-1') if 0 in b else b.decode('latin-1')

    def alloc(self, n):
        a = self.heap
        self.heap = (self.heap + n + 3) & ~3
        if self.heap > 0x1E0000:
            raise EmuError('emulated heap exhausted')
        self.mu.mem_write(a, bytes(n))
        return a

    def g(self, name):
        """the address of a global"""
        return self.sym[name]

    # ------------------------------------------------------------ calls
    def call(self, name, *args, limit=500_000_000):
        """call a function the Aztec way: arguments pushed right to left (('w', v) a word, ('l', v) a long);
        returns d0 (32 bits)"""
        sp = STACK
        for kind, v in reversed(args):
            if kind == 'w':
                sp -= 2
                self.w16(sp, v)
            else:
                sp -= 4
                self.w32(sp, v)
        sp -= 4
        self.w32(sp, STOP)
        self.mu.reg_write(UC_M68K_REG_A7, sp)
        self.mu.reg_write(UC_M68K_REG_A4, A4)
        addr = self.sym[name] if isinstance(name, str) else name
        self._err = None
        self.mu.emu_start(addr, STOP, count=limit)
        if self._err:
            raise self._err
        return self.mu.reg_read(UC_M68K_REG_D0) & 0xffffffff

    def hook(self, name, fn):
        """replace a function: fn(game, argp) is called with the address of its first argument and returns d0
        (or None to leave d0 alone); the function returns to its caller at once"""
        addr = self.sym[name] if isinstance(name, str) else name
        self.hooks[addr] = fn
        if addr not in self.hooked:                     # a code hook on this one address only: hooking every
            self.hooked.add(addr)                       # instruction would run Python for each of them
            self.mu.hook_add(UC_HOOK_CODE, self._code_hook, begin=addr, end=addr)

    def ret(self, val=None):
        sp = self.mu.reg_read(UC_M68K_REG_A7)
        self.mu.reg_write(UC_M68K_REG_PC, self.r32(sp))
        self.mu.reg_write(UC_M68K_REG_A7, sp + 4)
        if val is not None:
            self.mu.reg_write(UC_M68K_REG_D0, val & 0xffffffff)

    def _code_hook(self, mu, addr, size, user):
        fn = self.hooks.get(addr)
        if fn is None:
            return
        try:
            v = fn(self, mu.reg_read(UC_M68K_REG_A7) + 4)
        except Exception as e:          # an exception inside a unicorn hook is lost: keep it and stop
            self._err = e
            mu.emu_stop()
            return
        self.ret(v)

    def printf(self, argp):
        """format a printf call whose format pointer is at argp, with Aztec's 16-bit int: %d/%u/%x/%c take a
        word, %ld/%lx and %s a long"""
        import re
        fmt = self.cstr(self.r32(argp), 1024)
        p = argp + 4
        out = []
        pos = 0
        for m in re.finditer(r'%([-0 +#]*)(\d*)(?:\.(\d+))?(l?)([dusxXco%])', fmt):
            out.append(fmt[pos:m.start()])
            pos = m.end()
            flags, width, prec, lng, conv = m.groups()
            if conv == '%':
                out.append('%')
                continue
            if conv == 's':
                v = self.cstr(self.r32(p), 1024)
                p += 4
            elif lng:
                v = self.r32(p)
                p += 4
                if conv == 'd' and v & 0x80000000:
                    v -= 1 << 32
            else:
                v = self.r16(p)
                p += 2
                if conv == 'd' and v & 0x8000:
                    v -= 1 << 16
            if conv == 'c':
                conv, v = 's', chr(v & 0xff)
            spec = '%' + flags + width + ('.' + prec if prec else '') + ('d' if conv == 'u' else conv)
            out.append(spec % v)
        out.append(fmt[pos:])
        return ''.join(out)

    # ------------------------------------------------------------ GEMDOS (files only)
    def _path(self, name):
        name = name.replace('\\', '/').split(':')[-1].lstrip('/')
        for f in os.listdir(GAME):
            if f.lower() == name.lower():
                return os.path.join(GAME, f)
        return None

    def _gemdos(self, p):
        fn = self.r16(p)
        if fn == 0x3D:                                   # Fopen(name, mode)
            path = self._path(self.cstr(self.r32(p + 2)))
            self.log.append(('Fopen', self.cstr(self.r32(p + 2)), path))
            if not path:
                return -33 & 0xffffffff
            h = 6 + len(self.files)
            while h in self.files:
                h += 1
            self.files[h] = [open(path, 'rb').read(), 0]
            return h
        if fn == 0x3E:                                   # Fclose(h)
            self.files.pop(self.s16(p + 2), None)
            return 0
        if fn == 0x3F:                                   # Fread(h, n, buf)
            f = self.files.get(self.s16(p + 2))
            if f is None:
                return -37 & 0xffffffff
            n, buf = self.r32(p + 4), self.r32(p + 8)
            data = f[0][f[1]:f[1] + n]
            self.mu.mem_write(buf, data)
            f[1] += len(data)
            return len(data)
        if fn == 0x42:                                   # Fseek(off, h, mode)
            f = self.files.get(self.s16(p + 6))
            if f is None:
                return -37 & 0xffffffff
            off, mode = struct.unpack('>i', self.rd(p + 2, 4))[0], self.r16(p + 8)
            f[1] = max(0, min(len(f[0]), off + (0, f[1], len(f[0]))[mode]))
            return f[1]
        if fn == 0x19:                                   # Dgetdrv
            return 0
        self.log.append(('gemdos', hex(fn)))
        return 0
