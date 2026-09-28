#!/usr/bin/env python3
"""(Historical: bssmaster.a68 is gone, src/globals.c defines the uninitialised variables; the renames are done.  Other
tools still use file_list(), the include closure of a source.)

Rename the workers' own guessed names for uninitialised globals to the canonical name bssmaster.a68 already uses, so the
build-time alias rewrite (`build/symmap/aliases.json`) is no longer needed for them.

This is NOT the "move the uninitialised variables" idea that turned out to be unsafe (see RELINK.md, "Moving the uninitialised
variables"): `bssmaster.a68` keeps declaring every one of them, in the same order, at the front of the link, exactly as before --
only the SPELLING used in the workers' own C sources changes, to match what the alias step already renamed it to at build time.
The compiled bytes are unaffected: the alias substitution used to produce exactly this spelling in the assembly anyway, so making
the source say it directly is a no-op for the linker and the relink stays byte-identical.

  bssnames.py --plan     print the renames, and where one is skipped as unsafe (and why)
  bssnames.py --apply    do it

Deliberately narrow, all learned the hard way (cruder versions of this broke the relink badly, repeatedly):
  * `st['alias']` mixes true data aliases with CODE aliases and data-pointers-found-inside-code -- a handful of spellings are used
    for both a function and a variable, at different addresses (RELINK.md, "Names"). Only an entry a DIRECT data reference in
    that module's own compiled code actually backs up is used (`data_alias_only`).
  * A rename only happens where the name is actually DECLARED (an `extern` statement naming it) in the module's OWN .c file --
    never merely because the token appears somewhere in the file, and never for a name whose declaration lives only in a shared
    header. Renaming a header was tried and repeatedly proved unsafe in ways a purely textual check cannot rule out: a header
    declares one spelling as an array (`extern WORD gs_post[];`) that a DIFFERENT file already accesses as the scalar first
    element under its own, unrelated-looking name (`extern WORD capt_slot;`) -- unifying the spelling does not unify that
    mismatch, and the compiled code for otherwise-untouched files silently changed size. Restricting to same-file declarations
    sidesteps the whole class of cross-file inconsistency, at the cost of leaving header-declared names aliased.
  * A rename is skipped outright if the name also appears in what looks like a LOCAL declaration anywhere in the same file (a
    parameter or a block-local variable) -- such a short, common spelling can easily be reused, unrelated, as a local in some
    function, and renaming it there would silently make that function read a different global instead of shadowing it.
  * A rename is skipped if the target spelling already appears as its own token in the file (looks like an unrelated existing
    identifier -- left alone rather than risk a collision).
"""
import contextlib, io, json, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, prep                                                     # noqa: E402

SRC = os.path.join(relink.RECON, 'src')
INCLUDE = os.path.join(relink.RECON, 'include')
TYPES = r'(?:BYTE|UBYTE|WORD|UWORD|LONG|ULONG|VOID|char|int|long|short|unsigned|struct\s+\w+)'


def strip(n):
    return n[1:] if n.startswith('_') else n


def uncommented(text):
    """text with every /* ... */ and // comment blanked out (same length, so offsets still line up)"""
    def blank(m):
        return re.sub(r'[^\n]', ' ', m.group(0))
    text = re.sub(r'/\*.*?\*/', blank, text, flags=re.S)
    return re.sub(r'//[^\n]*', blank, text)


def sub_outside_comments(pattern, repl, text):
    """like re.sub, but a match inside a comment is left alone (the comment's WORDS may coincidentally spell an identifier)"""
    masked = uncommented(text)
    out, last = [], 0
    for m in re.finditer(pattern, masked):
        out.append(text[last:m.start()])
        out.append(repl)
        last = m.end()
    out.append(text[last:])
    return ''.join(out)


def declares(lname, text):
    """does (comment-stripped) `text` have a top-level `extern ... lname ...;` declaration for it?"""
    return re.search(r'(?m)^\s*extern\b[^;{}]{0,300}\b%s\b[^;{}]{0,300};' % re.escape(lname), text) is not None


def local_risk(lname, text):
    """does `lname` look like it is ALSO used as a function parameter or a block-local variable somewhere in (comment-stripped)
    `text` -- a short, generic spelling can easily be reused, unrelated, for something purely local."""
    pat = re.compile(r'\b%s\b' % re.escape(lname))
    lines = text.split('\n')
    for i, line in enumerate(lines):
        if not pat.search(line):
            continue
        if re.match(r'^\s*extern\b', line):
            continue
        # a K&R parameter type line: TYPE [*]name[, [*]name...]; right after a `func(args)` header, before the next `{`
        if re.match(r'^%s\s+[\w\s,\*]*\b%s\b[\w\s,\*]*;\s*$' % (TYPES, re.escape(lname)), line):
            j = i - 1
            while j >= 0 and re.match(r'^%s\s+[\w\s,\*]*;\s*$' % TYPES, lines[j]):
                j -= 1
            if j >= 0 and re.search(r'\w\s*\([^;{]*\)\s*$', lines[j]):
                return True
        # a block-local declaration: TYPE name; indented (inside a function body)
        if re.match(r'^[ \t]+%s\s+[\w\s,\*]*\b%s\b' % (TYPES, re.escape(lname)), line):
            return True
    return False


