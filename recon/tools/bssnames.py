#!/usr/bin/env python3
"""Rename the workers' own guessed names for uninitialised globals to the canonical name bssmaster.a68 already uses, so the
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
import contextlib, io, json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink, prep                                                     # noqa: E402

SRC = os.path.join(relink.RECON, 'src')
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
