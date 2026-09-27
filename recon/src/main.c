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
#include "gs.h"

extern WORD saveslot;		/* D:914C current save slot (Game 1..5) */

VOID sysinit(), DBInit(), ldfont(), MLoad(), grpinit(), dlginit(), abtwait(), TLoad(), Tfree(), msgcur(), Tmouse(), moudraw();
VOID sndstop(), systerm(), Pterm(), dlgterm(), grpterm();
VOID ovl0_load_trigger(), intro_screens(), ovl1_load_trigger(), ovl2();	/* also passed to ovunload: the first overlay entry stub of each overlay, D:075C, D:0774, D:0A9C */
VOID arena_init(), ovunload(), save_clear_state(), timers_clear(), cargo_init_holds(), encload(), setstate();
VOID game_noop_hook(), game_noop_hook_6bf6();
WORD menu_options(), starport_main_loop(), bridge_main(), tv_handler();

WORD main(argc, argv)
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
	ovl0_load_trigger();
	intro_screens();
	abtwait();
	ovunload(ovl0_load_trigger);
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
			gsdata[0] = prev;
			if (menu_options(-1) < 0)
				next = -1;
			else
				next = (UBYTE) gsdata[0];
			break;
		case 1:
		case 4:
			ovl0_load_trigger();
			next = starport_main_loop(prev, state);
			ovunload(ovl0_load_trigger);
			state = 1;
			break;
		case 2:
		case 5:
			gsdata[0] = 2;
			ovl1_load_trigger();
			next = bridge_main(prev, state == 5);
			ovunload(ovl1_load_trigger);
			if (next > 7) {
				state = 0;
				next -= 7;
			}
			break;
		case 3:
		case 6:
			gsdata[0] = 3;
			ovl2();
			next = tv_handler(prev, state == 6);
			ovunload(ovl2);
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
	game_noop_hook();
	game_noop_hook_6bf6();
	dlgterm();
	grpterm();
	sndstop();
	systerm();
	Pterm(0);
}
