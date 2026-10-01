/*
 * doprnt.c - the printf formatter and its helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1B820..0x1BFCC.  Same idea (and very nearly the same feature set) as Omega's doprint.c, but
 * this is a different revision of the source: character switch with both 'X' and 'x', a %w (word, low byte first) and %=,
 * no tolower before the switch, and the parse-table escape without a fmt++.  Not the standard printf: besides %c %d %u %x %o %s
 * %l? it has an arithmetic set that rewrites the current argument in place and re-reads the format (%+ %- %* %/ %# %& %| %^ %~
 * %< %> %\ %=), a repeat block %N( ... %), a select %[ ... %; ... %], argument positioning %g, recursion %r, and %z which
 * emits N nuls.  `width` (default 1) is the repeat count, `num` (default 0) the digits typed.  A caller may pass a parse table:
 * fmtchr finds the format letter in it and the matching pointer after it is called instead.
 *
 *   C:1B820  fmtchr    1-based index of ch in s, or 0
 *   C:1B854  putnum    value.w in a base, recursing per digit
 *   C:1B8E8  putlnum   the same for an unsigned long                   (uses .uldiv / .ulrem)
 *   C:1B97E  doprnt    the formatter
 *
 * The arithmetic escapes re-read the format with the new argument: `continue` of the `while (1)` around the parse (as in
 * Omega).  Four gotos stay, as no structured statement gives the original's branch targets: `done` (the parse-table
 * escape lands on the loop's own break, not past it), `sw` ('*' dispatches the next format letter again), `sel` (out
 * of the select's scan loop to its break) and `fill` ('z' joins the default arm, which case 0 already falls into).
 */
#include "sf.h"
#include "sys.h"

VOID putnum(), putlnum();
WORD fmtchr();

#ifdef AMIGA
WORD fmtchr(s, ch)
register BYTE *s;
register BYTE ch;
{
	register WORD i;

	i = 0;
	while (*s) {
		i++;
		if (*s++ == ch)
			return (i);
	}
	return (0);
}
#else
WORD fmtchr(s, ch)
BYTE *s;
BYTE ch;
{
	WORD i;

	for (i = 1; *s; i++)
		if (*s++ == ch)
			return (i);
	return (0);
}
#endif

VOID putnum(value, width, zeropad, base, addchar)
#ifdef AMIGA				/* the Amiga's keeps the numbers in registers */
register UWORD value;
register WORD width;
register BYTE zeropad;
register UWORD base;
#else
UWORD value;
WORD width;
BYTE zeropad;
UWORD base;
#endif
WORD (*addchar)();
{
	if (value >= base)
		putnum(value / base, width - 1, zeropad, base, addchar);
	else
		while (--width > 0)
			(*addchar)(zeropad ? '0' : ' ');
	value %= base;
	(*addchar)((value > 9 ? '7' : '0') + value);
}

VOID putlnum(value, width, zeropad, base, addchar)
#ifdef AMIGA				/* the Amiga's keeps the numbers in registers */
register ULONG value;
register WORD width;
register BYTE zeropad;
register UWORD base;
#else
ULONG value;
WORD width;
BYTE zeropad;
UWORD base;
#endif
WORD (*addchar)();
{
	if (value >= base)
		putlnum(value / base, width - 1, zeropad, base, addchar);
	else
		while (--width > 0)
			(*addchar)(zeropad ? '0' : ' ');
	base = value % base;
	(*addchar)((base > 9 ? '7' : '0') + base);
}

#ifdef AMIGA
/*
 * The Amiga's doprnt is the older formatter, Omega's (doprint.c) with three changes: argp in a register, %l signed, and
 * the select %[ counts while arg > 0.  It has no %c width, %w, %X, %= or %z-as-fill, and %z emits N nuls; %b packs BCD.
 */
