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

extern VOID TLoad(), TPallette(), Tdraw(), Tnoclip(), Tfree(), scalexy(), tw_printf(), tw_clear(), setshow(), scrcopy(), scrflip();
extern VOID scrfull(), mainview_fill(), land_starfield(), sndfrq(), snd_mute_all(), idle_tick(), kbtime(), mainview_clip();
extern WORD dlghit();
extern VOID streakinitb(), streakstep(), pulses(), warpfx();
extern LONG timrd();
extern WORD rand();
extern BYTE seccheck();
extern VOID streakview2(), doorsclosed();

VOID dockanim()
{
	LONG t;
	WORD i;

	TLoad(0x42, "launch", 3);
	streakview2();
	tw_clear();
	tw_printf("Closing Docking Bay Doors\n");
	setshow(0);
	scrcopy();
	mainview_fill(0);
	land_starfield(rand());
	scrflip();
	scrcopy();
	scrflip();
	sndfrq(0, 0xc90, 0x7f);
	TPallette(3, 0, 0);
	mainview_clip();
	t = timrd();
	i = 30;
	do {
		Tdraw(0x1f64 - i, 0x1f44, 3, 1);
		Tdraw(i + 0x1f64, 0x1f44, 3, 2);
		t += 14;
		while (t > timrd())
			idle_tick();
		scrflip();
	} while (--i >= 0);
	scrcopy();
	setshow(-1);
	Tnoclip();
	snd_mute_all();
	Tfree(3);
}

VOID doorsopen()
{
	LONG t;
	WORD i, j;

	setshow(0);
	scrcopy();
	mainview_clip();
	t = timrd();
	i = 1;
	do {
		mainview_fill(0);
		for (j = 0; j <= 0x58; j += 4)
			streakstep(j, wcx, wcy, 0);
		Tdraw(0x1f64 - i, 0x1f44, 3, 1);
		Tdraw(i + 0x1f64, 0x1f44, 3, 2);
		t += 14;
		while (t > timrd())
			idle_tick();
		scrflip();
	} while (++i <= 0x1e);
	scrfull();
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
	mainview_clip();
	Tdraw(0x1f64, 0x1f44, 3, 1);
	Tdraw(0x1f64, 0x1f44, 3, 2);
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
	tw_printf("Pre-Launch procedures complete.\n");
	tw_printf("Standing by to initiate launch.\n");
}

VOID launchdoors()
{
	tw_clear();
	tw_printf("Opening Docking Bay Doors\n");
	sndfrq(0, 0xc90, 0x7f);
	doorsopen();
	snd_mute_all();
	tw_printf("Commencing Launch Sequence\n");
	kbtime(7);
	pulses(0x1f64, 0x1f68);
	tw_printf("Leaving Starport...\n");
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
		dlghit();
		if (!seccheck()) {
			dlghit();
			enc_visible = -1;
		} else
			enc_visible = 0;
	}
	launchdoors();
	warpfx();
	kbtime(10);
	tw_printf("Starport Clear.\n");
	kbtime(7);
	tw_printf("Standing By To Leave Orbit.\n");
	Tfree(3);
}
