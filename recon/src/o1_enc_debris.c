/*
 * o1_enc_debris.c - salvage from the wrecks of an encounter, and the arena redraw.
 *
 * Original: O01.OVL hunk 3, O1:0x10EC4..0x11348 (1156 bytes, three functions, inline strings; end of the overlay code).
 * Worker w17.
 * The cargo of every wreck (a ship with ar_hp == 0) within 15 units is moved into a temporary hold "neardebr" (200 bytes)
 * which the player can take from; what is left is written back into the wrecks' cargo slots ("restdeb").
 *
 *   O1:10EC4  debristo    load the hold "neardebr" and move the cargo of the near wrecks into it: cash (kind 6) and the three
 *                         cargo slots; true if any wreck had cargo                            (Ghidra: enc_debris_to_cargo)
 *   O1:110E8  debrisfrom  write what is left in the hold back into the wrecks' slots, free the hold  (enc_debris_from_cargo)
 *   O1:112F6  encredraw   redraw the arena: background, ships, effects, beams                          (enc_redraw)
 */
#include "sf.h"
#include "o1_enc.h"

extern LONG debrisbuf;		/* D:A132 */
extern BYTE in_nebula;		/* D:AD36 */

extern LONG memget();
extern VOID memput(), holdinit(), holdsel(), holdmode(), holdadd(), scrcopy(), setshow(), fillmain(), vidclear(), scrnoclip(), scrflip();
extern VOID drawships(), effects(), beams(), holdtake();
extern WORD shipdist(), holdnext();
extern BYTE holdfits();

BYTE debristo()
{
	BYTE i, c, any;

	any = 0;
	debrisbuf = memget(0xc8, "neardebr");
	holdinit(debrisbuf, 0xc8, memget(0, "neardeb2"), 0);
	holdsel(2);
	holdmode(-1);
	for (i = 1; i <= nships; i++) {
		if (arena[i].ar_hp == 0 && shipdist(i) < 15) {
			if (arena[i].ar_cash)
				holdadd(1, 6, arena[i].ar_cash);
			if (c = arena[i].ar_kind[0]) {
				any = -1;
				if (arena[i].ar_qty[0])
					holdadd(1, c, arena[i].ar_qty[0]);
			}
			if (c = arena[i].ar_kind[1]) {
				any = -1;
				if (arena[i].ar_qty[1])
					holdadd(1, c, arena[i].ar_qty[1]);
			}
			if (c = arena[i].ar_kind[2]) {
				any = -1;
				if (arena[i].ar_qty[2])
					holdadd(1, c, arena[i].ar_qty[2]);
			}
		}
	}
	holdmode(0);
	return any;
}

VOID debrisfrom()
{
	BYTE i;
	WORD n;

	holdsel(2);
	for (i = 1; i <= nships; i++) {
		if (arena[i].ar_hp == 0 && shipdist(i) < 15) {
			if (holdfits(1, 6)) {
				arena[i].ar_cash = n = holdnext();
				if (n)
					holdtake();
			} else
				arena[i].ar_cash = 0;
			if (holdfits(1, arena[i].ar_kind[0])) {
				arena[i].ar_qty[0] = n = holdnext();
				if (n)
					holdtake();
			} else
				arena[i].ar_qty[0] = 0;
			if (holdfits(1, arena[i].ar_kind[1])) {
				arena[i].ar_qty[1] = n = holdnext();
				if (n)
					holdtake();
			} else
				arena[i].ar_qty[1] = 0;
			if (holdfits(1, arena[i].ar_kind[2])) {
				arena[i].ar_qty[2] = n = holdnext();
				if (n)
					holdtake();
			} else
				arena[i].ar_qty[2] = 0;
		}
	}
	memput(debrisbuf, "restdeb");
}

VOID encredraw()
{
	scrcopy();
	setshow(0);
	if (in_nebula)
		fillmain(5);
	else
		fillmain(0);
	vidclear();
	drawships();
	effects();
	beams();
	scrnoclip();
	scrflip();
	setshow(-1);
}
