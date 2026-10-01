#!/usr/bin/env python3
"""File-scope declarations in the C sources that repeat, or contradict, a declaration of a shared header.

  dupdecl.py HEADER [HEADER ...]            list them (SAME: an exact repeat; DIFFERENT: another type or shape)
  dupdecl.py --remove HEADER [HEADER ...]   drop the exact repeats

The declarations considered are those of the named headers and of the local headers they include (recursively); the sources
scanned are every C source whose include closure contains one of the named headers.  A declaration matches when its base
type and its shape -- pointer, array, function `()` -- are identical.  A variable defined in the file (no `extern`: globals.c)
is what the header declares, not a repeat; the parameter declarations of a K&R function definition are not file-scope.  Only `extern` declarations and function declarations are
ever removed: a plain `TYPE x;` at file scope is a tentative definition, and a K&R function definition `f(a) TYPE a; {`
never has a declaration's shape.  From a list (`extern BYTE a, b, c;`) only the repeated names go; a line that becomes empty
goes with its comment -- check that the header's comment says as much.  A DIFFERENT one is a conflict to resolve by hand
(the compiler reports it as ERROR 49 when both are visible).  Afterwards: check.sh (asmcheck, the relink).
"""
import glob, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink                                                           # noqa: E402

SRC = os.path.join(relink.RECON, 'src')
INCLUDE = os.path.join(relink.RECON, 'include')
TOKENS = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|(?<![\w.])[A-Za-z_]\w*', re.S)
TYPE = r'(?:struct\s+\w+|UBYTE|BYTE|UWORD|WORD|ULONG|LONG|VOID|char|int|long|short|unsigned)'


def mask(t):
    """comments, strings and preprocessor lines blanked (same length)"""
    t = TOKENS.sub(lambda m: ' ' * len(m.group(0)) if m.group(0)[0] in '/"\'' else m.group(0), t)
    return re.sub(r'(?m)^[ \t]*#[^\n]*', lambda m: ' ' * len(m.group(0)), t)


def top_decls(text):
    """[(start, end, base, [(declarator, name, shape, dstart, dend)])] of the file-scope declarations without initialiser"""
    m = mask(text)
    out, depth, stmt, params = [], 0, 0, False
    for i, c in enumerate(m):
        if c == '{':
            depth += 1
            params = False
        elif c == '}':
            depth -= 1
            if depth == 0:
                stmt = i + 1
        elif c == ';' and depth == 0:
            s = m[stmt:i]
            if re.search(r'\)\s*(register\s+)?%s\s' % TYPE, s):         # `f(a, b) WORD a;`: a K&R definition's parameters follow
                params = True
            k = re.match(r'(\s*)(extern\s+)?(%s)\s+' % TYPE, s)
            if k and not params and '=' not in s and '{' not in s:
                decls, pos = [], stmt + k.end()
                for d in re.split(r'(,)', s[k.end():]):
                    if d == ',':
                        pos += 1
                        continue
                    nm = re.search(r'[A-Za-z_]\w*', d)
                    if nm:
                        decls.append((d.strip(), nm.group(0), re.sub(r'\s+', '', d[:nm.start()] + '@' + d[nm.end():]), pos, pos + len(d)))
                    pos += len(d)
                out.append((stmt + len(k.group(1)), i + 1, re.sub(r'\s+', ' ', k.group(3)), decls))
            stmt = i + 1
    return out


def is_func(shape):
    """a function declaration `f()` / `*f()`, not a pointer to a function `(*f)()`"""
    return shape.endswith('()') and '@)' not in shape


def closure(name, seen=None):
    """a header and the local headers it includes, recursively: [(path, text)], the header itself first"""
    if seen is None:
        seen = set()
    out = []
    for d in (SRC, INCLUDE):
        p = os.path.join(d, name)
        if os.path.exists(p) and name not in seen:
            seen.add(name)
            text = open(p).read()
            out.append((p, text))
            for inc in re.findall(r'#include\s+"([^"]+)"', text):
                out += closure(inc, seen)
            break
    return out


def header_decls(names):
    decl = {}
    for n in names:
        for p, t in closure(n):
            for st, en, base, decls in top_decls(t):
                for d, nm, shape, a, b in decls:
                    decl.setdefault(nm, (base, shape, os.path.basename(p)))
    return decl


def users(names):
    return sorted(p for p in glob.glob(os.path.join(SRC, '*.c'))
                  if any(os.path.basename(h) in names for h, _ in closure(os.path.basename(p))[1:]))


def scan(names, remove=False):
    same = diff = 0
    for p in users(names):
        seen = {os.path.basename(h) for h, _ in closure(os.path.basename(p))[1:]}
        hdr = header_decls([n for n in names if n in seen])             # only the named headers this source includes
        t = open(p).read()
        edits = []
        for st, en, base, decls in top_decls(t):
            is_extern = t[st:en].lstrip().startswith('extern')
            drop = []
            for x in decls:
                if x[1] not in hdr:
                    continue
                if not is_extern and not is_func(x[2]):                  # a definition (globals.c): what the header declares
                    continue
                hb, hs, hf = hdr[x[1]]
                if (hb, hs) == (base, x[2]):
                    same += 1
                    print('SAME       %-20s %-24s %s' % (os.path.basename(p), x[1], hf))
                    if is_extern or is_func(x[2]):
                        drop.append(x)
                elif not re.search(r'\(\w', x[2]):                     # a K&R definition f(a) is not a declaration
                    diff += 1
                    print('DIFFERENT  %-20s %-24s file: %s %s   %s: %s %s' % (os.path.basename(p), x[1], base, x[2], hf, hb, hs))
            if not (remove and drop):
                continue
            keep = [x for x in decls if x not in drop]
            ls = t.rfind('\n', 0, st) + 1
            le = t.find('\n', en)
            le = len(t) if le < 0 else le
            rest = t[en:le].strip()
            if t[ls:st].strip() or (rest and not rest.startswith('/*')):
                print('    skipped, the declaration shares its line: %r' % t[ls:le])
                continue
            if not keep:
                edits.append((ls, le + 1, ''))
                print('    - %s' % t[ls:le].strip())
            else:
                first, last = decls[0][3], decls[-1][4]
                new = (' ' if t[first] == ' ' else '') + ', '.join(x[0] for x in keep)
                edits.append((first, last, new))
                print('    ~ %s' % (t[ls:first] + new + t[last:le]).strip())
        if edits:
            for a, b, r in sorted(edits, reverse=True):
                t = t[:a] + r + t[b:]
            open(p, 'w').write(t)
    print('%d exact repeats%s, %d conflicts' % (same, ' (the removable ones removed)' if remove else '', diff))


def main():
    args = sys.argv[1:]
    remove = '--remove' in args
    names = [a for a in args if a != '--remove']
    if not names:
        raise SystemExit(__doc__)
    scan(names, remove)


if __name__ == '__main__':
    main()
