/*
 * LOADAGO.C - AUTO/LOADAGO.PRG: loads the AmigaDOS hunk file STARFLT.AGO on bare TOS and starts it.
 *
 * Original: STARFLIG.HT/AUTO/LOADAGO.PRG, text 0x74..0x5AE (the start-up crunts1.s before it, initar.s after it).
 * Built with Alcyon C, the Atari Developer's Kit compiler, like Omega's AUTO/COMMAND.PRG, whose start-up and first
 * functions it shares.  The file has no symbol table, so every name here is ours.
 *
 * What it does (see docs/architecture.md "Starting the game"):
 *   main       prints "Loading...", clears memvalid ($420) so that a reset cold-boots, loads and starts STARFLT.AGO,
 *              and if the game ever returns, asks for a reboot and hangs.
 *   loadago    reads the hunk header, allocates the three hunks, reads the code and data hunks and relocates them,
 *              copies the HUNK_OVERLAY table, allocates the overlay buffer from the private trailer, fills in the
 *              table the overlay manager uses, and calls the code hunk's first byte:
 *              entry(WORD fh, LONG *hunktab, LONG freemem, LONG basepage).
 *   alloc      a bump allocator from the end of the loader's BSS: the game owns all memory above the loader.
 *
 * Status: byte-identical (build.py).  Five code-generation choices needed c168 flags of their own, added to the Omega
 * toolchain for this file (see build.py): a pushed (LONG) word widened with ext.l, not movea.w, in xread (-@itlext);
 * a long subscript indexing with Dn.l in reloc (-@longsub); *p += hunk loaded, added and stored back through one a0
 * (-@eqopadl); in *p++ = fh the ext.l after the pointer (-@extlast) and in *p++ = ovltab the address built in d0 by
 * lea (-@leapinc).  The two zero bytes at the end of the data section are link68's: it pads the data segment to a
 * longword, as it does the text.
 */
#include "portab.h"
#include "osbind.h"

/* the release (recon/include/sf.h SF_USA): build.py --usa compiles this file with SF_USA 1 for the USA release, whose
   STARFLT.AGO keeps its overlays inline (no trailer) and which leaves the file open for the game to read them from */
#ifndef SF_USA
#define SF_USA 0
#endif

EXTERN LONG _PSPVal;			/* basepage, set by crunts1.s */
EXTERN LONG _endgbl;			/* end of BSS, set by crunts1.s */

#define HUNK_END	0x3f2
#define HUNK_OVERLAY	0x3f5
#define TRAILER		0xabcdef67L	/* the ST build's trailer after the overlay table: the overlay buffer's size */

/* the AmigaDOS hunk header of STARFLT.AGO (HUNK_HEADER, no resident library names, 3 hunks 0..2) */
struct ahdr {
	LONG h_type;			/* 0x3f3 HUNK_HEADER */
	LONG h_names;			/* 0: no resident libraries */
	LONG h_count;			/* 3 */
	LONG h_first;			/* 0 */
	LONG h_last;			/* 2 */
	LONG h_size[3];			/* the hunks' sizes in longs */
};

LONG hunktab[8];			/* the hunks' addresses: 0 code, 1 data, 2 (the file handle's slot), 3..7 the overlay
					   buffer.  The game's overlay manager reads it (code hunk +16). */
LONG ovltab[21];			/* the HUNK_OVERLAY table (13 longs used), code hunk +12 */
struct ahdr hdr;

LONG freeptr = 0;			/* alloc's next free byte; 0 until the first call */

LONG EndExt()
{
	return (_endgbl);
}

VOID _main()
{
	main();
}

VOID doset()
{
	long *p;

	p = (long *)0x420;		/* memvalid: 0 makes the next reset a cold boot */
	*p = 0L;
}

LONG alloc(n)
LONG n;
{
	LONG p;

	if (freeptr == 0)		/* a comparison, not !freeptr: under c168 -v a bare condition is loaded into d0
					   (move.l _freeptr,d0 / bne), a comparison with 0 stays tst.l _freeptr as at 0xaa */
		freeptr = EndExt();
	p = freeptr;
	freeptr += n;
	return (p);
}

