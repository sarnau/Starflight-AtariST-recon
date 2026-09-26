/*
 * o0_dock.c - the Docking Bay of the Starport: the refusal message and the launch sequence.
 * O0:0x14D0..0x17C2 (754 bytes, two functions; strings and the two name tables are in the data hunk: +s).
 *
 *   O0:14D0  dock_report_requirement   "Report to <building> <reason>."  (waits for a click)   (Ghidra: dock_report_requirement)
 *   O0:157C  dock_docking_bay_screen   launch checks: no pending evaluation, no pending fine or award, every crew post
 *                                      filled, a ship name, engines, Endurium fuel in the hold; then the launch animation
 *                                      (doors opening, engine noise) and the dissolve to space; returns 10 (launch), or 8 with
 *                                      the refusal shown                                        (dock_docking_bay_screen)
 *
 * dockbldg[] (D:40A2) and dockwhy[] (D:40F2) are the building and reason strings the refusals pick from.
 */
#include "sf.h"
#include "w13_gs.h"

extern BYTE in_nebula;			/* D:AD36 (GS+0xB6A): cleared on launch */

BYTE *dockbldg[] = {
	"Operations", "Crew Assignment.", "Ship Configuration", "Trade Depot", ""
};
BYTE *dockwhy[] = {
	"for evaluation", "", "to christen ship", "to purchase engines", "to purchase fuel", ""
};

VOID screen_title(), prntat(), palette_reset(), kbwait(), msgclose(), msgopen(), setshow(), Tdraw(), Tblit(), msg();
VOID scrflip(), scrcopy(), kbtime(), mourest(), moudraw(), scrdiss(), sndfrq();
WORD strlen(), rand(), cargo_hold_amount();
LONG timrd(), stamp_get();
BYTE *game_state_ptr();

VOID dock_report_requirement(building, reason)
WORD building, reason;
{
	screen_title("Docking Bay");
	prntat(0x2ecc, 0x2ecc - strlen(dockbldg[building]) * 2, -2, "Report to %s", dockbldg[building]);
	if (reason != 1)
		prntat(0x2ed4, 0x2ede - strlen(dockwhy[reason]) * 2, -2, "%s.", dockwhy[reason]);
	palette_reset();
	kbwait();
	msgclose();
}

WORD dock_docking_bay_screen()
{
	LONG t;
	WORD w, ws;
	struct evalrec *rec;

	rec = (struct evalrec *) game_state_ptr(GS_EVAL);
	if (rec->er_x > 0 || gs_tvlost || stamp_get() || gs_sunstable) {
		dock_report_requirement(0, 0);
		return 8;
	}
	w = GS_POSTS;
	do {
		if (*(WORD *) &gsdata[w] < 0) {
			dock_report_requirement(1, 1);
			return 8;
		}
		w += 2;
	} while (w < 0x256);
	if (*game_state_ptr(GS_SHIPNAME) == 0) {
		dock_report_requirement(2, 2);
		return 8;
	}
	if (gs_engine == 0) {
		dock_report_requirement(2, 3);
		return 8;
	}
	if (cargo_hold_amount(1, 6) == 0) {
		dock_report_requirement(3, 4);
		return 8;
	}
	msgopen(0x1f40, 0);
	setshow(0);
	Tdraw(0x1f40, 0x1f40, 1, 0x1e);
	Tblit(0x2ee8, 0x2ee0, 1, 0x1f, 2);
	msg("Docking Bay");
	scrflip();
	kbtime(10);
	Tdraw(0x1f40, 0x1f40, 1, 0x1e);
	Tdraw(0x1f74, 0x1f78, 1, 0x3d);
	Tblit(0x2ee8, 0x2ee0, 1, 0x1f, 2);
	msg("Docking Bay");
	scrflip();
	scrcopy();
	Tdraw(0x1f40, 0x1f40, 1, 0x1e);
	Tdraw(0x1f74, 0x1f78, 1, 0x3d);
	mourest();
	msg("Docking Bay");
	w = 0x90;
	ws = 0;
	t = timrd();
	while ((LONG) w + t >= timrd()) {
		if ((LONG) ws + t <= timrd()) {
			sndfrq(0, 0x8e, 0x7f);
			while ((LONG) ws + t + 1 > timrd())
				;
			sndfrq(0, 0, 0);
			ws += rand(4);
		}
	}
	scrdiss();
	moudraw();
	msgclose();
	in_nebula = 0;
	return 10;
}
