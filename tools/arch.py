#!/usr/bin/env python3
"""Workbench for the architecture analysis (its results are in docs/architecture.md).
Loads hunk0 (code, base 0x10000), hunk1 data (base 0x40000, a4 = 0x40000+0x7FFE)
and the overlays O00..O02 (each linked at 0x80000 in this model), and offers a
capstone disassembler + stub/overlay-entry resolution."""
import sys, os, struct, capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ago

info, IMG, BASES = ago.relocated_image()
CODE = bytes(IMG[0]); DATA = bytes(IMG[1])
OVL = {}
for n in range(3):
    hk, body = ago.parse_ovl(n); OVL[n+1] = bytes(body)   # key: overlay number 1..3 (=O00..O02)
A4 = 0x40000 + 0x7FFE
CBASE, OBASE = 0x10000, 0x80000
md = capstone.Cs(capstone.CS_ARCH_M68K, capstone.CS_MODE_BIG_ENDIAN | capstone.CS_MODE_M68K_000)
md.detail = True

def u16(b, o): return struct.unpack('>H', b[o:o+2])[0]
def s16(b, o): return struct.unpack('>h', b[o:o+2])[0]
def u32(b, o): return struct.unpack('>L', b[o:o+4])[0]

# --- stub tables ------------------------------------------------------------
STUB = {}     # data offset -> ('code', codeoff)   for 0..0x75B
for o in range(0, 0x75C, 6):
    STUB[o] = ('code', u32(DATA, o+2) - CBASE)
OVENT = {}    # data offset -> (ovl number 1..3, offset in overlay)   for 0x75C..0xC63
for o in range(0x75C, 0xC64, 8):
    x = u32(DATA, o+4); OVENT[o] = (x >> 24, x & 0xFFFFFF)
def a4off_to_dataoff(n): return 0x7FFE + n    # n = signed d16(a4)
def stub_for_disp(disp):
    """disp = signed displacement used with a4 (jsr disp(a4)); returns description"""
    o = 0x7FFE + disp
    if o in STUB: return STUB[o]
    if o in OVENT: return ('ovl',) + OVENT[o]
    return None

def dis(buf, off, n=40, base=0, end=None):
    end = end or len(buf)
    out = []
    for i in md.disasm(buf[off:min(end, off+n*8)], base+off):
        out.append(i)
        if len(out) >= n: break
    return out

FUNC_STARTS = None
def funcs(buf):
    """offsets of `link a5,#n` (4E55) at even offsets"""
    res = []
    for o in range(0, len(buf)-4, 2):
        if buf[o:o+2] == b'\x4e\x55': res.append(o)
    return res

if __name__ == '__main__':
    print(len(STUB), len(OVENT))
    for k in OVL: print(k, len(OVL[k]), len(funcs(OVL[k])))
    print(len(funcs(CODE)))

# ---------------- function summariser ----------------------------------------
import re
def cstr(b, o, maxlen=80):
    e = b.find(b'\x00', o, o+maxlen)
    if e < 0: return None
    s = b[o:e]
    if len(s) >= 2 and all(0x20 <= c < 0x7f or c in (10, 13, 9) for c in s): return s.decode('latin1')
    return None

def scan_func(buf, start, end):
    """return dict(strings=[(off,str)], calls=[...], dataref=set)"""
    strs, calls = [], []
    o = start
    while o < end:
        w = u16(buf, o)
        if w == 0x487A or (w & 0xF1FF) == 0x41FA:          # pea d16(pc) / lea d16(pc),an
            t = o + 2 + s16(buf, o+2)
            if 0 <= t < len(buf):
                s = cstr(buf, t)
                if s: strs.append((o, s))
            o += 4; continue
        if w == 0x486C or (w & 0xF1FF) == 0x41EC:          # pea d16(a4) / lea d16(a4),an : data string
            t = 0x7FFE + s16(buf, o+2)
            if 0 <= t < len(DATA):
                s = cstr(DATA, t)
                if s: strs.append((o, s))
            o += 4; continue
        if w == 0x4EAC:                                    # jsr d16(a4)
            disp = s16(buf, o+2)
            calls.append((o, ('a4', disp, stub_for_disp(disp)))); o += 4; continue
        if w == 0x4EB9:
            calls.append((o, ('abs', u32(buf, o+2)))); o += 6; continue
        if w == 0x4EBA or w == 0x6100:                     # jsr/bsr d16(pc)
            calls.append((o, ('pc', o + 2 + s16(buf, o+2)))); o += 4; continue
        o += 2
    return dict(strings=strs, calls=calls)

