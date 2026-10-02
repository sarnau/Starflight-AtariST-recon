#!/usr/bin/env python3
"""Check the reconstruction: both releases and the Amiga version, byte for byte (recon/README.md, "Two releases", "The Amiga
version").

  check.sh            everything: the EOA and the USA release and the Amiga side by side (about 5 minutes)
  check.sh both       the two ST releases only
  check.sh eoa        the EOA release only (STARFLIG.HT)
  check.sh usa        the USA release only (games/Star Flight - Electronic Arts (USA).stx)
  check.sh amiga      the Amiga version only (games/starflight_amiga.zip)

Steps (each prints PASS or FAIL and its summary; the exit status is 1 if any step failed):

  first dupdecl           dupdecl.py over every header: no declaration repeats or contradicts a shared header, but the known
                          ones (KNOWN_DECLS)
  EOA   asmcheck          every C module's compiler output equal to that of the committed source (HEAD): a change that
                          must not change code leaves it identical (tools/asmcheck.py; CODE, PUBLIC, DIAGNOSTICS must be 0)
        relink            relink.sh from a clean build/: STARFLT.AGO and O00..O02.OVL identical
        modules           verify.py --all
        assembly modules  asmverify.py --all
        loader            loader/build.py: AUTO/LOADAGO.PRG identical
  USA   relink            relink.sh usa from a clean build_usa/: STARFLT.AGO identical
        modules           verify.py --usa --all
        assembly modules  asmverify.py --usa --all
        loader            loader/build.py --usa
  AMIGA relink            amiga_link.py from a clean build_amiga/link: starflt.ago identical
        functions         amiga.py sync --check: amiga_functions.csv's modules are the build's, its names the relink's
        am_globals.c      amiga.py bss: the Amiga's uninitialised data as the original's A4 references place it
        loop.ago          loop/build.py: c/loop.ago identical (Lattice C 3.03)
        modules           verify.py --amiga --all (the ST's own files are empty there)
  then  ghidra_sync       ghidra_sync.py --dry-run: rewrites build/ghidra (the clean relink removed it; sfemu reads it)

The three run in three threads: they share no files (build/, build_usa/ and build_amiga/, the loader in build*/loader,
verify.py's private work directories), and their lines print as their steps finish.
"""
import os, re, shutil, subprocess, sys, threading, time

HERE = os.path.dirname(os.path.abspath(__file__))
RECON = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)


KNOWN_DECLS = {('main.c', 'dlgrun')}      # LONG on purpose: DLGRUN_LONG hides dlgitem.h's WORD declaration (dupdecl ignores #ifndef)


def run(cmd, env=None):
    r = subprocess.run(cmd, cwd=RECON, capture_output=True, text=True, env=dict(os.environ, **(env or {})))
    return r.returncode, r.stdout + r.stderr


PRINT = threading.Lock()


def report(release, label, ok, summary, out, t0):
    with PRINT:
        _report(release, label, ok, summary, out, t0)
    return ok


def _report(release, label, ok, summary, out, t0):
    print('%-4s  %-4s %-17s %s  (%ds)' % ('PASS' if ok else 'FAIL', release, label, summary, time.time() - t0), flush=True)
    if not ok:
        for line in out.strip().splitlines()[-8:]:
            print('            ' + line)
    return ok


def count(out, word):
    return sum(1 for line in out.splitlines() if word in line)


def release_steps(usa):
    rel, env = ('USA', {'RELINK_USA': '1'}) if usa else ('EOA', {'RELINK_USA': '0'})
    flag = ['--usa'] if usa else []
    ok = True
    if not usa:
        import relink
        srcs = sorted(relink.c_sources())                              # every C source, globals.c included
        t0 = time.time()
        shutil.rmtree(os.path.join(RECON, 'build', 'asmbase'), ignore_errors=True)
        rc, out = run([sys.executable, 'tools/asmcheck.py', 'baseline-head'] + srcs, env)
        rc, out = run([sys.executable, 'tools/asmcheck.py', 'check'], env)
        last = out.strip().splitlines()[-1] if out.strip() else ''
        good = bool(re.search(r'\b0 CODE, 0 PUBLIC, 0 DIAGNOSTICS', last))
        ok &= report(rel, 'asmcheck', good, last, out, t0)
    t0 = time.time()
    shutil.rmtree(os.path.join(RECON, 'build_usa' if usa else 'build'), ignore_errors=True)
    rc, out = run(['./relink.sh'] + (['usa'] if usa else []), env)
    lines = [l.strip() for l in out.splitlines() if re.match(r'\s*\S+\.(AGO|OVL)\s+\d+ bytes', l)]
    ok &= report(rel, 'relink', rc == 0 and bool(lines) and all('IDENTICAL' in l for l in lines),
                 '; '.join(re.sub(r'\s+', ' ', l) for l in lines), out, t0)
    t0 = time.time()
    rc, out = run([sys.executable, 'tools/verify.py'] + flag + ['--all'], env)
    n, bad = count(out, 'IDENTICAL'), count(out, 'MISMATCH')
    ok &= report(rel, 'modules', rc == 0 and bad == 0, '%d identical, %d mismatches' % (n, bad), out, t0)
    t0 = time.time()
    rc, out = run([sys.executable, 'tools/asmverify.py'] + flag + ['--all'], env)
    n, bad = count(out, 'IDENTICAL'), count(out, 'MISMATCH')
    ok &= report(rel, 'assembly modules', rc == 0 and bad == 0, '%d identical, %d mismatches' % (n, bad), out, t0)
    t0 = time.time()
    rc, out = run([sys.executable, 'loader/build.py'] + flag, env)
    last = out.strip().splitlines()[-1] if out.strip() else ''
    ok &= report(rel, 'loader', rc == 0 and 'IDENTICAL' in last, re.sub(r'\s+', ' ', last), out, t0)
    return ok


