/*
 * sysio.c - c/loop.ago's toolkit: MicroMagic's Amiga file, console and printf routines in an early revision, compiled
 * with Lattice C 3.03 (loop.ago's hunk 8, its data hunk 9 and bss hunk 10; build.py).
 *
 * The same source as the Aztec-compiled toolkit of starflt.ago (src/am_obj_dos.c: am_dos.c, stdio.c, ctype.c, doprnt.c),
 * before the game's revision: in the same order and mostly the same code, but Fcreate / Fopen return the AmigaDOS handle
 * itself (no handle table yet), conyesno answers 1, the classes are range tests, %l prints unsigned, and doprnt takes
 * its function table as a fifth parameter.  int is 32 bits with Lattice.  loop.ago calls only printf; the rest came
 * along with the object.  The names are those of the counterparts (the file has no symbols for this hunk).
 *
 *   0000 Fcreate    open a new file: the handle, or -1              0300 Fopen      an existing file (MODE_OLDFILE)
 *   0024 Fdelete    DeleteFile: 0, or -1                             0324 Fwrite     Write
 *   0044 conyesno   a question; Y / y / Space: 1, N / n / BS / Del: 0  0342 Fseek128   to block blk (of 128 bytes)
 *   00D4 alloc      n bytes (sbrk) unless fewer than 48 would remain  0364 strcpy, 038A strcat, 03BE strlen
 *   010A pchar      printf's character: putchar                      03E2 atoi       counting down
 *   0122 printf     doprnt(fmt, &args, pchar)                        045A conrs      a line from keyget (Backspace edits)
 *   0140 sputc / 0158 sprintf  into a buffer                         04F4 min, 051C max, 0544 abs, 056A strcmp
 *   0186 conprintf  sprintf, then Write to Output()                 05BE Fread      Read
 *   01CE islower, 01F4 isupper, 021A isdigit, 0240 toupper,         05DC Fclose     Close: 0
 *   027A tolower                                                     05F2 puts       through pchar
 *   02B4 putchar    conputc                                          0616 fmtchr     1-based index of ch in s, or 0
 *   02CA conputc    Write(Output(), &c, 1)                           0646 putnum, 06E8 putlnum   a number, recursively
 *   02EC exit       _exit                                            078A doprnt     the formatter
 *
 * Compiled with LC2 -v (no stack checks).  Lattice orders a switch's table in reverse of the case labels and keeps a
 * function's last value in d0 when it ends without a return (Fcreate, Fopen); "%r" is one array for both of its users.
 */
#define MODE_OLDFILE	1005L
#define MODE_NEWFILE	1006L
#define MEMF_PUBLIC	1L
#define MEMF_LARGEST	0x20000L

extern long Open(), Read(), Write(), Output(), Seek(), DeleteFile(), AvailMem();
extern char *sbrk();
int pchar(), sputc();
static char *sbp;
char rfmt[] = "%r";
char islower(), isupper(), isdigit();

long Fcreate(name)
char *name;
{
	long fh;

	return ((fh = Open(name, MODE_NEWFILE)) ? fh : -1);
}

int Fdelete(name)
char *name;
{
	if (!DeleteFile(name))
		return (-1);
	return (0);
}

int conyesno(fmt, args)
char *fmt;
int args;
{
	printf(rfmt, fmt, &args);
	for (;;)
		switch (keyget()) {
		case 'Y':
		case 'y':
		case ' ':
			printf("Yes\n");
			return (1);
		case 'N':
		case 'n':
		case 8:
		case 0x7f:
			printf("No\n");
			return (0);
		}
}

char *alloc(n)
long n;
{
	if (AvailMem(MEMF_LARGEST | MEMF_PUBLIC) < n + 48)
		return (0);
	return (sbrk(n));
}

pchar(c)
char c;
{
	putchar(c);
}

printf(fmt, args)
char *fmt;
int args;
{
	doprnt(fmt, &args, pchar, 0L);
}

sputc(c)
char c;
{
	*sbp++ = c;
}

sprintf(buf, fmt, args)
char *buf, *fmt;
int args;
{
	sbp = buf;
	doprnt(fmt, &args, sputc, 0L);
	*sbp = 0;
}

conprintf(fmt, args)
char *fmt;
int args;
{
	char buf[256];

	sprintf(buf, rfmt, fmt, &args);
	Write(Output(), buf, (long) strlen(buf));
}

char islower(c)
register char c;
{
	return (c >= 'a' && c <= 'z');
}

char isupper(c)
register char c;
{
	return (c >= 'A' && c <= 'Z');
}

char isdigit(c)
register char c;
{
	return (c >= '0' && c <= '9');
}

char toupper(c)
register char c;
{
	if (islower(c))
		return (c - 'a' + 'A');
	return (c);
}

