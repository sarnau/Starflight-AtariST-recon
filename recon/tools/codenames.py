#!/usr/bin/env python3
"""Rename the workers' own guessed names for FUNCTIONS to the canonical name (the spelling the module that actually defines the
function uses), so the build-time alias rewrite is no longer needed for them -- the code-alias counterpart of `bssnames.py`.

A canonical function name is simply whatever its own defining module calls it (`symmap.analyse()`'s `defc`, from the produced
symbol table): the defining module itself never gets an alias entry for its own function (it already says the right name), so
every entry in `st['alias']` that turns out to be code-backed is purely a CALLER's own forward-declaration spelling for a
function defined elsewhere -- there is no "rename the definition" case to handle, unlike data.

  codenames.py --plan     print the renames, and where one is skipped as unsafe (and why)
  codenames.py --apply    do it

Same discipline as bssnames.py, learned there the hard way:
  * `st['alias']` mixes code aliases with data aliases and data-pointers-found-inside-code. Only an entry whose EVERY reference
    under that name, in that module's own compiled code, is a CODE (`'F'`) target resolving to exactly this canonical function
    is used (`code_alias_only`) -- never a data alias that happens to share a spelling with a function (RELINK.md, "Names").
  * A rename only happens where the name is actually forward-DECLARED (`extern TYPE name();`) in the module's OWN .c file, never
    merely called, and never for a name declared only via a shared header -- bssnames.py's header attempt broke the relink
    repeatedly in ways a textual check cannot rule out, and there is no reason to expect function names are any safer.
  * A rename is skipped if the target spelling already appears as its own token in the file (looks like an unrelated existing
    identifier), or if the name also looks like it is used as a local variable or parameter somewhere in the file.
"""
import contextlib, io, json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, prep, symmap                                            # noqa: E402
import bssnames                                                        # noqa: E402 -- reuse uncommented/sub_outside_comments/local_risk/SRC

SRC = bssnames.SRC


def strip(n):
    return n[1:] if n.startswith('_') else n


def declares_call(lname, text):
    """does (comment-stripped) `text` have a top-level `extern ... lname() ...;` forward declaration for it?"""
    return re.search(r'(?m)^\s*extern\b[^;{}]{0,300}\b%s\s*\(\s*\)[^;{}]{0,300};' % re.escape(lname), text) is not None


def code_alias_only(alias, defc):
    """keep only alias entries a DIRECT code reference in that module's own compiled code backs up (see module docstring)."""
    refs = json.load(open(os.path.join(relink.BUILD, 'symmap', 'refs.json')))
    out = {}
    for m, d in alias.items():
        v = refs.get(m)
        if not v:
            continue
        by_base = {}                                                  # local name (as seen in code) -> set of canonical names its CODE targets resolve to
        for x in v['refs']:
            b, t = x['base'], x['target']
            if b and b[0] == 'G' and t and t[0] == 'F':
                by_base.setdefault(b[1], set()).add(defc.get((t[1], t[2] - x['add'])))
        keep = {k: c for k, c in d.items() if by_base.get(k) == {c}}   # every CODE reference under this name resolves to exactly this canonical function
        if keep:
            out[m] = keep
    return out