VOID doprnt(fmt, argp, addchar, parsetab)
BYTE *fmt;
register WORD *argp;
WORD (*addchar)();
BYTE *parsetab;
{
	BYTE *s;
	BYTE *save;
	WORD *bp;
	WORD n;
	WORD width;
	WORD arg;
	WORD rep;
	WORD *save2;
	BYTE zeropad;
	LONG *lp;
	LONG lval;
	BYTE **sp;

	bp = argp;
	rep = 0;
	while (*fmt) {
		if (*fmt == '%') {
			arg = *bp;
			fmt++;
			while (1) {
			width = 1;
			zeropad = 0;
			if (*fmt == '*') {
				width = *bp++;
				fmt++;
			} else if (isdigit(*fmt)) {
				zeropad = (*fmt == '0');
				width = *fmt++ - '0';
				while (isdigit(*fmt))
					width = *fmt++ + width * 10 - '0';
			}
			if (parsetab && (n = fmtchr(parsetab, tolower(*fmt)))) {
				fmt++;
				(*(WORD (*)()) *(&parsetab + n))(arg, width, addchar, &bp, &fmt);
				goto done;
			}
			switch (tolower(*fmt++)) {
			case 'c':
				(*addchar)(arg);
				bp++;
				break;
			case 'd':
				if (arg < 0) {
					(*addchar)('-');
					width--;
					arg = -arg;
				}
			case 'u':
				putnum(arg, width, zeropad, 10, addchar);
				bp++;
				break;
			case 's':
				sp = (BYTE **) bp;
				s = *sp++;
				bp = (WORD *) sp;
				while (*s) {
					(*addchar)(*s++);
					width--;
				}
				while (width-- > 0)
					(*addchar)(' ');
				break;
			case 'x':
				putnum(arg, width, zeropad, 16, addchar);
				bp++;
				break;
			case 'o':
				putnum(arg, width, zeropad, 8, addchar);
				bp++;
				break;
			case 'l':
				lp = (LONG *) bp;
				lval = *lp++;
				if (lval < 0) {
					(*addchar)('-');
					width--;
					lval = -lval;
				}
				putlnum(lval, width, zeropad, 10, addchar);
				bp = (WORD *) lp;
				break;
			case 'r':
				sp = (BYTE **) bp;
				s = *sp++;
				doprnt(s, *sp++, addchar, parsetab, *(&parsetab + 1));
				bp = (WORD *) sp;
				break;
			case '+':
				arg += width;
				continue;
			case '>':
				arg >>= width;
				continue;
			case '<':
				arg <<= width;
				continue;
			case 'z':
				while (width--)
					(*addchar)(0);
				break;
			case '(':
				rep = arg;
				save = fmt;
				bp++;
				if (rep == 0) {
					while (*fmt && (*fmt++ != '%' || *fmt != ')'))
						;
					if (*fmt)
						fmt++;
				}
				break;
			case ')':
				if (--rep > 0)
					fmt = save;
				break;
			case '[':
				save2 = bp + 1;
				while (*fmt && arg > 0) {
					if (*fmt++ == '%')
						switch (*fmt++) {
						case ';':
							arg--;
							break;
						case ':':
							goto sel;
						case ']':
							bp = save2;
							goto sel;
						}
				}
			sel:
				break;
			case ']':
				bp = save2;
				break;
			case ':':
			case ';':
				while (*fmt && (*fmt++ != '%' || *fmt != ']'))
					;
				if (*fmt)
					fmt++;
				bp = save2;
				break;
			case 'g':
				bp = argp + width;
				break;
			case '&':
				arg &= width;
				continue;
			case '*':
				arg *= width;
				continue;
			case '-':
				arg -= width;
				continue;
			case '^':
				arg ^= width;
				continue;
			case '/':
				arg /= width;
				continue;
			case '#':
				arg %= width;
				continue;
			case '|':
				arg |= width;
				continue;
			case '~':
				arg = ~arg;
				continue;
			case '\\':
				arg = (UWORD) arg / (UWORD) width;
				continue;
			case 'b':
				arg = ((arg / 10) << 4) + arg % 10;
				continue;
			default:
				while (width--)
					(*addchar)(fmt[-1]);
				break;
			}
			done:
			break;
			}
		} else
			(*addchar)(*fmt++);
	}
}
#else
VOID doprnt(fmt, argp, addchar, parsetab)
BYTE *fmt;
WORD *argp;
WORD (*addchar)();
BYTE *parsetab;
{
	register BYTE c;
	BYTE zeropad;
	BYTE *s;
	BYTE *save;
	WORD n;
	WORD *bp;
	WORD num;
	WORD width;
	WORD arg;
	WORD rep;
	WORD *save2;
	LONG *lp;

	bp = argp;
	rep = 0;
	while (c = *fmt++) {
		if (c == '%') {
			arg = *bp;
			while (1) {
				c = *fmt++;
				if (c >= '0' && c <= '9') {
					zeropad = (c == '0');
					num = c - '0';
					while ((c = *fmt++) >= '0' && c <= '9')
						num = c + num * 10 - '0';
					width = num;
				} else {
					num = 0;
					zeropad = 0;
					width = 1;
				}
				if (parsetab && (n = fmtchr(parsetab, c))) {
					(*(WORD (*)()) *(&parsetab + n))(arg, num, addchar, &bp, &fmt);
					goto done;
				}
sw:
				switch (c) {
			case 'd':
					if (arg < 0) {
						(*addchar)('-');
						num--;
						arg = -arg;
					}
			case 'u':
					putnum(arg, num, zeropad, 10, addchar);
					bp++;
					break;
			case 's':
					s = *((BYTE **) bp)++;
					if (s)
						while (*s) {
							(*addchar)(*s++);
							num--;
						}
					while (num-- > 0)
						(*addchar)(' ');
					break;
			case 'c':
					if (num > 1) {
						while (num > 2) {
							(*addchar)(0);
							num--;
						}
						(*addchar)(arg >> 8);
					}
					(*addchar)(arg);
					bp++;
					break;
			case 'w':
					while (num > 2) {
						(*addchar)(0);
						num--;
					}
					(*addchar)(arg);
					(*addchar)(arg >> 8);
					bp++;
					break;
			case 'X':
			case 'x':
					putnum(arg, num, zeropad, 16, addchar);
					bp++;
					break;
			case 'o':
					putnum(arg, num, zeropad, 8, addchar);
					bp++;
					break;
			case 'l':
					lp = (LONG *) bp;
					n = 11;
					switch (*fmt++) {
				case 'd':
						break;
				case 'u':
						n = 10;
						break;
				case 'x':
						n = 16;
						break;
				case 'o':
						n = 8;
						break;
				default:
						fmt--;
					}
					if ((n & 1) && *lp < 0) {
						(*addchar)('-');
						num--;
						*lp = -*lp;
					}
					putlnum(*lp++, num, zeropad, n & ~1, addchar);
					bp = (WORD *) lp;
					break;
			case 'r':
					s = *((BYTE **) bp)++;
					doprnt(s, *((LONG *) bp)++, addchar, parsetab, *(&parsetab + 1));
					break;
			case '+':
					arg += width;
					continue;
			case '>':
					arg >>= width;
					continue;
			case '<':
					arg <<= width;
					continue;
			case '(':
					rep = arg;
					save = fmt;
					bp++;
					if (rep == 0) {
						while (*fmt && (*fmt++ != '%' || *fmt != ')'))
							;
						if (*fmt)
							fmt++;
					}
					break;
			case ')':
					if (--rep > 0)
						fmt = save;
					break;
			case '[':
					save2 = bp + 1;
					while (*fmt && arg > 0) {
						if (*fmt++ == '%')
							switch (*fmt++) {
						case ';':
								arg--;
								break;
						case ':':
								goto sel;
						case ']':
								bp = save2;
								goto sel;
							}
					}
sel:
					break;
			case ']':
					bp = save2;
					break;
			case ':':
			case ';':
					while (*fmt && (*fmt++ != '%' || *fmt != ']'))
						;
					if (*fmt)
						fmt++;
					bp = save2;
					break;
			case 'g':
					bp = argp + num;
					break;
			case '&':
					arg &= width;
					continue;
			case '*':
					if (num == 0) {
						num = width = arg;
						bp++;
						arg = *bp;
						c = *fmt++;
						goto sw;
					}
					arg *= width;
					continue;
			case '-':
					arg -= width;
					continue;
			case '^':
					arg ^= width;
					continue;
			case '/':
					arg /= width;
					continue;
			case '#':
					arg %= width;
					continue;
			case '|':
					arg |= width;
					continue;
			case '~':
					arg = ~arg;
					continue;
			case '\\':
					arg = (UWORD) arg / (UWORD) width;
					continue;
			case '=':
					arg = num;
					continue;
			case 'z':
					c = 0;
					goto fill;
			case 0:
					fmt--;
					c = '%';
			default:
fill:
					while (--width >= 0)
						(*addchar)(c);
					break;
				}
done:
				break;
			}
		} else
			(*addchar)(c);
	}
}
#endif
