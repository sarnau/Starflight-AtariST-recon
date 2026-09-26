#!/usr/bin/env python3
"""Fingerprint the code generator of Amiga C compilers, and compare Starflight with them.

  compiler_fingerprint.py NAME=SPEC [NAME=SPEC ...]

SPEC is a glob of AmigaDOS load files (programs built by that compiler release; every code hunk is used) or
`lib:PATH` for a Lattice/SAS `HUNK_LIB` (`lc.lib` ...; the compiled modules of the library).  'Starflight'
(STARFLT.AGO hunk 0 + the three overlays) is always reported first.  Extract the disks with tools/adf.py first.

Per corpus, over the `link a5` functions:
  regs      registers saved by the first `movem` after `link a5` (register variables)
  sched     for a call followed by {stack cleanup, use of the result}: how often is the result used BEFORE the cleanup
            (Aztec 3.4: 0 %; Aztec 3.6a with +x3: ~78 %; Aztec 5.0a: ~42 %; Starflight: ~78 %)
  cleanup   `lea n(a7),a7` versus `addq #n,a7`
  switch    `switch` dispatch idiom:
              A   bra-table              cmpi ; bcc.w ; asl #2,d0 ; jmp pc@(2,d0)                    (Lattice 5.00 / 5.02)
              B   word table after       ... add.w d0,d0 ; move.w pc@(6,d0.w),d0 ; jmp pc@(4,d0.w)   (Lattice 5.04 / SAS/C 5.10)
              C32 word table before      ... asl.l #1,d0 ; move.w pc@(x,d0.w),d0 ; jmp pc@(0,d0.w)   (Aztec 3.x; Starflight)
              C16 word table before      ... add.w d0,d0 ; move.w pc@(x,d0.w),d0 ; jmp pc@(0,d0.w)   (Aztec 5.0a)
  helpers   (program corpora only) programs that contain Starflight's multiply/divide helper bytes and its startup sequence
Needs capstone.
"""
import glob, os, re, struct, sys, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000
from ago import parse_ago, parse_ovl

md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)
REGS = ['a7', 'a6', 'a5', 'a4', 'a3', 'a2', 'a1', 'a0', 'd7', 'd6', 'd5', 'd4', 'd3', 'd2', 'd1', 'd0']
SWITCH = collections.OrderedDict([
    ('A   bra-table (asl #2)',            re.compile(rb'\xe5[\x40\x80]\x4e\xfb[\x00\x08]\x02')),
    ('B   word table after (add.w)',      re.compile(rb'\xd0\x40\x30\x3b\x00\x06\x4e\xfb\x00\x04')),
    ('C32 word table before (asl.l #1)',  re.compile(rb'\xe3\x80\x30\x3b..\x4e\xfb\x00\x00', re.S)),
    ('C16 word table before (add.w)',     re.compile(rb'\xd0\x40\x30\x3b..\x4e\xfb\x00\x00', re.S)),
])


def hunk_codes(path):
    """All HUNK_CODE bodies of an AmigaDOS load file (programs built by Aztec have several code hunks)."""
    d = open(path, 'rb').read()
    U = lambda o: struct.unpack('>L', d[o:o + 4])[0]
    if U(0) != 1011:
        raise ValueError('not a hunk executable')
    first, last = U(12), U(16)
    n = last - first + 1
    o = 20 + 4 * n
    out = []
    for _ in range(n):
        t = U(o) & 0x3fffffff
        sz = U(o + 4)
        o += 8
        if t in (1001, 1002):
            if t == 1001:
                out.append(d[o:o + 4 * sz])
            o += 4 * sz
        elif t != 1003:
            raise ValueError('unexpected hunk %d' % t)
        while True:                      # relocation / symbol / debug blocks up to HUNK_END
            t2 = U(o) & 0x3fffffff
            o += 4
            if t2 == 1010:
                break
            if t2 in (1004, 1005, 1006, 1015, 1016, 1017):
                while True:
                    c = U(o); o += 4
                    if not c: break
                    o += 4 + 4 * c
            elif t2 == 1008:
                while True:
                    ln = U(o); o += 4
                    if not ln: break
                    o += 4 * ln + 4
            elif t2 == 1009:
                o += 4 + 4 * U(o)
            else:
                raise ValueError('unexpected block %d' % t2)
    return out


def hunk_code(path):
    """All code hunks of one file, concatenated."""
    return b''.join(hunk_codes(path))


