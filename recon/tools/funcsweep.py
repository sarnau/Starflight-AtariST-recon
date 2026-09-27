#!/usr/bin/env python3
"""Rename every worker-guessed FUNCTION name the alias table still rewrites to the canonical name -- everywhere at once.

`codenames.py` only renamed a name where the module's own `.c` file declares it, and its header variant (`--auto-headers`)
renamed through ONE header and that header's users at a time.  Both left the old spelling alive somewhere (a second header
declaring it, a file not reached through that header), and every such partial rename failed the relink.  This tool renames a
name consistently in EVERY file the build sees -- all of src/*.c, src/*.h, include/*.h (not src/wip, which is not built) --
which is simply what the source would have said had the worker known the right name.

  funcsweep.py --plan               print the candidates and the ones skipped (and why)
  funcsweep.py --run [--batch N]    rename, verifying every step with a full relink; keep only what stays byte-identical

A candidate needs:
  * exactly one canonical target for the old name across all modules;
  * the old name defined by NO module (else renaming it would redirect that module's own definition and its other callers)
    and not involved in symbol_renames.json;
  * every reference under the old name, in every module's compiled code (refs.json), resolving to that one target function.
The substitution skips comments (a worker's name in a comment documents where it came from) and string / character literals.

Nothing is trusted to the analysis alone: a batch of renames is applied to the source tree, `relink.sh` runs in full, and the
batch is kept only if all four files are IDENTICAL to the original, no module failed to build, 0 bytes differ, no symbol is
undefined.  A failing batch is reverted and split in halves until the offending single name is found; that one is reverted
and reported.  A signal restores the batch in flight, so an interrupted run never leaves a half-applied rename behind.
The run starts with a baseline relink that must itself be identical (it also makes the analysis read a fresh build).
"""
import collections, contextlib, io, json, os, re, signal, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import relink                                                          # noqa: E402

RECON = relink.RECON
SRC = os.path.join(RECON, 'src')
INC = os.path.join(RECON, 'include')
FILES = ('STARFLT.AGO', 'O00.OVL', 'O01.OVL', 'O02.OVL')

TOKENS = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|(?<![\w.])[A-Za-z_]\w*', re.S)


def source_files():
    out = [os.path.join(SRC, f) for f in sorted(os.listdir(SRC)) if f.endswith(('.c', '.h'))]
    return out + [os.path.join(INC, f) for f in sorted(os.listdir(INC)) if f.endswith('.h')]


def identifiers(text):
    """identifiers outside comments and string / character literals"""
    return {m.group(0) for m in TOKENS.finditer(text) if m.group(0)[0] not in '/"\''}


def rename_ids(text, table):
    """replace whole identifiers per `table`, never inside a comment or a string / character literal"""
    return TOKENS.sub(lambda m: table.get(m.group(0), m.group(0)) if m.group(0)[0] not in '/"\'' else m.group(0), text)


def strip(n):
    return n[1:] if n.startswith('_') else n