def data_alias_only(alias, canon):
    """keep only alias entries a DIRECT data reference in that module's own compiled code backs up (see module docstring)."""
    refs = json.load(open(os.path.join(relink.BUILD, 'symmap', 'refs.json')))
    out = {}
    for m, d in alias.items():
        v = refs.get(m)
        if not v:
            continue
        by_base = {}                                                  # local name (as seen in code) -> set of canonical names its DATA targets resolve to
        for x in v['refs']:
            b, t = x['base'], x['target']
            if b and b[0] == 'G' and t and t[0] == 'D':
                by_base.setdefault(b[1], set()).add(canon.get(t[1]))
        keep = {k: c for k, c in d.items() if by_base.get(k) == {c}}   # every DATA reference under this name resolves to exactly this canonical name
        if keep:
            out[m] = keep
    return out


def all_c_files():
    return sorted(f for f in os.listdir(SRC) if f.endswith('.c'))


def file_list(src, seen=None):
    """[(path, text)] for `src` (a filename) and the local headers it includes, recursively; the file itself first."""
    if seen is None:
        seen = set()
    out = []
    for d in (SRC, INCLUDE):
        p = os.path.join(d, src)
        if os.path.exists(p) and src not in seen:
            seen.add(src)
            text = open(p).read()
            out.append((p, text))
            for inc in re.findall(r'#include\s+"([^"]+)"', text):
                out += file_list(inc, seen)
            break
    return out


def header_candidates(alias, canon, rows):
    """-> {(header_path, lname): (cname, [c_file_paths using it])} for a name declared (only) in a shared header, where every
    module that needs a rename for it wants the SAME target, and every OTHER includer's own compiled references to that literal
    name (verified against refs.json, not just textual presence) resolve to that same target too. This is necessary but -- see
    `verify_header_renames` -- NOT sufficient: even a fully self-consistent header rename can silently perturb the analysis
    through an unrelated channel (the probe link's dummy-symbol count, if the new spelling happens to already be independently
    referenced elsewhere), so every candidate here still gets tried and kept only if the full relink stays byte-identical."""
    refs = json.load(open(os.path.join(relink.BUILD, 'symmap', 'refs.json')))
    src_module = {r['src']: mm for mm, r in rows.items() if r['src'].endswith('.c')}
    wanted = {}                                                        # (header path, lname) -> {cname: [modules]}
    for m, d in sorted(alias.items()):
        r = rows.get(m)
        if not r or not r['src'].endswith('.c'):
            continue
        own_path = os.path.join(SRC, r['src'])
        own_text = uncommented(open(own_path).read())
        for local, canonical in sorted(d.items()):
            cname = strip(canonical)
            lname = strip(local)
            if lname == cname or declares(lname, own_text):
                continue                                                # handled directly, or not a bss name -- plan() deals with those
            files = file_list(r['src'])
            hit = [p for p, t in files[1:] if declares(lname, uncommented(t))]
            for p in hit:
                wanted.setdefault((p, lname), {}).setdefault(cname, []).append(m)

    out = {}
    for (hp, lname), targets in wanted.items():
        if len(targets) > 1:
            continue                                                   # different modules want different targets for the same header spelling: leave aliased
        cname = next(iter(targets))
        users = []
        ok = True
        for cf in all_c_files():
            files = file_list(cf)
            if not any(p == hp for p, t in files):
                continue
            cpath, ctext = files[0]
            ctext = uncommented(ctext)
            if not re.search(r'\b%s\b' % re.escape(lname), ctext):
                continue
            mm = src_module.get(cf)
            seen_targets = {canon.get(x['target'][1]) for x in refs.get(mm, {}).get('refs', ())
                            if x['base'] and x['base'] == ['G', '_' + lname] and x['target'][0] == 'D'} if mm else set()
            if seen_targets and seen_targets != {'_' + cname}:
                ok = False
                break
            users.append(cpath)
        if ok and users:
            out[(hp, lname)] = (cname, users)
    return out


def snapshot(paths):
    return {p: open(p).read() for p in paths}


def restore(snap):
    for p, t in snap.items():
        open(p, 'w').write(t)