char tolower(c)
register char c;
{
	if (isupper(c))
		return (c - 'A' + 'a');
	return (c);
}

putchar(c)
char c;
{
	conputc(c);
}

conputc(c)
char c;
{
	Write(Output(), &c, 1L);
}

exit(code)
int code;
{
	_exit(code);
}

long Fopen(name, mode)
char *name;
int mode;
{
	long fh;

	return ((fh = Open(name, MODE_OLDFILE)) ? fh : -1);
}

long Fwrite(fh, buf, n)
long fh;
char *buf;
long n;
{
	return (Write(fh, buf, n));
}

long Fseek128(fh, blk)
long fh, blk;
{
	return (Seek(fh, blk << 7, -1L));
}

strcpy(d, s)
register char *d, *s;
{
	while (*d++ = *s++)
		;
}

strcat(d, s)
char *d, *s;
{
	while (*d)
		d++;
	while (*s)
		*d++ = *s++;
	*d = 0;
}

strlen(s)
register char *s;
{
	register int n;

	n = 0;
	while (*s++)
		n++;
	return (n);
}

atoi(s)
char *s;
{
	char neg;
	long n;

	n = 0;
	if (*s == '-') {
		neg = 1;
		s++;
	} else
		neg = 0;
	while (isdigit(*s))
		n = n * 10 - (*s++ - '0');
	return (neg ? n : -n);
}

conrs(s, maxlen)
char *s;
int maxlen;
{
	int n;
	char *p;
	char c;

	p = s;
	n = 0;
	for (;;) {
		c = keyget();
		if (c == 8) {
			if (p > s) {
				p--;
				n--;
				putchar(8);
				putchar(' ');
				putchar(8);
			}
		} else if (c == '\r' || c == '\n') {
			*p = 0;
			return;
		} else if (n < maxlen - 1) {
			putchar(c);
			*p++ = c;
			n++;
		}
	}
}

min(a, b)
register int a, b;
{
	if (a <= b)
		return (a);
	return (b);
}

max(a, b)
register int a, b;
{
	if (a >= b)
		return (a);
	return (b);
}

abs(a)
register int a;
{
	if (a < 0)
		return (-a);
	return (a);
}

strcmp(a, b)
char *a, *b;
{
	while (*a == *b && *a) {
		a++;
		b++;
	}
	if (*a < *b)
		return (-1);
	if (*a > *b)
		return (1);
	return (0);
}

long Fread(fh, buf, n)
long fh;
char *buf;
long n;
{
	return (Read(fh, buf, n));
}

Fclose(fh)
long fh;
{
	Close(fh);
	return (0);
}

puts(s)
char *s;
{
	while (*s)
		pchar(*s++);
}

fmtchr(s, ch)
char *s;
char ch;
{
	int i;

	i = 0;
	while (*s) {
		i++;
		if (*s++ == ch)
			return (i);
	}
	return (0);
}

putnum(value, width, zeropad, base, addchar)
unsigned value;
int width;
char zeropad;
unsigned base;
int (*addchar)();
{
	if (value >= base)
		putnum(value / base, width - 1, zeropad, base, addchar);
	else
		while (--width > 0)
			(*addchar)(zeropad ? '0' : ' ');
	value %= base;
	(*addchar)(value + (value > 9 ? '7' : '0'));
}

putlnum(value, width, zeropad, base, addchar)
unsigned long value;
int width;
char zeropad;
unsigned base;
int (*addchar)();
{
	if (value >= base)
		putlnum(value / base, width - 1, zeropad, base, addchar);
	else
		while (--width > 0)
			(*addchar)(zeropad ? '0' : ' ');
	base = value % base;
	(*addchar)(base + (base > 9 ? '7' : '0'));
}

doprnt(fmt, argp, addchar, parsetab, functab)
char *fmt;
int *argp;
int (*addchar)();
char *parsetab;
int (*functab)();
{
	char *s;
	char *save;
	int n;
	int *bp;
	int width;
	int arg;
	int rep;
	int *save2;
	char zeropad;
	long *lp;
	char **sp;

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
					width = width * 10 + *fmt++ - '0';
			}
			if (parsetab && (n = fmtchr(parsetab, tolower(*fmt)))) {
				fmt++;
				(**(&functab + n - 1))(arg, width, addchar, &bp, &fmt);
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
				sp = (char **) bp;
				s = *sp++;
				bp = (int *) sp;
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
				lp = (long *) bp;
				putlnum(*lp++, width, zeropad, 10, addchar);
				bp = (int *) lp;
				break;
			case 'r':
				sp = (char **) bp;
				s = *sp++;
				doprnt(s, *sp++, addchar, parsetab, functab);
				bp = (int *) sp;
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
			case ';':
			case ':':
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
				arg = (unsigned) arg / (unsigned) width;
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
