#!/usr/bin/env python3
"""Rename the workers' own guessed names for INITIALISED data to the canonical name, exactly like `bssnames.py` does for the
uninitialised ones -- this is the D < 0x914C half of the same alias table, left out of bssnames.py because it needed a
different filter (`D >= prep.INIT_END`) and a different, `+N` pointer-arithmetic exclusion (a canonical target such as
`_thrynn_msg_artifact+12` names an offset into another item, not a whole identifier: there is no plain spelling to substitute,
so it stays aliased). Everything else -- same-file-declaration only, the local-shadow-risk and already-exists checks, the
verify-before-keep discipline -- is identical; see bssnames.py's module docstring for why each of those exists.

  datanames.py --plan     print the renames, and where one is skipped as unsafe (and why)
  datanames.py --apply    do it
"""
import contextlib, io, json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, prep                                                     # noqa: E402
import bssnames                                                        # noqa: E402 -- reuse declares/uncommented/sub_outside_comments/local_risk/SRC

SRC = bssnames.SRC
strip = bssnames.strip


def data_alias_only(alias, canon):
    """keep only alias entries a DIRECT data reference (D < INIT_END, a plain name -- no `+N`) in that module's own compiled
    code backs up."""
    refs = json.load(open(os.path.join(relink.BUILD, 'symmap', 'refs.json')))
    out = {}
    for m, d in alias.items():
        v = refs.get(m)
        if not v:
            continue
        by_base = {}
        for x in v['refs']:
            b, t = x['base'], x['target']
            if b and b[0] == 'G' and t and t[0] == 'D' and t[1] < prep.INIT_END:
                by_base.setdefault(b[1], set()).add(canon.get(t[1]))
        keep = {k: c for k, c in d.items() if '+' not in c and by_base.get(k) == {c}}
        if keep:
            out[m] = keep
    return out


def plan():
    """-> (file_renames: {path: {lname: cname}}, skipped: [(module, lname, cname, reason)])"""
    with contextlib.redirect_stdout(io.StringIO()):
        st = prep.main()
    canon = st['canon']
    rows = relink.rows()
    alias = data_alias_only(st['alias'], canon)

    direct = {}
    skipped = []

    for m, d in sorted(alias.items()):
        r = rows.get(m)
        if not r or not r['src'].endswith('.c'):
            continue
        for local, canonical in sorted(d.items()):
            cname = strip(canonical)
            lname = strip(local)
            if lname == cname:
                continue
            own_path = os.path.join(SRC, r['src'])
            own_text = bssnames.uncommented(open(own_path).read())
            if not bssnames.declares(lname, own_text):
                skipped.append((m, lname, cname, 'no extern declaration of it in its own .c file (only via a header, or not at all)'))
                continue
            if direct.setdefault(own_path, {}).setdefault(lname, cname) != cname:
                skipped.append((m, lname, cname, 'conflicts with another target for the same name in this file'))

    final = {}
    for p, d in direct.items():
        text = bssnames.uncommented(open(p).read())
        keep = {}
        for lname, cname in d.items():
            if bssnames.local_risk(lname, text):
                skipped.append(('?', lname, cname, 'also looks like a local variable or parameter in %s' % os.path.basename(p)))
                continue
            if re.search(r'\b%s\b' % re.escape(cname), re.sub(r'\b%s\b' % re.escape(lname), '', text)):
                skipped.append(('?', lname, cname, 'the target spelling already exists in %s' % os.path.basename(p)))
                continue
            keep[lname] = cname
        if keep:
            final[p] = keep
    return final, skipped


def apply(file_renames):
    for p, d in file_renames.items():
        text = open(p).read()
        for lname, cname in sorted(d.items(), key=lambda kv: -len(kv[0])):
            text = bssnames.sub_outside_comments(r'\b%s\b' % re.escape(lname), cname, text)
        open(p, 'w').write(text)


if __name__ == '__main__':
    file_renames, skipped = plan()
    if '--plan' in sys.argv:
        for p, d in sorted(file_renames.items()):
            print(os.path.relpath(p, relink.RECON))
            for lname, cname in sorted(d.items()):
                print('   %s -> %s' % (lname, cname))
        if skipped:
            print('skipped (%d):' % len(skipped))
            for m, lname, cname, why in skipped:
                print('   %-16s %s -> %s : %s' % (m, lname, cname, why))
    if '--apply' in sys.argv:
        apply(file_renames)
        print('renamed in %d files (%d identifiers), %d skipped' %
              (len(file_renames), sum(len(d) for d in file_renames.values()), len(skipped)))
