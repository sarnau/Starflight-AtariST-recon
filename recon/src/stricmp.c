/*
 * stricmp.c - case-insensitive string equality: the Amiga build's own file (docs/amiga-version.md; Omega has a stricmp.c too).
 * The ST build has stricmp in ctype.c.
 *
 * Original (Amiga): starflt.ago hunk 0, C:14E20..14E78.
 *
 *   C:14E20  stricmp   true if equal
 */
#define CTYPE_C				/* sys.h: no WORD declaration of stricmp here */
#include "sf.h"
#include "sys.h"

#ifdef AMIGA
BYTE stricmp(s1, s2)
register BYTE *s1;
register BYTE *s2;
{
	while (*s1) {
		if (*s1 != *s2 && tolower(*s1) != tolower(*s2))
			return (0);
		s1++;
		s2++;
	}
	return (*s2 == 0);
}
#endif
