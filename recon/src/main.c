/*
 * main.c - the top-level state machine (C:0x029C..0x04A4, 520 bytes; one function, inline strings
 * "starflt" (font), "starflt" (sound library), "main" (arena tag), "always" (tile library)).  Ghidra: main.
 *
 * Init: toolkit (sysinit), 40000-byte far-memory pool (DBInit), font and sound library "starflt", 58 resource groups
 * (grpinit), dialogs (dlginit), the memory arena (tag "main"), overlay 0 (intro: entries 0 and 0x71A), ALWAYS.TLB into tile
 * group 0, a cleared game block, save slot 1, ENCNTRS.DAT.  Then the loop over the states
 *   0 Options menu, 1/4 Starport (overlay 0), 2/5 Bridge (overlay 1), 3/6 planet surface (overlay 2).
 * The switch is compiled as a jump table (seven consecutive cases 0..6, the table of word offsets sits in the code between the
 * case bodies and the dispatch: Aztec does that for dense switches).  See analysis/30-game-architecture.md 3.2.
 */
#include "w7_gs.h"

extern WORD saveslot;		/* D:914C current save slot (Game 1..5) */
extern BYTE ovl0stub[], ovl1stub[], ovl2stub[];	/* D:075C, D:0774, D:0A9C: first overlay entry stub of each overlay */

VOID sysinit(), DBInit(), ldfont(), MLoad(), grpinit(), dlginit(), abtwait(), TLoad(), Tfree(), msgcur(), Tmouse(), moudraw();
VOID sndstop(), systerm(), Pterm_exit(), dlgnop(), gamedone();
VOID ov0_start(), ov0_intro(), ov1_start(), ov2_start();
VOID arena_init(), ovl_unload(), save_clear_state(), timers_clear(), cargo_init_holds(), encload(), setstate();
VOID hook_2f76(), hook_6bf6();
WORD menu_options(), ov0_starport(), bridge_main(), tv_handler();

main(argc, argv)
WORD argc;
BYTE **argv;
{
	WORD state, prev, next;

	sysinit(argc, argv);
	DBInit(40000L);
	ldfont('A', "starflt");
	MLoad('A', "starflt");
	grpinit(58);
	dlginit();
	arena_init("main");
	ov0_start();
	ov0_intro();
	abtwait();
	ovl_unload(ovl0stub);
	TLoad('A', "always", 0);
	save_clear_state();
	timers_clear();
	saveslot = 1;
	cargo_init_holds();
	encload();
	msgcur(0, 1);
	Tmouse(0, 1);
	moudraw();
	prev = 0x7f;
	state = 0;
	do {
		setstate(state);
		switch (state) {
		case 0:
			gs_mode = prev;
			if (menu_options(-1) < 0)
				next = -1;
			else
				next = (UBYTE) gs_mode;
			break;
		case 1:
		case 4:
			ov0_start();
			next = ov0_starport(prev, state);
			ovl_unload(ovl0stub);
			state = 1;
			break;
		case 2:
		case 5:
			gs_mode = 2;
			ov1_start();
			next = bridge_main(prev, state == 5);
			ovl_unload(ovl1stub);
			if (next > 7) {
				state = 0;
				next -= 7;
			}
			break;
		case 3:
		case 6:
			gs_mode = 3;
			ov2_start();
			next = tv_handler(prev, state == 6);
			ovl_unload(ovl2stub);
			if (next > 7) {
				state = 0;
				next -= 7;
			}
			break;
		}
		prev = state;
		state = next;
	} while (state >= 0);
	Tfree(0);
	hook_2f76();
	hook_6bf6();
	dlgnop();
	gamedone();
	sndstop();
	systerm();
	Pterm_exit(0);
}
