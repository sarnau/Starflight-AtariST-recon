#!/usr/bin/env python3
"""Compare the same programs built by two compiler releases, function by function.

  pair_compare.py DIR_A DIR_B [-v]

DIR_A / DIR_B hold same-named AmigaDOS load files (e.g. the `bin/` utilities of Aztec 3.4 and 3.6a).  Functions are split
at `link a5`, disassembled with capstone, numbers masked, and compared instruction-for-instruction.  Prints how many
functions are identical and (with -v) the most frequent differences (what one compiler emits where the other emits something else).
"""
import collections, difflib, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from compiler_fingerprint import hunk_code, functions, md


def skeleton(fb):
    out = []
    for i in md.disasm(fb, 0):
        op = re.sub(r'\$[0-9a-f]+', 'N', i.op_str)
        op = re.sub(r'-?\d+', 'N', op)
        out.append(i.mnemonic + ' ' + op)
    return out


def main():
    a, b = sys.argv[1], sys.argv[2]
    verbose = '-v' in sys.argv
    tot = same = progs = 0
    kinds = collections.Counter()
    for f in sorted(os.listdir(a)):
        pa, pb = os.path.join(a, f), os.path.join(b, f)
        if not (os.path.isfile(pa) and os.path.isfile(pb)):
            continue
        try:
            fa, fb = functions(hunk_code(pa)), functions(hunk_code(pb))
        except Exception:
            continue
        if len(fa) != len(fb):
            print('%s: function counts differ (%d vs %d), skipped' % (f, len(fa), len(fb)))
            continue
        progs += 1
        for xa, xb in zip(fa, fb):
            sa, sb = skeleton(xa), skeleton(xb)
            tot += 1
            if sa == sb:
                same += 1
                continue
            for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, sa, sb, autojunk=False).get_opcodes():
                if tag != 'equal':
                    kinds[(' ; '.join(sa[i1:i2])[:60], ' ; '.join(sb[j1:j2])[:60])] += 1
    print('%d programs, %d corresponding functions, %d identical (%.0f%%)' % (progs, tot, same, 100.0 * same / max(1, tot)))
    if verbose:
        for (x, y), n in kinds.most_common(15):
            print('%5d  A: %-45s | B: %s' % (n, x, y))


if __name__ == '__main__':
    main()
