#!/usr/bin/env python3
"""Extract every table of code addresses from STARFLT.AGO and the overlays.

Three kinds exist (docs/architecture.md §3 and §6; the menus in recon/src/bridge.c):
  1. call stubs at the start of the data hunk (resident `jmp abs.l`, then overlay `bsr.w mgr` entries)
     -- already enumerated with names in tools/stubs.csv; this tool re-derives the overlay table.
  2. code-pointer tables in the data hunk (callbacks, menu/dialog item records, handler arrays)
  3. compiler-generated switch tables in the code (Aztec's idiom: word offsets, `jmp pc@(d0.w)`)

Usage: code_tables.py [outdir]     (default extracted/tables, not kept in git)
"""
import csv, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ago import parse_ago, parse_ovl, relocated_image

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'extracted', 'tables')
os.makedirs(OUT, exist_ok=True)

info, img, bases = relocated_image()
code = bytes(img[0]); data = bytes(img[1])
u16 = lambda b, o: struct.unpack('>H', b[o:o+2])[0]
s16 = lambda b, o: struct.unpack('>h', b[o:o+2])[0]
u32 = lambda b, o: struct.unpack('>L', b[o:o+4])[0]
A4 = 0x7FFE                                   # a4 = data_base + 0x7ffe

def func_starts(blob):
    """link a5,#n (4E55) at even offsets; good enough to attribute an address to a function"""
    return sorted(i for i in range(0, len(blob) - 3, 2) if blob[i:i+2] == b'\x4e\x55')

def owner(starts, off):
    import bisect
    i = bisect.bisect_right(starts, off) - 1
    return starts[i] if i >= 0 else None

fs_code = func_starts(code)

# ---------------------------------------------------------------- 1. overlay table
ov = info['overlay_table']
n_ov = ov[0]
overlays = []
for k in range(n_ov):
    fpos, stub_off, desc_off = ov[1 + 2*k], ov[2 + 2*k] >> 16, ov[2 + 2*k] & 0xffff
    d = struct.pack('>13L', *ov)
    hunk, nstubs = struct.unpack('>HH', d[4 + desc_off: 8 + desc_off])
    overlays.append(dict(n=k + 1, orig_file_pos=fpos, stub_data_off=stub_off, desc_off=desc_off, hunk=hunk, nstubs=nstubs))
with open(os.path.join(OUT, 'overlay_table.csv'), 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['ovl#', 'file', 'hunk', 'orig_inline_file_pos', 'first_stub_data_off', 'first_stub_a4_disp', 'n_stubs', 'body_bytes'])
    for o in overlays:
        h, body = parse_ovl(o['n'] - 1)
        assert h == o['hunk']
        w.writerow([o['n'], 'O%02d.OVL' % (o['n'] - 1), o['hunk'], o['orig_file_pos'], '0x%04X' % o['stub_data_off'],
                    o['stub_data_off'] - A4, o['nstubs'], len(body)])

# overlay entry stubs: 8 bytes each  6100 dddd | ovl# | 0 | entry offset (word)   (bsr.w to the manager)
rows = []
for o in overlays:
    body = parse_ovl(o['n'] - 1)[1]
    fs = func_starts(body)
    for i in range(o['nstubs']):
        so = o['stub_data_off'] + 8 * i
        assert u16(data, so) == 0x6100, hex(so)
        ovn, zero, entry = data[so + 4], data[so + 5], u16(data, so + 6)
        # the loader stores the entry offset in the last word; 24-bit when 'zero' byte used
        entry = (zero << 16) | entry
        assert ovn == o['n']
        rows.append([o['n'], i, '0x%04X' % so, so - A4, '0x%05X' % entry, 'yes' if entry in fs else 'no', 'O%02d.OVL' % (o['n'] - 1)])
with open(os.path.join(OUT, 'overlay_entries.csv'), 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['ovl#', 'entry#', 'stub_data_off', 'a4_disp', 'entry_off_in_overlay', 'at_link_a5', 'file'])
    w.writerows(rows)

# ---------------------------------------------------------------- resident stubs
stubs = []
o = 0
while data[o:o+2] == b'\x4e\xf9':
    stubs.append((o, u32(data, o + 2) - bases[0]))
    o += 6
with open(os.path.join(OUT, 'resident_stubs.csv'), 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['stub#', 'data_off', 'a4_disp', 'target_code_off', 'target_ghidra', 'at_link_a5'])
    for i, (so, t) in enumerate(stubs):
        w.writerow([i, '0x%04X' % so, so - A4, '0x%05X' % t, '0x%X' % (0x20028 + t), 'yes' if t in set(fs_code) else 'no'])
stub_targets = {t for _, t in stubs}

# ---------------------------------------------------------------- 2. code pointers in the data hunk
ptr_offs = sorted(info['hunks'][1].relocs.get(0, []))
stub_offs = {so + 2 for so, _ in stubs}
others = [p for p in ptr_offs if p not in stub_offs]
starts_set = set(fs_code)
runs, cur = [], []
for p in others:
    if cur and p - cur[-1] <= 16 and (len(cur) < 2 or p - cur[-1] == cur[-1] - cur[-2]):
        cur.append(p)
    elif cur and len(cur) == 1 and p - cur[-1] <= 16:
        cur.append(p)
    else:
        if cur: runs.append(cur)
        cur = [p]
if cur: runs.append(cur)
def cstr(off):
    e = code.find(b'\0', off)
    return code[off:e] if 0 < e - off < 200 else b''
def is_text(off):
    b = cstr(off)
    return len(b) >= 3 and all(32 <= c < 127 for c in b)

