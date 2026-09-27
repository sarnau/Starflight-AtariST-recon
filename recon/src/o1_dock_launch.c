/*
 * o1_dock_launch.c - docking and launch of the starport: the bay doors, the pre-launch messages, the launch.
 *
 * Original: O01.OVL hunk 3, O1:0xE4E4..0xE8F0 (1036 bytes, eleven functions).  Worker w17.  Compiled with +S: the strings are
 * in the data hunk (D:5D6F..D:5E44), pooled per source file in order of use.  The tile group 3 holds the door tiles
 * (tile file "launch", resource 0x42); Tdim(x, y, 3, n) draws the door tile n at column x.
 *
 *   O1:0E4E4  dockanim     Closing Docking Bay Doors: the doors slide together over a star field   (Ghidra: dock_docking_anim)
 *   O1:0E5E0  doorsopen    the doors slide apart in front of the streak background                 (dock_fn_e5e0_o1)
 *   O1:0E6A4  streakview   the streak view rectangle (from the main area) and the first streaks    (gfx_fn_e6a4_o1)
 *   O1:0E73E   streakview2 the same, after shrinking the rectangle (dead: the call recomputes it)   (gfx_fn_e73e_o1)
 *   O1:0E792  doorsclosed  draw both closed doors                                                     (dock_draw_doors_closed)
 *   O1:0E7CE  prelaunch    "Pre-Launch procedures complete." "Standing by to initiate launch."        (dock_prelaunch_done)
 *   O1:0E812  launchdoors  Opening Docking Bay Doors, Commencing Launch Sequence, Leaving Starport   (dock_open_doors_launch)
 *   O1:0E874  nop2         empty                                                                        (dock_nop)
 *   O1:0E87C  dock_launch  the launch sequence; with the flag it runs the security check first (D:AD22 = check failed)
 *                                                                                                       (dock_launch)
 */
#include "sf.h"

extern WORD warpspread, warplimit, warprange, wleft, wright, wtop, wbot, wcx, wcy;
extern BYTE enc_visible;		/* D:AD22 */

extern VOID TLoad(), TPallette(), Tdim(), Tnoclip(), Tfree(), scalexy(), msgprintf(), fxfuel(), setshow(), scrcopy(), scrflip();
extern VOID scrnoclip(), fillmain(), starfield(), sndfrq(), sndoff(), idle_tick(), delay_ticks(), dlgmouse(), vidclear();
extern VOID streakinitb(), streakstep(), pulses(), warpfx();
extern LONG timrd();
extern WORD rnd();
extern BYTE seccheck();
extern VOID streakview2(), doorsclosed();

VOID dockanim()
{
	LONG t;
	WORD i;

	TLoad(0x42, "launch", 3);
	streakview2();
	fxfuel();
	msgprintf("Closing Docking Bay Doors\n");
	setshow(0);
	scrcopy();
	fillmain(0);
	starfield(rnd());
	scrflip();
	scrcopy();
	scrflip();
	sndfrq(0, 0xc90, 0x7f);
	TPallette(3, 0, 0);
	vidclear();
	t = timrd();
	i = 30;
	do {
		Tdim(0x1f64 - i, 0x1f44, 3, 1);
		Tdim(i + 0x1f64, 0x1f44, 3, 2);
		t += 14;
		while (t > timrd())
			idle_tick();
		scrflip();
	} while (--i >= 0);
	scrcopy();
	setshow(-1);
	Tnoclip();
	sndoff();
	Tfree(3);
}

VOID doorsopen()
{
	LONG t;
	WORD i, j;

	setshow(0);
	scrcopy();
	vidclear();
	t = timrd();
	i = 1;
	do {
		fillmain(0);
		for (j = 0; j <= 0x58; j += 4)
			streakstep(j, wcx, wcy, 0);
		Tdim(0x1f64 - i, 0x1f44, 3, 1);
		Tdim(i + 0x1f64, 0x1f44, 3, 2);
		t += 14;
		while (t > timrd())
			idle_tick();
		scrflip();
	} while (++i <= 0x1e);
	scrnoclip();
	setshow(-1);
}

VOID streakview()
{
	WORD i;

	scalexy(0x1f46, 0x1f44, &wtop, &wleft);
	scalexy(0x1f82, 0x1f8c, &wbot, &wright);
	scalexy(0x1f64, 0x1f8c, &wcy, &wright);
	wcx = (wleft + wright) >> 1;
	warprange = (wbot - wcy) * 0x43;
	warplimit = (wbot - wcy) * 3;
	warpspread = warprange >> 1;
	for (i = 0; i <= 0x58; i += 4)
		streakinitb(i);
}

VOID streakview2()
{
	scalexy(0x1f46, 0x1f44, &wtop, &wleft);
	scalexy(0x1f82, 0x1f8c, &wbot, &wright);
	scalexy(0x1f64, 0x1f8c, &wcy, &wright);
	wright--;
	wbot--;
	streakview();
}

VOID doorsclosed()
{
	vidclear();
	Tdim(0x1f64, 0x1f44, 3, 1);
	Tdim(0x1f64, 0x1f44, 3, 2);
	Tnoclip();
}

VOID prelaunch()
{
	streakview2();
	setshow(0);
	scrcopy();
	doorsclosed();
	TPallette(3, 0, -1, 0);
	setshow(-1);
	msgprintf("Pre-Launch procedures complete.\n");
	msgprintf("Standing by to initiate launch.\n");
}

VOID launchdoors()
{
	fxfuel();
	msgprintf("Opening Docking Bay Doors\n");
	sndfrq(0, 0xc90, 0x7f);
	doorsopen();
	sndoff();
	msgprintf("Commencing Launch Sequence\n");
	delay_ticks(7);
	pulses(0x1f64, 0x1f68);
	msgprintf("Leaving Starport...\n");
	scrcopy();
	TPallette(0, 0, -1);
}

VOID nop2()
{
}

VOID dock_launch(check)
WORD check;
{
	TLoad(0x42, "launch", 3);
	if (check) {
		prelaunch();
		dlgmouse();
		if (!seccheck()) {
			dlgmouse();
			enc_visible = -1;
		} else
			enc_visible = 0;
	}
	launchdoors();
	warpfx();
	delay_ticks(10);
	msgprintf("Starport Clear.\n");
	delay_ticks(7);
	msgprintf("Standing By To Leave Orbit.\n");
	Tfree(3);
}
