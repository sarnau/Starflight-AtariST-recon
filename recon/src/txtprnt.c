/*
 * txtprnt.c - text drawn into the page through doprnt.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11878..0x11A96 (542 bytes, nine functions, inline strings "vka", "%r", "Error: %r").
 * Omega's txtprnt.c plus its prntat.c (there sndinit is the third function of prntat.c; Starflight keeps it at C:12642).
 * ONE module: prntat's call to txtprnt is a bsr.b (the assembler shortens jsr to a same-module target within 127 bytes;
 * Error's and fmtclr's calls to the more distant txtcolr/txtpos/txtprnt stay jsr).
 *
 *   C:11878  txtcolr   text colour: -1 normal, -2 inverse, -3 half-tone, else literal   (Ghidra: txt_colr)
 *   C:118CC  txtpos    set the text pen from a logical position                         (txt_pos)
 *   C:118EC  fmtrow    %Nv: move the pen to logical row N                               (txt_fmt_row)
 *   C:1190C  fmtcol    %Nk: move the pen to logical column N                           (txt_fmt_col)
 *   C:1192C  fmtclr    %Na: set colour N                                                (txt_fmt_clr)
 *   C:1193E  txtputc   character sink: drwchar at the pen, advance the pen              (txt_putc)
 *   C:1196E  txtprnt   doprnt to the screen with the parse table "vka" and the three handlers   (txt_prnt)
 *   C:1199E  prntat    printf at logical (y,x) in a colour, via txtprnt("%r", fmt, &args)       (txt_print_at)
 *   C:119D0  Error     the error strip: print, beep, wait for a key; 'q' quits                  (lib_error)
 *
 * "vka" is the doprnt parse table: the letters v, k and a select the entries of the handler list pushed after it.
 * The globals txtclr, txtx, txty (words) are defined in rand.c's data, txtgray (byte) elsewhere
 * (D:9340, 933E, 933C, 9342); they are only referenced here.  The colour word is foreground + (background << 4).
 * Error paints the bottom strip (fillrec 0xF9E,0x7D0..0xFA0,0xFA0 white), prints "Error: ..." inverse, rings the bell,
 * waits for a key; if that key is 'q' it calls systerm and Pterm(1); otherwise it clears the strip and restores the
 * page shown (setshow).  The saved getshow() value is a BYTE (move.b d0,-1(a5)).
 * The switch in txtcolr compiles to the sub.l/subq.l chain (Aztec has no jump table for switch).
 */
#include "sf.h"

extern WORD txtclr, txtx, txty;
extern BYTE txtgray;

WORD drwchar(), keyget();
BYTE getshow(), kbchk(), kbd_stat();
VOID scalexy(), doprnt(), setshow(), fillrec(), bell(), abtwait(), systerm(), Pterm_exit();

VOID txtcolr(c)
WORD c;
{
	switch (c) {
	case -1:
		txtclr = 1;
		txtgray = 0;
		break;
	case -2:
		txtclr = 16;
		txtgray = 0;
		break;
	case -3:
		txtclr = 1;
		txtgray = -1;
		break;
	default:
		txtclr = c;
		txtgray = 0;
		break;
	}
}

VOID txtpos(y, x)
WORD y, x;
{
	scalexy(y, x, &txty, &txtx);
}

VOID fmtrow(arg, width)
WORD arg, width;
{
	scalexy(width, arg, &txty, &arg);
}

VOID fmtcol(arg, width)
WORD arg, width;
{
	scalexy(arg, width, &arg, &txtx);
}

VOID fmtclr(arg, width)
WORD arg, width;
{
	txtcolr(width);
}

VOID txtputc(c)
BYTE c;
{
	txtx += drwchar(txty, txtx, c, txtclr, txtgray);
}

VOID txtprnt(fmt)
BYTE *fmt;
{
	doprnt(fmt, &fmt + 1, txtputc, "vka", fmtrow, fmtcol, fmtclr);
}

VOID prntat(y, x, colour, fmt, args)
WORD y, x, colour;
BYTE *fmt;
WORD args;
{
	txtcolr(colour);
	txtpos(y, x);
	txtprnt("%r", fmt, &args);
}

VOID Error(fmt, args)
BYTE *fmt;
WORD args;
{
	BYTE back;

	back = getshow();
	setshow(-1);
	fillrec(0xf9e, 0x7d0, 0xfa0, 0xfa0, 1);
	txtcolr(-2);
	txtpos(0xf9e, 0x7d0);
	txtprnt("Error: %r", fmt, &args);
	bell();
	abtwait();
	while (!kbchk())
		;
	if (kbd_stat()) {
		if (keyget() == 'q') {
			systerm();
			Pterm_exit(1);
		}
	}
	abtwait();
	txtcolr(-1);
	fillrec(0xf9e, 0x7d0, 0xfa0, 0xfa0, 0);
	setshow(back);
}