fcsv = open(os.path.join(OUT, 'data_code_pointers.csv'), 'w', newline='')
scsv = open(os.path.join(OUT, 'data_string_pointers.csv'), 'w', newline='')
wf, ws = csv.writer(fcsv), csv.writer(scsv)
wf.writerow(['run', 'data_off', 'a4_disp', 'stride', 'target_code_off', 'target_ghidra', 'in_function', 'is_resident_stub_target'])
ws.writerow(['run', 'data_off', 'a4_disp', 'stride', 'target_code_off', 'text'])
n_code = n_str = 0
for ri, r in enumerate(runs):
    stride = r[1] - r[0] if len(r) > 1 else 0
    for p in r:
        t = u32(data, p) - bases[0]
        if t in starts_set or t == 0x163A or not is_text(t):
            wf.writerow([ri, '0x%04X' % p, p - A4, stride, '0x%05X' % t, '0x%X' % (0x20028 + t),
                         '0x%05X' % (owner(fs_code, t) or 0), 'yes' if t in stub_targets else 'no']); n_code += 1
        else:
            ws.writerow([ri, '0x%04X' % p, p - A4, stride, '0x%05X' % t, cstr(t).decode('latin1')]); n_str += 1
fcsv.close(); scsv.close()


# ---------------------------------------------------------------- 2b. menu/command records (12 bytes)
#   { char *label (data ptr, 4) ; WORD key (ASCII in high byte) ; WORD arg ; void (*handler)() (code ptr, 4) }
def dstr(off):
    e = data.find(b'\0', off)
    return data[off:e].decode('latin1') if 0 <= off < len(data) and 0 < e - off < 60 else ''
menu_rows = []
for r in runs:
    if len(r) < 2 or r[1] - r[0] != 12:
        continue
    for p_ in r:
        rec = p_ - 8
        lab = u32(data, rec) - bases[1]
        if not (0 <= lab < len(data)):
            break
        key, arg = data[rec + 4], struct.unpack('>h', data[rec + 6:rec + 8])[0]
        menu_rows.append([r[0], '0x%04X' % rec, dstr(lab), chr(key) if 32 <= key < 127 else '0x%02X' % key, arg,
                          '0x%05X' % (u32(data, p_) - bases[0]), '0x%X' % (0x20028 + u32(data, p_) - bases[0])])
with open(os.path.join(OUT, 'menu_command_records.csv'), 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['run_first_ptr_off', 'record_data_off', 'label', 'key', 'arg', 'handler_code_off', 'handler_ghidra'])
    w.writerows(menu_rows)
print('menu/command records: %d' % len(menu_rows))

# ---------------------------------------------------------------- 3. switch tables
def scan_switches(blob, name, starts):
    res = []
    for p in range(0, len(blob) - 4, 2):
        if blob[p:p+4] != b'\x4e\xfb\x00\x00':
            continue
        if u16(blob, p - 4) != 0x303b:                       # move.w pc@(d8,d0.w),d0
            continue
        ext = blob[p - 2]
        if ext != 0 and (blob[p - 2] & 0xf8) != 0x00:        # brief extension word, D0.w
            pass
        d8 = struct.unpack('b', blob[p - 1:p])[0]
        table = (p - 2) + d8
        # cmpi.l #N,d0 (B0BC) 14 bytes before the jmp, or cmpi.w #N,d0 (0C40) 12 bytes before
        n = None
        for back in range(14, 24, 2):           # cmp, bcc.s/bcc.w, asl #1, move.w = 14 or 16 bytes back
            q = p - back
            if q < 0:
                break
            if u16(blob, q) == 0xB0BC:          # cmpi.l #N,d0
                n = u32(blob, q + 2); break
            if u16(blob, q) == 0x0C40:          # cmpi.w #N,d0
                n = u16(blob, q + 2); break
        if n is None or n > 400 or table < 0:
            # unknown bound: mark it, table ends where the switch code starts
            n = (p - 14 - table) // 2 if table < p - 14 else 0
            certain = 'no'
        else:
            certain = 'yes'
        base = p + 2
        targets = [base + s16(blob, table + 2 * i) for i in range(n)] if n else []
        res.append(dict(unit=name, jmp=p, table=table, n=n, certain=certain, func=owner(starts, p), targets=targets))
    return res

sw = scan_switches(code, 'hunk0', fs_code)
for k in range(3):
    body = parse_ovl(k)[1]
    sw += scan_switches(body, 'O%02d' % k, func_starts(body))
with open(os.path.join(OUT, 'switch_tables.csv'), 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['unit', 'in_function', 'jmp_off', 'table_off', 'n_cases', 'count_from_cmp', 'case_targets'])
    for s in sw:
        w.writerow([s['unit'], '0x%05X' % (s['func'] or 0), '0x%05X' % s['jmp'], '0x%05X' % s['table'], s['n'], s['certain'],
                    ' '.join('%X' % t for t in s['targets'])])

print('resident stubs      : %d' % len(stubs))
print('overlays            :', [(o['n'], o['hunk'], o['nstubs']) for o in overlays], '=', sum(o['nstubs'] for o in overlays), 'entries')
print('data pointers       : %d outside the stub table in %d runs -> %d code, %d string' % (len(others), len(runs), n_code, n_str))
print('switch tables       : %s' % {u: sum(1 for s in sw if s['unit'] == u) for u in sorted({s['unit'] for s in sw})},
      '(certain count: %d/%d)' % (sum(1 for s in sw if s['certain'] == 'yes'), len(sw)))
print('largest switches    :', sorted(((s['n'], s['unit'], hex(s['jmp'])) for s in sw), reverse=True)[:5])
print('written to', os.path.normpath(OUT))