def corpus(spec):
    """-> (list of code blobs, list of raw file contents or None)"""
    if spec == 'Starflight':
        return [parse_ago()['hunks'][0].data] + [parse_ovl(k)[1] for k in range(3)], None
    if spec.startswith('lib:'):
        from lclib_modules import modules
        return [m['code'] for m in modules(spec[4:])], None
    codes, raw = [], []
    for f in sorted(glob.glob(spec)):
        if not os.path.isfile(f):
            continue
        try:
            codes.append(hunk_code(f))
            raw.append(open(f, 'rb').read())
        except Exception:
            pass
    return codes, raw


def functions(code):
    idx = [i for i in range(0, len(code) - 3, 2) if code[i:i + 2] == b'\x4e\x55']
    return [code[a:b] for a, b in zip(idx, idx[1:] + [len(code)])]


def is_cleanup(i):
    return (i.mnemonic in ('addq.w', 'addq.l') and i.op_str.endswith(('a7', 'sp'))) or \
           (i.mnemonic == 'lea.l' and re.search(r'\(a7\), a7', i.op_str))


def uses_result(i):
    m, o = i.mnemonic, i.op_str
    return m.startswith(('tst', 'cmp', 'ext')) or (m.startswith('move') and o.startswith('d0,'))


def analyse(codes):
    c = collections.Counter()
    for code in codes:
        for k, rx in SWITCH.items():
            c['sw ' + k] += len(rx.findall(code))
        for fb in functions(code):
            c['funcs'] += 1
            m = re.match(b'\x4e\x55..\x48\xe7(..)', fb, re.S)
            if m:
                c['frames'] += 1
                mask = struct.unpack('>H', m.group(1))[0]
                for k, r in enumerate(REGS):
                    if mask >> k & 1:
                        c['reg_' + r] += 1
            ins = list(md.disasm(fb, 0))
            for i in ins:
                if i.mnemonic in ('addq.w', 'addq.l') and i.op_str.endswith(('a7', 'sp')):
                    c['addq'] += 1
                elif i.mnemonic == 'lea.l' and re.search(r'\(a7\), a7', i.op_str):
                    c['lea'] += 1
            for k in range(len(ins) - 2):
                if ins[k].mnemonic not in ('jsr', 'bsr', 'bsr.w', 'bsr.b'):
                    continue
                a, b = ins[k + 1], ins[k + 2]
                if is_cleanup(a) and not is_cleanup(b) and uses_result(b):
                    c['clean_first'] += 1
                elif is_cleanup(b) and not is_cleanup(a) and uses_result(a):
                    c['use_first'] += 1
    return c


def main():
    sf = parse_ago()['hunks'][0].data
    helpers = {'lmul (36 B)': sf[0x1C264:0x1C288], 'ldiv (40 B)': sf[0x1C288:0x1C2B0], 'lrem (38 B)': sf[0x1C2B0:0x1C2D6],
               'udiv tail (90 B)': sf[0x1C2D6:0x1C330], 'startup FPU seq (16 B)': bytes.fromhex('082e0004012967104bfa00084eaeffe2')}
    specs = [('Starflight', 'Starflight')] + [tuple(a.split('=', 1)) for a in sys.argv[1:]]
    for name, spec in specs:
        codes, raw = corpus(spec)
        c = analyse(codes)
        t = c['clean_first'] + c['use_first']
        print('== %s: %d code blobs, %d functions, %d frames with movem' % (name, len(codes), c['funcs'], c['frames']))
        print('   regs saved       :', {r: c['reg_' + r] for r in ('a6', 'a4', 'a3', 'a2', 'd7', 'd6', 'd5', 'd4', 'd3', 'd2')})
        print('   result-first     : %d of %d call sites = %.1f%%' % (c['use_first'], t, 100.0 * c['use_first'] / max(1, t)))
        print('   cleanup          : lea %d, addq %d (lea share %.0f%%)' % (c['lea'], c['addq'], 100.0 * c['lea'] / max(1, c['lea'] + c['addq'])))
        print('   switch idioms    :', {k[3:]: v for k, v in c.items() if k.startswith('sw ') and v})
        if raw:
            print('   helper bytes in %d programs:' % len(raw), {k: sum(1 for x in raw if v in x) for k, v in helpers.items()})


if __name__ == '__main__':
    if len(sys.argv) < 2:
        print(__doc__); sys.exit(1)
    main()