def func_ranges(buf):
    fs = funcs(buf)
    return [(fs[i], fs[i+1] if i+1 < len(fs) else len(buf)) for i in range(len(fs))]

def _fmt_target(disp):
    r = stub_for_disp(disp)
    if r is None: return '?'
    if r[0] == 'code': return 'C%x' % r[1]
    return 'O%d:%x' % (r[1]-1, r[2])

def flow_end(buf, start, limit):
    """highest offset reached by following branches from start (jump tables handled); returns end offset"""
    seen = set(); work = [start]; hi = start
    while work:
        o = work.pop()
        while start <= o < limit and o not in seen:
            seen.add(o)
            ins = list(md.disasm(buf[o:o+10], 0x1000000+o, 1))
            if not ins: break
            i = ins[0]; w = u16(buf, o); m = i.mnemonic
            nxt = o + i.size; hi = max(hi, nxt)
            if m == 'rts' or m == 'rte': break
            if m == 'jmp' and w in (0x4EFB,):        # jump table: 4EFB 0000+d8, table located by preceding move.w
                # find table: search back for 'move.w disp(pc,d0.w),d0' (303B) within 12 bytes
                for b in range(o-2, o-16, -2):
                    if u16(buf, b) == 0x303B and (u16(buf, b+2) & 0xFF00) == 0x0000:
                        tb = b + 2 + s16(buf, b+2 + 0) if False else None
                        break
                # generic: table start = address after preceding bra/branch; use ext-word displacement
                for b in range(o-2, o-16, -2):
                    if u16(buf, b) == 0x303B:
                        ext = u16(buf, b+2)
                        tb = b + 2 + (ext & 0xFF if (ext & 0xFF) < 0x80 else (ext & 0xFF) - 256)
                        d8 = u16(buf, o+2); d8 = d8 & 0xFF; d8 = d8 - 256 if d8 >= 128 else d8
                        base = o + 2 + d8
                        # count entries: from cmp.l #N before
                        n = 0
                        for c in range(b-2, b-30, -2):
                            if u16(buf, c) == 0xB0BC: n = struct.unpack('>L', buf[c+2:c+6])[0]; break
                        for k in range(n):
                            t = base + s16(buf, tb + 2*k)
                            work.append(t); hi = max(hi, tb + 2*n)
                        break
                break
            if m == 'jmp' or m == 'bra' or m == 'jra':
                if w in (0x4EF9, 0x4EFA):
                    if w == 0x4EFA: work.append(o+2+s16(buf, o+2))
                    break
                if (w & 0xFF00) == 0x6000:
                    d = w & 0xFF
                    if d == 0: t = o+2+s16(buf, o+2)
                    elif d == 0xFF: t = o+2+s32(buf, o+2)
                    else: t = o+2+(d-256 if d >= 128 else d)
                    work.append(t); break
                break
            if (w & 0xF000) == 0x6000 and (w & 0xFF00) != 0x6100:       # Bcc
                d = w & 0xFF
                if d == 0: t = o+2+s16(buf, o+2)
                else: t = o+2+(d-256 if d >= 128 else d)
                work.append(t)
            if (w & 0xF0F8) == 0x50C8:                          # DBcc
                work.append(o+2+s16(buf, o+2))
            o = nxt
    return hi
def s32(b, o): return struct.unpack('>l', b[o:o+4])[0]

