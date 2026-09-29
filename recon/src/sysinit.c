/*
 * sysinit.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: sysinit, kbwait, rand, txtprnt.
 */
#include "sf.h"
#include "gfx.h"
#include "snd.h"
#include "sndfrq.h"
#include "txt.h"
#include "sys.h"
#include "coords.h"
#include "colours.h"

/*
 * sysinit: start-up and shutdown of the ST toolkit subsystems.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11582..0x115E6 (100 bytes, two functions).  In Omega these two live at the end of
 * savechg.c (with the selector helpers); Starflight's toolkit has no selector, so the module is just the pair.
 *
 *   C:11582  sysinit  start every subsystem              (Ghidra: init_sysinit)
 *   C:115C6  systerm  shut them down in reverse order    (Ghidra: init_systerm)
 *
 * sysinit(argc, argv): vidinit(argc,argv) [C:18BE8], sndinit(argc,argv) [C:12642], mouinit(argc,argv) [C:17F0E],
 * timinit, kbd_init, rndinit, txtcolr(-1).  Both sndinit and mouinit take the same (argc, argv) pair as vidinit.
 */
VOID vidinit(), sndinit(), mouinit(), timinit(), kbd_init(), rndinit(), txtcolr();
VOID kbd_term(), rndterm(), timterm(), mouexit(), sndterm(), scrquit();

VOID sysinit(argc, argv)
WORD argc;
BYTE **argv;
{
	vidinit(argc, argv);
	sndinit(argc, argv);
	mouinit(argc, argv);
	timinit();
	kbd_init();
	rndinit();
	txtcolr(TX_NORMAL);
}

VOID systerm()
{
	kbd_term();
	rndterm();
	timterm();
	mouexit();
	sndterm();
	scrquit();
}

/*
 * kbwait: the keyboard/mouse/joystick wait layer of the ST toolkit.
 *
 * Original: STARFLT.AGO hunk 0, C:0x115E6..0x116E0 (250 bytes, five functions).  The same module exists in Omega
 * (kbwait.c there); the ST toolkit is MicroMagic's, shared by both games.
 *
 *   C:115E6  kbchk     is a key, a click or the joystick waiting        (Ghidra: ui_input_pending)
 *   C:1160E  abtwait   throw away every pending key and click           (ui_flush_input)
 *   C:11642  kbwait    clear, wait for a stroke while idling, clear     (ui_wait_key)
 *   C:1165A  kbtime    wait n*7 ticks or for a stroke                   (ui_wait_ticks_or_key)
 *   C:116A8  ticwait   wait n*7 ticks, then clear                       (ui_wait_ticks)
 */
BYTE mouchk(), joychk();

BYTE kbchk()
{
	return (kbstat() || mouchk() || joychk());
}

VOID abtwait()
{
	WORD y, x;

	while (kbstat())
		kbget();
	while (getmous(7, &y, &x))
		;
	joychk();
}

VOID kbwait()
{
	abtwait();
	while (!kbchk())
		idle_tick();
	abtwait();
}

VOID kbtime(n)
WORD n;
{
	LONG t;

	n *= 7;
	t = timrd();
	while (!kbchk() && (!n || t + n > timrd())) {
		if (sndbusy())
			idle_tick();
	}
}

VOID ticwait(n)
WORD n;
{
	LONG t;

	t = timrd() + n * 7;
	while (timrd() < t) {
		if (sndbusy())
			idle_tick();
	}
	abtwait();
}

/*
 * rand: the refusal tone, compass headings and the random numbers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x116E0..0x11878.  Same module as Omega's rand.c (MicroMagic ST toolkit).
 *
 *   C:116E0  bonk      refusal tone                                    (Ghidra: ui_beep)
 *   C:11748  dirto     eight-way heading from (y,x) to (ty,tx)         (lib_direction8)
 *   C:117C2  rndinit   seed from XBIOS Random()                        (lib_rndinit)
 *   C:117D2  rndterm   empty
 *   C:117DA  rand      0..n-1                                          (lib_rand)
 *   C:11836  clrscrn   fill the screen with one colour                 (gfx_clear_screen)
 *   C:1185E  txtfgbg   text colour from foreground/background          (txt_fgbg)
 */