def header_candidates(alias, defc, rows):
    """-> {(header_path, lname): (cname, [c_file_paths using it])} for a function name forward-declared (only) in a shared
    header, where every module that needs a rename for it wants the SAME target, and every OTHER includer's own compiled calls
    under that literal name (verified against refs.json, not just textual presence) resolve to that same function too. Still
    not sufficient on its own -- see `bssnames.header_candidates` and the "Header-declared names" finding in RELINK.md -- every
    candidate here still has to survive a full relink to be kept."""
    refs = json.load(open(os.path.join(relink.BUILD, 'symmap', 'refs.json')))
    src_module = {r['src']: mm for mm, r in rows.items() if r['src'].endswith('.c')}
    wanted = {}
    for m, d in sorted(alias.items()):
        r = rows.get(m)
        if not r or not r['src'].endswith('.c'):
            continue
        own_path = os.path.join(SRC, r['src'])
        own_text = bssnames.uncommented(open(own_path).read())
        for local, canonical in sorted(d.items()):
            cname = strip(canonical)
            lname = strip(local)
            if lname == cname or declares_call(lname, own_text):
                continue
            files = bssnames.file_list(r['src'])
            hit = [p for p, t in files[1:] if declares_call(lname, bssnames.uncommented(t))]
            for p in hit:
                wanted.setdefault((p, lname), {}).setdefault(cname, []).append(m)

    out = {}
    for (hp, lname), targets in wanted.items():
        if len(targets) > 1:
            continue
        cname = next(iter(targets))
        users = []
        ok = True
        for cf in bssnames.all_c_files():
            files = bssnames.file_list(cf)
            if not any(p == hp for p, t in files):
                continue
            cpath, ctext = files[0]
            ctext = bssnames.uncommented(ctext)
            if not re.search(r'\b%s\b' % re.escape(lname), ctext):
                continue
            mm = src_module.get(cf)
            seen = {defc.get((x['target'][1], x['target'][2] - x['add'])) for x in refs.get(mm, {}).get('refs', ())
                    if x['base'] and x['base'] == ['G', '_' + lname] and x['target'][0] == 'F'} if mm else set()
            if seen and seen != {'_' + cname}:
                ok = False
                break
            users.append(cpath)
        if ok and users:
            out[(hp, lname)] = (cname, users)
    return out


def plan_headers():
    """the header-declared candidates, filtered by the same local-shadow-risk and target-already-exists checks as plan()."""
    with contextlib.redirect_stdout(io.StringIO()):
        st = prep.main()
        an = symmap.analyse()
    rows = relink.rows()
    alias = code_alias_only(st['alias'], an['defc'])
    candidates = header_candidates(alias, an['defc'], rows)
    final, skipped = {}, []
    for (hp, lname), (cname, users) in candidates.items():
        bad = False
        for p in [hp] + users:
            text = bssnames.uncommented(open(p).read())
            if bssnames.local_risk(lname, text):
                skipped.append(('?', lname, cname, 'also looks like a local variable or parameter in %s' % os.path.basename(p)))
                bad = True
                break
            if re.search(r'\b%s\b' % re.escape(cname), re.sub(r'\b%s\b' % re.escape(lname), '', text)):
                skipped.append(('?', lname, cname, 'the target spelling already exists in %s' % os.path.basename(p)))
                bad = True
                break
        if not bad:
            final[(hp, lname)] = (cname, users)
    return final, skipped


def plan():
    """-> (file_renames: {path: {lname: cname}}, skipped: [(module, lname, cname, reason)])"""
    with contextlib.redirect_stdout(io.StringIO()):
        st = prep.main()
        an = symmap.analyse()
    rows = relink.rows()
    alias = code_alias_only(st['alias'], an['defc'])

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
            if not declares_call(lname, own_text):
                skipped.append((m, lname, cname, 'no extern forward declaration of it in its own .c file (only via a header, or not at all)'))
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
        for lname, cname in sorted(d.items(), key=lambda kv: -len(kv[0])):        # longest names first: avoid partial-match issues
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
    if '--plan-headers' in sys.argv:
        final, skipped = plan_headers()
        for (hp, lname), (cname, users) in sorted(final.items()):
            print('%s: %s -> %s  (%d files)' % (os.path.relpath(hp, relink.RECON), lname, cname, len(users) + 1))
        if skipped:
            print('skipped (%d):' % len(skipped))
            for m, lname, cname, why in skipped:
                print('   %s -> %s : %s' % (lname, cname, why))
    if '--auto-headers' in sys.argv:
        final, skipped = plan_headers()
        print('%d candidates, %d pre-filtered as unsafe' % (len(final), len(skipped)))
        kept, reverted = bssnames.verify_header_renames(final)
        print('kept %d, reverted %d' % (len(kept), len(reverted)))
