/*
 * cargo_tenths.c - decimal volumes in tenths of a cubic metre: text -> number and number -> text.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x3D26..0x3EA2.
 *
 *   C:03D26  parse_tenths   "n" or "n.d" -> value * 10                                       (Ghidra: lib_parse_tenths)
 *   C:03DCC  format_tenths  value in tenths -> "n.d" in buf, followed by a 1 byte after the terminator (the "default text"
 *                           marker of the line editor inpline)                                (lib_format_tenths)
 */
#include "sf.h"

extern WORD isdigit();
extern VOID strcpy();

LONG parse_tenths(s)
BYTE *s;
{
	LONG v;

	v = 0;
	while (isdigit(*s)) {
		v = v * 10 + *s - '0';
		s++;
	}
	if (*s == '.' && isdigit(s[1])) {
		s++;
		v = v * 10 + *s - '0';
	} else
		v = v * 10;
	return v;
}

VOID format_tenths(v, buf)
WORD v;
BYTE *buf;
{
	BYTE tmp[9];
	WORD i;

	i = 8;
	tmp[i] = 0;
	i--;
	tmp[i] = v % 10 + '0';
	v /= 10;
	i--;
	tmp[i] = '.';
	if (v <= 0) {
		i--;
		tmp[i] = '0';
	}
	while (v > 0) {
		i--;
		tmp[i] = v % 10 + '0';
		v /= 10;
	}
	strcpy(buf, tmp + i);
	*(buf + 9 - i) = 1;
}
