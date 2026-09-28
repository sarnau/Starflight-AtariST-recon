/*
 * ctype.c - character classes and case folding, on top of them the upper/lower-case string routines and stricmp.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1BFCC..0x1C1D4.  Omega has the same functions spread over isalpha.c, isupper.c, tolower.c and
 * stricmp.c; here isalpha/tolower/toupper call isupper/islower with bsr.b, so at least those are one module, and everything is
 * verified as one.  All of them take a WORD character (no table).
 *
 *   C:1BFCC  isalpha    (Ghidra: lib_isalpha)
 *   C:1BFF2  isdigit    (lib_isdigit)
 *   C:1C010  islower    (lib_islower)
 *   C:1C02E  isupper    (lib_isupper)
 *   C:1C04C  tolower    (lib_tolower)
 *   C:1C06E  toupper    (lib_toupper)
 *   C:1C090  strlower   in place                                   (lib_strlower)
 *   C:1C0C6  strupper   in place                                   (lib_strupper)
 *   C:1C0FC  stricmp    case-insensitive equality, true if equal   (lib_stricmp, 152 callers)
 *   C:1C160  strigt     case-insensitive a > b -> -1, else 0       (lib_strigt, dead)
 */
#define CTYPE_C				/* sys.h: no WORD declaration of stricmp here */
#include "sf.h"
#include "sys.h"

WORD isupper(), islower();

WORD isalpha(c)
WORD c;
{
	return (isupper(c) || islower(c));
}

WORD isdigit(c)
WORD c;
{
	return (c >= '0' && c <= '9');
}

WORD islower(c)
WORD c;
{
	return (c >= 'a' && c <= 'z');
}

WORD isupper(c)
WORD c;
{
	return (c >= 'A' && c <= 'Z');
}

WORD tolower(c)
WORD c;
{
	return (isupper(c) ? c + ' ' : c);
}

WORD toupper(c)
WORD c;
{
	return (islower(c) ? c - ' ' : c);
}

VOID strlower(s)
BYTE *s;
{
	s--;
	while (*++s)
		if (isupper(*s))
			*s += ' ';
}

VOID strupper(s)
BYTE *s;
{
	s--;
	while (*++s)
		if (islower(*s))
			*s -= ' ';
}

BYTE stricmp(s1, s2)
BYTE *s1;
BYTE *s2;
{
	while (*s1) {
		if (*s1 != *s2 && tolower(*s1) != tolower(*s2))
			return (0);
		s1++;
		s2++;
	}
	return (*s2 == 0);
}

BYTE strigt(s1, s2)
BYTE *s1;
BYTE *s2;
{
	while (*s1) {
		if (tolower(*s1) > tolower(*s2))
			return ((BYTE) -1);
		if (tolower(*s1) < tolower(*s2))
			return (0);
		s2++;
		s1++;
	}
	return (0);
}