def plan(kind='func'):
    """-> (candidates [(old, new, [paths])], skipped [(old, new, reason)]), from the CURRENT build's analysis.
    kind 'func': aliases whose target is a function; 'data': aliases whose target is a data name"""
    import prep, symmap
    env = dict(os.environ)
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            st = prep.main()
            an = symmap.analyse()
    finally:                                                           # the analysis sets RELINK_NOGEN in-process: never let it leak
        os.environ.clear()
        os.environ.update(env)
    defc = an['defc']
    canon = st['canon']
    if kind == 'func':
        defined = set(defc.values())
        resolve = lambda x, t: defc.get((t[1], t[2] - x['add'])) if t and t[0] == 'F' else repr(t)
    else:
        defined = {n for n in canon.values() if n}
        resolve = lambda x, t: canon.get(t[1]) if t and t[0] == 'D' else repr(t)
    aliases = json.load(open(os.path.join(relink.BUILD, 'symmap', 'aliases.json')))['modules']
    refs = json.load(open(os.path.join(relink.BUILD, 'symmap', 'refs.json')))
    renamed = set()
    for m, t in json.load(open(os.path.join(RECON, 'symbol_renames.json'))).items():
        if isinstance(t, dict):
            renamed |= set(t) | set(t.values())
    targets = collections.defaultdict(set)
    for m, d in aliases.items():
        for old, new in d.items():
            if new in defined:
                targets[old].add(new)
    texts = {p: open(p).read() for p in source_files()}
    ids = {p: identifiers(t) for p, t in texts.items()}
    cands, skipped = [], []
    for old in sorted(targets):
        new = next(iter(targets[old]))
        if len(targets[old]) > 1:
            skipped.append((old, sorted(targets[old]), 'several canonical targets'))
            continue
        if old.startswith('__'):
            skipped.append((old, new, 'a linker-defined symbol, not a worker spelling'))
            continue
        if old in defined:
            skipped.append((old, new, 'the old name is itself defined by a module'))
            continue
        if old in renamed or new in renamed:
            skipped.append((old, new, 'involved in symbol_renames.json'))
            continue
        bad = []
        for m, v in refs.items():
            seen = set()
            for x in v['refs']:
                if x['base'] == ['G', old]:
                    seen.add(resolve(x, x['target']))
            if seen and seen != {new}:
                bad.append(m)
        if bad:
            skipped.append((old, new, 'refers to something else in %s' % ', '.join(bad)))
            continue
        paths = [p for p in texts if strip(old) in ids[p]]
        if not paths:
            skipped.append((old, new, 'not found in any source file'))
            continue
        cands.append((strip(old), strip(new), paths))
    return cands, skipped


def relink_check():
    env = {k: v for k, v in os.environ.items() if not k.startswith('RELINK_')}    # e.g. RELINK_NOGEN would drop bssmaster
    r = subprocess.run(['sh', os.path.join(RECON, 'relink.sh')], capture_output=True, text=True, cwd=RECON, env=env)
    out = r.stdout + r.stderr
    ok = (r.returncode == 0
          and all(re.search(r'^%s\s+\d+ bytes\s+IDENTICAL to the original$' % re.escape(f), out, re.M) for f in FILES)
          and 'total differing bytes 0' in out
          and len(re.findall(r'^built \d+ modules \(stages \[\d\]\), 0 failed$', out, re.M)) == 2
          and 'undefined symbols: 0   multiply defined: 0' in out)
    return ok, out


def c_sources():
    """{src: cflags} of every C source the build compiles"""
    env = dict(os.environ)
    try:
        return {r['src']: r['cflags'] for r in relink.rows().values() if r['src'].endswith('.c') and not r.get('gen')}
    finally:
        os.environ.clear()
        os.environ.update(env)


def compile_diag(src, cflags):
    """Counter of the compiler's diagnostics (kind, without line numbers) for src/<src> with the CURRENT headers.  relink.sh
    does not compile strictly -- the compiler writes assembly after an error, which can even come out byte-identical -- so a
    rename is also held to: no file may gain a diagnostic"""
    import shutil, tempfile, verify
    w = tempfile.mkdtemp(prefix='sfd_')
    try:
        for d in (INC, SRC):
            for h in os.listdir(d):
                if h.endswith('.h'):
                    shutil.copy(os.path.join(d, h), w)
        shutil.copy(os.path.join(SRC, src), w)
        rc, out = verify.az(w, 'cc', *cflags.split(), '-A', src)
        return collections.Counter(re.findall(r'(?:WARNING|ERROR) \d+: [^:\n]*', out))
    finally:
        shutil.rmtree(w, ignore_errors=True)


def affected(srcs, paths):
    """the C sources that are, or include (recursively), one of `paths`"""
    import bssnames
    paths = {os.path.abspath(p) for p in paths}
    return [s for s in srcs if any(os.path.abspath(p) in paths for p, _ in bssnames.file_list(s))]