def relink_ok():
    # prep.py / symmap.py set RELINK_NOGEN when imported: inherited by relink.sh it drops bssmaster, and NOTHING can come out
    # identical -- which is what made every --auto-headers candidate look unsafe before this was fixed (RELINK.md)
    env = {k: v for k, v in os.environ.items() if not k.startswith('RELINK_')}
    r = subprocess.run(['sh', os.path.join(relink.RECON, 'relink.sh')], capture_output=True, text=True, env=env)
    out = r.stdout + r.stderr
    return out.count('IDENTICAL to the original') == 4 and 'differ' not in out.split('total differing')[-1], out


def verify_header_renames(candidates):
    """try each header-declared rename in turn against the CURRENT source tree, keeping it only if the full relink is still
    byte-identical afterwards; reverts and moves on otherwise. -> (kept: {(header_path, lname): (cname, files)}, reverted: [...])

    A signal (Ctrl-C, or this process being killed) restores whichever candidate is mid-flight before the process exits, so an
    interrupted run never leaves the source tree with a candidate applied but not yet judged."""
    import signal
    kept, reverted = {}, []
    pending = None

    def on_signal(signum, frame):
        if pending:
            restore(pending)
        raise SystemExit(1)
    old = {s: signal.signal(s, on_signal) for s in (signal.SIGINT, signal.SIGTERM)}
    try:
        for (hp, lname), (cname, users) in sorted(candidates.items()):
            paths = [hp] + users
            pending = snapshot(paths)
            for p in paths:
                open(p, 'w').write(sub_outside_comments(r'\b%s\b' % re.escape(lname), cname, open(p).read()))
            ok, out = relink_ok()
            if ok:
                kept[(hp, lname)] = (cname, users)
                print('kept   %-20s %s -> %s  (%d files)' % (os.path.basename(hp), lname, cname, len(paths)))
            else:
                restore(pending)
                reverted.append((hp, lname, cname))
                print('reverted %-20s %s -> %s' % (os.path.basename(hp), lname, cname))
            pending = None
    finally:
        for s, h in old.items():
            signal.signal(s, h)
    return kept, reverted


def plan():
    """-> (file_renames: {path: {lname: cname}}, skipped: [(module, lname, cname, reason)])

    Deliberately narrow: only a name DECLARED in the module's OWN .c file is renamed, never one whose declaration lives in a
    shared header. A header rename was tried and repeatedly proved unsafe in ways a purely textual check cannot rule out -- e.g.
    a header declares one spelling as an array (`extern WORD gs_post[];`) that a DIFFERENT file already accesses as the scalar
    first element under its own, unrelated-looking name (`extern WORD capt_slot;`), and unifying the spelling does not unify
    that mismatch. Restricting to same-file declarations sidesteps the whole class of cross-file inconsistency."""
    with contextlib.redirect_stdout(io.StringIO()):
        st = prep.main()
    canon = st['canon']
    bss_names = {strip(n) for D, n in canon.items() if D >= prep.INIT_END and n}
    rows = relink.rows()
    alias = data_alias_only(st['alias'], canon)

    direct = {}                                                        # module .c path -> {lname: cname}
    skipped = []

    for m, d in sorted(alias.items()):
        r = rows.get(m)
        if not r or not r['src'].endswith('.c'):
            continue
        for local, canonical in sorted(d.items()):
            cname = strip(canonical)
            if cname not in bss_names:
                continue
            lname = strip(local)
            if lname == cname:
                continue
            own_path, own_text = os.path.join(SRC, r['src']), uncommented(open(os.path.join(SRC, r['src'])).read())
            if not declares(lname, own_text):
                skipped.append((m, lname, cname, 'no extern declaration of it in its own .c file (only via a header, or not at all)'))
                continue
            if direct.setdefault(own_path, {}).setdefault(lname, cname) != cname:
                skipped.append((m, lname, cname, 'conflicts with another target for the same name in this file'))

    file_renames = direct

    # local-shadow risk and target-already-exists checks, against the full (comment-stripped) text of each touched file
    final = {}
    for p, d in file_renames.items():
        text = uncommented(open(p).read())
        keep = {}
        for lname, cname in d.items():
            if local_risk(lname, text):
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
            text = sub_outside_comments(r'\b%s\b' % re.escape(lname), cname, text)
        open(p, 'w').write(text)


def plan_headers():
    """the header-declared candidates, filtered by the same local-shadow-risk and target-already-exists checks as plan()."""
    with contextlib.redirect_stdout(io.StringIO()):
        st = prep.main()
    canon = st['canon']
    rows = relink.rows()
    alias = data_alias_only(st['alias'], canon)
    candidates = header_candidates(alias, canon, rows)
    final, skipped = {}, []
    for (hp, lname), (cname, users) in candidates.items():
        bad = False
        for p in [hp] + users:
            text = uncommented(open(p).read())
            if local_risk(lname, text):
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
        kept, reverted = verify_header_renames(final)
        print('kept %d, reverted %d' % (len(kept), len(reverted)))
