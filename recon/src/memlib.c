/*
 * memlib.c - number conversion and the block/search primitives.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A898..0x1AA16.  MicroMagic ST toolkit; Omega has the same block primitives (mem.c there).
 *
 *   C:1A898  atoi              decimal string -> word (accumulates negatively)   (Ghidra: lib_atoi)
 *   C:1A904  memmove_src2dest  overlap-safe copy, 56 callers                      (lib_memmove)
 *   C:1A956  memset            (p;n;c)                                            (lib_memset)
 *   C:1A982  memchr            (s;n;c) -> index or n                              (lib_memchr)
 *   C:1A9B2  findshort         (p;n;val) word search                              (lib_findshort, dead)
 *   C:1A9E2  strrchr_offset    backwards search                                   (lib_strrchr_offset, dead)
 */
#include "sf.h"

#include "sys.h"

WORD atoi(s)
BYTE *s;
{
	BYTE neg;
	WORD n;

	n = 0;
	if (*s == '-') {
		neg = -1;
		s++;
	} else
		neg = 0;
	while (isdigit(*s))
		n = n * 10 - (*s++ - '0');
	return (neg ? n : -n);
}

VOID memmove_src2dest(src, dest, n)
register BYTE *src;
register BYTE *dest;
register WORD n;
{
	if (src > dest) {
		while (n--)
			*dest++ = *src++;
	} else {
		src += n;
		dest += n;
		while (n--)
			*--dest = *--src;
	}
}

VOID memset(p, n, c)
register BYTE *p;
register WORD n;
register BYTE c;
{
	while (n-- > 0)
		*p++ = c;
}

WORD memchr(s, n, c)
register BYTE *s;
WORD n;
register BYTE c;
{
	register WORD i;

	for (i = 0; i < n && *s++ != c; i++)
		;
	return (i);
}

WORD findshort(p, n, val)
register UWORD *p;
WORD n;
register UWORD val;
{
	register WORD i;

	for (i = 0; i < n && *p++ != val; i++)
		;
	return (i);
}

WORD strrchr_offset(s, n, c)
register BYTE *s;
WORD n;
register BYTE c;
{
	register WORD i;

	for (i = n; i > 0 && *s-- != c; i--)
		;
	return (i - n);
}