WORD xopen(name, mode)
BYTE *name;
WORD mode;
{
	return (gemdos(0x3d, name, mode));
}

VOID xclose(fh)
WORD fh;
{
	gemdos(0x3e, fh);
}

WORD xread(fh, buf, n)
WORD fh;
BYTE *buf;
WORD n;
{
	return (gemdos(0x3f, fh, (LONG)n, buf));
}

LONG xlread(fh, buf, n)
WORD fh;
BYTE *buf;
LONG n;
{
	return (gemdos(0x3f, fh, n, buf));
}

LONG xseek(fh, off, mode)		/* never called */
WORD fh;
LONG off;
WORD mode;
{
	return (gemdos(0x42, off, fh, mode));
}

/* the relocation blocks after a hunk (HUNK_RELOC32: count, target hunk, offsets; a count of 0 ends), then HUNK_END */
VOID reloc(fh, base)
WORD fh;
LONG base;
{
	LONG n, hunk, off, type;
	LONG *p;

	xread(fh, &type, 4);
	if (type == HUNK_END) {		/* the braces make bne over a bra.w to the exit (0x196), as in Omega's cmd code; */
		return;			/* without them the test is a single beq */
	}
	xread(fh, &n, 4);
	while (n) {			/* a bare condition: move.l -4(a6),d0 / bne at 0x226 (c168 -v) */
		xread(fh, &hunk, 4);
		hunk = hunktab[hunk];
		while (--n >= 0) {
			xread(fh, &off, 4);
			p = base + off;
			*p += hunk;	/* movea.l / move.l (a0),d0 / add.l hunk,d0 / move.l d0,(a0) (-@eqopadl) */
		}
		xread(fh, &n, 4);
	}
	xread(fh, &type, 4);
}

VOID loadago(name)
BYTE *name;
{
	LONG v;
	LONG *p;
	WORD fh, i;
	LONG (*entry)();

	if ((fh = xopen(name, 0)) < 0) {	/* braces: bge over a bra.w to the exit (0x25c), like reloc's */
		return;
	}
	xread(fh, &hdr, 0x20);
	for (i = 0; i < 3; i++)
		hunktab[i] = alloc(hdr.h_size[i] << 2);
	xread(fh, &v, 4);			/* HUNK_CODE */
	xread(fh, &v, 4);			/* its size in longs */
	v <<= 2;
	xlread(fh, hunktab[0], v);
	reloc(fh, hunktab[0]);
	xread(fh, &v, 4);			/* HUNK_DATA */
	xread(fh, &v, 4);
	v <<= 2;
	xlread(fh, hunktab[1], v);
	reloc(fh, hunktab[1]);
	xread(fh, &v, 4);			/* HUNK_BSS, its size, HUNK_END */
	xread(fh, &v, 4);
	xread(fh, &v, 4);
#if !SF_USA
	v = 0;
#endif
	if (xread(fh, &v, 4) == 4 && v == HUNK_OVERLAY) {
		xread(fh, &v, 4);
		v++;
		xread(fh, ovltab, (WORD)(v << 2));
		p = hunktab[0];
		p += 2;
		*p++ = fh;
		*p++ = ovltab;
		*p++ = hunktab;
#if SF_USA
		hunktab[3] = alloc(0x11c00L);
#else
		xread(fh, &v, 4);
		if (v == TRAILER) {
			xread(fh, &v, 4);
			hunktab[3] = alloc(v);
			xclose(fh);
			fh = -1;
			p = hunktab[0];
			p += 2;
			*p++ = fh;
		} else
			hunktab[3] = alloc(0x11c00L);
#endif
		for (i = 4; i < 8; i++)
			hunktab[i] = hunktab[3];
	}
	entry = hunktab[0];
	(*entry)(fh, hunktab, alloc(0L), _PSPVal);
#if SF_USA
	xclose(fh);
#else
	if (fh >= 0)
		xclose(fh);
#endif
}

VOID print(s)
BYTE *s;
{
	gemdos(9, s);				/* Cconws */
}

VOID main()
{
	print("Loading...\r\n");
	Supexec(doset);
	loadago("STARFLT.AGO");
	print("\033H\033JPlease re-boot your system.");
	while ((BYTE)-1)
		;
	Pterm(0);
}