LONG Random();

extern WORD txtclr;
extern WORD txtx;
extern WORD txty;

VOID bonk()
{
	LONG t;

	t = timrd();
	sndclik(0);
	sndfrq(SV_C, NOTE_E5, SND_FULL);
	while (timrd() < t + 5)
		idle_tick();
	sndfrq(SV_C, 0, SND_OFF);
	while (timrd() < t + 6)
		idle_tick();
	sndclik((BYTE) -1);
}

WORD dirto(y, x, ty, tx)
WORD y, x, ty, tx;
{
	if (ty < y) {
		if (tx < x)
			return HEAD_NW;
		if (tx > x)
			return HEAD_NE;
		return HEAD_N;
	}
	if (ty > y) {
		if (tx < x)
			return HEAD_SW;
		if (tx > x)
			return HEAD_SE;
		return HEAD_S;
	}
	if (tx < x)
		return HEAD_W;
	if (tx > x)
		return HEAD_E;
	return -1;
}

VOID rndinit()
{
	rseed = Random();
}

VOID rndterm()
{
}

WORD rand(n)
WORD n;
{
	LONG lim;

	if (n <= 1)
		return 0;
	lim = 0x3fffffffL + n;
	lim = lim / n;
	rseed = rseed * 27941 + 1;
	return (rseed & 0x3fffffffL) / lim;
}

VOID clrscrn(colour)
BYTE colour;
{
	fillrec(0, 0, scrhigh(), scrwide(), colour);
}

VOID txtfgbg(fg, bg)
WORD fg, bg;
{
	txtclr = (bg << 4) + fg;
	txtgray = 0;
}

/*
 * txtprnt: text drawn into the page through doprnt.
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
 * The globals txtclr, txtx, txty (words) are defined in sysinit.c's data, txtgray (byte) elsewhere
 * (D:9340, 933E, 933C, 9342); they are only referenced here.  The colour word is foreground + (background << 4).
 * Error paints the bottom strip (fillrec 3998,2000..4000,4000 white), prints "Error: ..." inverse, rings the bell,
 * waits for a key; if that key is 'q' it calls systerm and Pterm(1); otherwise it clears the strip and restores the
 * page shown (setshow).  The saved scrback() value is a BYTE (move.b d0,-1(a5)).
 * The switch in txtcolr compiles to the sub.l/subq.l chain (Aztec has no jump table for switch).
 */

WORD drwchar();

VOID txtcolr(c)
WORD c;
{
	switch (c) {
	case TX_NORMAL:
		txtclr = INK(CLR_WHITE, CLR_BLACK);
		txtgray = 0;
		break;
	case TX_INVERSE:
		txtclr = INK(CLR_BLACK, CLR_WHITE);
		txtgray = 0;
		break;
	case TX_GREY:
		txtclr = INK(CLR_WHITE, CLR_BLACK);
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

	back = scrback();
	setshow(-1);
	fillrec(CELL_FAR(-2), CELL(0), CELL_FAR(0), CELL_FAR(0), CLR_WHITE);
	txtcolr(TX_INVERSE);
	txtpos(CELL_FAR(-2), CELL(0));
	txtprnt("Error: %r", fmt, &args);
	Bell();
	abtwait();
	while (!kbchk())
		;
	if (kbd_stat()) {
		if (keyget() == 'q') {
			systerm();
			Pterm(1);
		}
	}
	abtwait();
	txtcolr(TX_NORMAL);
	fillrec(CELL_FAR(-2), CELL(0), CELL_FAR(0), CELL_FAR(0), CLR_BLACK);
	setshow(back);
}
