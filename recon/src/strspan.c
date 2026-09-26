/*
 * strspan.c - small string scanning helpers used by the game's text handling (a parser for typed commands).
 *
 * Original: STARFLT.AGO hunk 0, C:0xED88..0xEECC (324 bytes, five functions), between the triangle filler and the planet generator.
 *
 *   C:0ED88  spanout    (Ghidra: lib_span_char_run)    count leading characters of p that are NOT in the class
 *   C:0EDCE  spanin     (lib_span_char_run2)           count leading characters of p that ARE in the class
 *   C:0EE14  skipout    (lib_skip_not_in_set)          advance p over characters that are not in the set
 *   C:0EE48  skipin     (lib_skip_in_set)              advance p over characters that are in the set
 *   C:0EE7C  prefixmatch(lib_prefix_match_nocase)      is the (whole) first string a case-insensitive prefix of the second: -1 / 0
 *
 * strnchr_idx(set, len, c) is the library's index-of (returns len when c is not among the first len characters);
 * strchr(set, c) returns a pointer to the character or to the terminator.
 */
#include "sf.h"

WORD strnchr_idx(), tolower();
BYTE *strchr();

LONG spanout(p, n, set, len)
BYTE *p;
WORD n;
BYTE *set;
WORD len;
{
	BYTE *start;

	start = p;
	while (n-- > 0 && strnchr_idx(set, len, *p) == len)
		p++;
	return p - start;
}

LONG spanin(p, n, set, len)
BYTE *p;
WORD n;
BYTE *set;
WORD len;
{
	BYTE *start;

	start = p;
	while (n-- > 0 && strnchr_idx(set, len, *p) < len)
		p++;
	return p - start;
}

BYTE *skipout(p, set)
BYTE *p;
BYTE *set;
{
	while (*p && !*strchr(set, *p))
		p++;
	return p;
}

BYTE *skipin(p, set)
BYTE *p;
BYTE *set;
{
	while (*p && *strchr(set, *p))
		p++;
	return p;
}

WORD prefixmatch(pat, text)
BYTE *pat;
BYTE *text;
{
	while (*pat) {
		if (!*text || tolower(*pat) != tolower(*text))
			return 0;
		pat++;
		text++;
	}
	return -1;
}
