#!/usr/bin/env python3
"""w14_datacsv.py : regenerate recon/notes/w14_data.csv from the `extern T name; /* D:xxxx comment */` lines of my modules"""
import re, glob, csv, os
HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.join(HERE, '..')
files = [l.split(',')[1] for l in open(os.path.join(RECON, 'modules.d', 'w14.csv')).read().splitlines()[1:]]
alias = {'D35A': 'aliased: nalien (w15), nships (w17)', 'D302': 'aliased: vtypes (w15)', 'D0AA': 'aliased: aliens (w15)', '5274': 'aliased: cm_ships (w16)',
         'A1CC': 'the ship game-state record (gamestate/ship/gsblock of w7/w9/w20)', 'A1AC': 'pointer to the current planet record (curplanet in w9/w10/w12/w17/w20)',
         'A46A': 'aliased: stardate (w9), curdate (w7), gs_date (w10)', 'A730': 'aliased: galx (w9), gal_x (w10), starx (w17)',
         'A731': 'aliased: galy (w9), gal_y (w10), stary (w17), ship_row (w11)', 'AD25': 'aliased: orbit (w9), planet_orbit (w10), shipplan (w17)',
         'AD36': 'aliased: in_nebula (w10), nebula (w17), flag_ad36 (w11)', 'AD37': 'aliased: gs_dock (w10)', 'AD22': 'aliased: flag_ad22 (w11), seccfail (w17)',
         'BC2E': 'aliased: weapon_a (w10), flag_bc2e (w11): missile device switched off', 'BC2F': 'aliased: weapon_b (w10), flag_bc2f (w11): laser switched off',
         'BC2C': 'aliased: engine_off (w10), police_flag (w11): engine switched off', 'BC2D': 'shield switched off', 'BC30': 'aliased: flag_bc30 (w11): comm switched off',
         'BC31': 'aliased: flag_bc31 (w11): sensor switched off', 'BC41': 'aliased: elan_destroyed (w11)',
         'A1CD': 'aliased: ship_mode (w9/w11), gs_sub (w7/w10)', 'A1D2': 'aliased: gs_shield (w7/w10), flag_a1d2 (w11)', '5234': 'aliased: gm_inited (w10)',
         'A732': 'aliased: gs_armor_pts (w10)', 'A734': 'aliased: gs_shield_energy (w10)', 'A736': 'aliased: gs_sensor_cond (w10)', 'AEC0': 'aliased: enddate (w7)',
         'BDCC': 'the encounter type records (204 bytes = 51 x 4)', 'BE98': 'pointer to the encounter instances (encptr in w7)', 'BE9C': 'aliased: encw1 (w7)',
         'BE9E': 'aliased: encw2 (w7)', '0D04': 'aliased: gasname (w7)', '0D60': 'aliased: mineralname (w7)', 'D36C': 'aliased: ship_cloak (w15)'}
elems = {'atmname': 23, 'lithname': 23, 'gs': '0x1C00', 'comp_item': 7, 'repair_items': 5, 'enctypes': 51, 'eslots': 25, 'vessels': 4}
rows, seen = [], set()
for f in files:
    for line in open(os.path.join(RECON, 'src', f)):
        m = re.match(r'extern\s+(.+?)\s*;\s*/\*\s*D:([0-9A-F]{4})\s*(.*?)\s*\*/', line)
        if not m or m.group(2) in seen:
            continue
        decl, off, com = m.groups()
        name = re.search(r'(\w+)(\[\])?$', decl).group(1)
        typ = decl[:decl.rindex(name)].strip().replace(' *', '*').replace('*', ' *').strip()
        seen.add(off)
        c = '; '.join(x for x in (com, alias.get(off, '')) if x)
        rows.append((name, off, typ + ('[]' if '[]' in decl else ''), elems.get(name, 1), c))
rows += [('surfname', '4890', 'BYTE *[]', 6, 'defined in o1_scan_b: crystalline gas liquid frozen molten rock (predominant surface names)'),
         ('densname', '48FA', 'BYTE *[]', 6, 'defined in o1_scan_b: none, very thin, thin, moderate, thick, very thick'),
         ('tempname', '4968', 'BYTE *[]', 6, 'defined in o1_scan_b: sub-arctic arctic temperate tropical searing inferno'),
         ('wethname', '49DE', 'BYTE *[]', 5, 'defined in o1_scan_b: none calm moderate violent extremely violent'),
         ('racetile', '4D86', 'BYTE *[]', 15, 'defined in o1_scan_e: tile library name of races 1..15 (VELOXI SPEMIN THRYNN ELOWAN MECHAN GAZURTOI UHLEK NOMAD MYSTERIO ENTERPRIZE MINSTREL VPROBE STARPORTS DERELICT POLICE)')]
rows.sort(key=lambda r: r[1])
with open(os.path.join(RECON, 'notes', 'w14_data.csv'), 'w', newline='') as fh:
    w = csv.writer(fh)
    w.writerow(['name', 'data_offset_hex', 'type', 'elements', 'comment'])
    w.writerows(rows)
print(len(rows), 'rows')