def amiga_steps():
    ok = True
    t0 = time.time()
    shutil.rmtree(os.path.join(RECON, 'build_amiga', 'link'), ignore_errors=True)
    rc, out = run([sys.executable, 'tools/amiga_link.py'])
    lines = [l.strip() for l in out.splitlines() if re.match(r'\s*starflt\.ago\s+\d+ bytes', l)]
    ok &= report('AMI', 'relink', rc == 0 and bool(lines) and all('IDENTICAL' in l for l in lines),
                 '; '.join(re.sub(r'\s+', ' ', l) for l in lines) or 'no starflt.ago', out, t0)
    t0 = time.time()
    rc, out = run([sys.executable, 'tools/amiga.py', 'sync', '--check'])
    last = out.strip().splitlines()[-1] if out.strip() else ''
    ok &= report('AMI', 'functions', rc == 0 and last == '0 rows differ' and len(out.strip().splitlines()) == 1,
                 'amiga_functions.csv in step with the build' if rc == 0 else last, out, t0)
    t0 = time.time()
    rc, out = run([sys.executable, 'tools/amiga.py', 'bss'])
    last = out.strip().splitlines()[-1] if out.strip() else ''
    ok &= report('AMI', 'am_globals.c', rc == 0 and 'original' in last and not last.startswith('+'),
                 last if rc == 0 else 'differs from the original\'s references (amiga.py bss)', out, t0)
    t0 = time.time()
    rc, out = run([sys.executable, 'loop/build.py'])
    last = out.strip().splitlines()[-1] if out.strip() else ''
    ok &= report('AMI', 'loop.ago', rc == 0 and 'IDENTICAL' in last, re.sub(r'\s+', ' ', last), out, t0)
    t0 = time.time()
    rc, out = run([sys.executable, 'tools/verify.py', '--amiga', '--all'])
    n, bad, empty = count(out, 'IDENTICAL'), count(out, 'MISMATCH'), count(out, 'empty under AMIGA')
    ok &= report('AMI', 'modules', rc == 0 and bad == 0, '%d identical, %d mismatches, %d ST only (empty)' % (n, bad, empty),
                 out, t0)
    return ok


def main():
    what = sys.argv[1] if len(sys.argv) > 1 else 'all'
    if what not in ('all', 'both', 'eoa', 'usa', 'amiga'):
        raise SystemExit(__doc__)
    ok = True
    t0 = time.time()
    hdrs = sorted(f for d in ('src', 'include') for f in os.listdir(os.path.join(RECON, d)) if f.endswith('.h'))
    rc, out = run([sys.executable, 'tools/dupdecl.py'] + hdrs)
    found = [l.split()[:3] for l in out.splitlines() if l.startswith(('SAME', 'DIFFERENT'))]
    new = [f for f in found if (f[1], f[2]) not in KNOWN_DECLS]
    ok &= report('', 'dupdecl', rc == 0 and not new, '%d findings, %d known, %d new' % (len(found), len(found) - len(new), len(new)),
                 '\n'.join(' '.join(f) for f in new) or out, t0)
    results = {}
    threads = [threading.Thread(target=lambda u=u: results.__setitem__(u, release_steps(u)))
               for u, name in ((False, 'eoa'), (True, 'usa')) if what in ('all', 'both', name)]
    if what in ('all', 'amiga'):
        threads.append(threading.Thread(target=lambda: results.__setitem__('amiga', amiga_steps())))
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    ok &= all(results.get(u, False) for u in results) and len(results) == len(threads)
    t0 = time.time()
    rc, out = run([sys.executable, 'tools/ghidra_sync.py', '--dry-run'], {'RELINK_USA': '0'})
    ok &= report('', 'ghidra_sync', rc == 0, out.strip().splitlines()[-1] if out.strip() else '', out, t0)
    print('all checks passed' if ok else 'SOME CHECKS FAILED')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
