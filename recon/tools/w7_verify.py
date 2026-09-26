#!/usr/bin/env python3
"""w7_verify.py: private wrapper around verify.py for worker w7 (the global manifest scan aborts on other workers' duplicates).

  w7_verify.py NAME...                     verify modules of modules.d/w7.csv
  w7_verify.py --show NAME                 side by side
  w7_verify.py --try FILE.c START END [--show] [cflags...]     try any source file (e.g. src/wip/x.c) against C:START..END
"""
import csv, os, shutil, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify

RECON = verify.RECON
_cmp = verify.compare


def compare(orig, mine, ostart):
    # ln pads the hunk to a longword (the 2-byte _main stub + module): drop a 2-byte zero pad after the module
    if len(mine) == len(orig) + 2 and mine[-2:] == b'\0\0':
        mine = mine[:-2]
    return _cmp(orig, mine, ostart)


if not os.environ.get("W7_STOCK"):
    verify.compare = compare
_re = __import__('re')


def function_end(code, start, limit):
    """like verify.function_end, but a function also ends at an unconditional bra/jmp that no forward branch skips over
    (functions ending in a backward `bra` are followed by inline data that must not be decoded as code)"""
    furthest = start
    off = start
    for i in verify.md.disasm(code[start:limit], start):
        m = _re.match(r'^\$([0-9a-f]+)$', i.op_str.split(',')[-1].strip()) if i.mnemonic.startswith(('b', 'db')) else None
        if m:
            t = int(m.group(1), 16)
            if start <= t < limit:
                furthest = max(furthest, t)
        off = i.address + i.size
        if (i.mnemonic == 'rts' or i.mnemonic in ('bra', 'bra.b', 'bra.w', 'bra.s')) and i.address >= furthest:
            return off
    return off


if not os.environ.get("W7_STOCK"):
    verify.function_end = function_end


def module_span(work, base, defined):
    """like verify.module_span, but the module starts right after the linker stubs (2 bytes each), so inline data that
    precedes the module's first function (string constants of an initialised table declared first) is included"""
    code = verify.read_exe_code(os.path.join(work, 'vout'))
    sym = []
    in_code = False
    for line in open(os.path.join(work, 'vout.sym')):
        if line.startswith('Segment'):
            in_code = 'Hunk 000' in line
            continue
        m = _re.match(r'\s*([0-9a-f]{8})\s+(\S+)', line)
        if m and in_code:
            sym.append((int(m.group(1), 16), m.group(2)))
    sym.sort()
    mine = [(a, n) for a, n in sym if n in defined and n.startswith('_')]
    first = min(a for a, _ in mine)
    last = max(a for a, _ in mine)
    nxt = min([a for a, n in sym if a > last and n not in defined] or [len(code)])
    stubs = [a for a, n in sym if a < first and n not in defined and not n.startswith('__H')]
    begin = (max(stubs) + 2) if stubs else first
    return code[begin:nxt], {n: a - begin for a, n in mine}


if not os.environ.get("W7_STOCK"):
    verify.module_span = module_span
_az = verify.az


def az(work, *a):
    # a module that defines main() clashes with the verifier's _main stub: drop the stub then
    if a[:2] == ('as', 'vstubs.asm'):
        for f in os.listdir(work):
            if f.endswith('.asm') and f != 'vstubs.asm' and '_main:' in open(os.path.join(work, f)).read():
                t = open(os.path.join(work, 'vstubs.asm')).read().replace('\tpublic\t_main\n_main\trts\n', '')
                open(os.path.join(work, 'vstubs.asm'), 'w').write(t)
    return _az(work, *a)


if not os.environ.get("W7_STOCK"):
    verify.az = az
args = sys.argv[1:]


def mine():
    out = {}
    for path in (os.path.join(RECON, 'modules.d', 'w7.csv'),):
        for r in csv.DictReader(open(path)):
            out[r['module']] = r
    return out


if args and args[0] == '--try':
    f = os.path.abspath(args[1])
    start, end = args[2], args[3]
    rest = args[4:]
    show = '--show' in rest
    flags = ' '.join(x for x in rest if x != '--show') or '+x3'
    tmp = tempfile.mkdtemp(prefix='w7t_')
    os.makedirs(os.path.join(tmp, 'src'))
    os.symlink(os.path.join(RECON, 'include'), os.path.join(tmp, 'include'))
    for h in os.listdir(os.path.join(RECON, 'src')):
        if h.endswith('.h'):
            shutil.copy(os.path.join(RECON, 'src', h), os.path.join(tmp, 'src'))
    base = os.path.basename(f)
    shutil.copy(f, os.path.join(tmp, 'src', base))
    verify.RECON = tmp
    row = dict(module=base[:-2], src=base, unit='C', start=start, end=end, cflags=flags)
    try:
        if show:
            verify.show(row)
        verify.verify(row)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    sys.exit(0)

mods = mine()
if args and args[0] == '--show':
    verify.show(mods[args[1]])
    sys.exit(0)
if not args or args[0] == '--all':
    args = list(mods)
for n in args:
    verify.verify(mods[n])
