import re, sys, os
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import orig
funcs, stubs = orig.load()
b = orig.unit_bytes('O2')
starts = sorted(o for (u, o) in funcs if u == 'O2' and 0x5000 <= o < 0xA700)
from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000
md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)
join, split = [], []
for i, s in enumerate(starts):
    e = starts[i+1] if i+1 < len(starts) else 0xA700
    for ins in md.disasm(b[s:e], s):
        if ins.mnemonic in ('bsr.b', 'bsr', 'jsr', 'bsr.w'):
            m = re.match(r'^\$([0-9a-f]+)(\(pc\))?$', ins.op_str)
            if not m: continue
            if ins.mnemonic == 'jsr' and not m.group(2): continue
            t = int(m.group(1), 16)
            if ins.mnemonic == 'bsr.b':
                join.append((ins.address, t))
            else:
                disp = t - (ins.address + 2)
                # jsr d16(pc): could have been bsr.b if -128<=disp'<=127 where disp' relative to ins+2
                if -128 <= disp <= 127 and t != ins.address:
                    split.append((ins.address, t))
print('bsr.b (same module):')
for a, t in join: print('  %05X -> %05X' % (a, t))
print('short jsr (=> different modules):')
for a, t in split: print('  %05X -> %05X' % (a, t))