class Sweep:
    def __init__(self, log, diag=False):
        self.log = open(log, 'a')
        self.pending = None
        self.kept, self.failed = [], []
        self.srcs = c_sources() if diag else None
        self.diag = self.diags(list(self.srcs)) if diag else None

    def diags(self, srcs):
        from concurrent.futures import ThreadPoolExecutor
        with ThreadPoolExecutor(8) as ex:
            return dict(zip(srcs, ex.map(lambda s: compile_diag(s, self.srcs[s]), srcs)))

    def diag_changes(self, paths):
        """[(src, before, after)] for every affected C source whose diagnostics changed; updates nothing"""
        srcs = affected(self.srcs, paths)
        now = self.diags(srcs)
        return [(s, dict(self.diag[s]), dict(now[s])) for s in srcs if now[s] != self.diag[s]], now

    def say(self, s):
        line = '%s %s' % (time.strftime('%H:%M:%S'), s)
        print(line, flush=True)
        self.log.write(line + '\n')
        self.log.flush()

    def restore(self):
        if self.pending:
            for p, t in self.pending.items():
                open(p, 'w').write(t)
            self.pending = None

    def attempt(self, batch):
        paths = sorted({p for _, _, ps in batch for p in ps})
        self.pending = {p: open(p).read() for p in paths}
        table = {o: n for o, n, _ in batch}
        for p in paths:
            open(p, 'w').write(rename_ids(self.pending[p], table))
        t0 = time.time()
        ok, out = relink_check()
        names = ' '.join('%s->%s' % (o, n) for o, n, _ in batch)
        if ok and self.diag is not None:
            changed, now = self.diag_changes(paths)
            if changed:
                ok = False
                out = 'relink IDENTICAL, but compiler diagnostics changed:\n' + '\n'.join('%s: %s -> %s' % c for c in changed)
            else:
                self.diag.update(now)
        if ok:
            self.pending = None
            self.kept += batch
            self.say('kept     %2d  (%3.0fs)  %s' % (len(batch), time.time() - t0, names))
            return
        self.restore()
        self.say('failed   %2d  (%3.0fs)  %s' % (len(batch), time.time() - t0, names))
        if len(batch) == 1:
            self.failed.append(batch[0])
            self.log.write(''.join('    | %s\n' % l for l in out.splitlines()[-25:]))
            self.log.flush()
            return
        h = len(batch) // 2
        self.attempt(batch[:h])
        self.attempt(batch[h:])

    def run(self, cands, size):
        def on_signal(signum, frame):
            self.restore()
            self.say('interrupted (signal %d): batch in flight restored' % signum)
            raise SystemExit(1)
        old = {s: signal.signal(s, on_signal) for s in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP)}
        try:
            for i in range(0, len(cands), size):
                self.attempt(cands[i:i + size])
                self.say('progress %d/%d names done, %d kept, %d failed' % (min(i + size, len(cands)), len(cands),
                                                                             len(self.kept), len(self.failed)))
        finally:
            for s, h in old.items():
                signal.signal(s, h)


def main():
    kind = 'data' if '--data' in sys.argv else 'func'
    if '--plan' in sys.argv:
        cands, skipped = plan(kind)
        for o, n, ps in cands:
            print('%-28s -> %-28s %d files' % (o, n, len(ps)))
        print('%d candidates, %d skipped' % (len(cands), len(skipped)))
        for o, n, why in skipped:
            print('   skipped %s -> %s : %s' % (o, n, why))
    if '--run' in sys.argv:
        size = int(sys.argv[sys.argv.index('--batch') + 1]) if '--batch' in sys.argv else 12
        log = sys.argv[sys.argv.index('--log') + 1] if '--log' in sys.argv else os.path.join(relink.BUILD, 'funcsweep.log')
        sw = Sweep(log, diag=True)
        ok, out = relink_check()                                       # baseline: identical, and a fresh build for the analysis
        if not ok:
            sw.say('baseline relink is NOT identical -- refusing to start')
            sw.log.write(out)
            raise SystemExit(1)
        cands, skipped = plan(kind)
        sw.say('baseline identical; %d candidates, %d skipped' % (len(cands), len(skipped)))
        sw.run(cands, size)
        ok, out = relink_check()
        sw.say('final relink: %s; kept %d, failed %d' % ('IDENTICAL' if ok else 'NOT IDENTICAL', len(sw.kept), len(sw.failed)))
        for o, n, _ in sw.failed:
            sw.say('   not renamed: %s -> %s' % (o, n))
        if not ok:
            raise SystemExit(1)


if __name__ == '__main__':
    main()