def listing(which, start, end=None, maxn=3000, compact=True):
    """which: 'C' or 0/1/2 (overlay number).  Prints annotated disassembly."""
    if which == 'C': buf, base = CODE, CBASE
    else: buf, base = OVL[which+1], OBASE
    if end is None:
        end = start + 400
        for s, e in func_ranges(buf):
            if s == start: end = e; break
        end = min(end, flow_end(buf, start, end) + 0)
    out = []; o = start; n = 0; pend = []
    def flush():
        if pend: out.append('        push ' + ', '.join(pend)); pend.clear()
    while o < end and n < maxn:
        ins = list(md.disasm(buf[o:o+10], base+o, 1))
        if not ins:
            flush(); out.append('%05x: .word %04x' % (o, u16(buf, o))); o += 2; continue
        i = ins[0]; txt = '%s %s' % (i.mnemonic, i.op_str)
        w = u16(buf, o)
        note = ''
        if w == 0x4EAC: note = ' ; -> ' + _fmt_target(s16(buf, o+2))
        elif w == 0x4EB9:
            t = u32(buf, o+2); note = ' ; -> C%x' % (t-CBASE)
        elif w == 0x487A or (w & 0xF1FF) == 0x41FA:
            t = o+2+s16(buf, o+2); s = cstr(buf, t) if 0 <= t < len(buf) else None
            note = ' ; str %r' % s if s else ' ; pc-> %x' % t
        elif w in (0x4EBA, 0x6100): note = ' ; -> %x' % (o+2+s16(buf, o+2))
        elif w == 0x486C or (w & 0xF1FF) == 0x41EC:
            t = 0x7FFE + s16(buf, o+2); s = cstr(DATA, t) if 0 <= t < len(DATA) else None
            note = ' ; data %04x %r' % (t, s) if s else ' ; data %04x' % t
        if compact:
            if i.mnemonic.startswith('move') and i.op_str.endswith(', -(a7)') and 'a7' not in i.op_str.split(',')[0]:
                pend.append(i.op_str[:-len(', -(a7)')].replace('#$', '$') + ('' if i.size <= 4 else ''))
                o += i.size; n += 1; continue
            if i.mnemonic == 'pea.l' or (i.mnemonic == 'clr' and i.op_str.endswith('-(a7)')):
                pend.append(('pea ' + i.op_str + note) if i.mnemonic == 'pea.l' else '0'); o += i.size; n += 1; continue
        flush()
        out.append('%05x: %s%s' % (o, txt, note)); o += i.size; n += 1
    flush()
    return '\n'.join(out)

# ---------------- a4 global usage -----------------------------------------------
def a4_usage():
    """returns {disp: {'n':count,'w':writes,'sizes':set,'funcs':set((mod,off))}} scanning all functions"""
    from capstone import m68k_const as M
    use = {}
    mods = [('C', CODE)] + [(k-1, OVL[k]) for k in OVL]
    for mod, buf in mods:
        for s, e in func_ranges(buf):
            o = s
            while o < e:
                ins = list(md.disasm(buf[o:o+10], 0, 1))
                if not ins: o += 2; continue
                i = ins[0]
                try: ops = i.operands
                except Exception: o += 2; continue
                for op in ops:
                    if op.type == M.M68K_OP_MEM and op.mem.base_reg == M.M68K_REG_A4:
                        d = op.mem.disp
                        u = use.setdefault(d, dict(n=0, w=0, sizes=set(), funcs=set(), ops=set()))
                        u['n'] += 1; u['funcs'].add((mod, s)); u['ops'].add(i.mnemonic)
                        sfx = i.mnemonic.split('.')[-1] if '.' in i.mnemonic else ''
                        if sfx: u['sizes'].add(sfx)
                        if i.mnemonic.startswith(('clr', 'move', 'add', 'sub', 'st', 'or', 'and', 'neg', 'not', 'eor', 'bset', 'bclr')) and op is ops[-1]:
                            u['w'] += 1
                o += i.size
    return use

# ---------------- cross references -------------------------------------------------
def _fs(buf):
    r = func_ranges(buf); return [a for a, b in r]
def build_xrefs():
    """returns dict target-key -> list of (src-key, kind); keys: ('C',off) / (n,off) with n = 0..2 overlay index.
    kinds: call (jsr/bsr), ref (pea/lea pc-relative to a function start or address taken), data (from data hunk relocs)"""
    X = {}
    mods = [('C', CODE)] + [(k-1, OVL[k]) for k in OVL]
    starts = {m: set(_fs(b)) for m, b in mods}
    def add(t, s, k): X.setdefault(t, []).append((s, k))
    for mod, buf in mods:
        fr = func_ranges(buf)
        for s, e in fr:
            r = scan_func(buf, s, e)
            for o, c in r['calls']:
                if c[0] == 'a4':
                    st = c[2]
                    if st is None: continue
                    if st[0] == 'code': add(('C', st[1]), (mod, s), 'call')
                    else: add((st[1]-1, st[2]), (mod, s), 'call')
                elif c[0] == 'abs': add(('C', c[1]-CBASE), (mod, s), 'call')
                else: add((mod, c[1]), (mod, s), 'call')
            o = s
            while o < e:
                w = u16(buf, o)
                if w == 0x487A or (w & 0xF1FF) == 0x41FA:
                    t = o + 2 + s16(buf, o+2)
                    if t in starts[mod]: add((mod, t), (mod, s), 'ref')
                    o += 4; continue
                o += 2
    # data-hunk pointers to code
    h = ago.parse_ago()['hunks'][1]
    for off in h.relocs.get(0, []):
        v = u32(DATA, off) - CBASE
        if off >= 0x75C or off % 6 == 2 and off < 0x75C: pass
        if off < 0x75C and off % 6 == 2: continue      # stub itself
        add(('C', v), ('D', off), 'data')
    return X
