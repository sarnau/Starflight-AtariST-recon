/*
 * keymatch.c - does a typed key match a dialog item's shortcut code.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1572A..0x157D6 (172 bytes).  Omega: keymatch() at the end of varproc.c, called only by
 * dlgproc there as here; Starflight has it as a module of its own just before dlgproc.
 *
 *   C:1572A  keymatch  (k, c): 0 never matches; 1..31 is the key code + 0x100 (K_SPECIAL); '*' any key; '#' ` or Esc;
 *                      '@' Return or LF; anything else the letter case-blind.   (Ghidra: ui_key_match)
 */
#include "sf.h"

#define K_SPECIAL	0x100
#define DK_ANY		'*'
#define DK_ESC		'#'
#define DK_RETURN	'@'

extern WORD tolower();

BYTE keymatch(k, c)
WORD k, c;
{
	if (!k)
		return (0);
	if (k < ' ')
		return (c == k + K_SPECIAL);
	switch (k) {
	case DK_ANY:
		return ((BYTE) -1);
	case DK_ESC:
		return (c == '`' || c == 27);
	case DK_RETURN:
		return (c == 13 || c == 10);
	}
	return (tolower(k) == tolower(c));
}
