/*
 * o0_dock.c - the Docking Bay of the Starport: the refusal message and the launch sequence.
 * O0:0x14D0..0x17C2 (754 bytes, two functions; strings and the two name tables are in the data hunk: +s).
 *
 *   O0:14D0  dock_report_requirement   "Report to <building> <reason>."  (waits for a click)
 *   O0:157C  dock_docking_bay_screen   launch checks: no pending evaluation, no pending fine or award, every crew post
 *                                      filled, a ship name, engines, Endurium fuel in the hold; then the launch animation
 *                                      (doors opening, engine noise) and the dissolve to space; returns 10 (launch), or 8 with
 *                                      the refusal shown
 *
 * dockbldg[] (D:40A2) and dockwhy[] (D:40F2) are the building and reason strings the refusals pick from.
 */
#include "sf.h"
#include "gs.h"
#include "cargo.h"
#include "gfx.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"
#include "sndfrq.h"

BYTE *dockbldg[] = {
	"Operations", "Crew Assignment.", "Ship Configuration", "Trade Depot", ""
};
BYTE *dockwhy[] = {
	"for evaluation", "", "to christen ship", "to purchase engines", "to purchase fuel", ""
};


VOID dock_report_requirement(building, reason)
WORD building, reason;
{
	screen_title("Docking Bay");
	prntat(AT_MID(-20), AT_MID(-20) - strlen(dockbldg[building]) * 2, TX_INVERSE, "Report to %s", dockbldg[building]);
	if (reason != 1)
		prntat(AT_MID(-12), AT_MID(-2) - strlen(dockwhy[reason]) * 2, TX_INVERSE, "%s.", dockwhy[reason]);
	palette_reset();
	kbwait();
	msgclose();
}

WORD dock_docking_bay_screen()
{
	LONG t;
	WORD w, ws;
	struct plog *rec;

	rec = (struct plog *) game_state_ptr(GS_EVAL);
	if (rec->pg_sx > 0 || gs.tv_lost || debt_get() || gs.sunstable) {
		dock_report_requirement(0, 0);
		return SP_CONCOURSE;
	}
	w = GS_POSTS;
	do {
		if (GSW(w) < 0) {
			dock_report_requirement(1, 1);
			return SP_CONCOURSE;
		}
		w += 2;
#if SF_FIX_DOCK_POSTS
	} while (w < GS_POSTS + 2 * NPOSTS);	/* sf.h: the six posts */
#else
	} while (w < GS_POSTS + 14);	/* seven words: one past the six posts (bugs.md) */
#endif
	if (*game_state_ptr(GS_SHIPNAME) == 0) {
		dock_report_requirement(2, 2);
		return SP_CONCOURSE;
	}
	if (gs.engine_class == 0) {
		dock_report_requirement(2, 3);
		return SP_CONCOURSE;
	}
	if (cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM) == 0) {
		dock_report_requirement(3, 4);
		return SP_CONCOURSE;
	}
	msgopen(AT(0), 0);
	setshow(0);
	Tdraw(AT(0), AT(0), TG_SCREEN, PORT_CONCOURSE);
	Tblit(AT_MID(8), AT_MID(0), TG_SCREEN, PORT_ASTRONAUT, TB_MASKED);
	msg("Docking Bay");
	scrflip();
	kbtime(10);
	Tdraw(AT(0), AT(0), TG_SCREEN, PORT_CONCOURSE);
	Tdraw(AT(52), AT(56), TG_SCREEN, PORT_BAY);
	Tblit(AT_MID(8), AT_MID(0), TG_SCREEN, PORT_ASTRONAUT, TB_MASKED);
	msg("Docking Bay");
	scrflip();
	scrcopy();
	Tdraw(AT(0), AT(0), TG_SCREEN, PORT_CONCOURSE);
	Tdraw(AT(52), AT(56), TG_SCREEN, PORT_BAY);
	mourest();
	msg("Docking Bay");
	w = 144;		/* ticks */
	ws = 0;
	t = timrd();
	while ((LONG) w + t >= timrd()) {
		if ((LONG) ws + t <= timrd()) {
			sndfrq(SV_A, PLAT(142, 226), SND_FULL);
			while ((LONG) ws + t + 1 > timrd())
				;
			sndfrq(SV_A, 0, SND_OFF);
			ws += rand(4);
		}
	}
	scrdiss();
	moudraw();
	msgclose();
	gs.in_nebula = 0;
	return SP_LAUNCH;
}
