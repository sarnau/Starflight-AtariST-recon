/*
 * string.c - the string routines and the two empty printer hooks.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1B06E..0x1B152.  Omega's string.c has the same routines (strcat reaches strcpy with bsr).
 *
 *   C:1B06E  strcat    (68 callers)
 *   C:1B090  strcmp    1 / -1 / 0                        (dead)
 *   C:1B0D8  strcpy    do-while copy
 *   C:1B0FA  strlen
 *   C:1B11C  strchr    pointer to the first c, or to the terminator
 *   C:1B142  prninit   empty, own frame                  (dead)
 *   C:1B14A  prndone   empty, own frame                  (dead)
 */
#include "sf.h"
#include "sys.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: c.lib and am_path.c */

VOID strcat(dst, src)
BYTE *dst;
BYTE *src;
{
	while (*dst)
		dst++;
	strcpy(dst, src);
}

WORD strcmp(a, b)
BYTE *a;
BYTE *b;
{
	while (*a || *b) {
		if (*a > *b)
			return (1);
		if (*a < *b)
			return (-1);
		a++;
		b++;
	}
	return (0);
}

VOID strcpy(dst, src)
BYTE *dst;
BYTE *src;
{
	do
		*dst++ = *src;
	while (*src++);
}

WORD strlen(s)
BYTE *s;
{
	WORD n;

	for (n = 0; *s++; n++)
		;
	return (n);
}

BYTE *strchr(s, c)
BYTE *s;
BYTE c;
{
	while (*s && *s != c)
		s++;
	return (s);
}

VOID prninit()
{
}

VOID prndone()
{
}
#endif
