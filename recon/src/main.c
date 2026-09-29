/*
 * main.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: main, menu, uiutil, gametime, arena.
 */
#define DLGRUN_LONG			/* dlgitem.h: this file declares dlgrun LONG, as the original did */
#include "sf.h"
#include "gs.h"
#include "cargo.h"
#include "gfx.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "dlgitem.h"
#include "enc.h"
#include "tv.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"
#include "bridge.h"

/*
 * main: the top-level state machine (C:0x029C..0x04A4, 520 bytes; one function, inline strings
 * "starflt" (font), "starflt" (sound library), "main" (arena tag), "always" (tile library)).  Ghidra: main.
 *
 * Init: toolkit (sysinit), 40000-byte far-memory pool (DBInit), font and sound library "starflt", group memory (grpinit(58): at least 58 KB, all free memory up to 400,000 bytes)
 * (grpinit), dialogs (dlginit), the memory arena (tag "main"), overlay 0 (intro: entries 0 and 0x71A), ALWAYS.TLB into tile
 * group 0, a cleared game block, save slot 1, ENCNTRS.DAT.  Then the loop over the states
 *   0 Options menu, 1/4 Starport (overlay 0), 2/5 Bridge (overlay 1), 3/6 planet surface (overlay 2).
 * The switch is compiled as a jump table (seven consecutive cases 0..6, the table of word offsets sits in the code between the
 * case bodies and the dispatch: Aztec does that for dense switches).  See analysis/30-game-architecture.md 3.2.
 */
VOID sysinit(), DBInit(), ldfont(), MLoad(), grpinit(), dlginit(), msgcur();
VOID dlgterm(), grpterm();
VOID ovl0_load_trigger(), intro_screens(), ovl1_load_trigger(), ovl2_load_trigger();	/* also passed to ovunload: the first overlay entry stub of each overlay, D:075C, D:0774, D:0A9C */
VOID ovunload(), timers_clear(), encload(), setstate();
WORD starport_main_loop(), bridge_main(), tv_handler();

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
	TLoad('A', "always", TG_ALWAYS);
	save_clear_state();
	timers_clear();
	saveslot = 1;
	cargo_init_holds();
	encload();
	msgcur(0, 1);
	Tmouse(TG_ALWAYS, AL_POINTER);
	moudraw();
	prev = GM_NONE;
	state = GM_OPTIONS;
	do {
		setstate(state);
		switch (state) {
		case GM_OPTIONS:
			gs_mode = prev;
			if (menu_options(-1) < 0)
				next = GM_QUIT;
			else
				next = (UBYTE) gs_mode;
			break;
		case GM_STARPORT:
		case GM_STARPORT_NEW:
			ovl0_load_trigger();
			next = starport_main_loop(prev, state);
			ovunload(ovl0_load_trigger);
			state = GM_STARPORT;
			break;
		case GM_BRIDGE:
		case GM_BRIDGE_EMBARK:
			gs_mode = GM_BRIDGE;
			ovl1_load_trigger();
			next = bridge_main(prev, state == GM_BRIDGE_EMBARK);
			ovunload(ovl1_load_trigger);
			if (next > GM_LOADED) {
				state = GM_OPTIONS;
				next -= GM_LOADED;
			}
			break;
		case GM_SURFACE:
		case GM_SURFACE_RETURN:
			gs_mode = GM_SURFACE;
			ovl2_load_trigger();
			next = tv_handler(prev, state == GM_SURFACE_RETURN);
			ovunload(ovl2_load_trigger);
			if (next > GM_LOADED) {
				state = GM_OPTIONS;
				next -= GM_LOADED;
			}
			break;
		}
		prev = state;
		state = next;
	} while (state >= 0);
	Tfree(TG_ALWAYS);
	game_noop_hook();
	save_noop_hook();
	dlgterm();
	grpterm();
	sndstop();
	systerm();
	Pterm(0);
}

/*
 * menu: the Options screen and the game start / save helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x04A4..0x0F5C.  Ghidra names in brackets.
 *
 *   C:004A4  sndtoggle    SOUND ON check box callback                         (snd_toggle_enabled)
 *   C:004CA  menuexit_set / C:004D8 menuexit_clear   flag "leave the slot dialog"        (menu_set_exit_flag / menu_clear_exit_flag)
 *   C:004E4  bridgedirty_set / C:004F2 bridgedirty_clear   the Bridge state needs a flush before save/load (save_set/clear_bridge_dirty)
 *   C:004FE  flushbridge  before save/load: unless in mode 1/3/4/6/0x7f tell the encounter code to close down  (save_flush_bridge_state)
 *   C:00548  menu_options the Options dialog: RESUME SAVE LOAD NEW QUIT SOUND ON, GAME OVER cause text, the game slot dialog
 *                         (Game 1..5, DON'T SAVE GAME) used by SAVE / LOAD / NEW / QUIT, and at boot (mode 0x7F) directly.
 *                         Returns 1 RESUME, 0 a game was loaded/created, -1 QUIT.       (menu_options)
 *   C:00D46  artifax_cb   file callback: ARTIFAX.DAT (0x290 bytes) into GS+0x2A2       (save_load_artifax_cb)
 *   C:00D76  encntrs_cb   file callback: ENCNTRS.DAT from offset 0xCC, 0x4F8 bytes into GS+0xCF6   (save_load_encntrs_cb)
 *   C:00DBC  new_game     initialise a fresh game block and write it to a slot     (save_new_game)
 *
 * flushbridge -> bridgedirty_clear is a bsr.b (same file).  menu_options' two switches over the GAME OVER cause and over the
 * dialog kind are compiled as jump tables (word offsets in the code after the case bodies).
 */
/* data moved here from the data-only modules of the relink */
/* D:0C8E 2 bytes - GAME OVER cause 1..8 (0 = none); set by over_set (C:142E) shown by menu_options */
WORD gameover = 0;

/* D:0C90 1 bytes - SOUND ON flag (sndtoggle) */
BYTE soundon = -1;

/* D:0C91 1 bytes - flag: leave the slot dialog (CANCEL button) */
BYTE menuexit = 0;

extern BYTE soundon;		/* D:0C90 */
extern BYTE menuexit;		/* D:0C91 */
extern BYTE bridgedirty;	/* D:0CA6 */

VOID snd_enable(), ship_repair_heal_reset();
VOID tw_setcursor();
VOID save_save_game(), save_load_game();
LONG dlgrun();
VOID new_game();

/* the items of the Options dialog (the choice returned) */
#define OPT_RESUME	0	/* RESUME button */
#define OPT_SAVE	1	/* SAVE button */
#define OPT_LOAD	2	/* LOAD button */
#define OPT_NEW		3	/* NEW button */
#define OPT_QUIT	4	/* QUIT button */
#define OPT_SOUND	5	/* SOUND ON check box */
/* the items of the game slot dialog that follows */
#define SLT_SLOTS	0	/* radio group of the slots (DA_VAR saveslot: the item chosen) */
#define SLT_GAME1	1	/* the slot radios Game 1 .. Game 5 */
#define SLT_GAME2	2
#define SLT_GAME3	3
#define SLT_GAME4	4
#define SLT_GAME5	5
#define SLT_NOSAVE	6	/* DON'T SAVE GAME radio */
#define SLT_OK		7	/* SAVE button (relabelled LOAD / NEW / QUIT) */
#define SLT_CANCEL	8	/* CANCEL button */

VOID sndtoggle()
{
	soundon = !soundon;
	snd_enable(soundon);
}

VOID menuexit_set()
{
	menuexit = (BYTE) -1;
}

VOID menuexit_clear()
{
	menuexit = 0;
}

VOID bridgedirty_set()
{
	bridgedirty = (BYTE) -1;
}

VOID bridgedirty_clear()
{
	bridgedirty = 0;
}

VOID flushbridge()
{
	WORD m;

	m = (UBYTE) gs_mode;
	if (m != GM_STARPORT && m != GM_STARPORT_NEW && m != GM_SURFACE && m != GM_SURFACE_RETURN && m != GM_NONE) {
		if (bridgedirty)
			enc_end();
		ship_repair_heal_reset();
	}
	bridgedirty_clear();
}

WORD menu_options(cansave)
BYTE cansave;
{
	WORD choice;
	BYTE done;
	LONG t;

	t = timer_remaining(0);
	do {
		if (gs_mode != GM_NONE) {
			screen_title("Options");
			dlgnew();
			menuexit_clear();
			dlgadd(DI_BUTTON, AT_MID(-20), AT_MID(-12), "RESUME", DS_CLOSE, DA_KEY, 'r',
			    DI_BUTTON, AT_MID(-12), AT_MID(-12), "SAVE", DS_CLOSE, DA_KEY, 's',
			    DI_BUTTON, AT_MID(-4), AT_MID(-12), "LOAD", DS_CLOSE, DA_KEY, 'l',
			    DI_BUTTON, AT_MID(4), AT_MID(-12), "NEW", DS_CLOSE, DA_KEY, 'n',
			    DI_BUTTON, AT_MID(12), AT_MID(-12), "QUIT", DS_CLOSE, DA_KEY, 'q', 0);
			dlgadd(DI_CHECK, AT_MID(24), AT_MID(-18), "SOUND ON", DA_CALL, sndtoggle, DA_KEY, K_CTRL('S'), 0);
			if (soundon)
				DLItem(OPT_SOUND, DS_ON);
			if (gameover) {
				start_song(SONG_GAME_OVER);
				dlgeach(OPT_RESUME, OPT_SAVE, DS_DISABLED);
				prntat(AT_MID(-30), AT_MID(-36), INK(CLR_RED, CLR_WHITE), "    GAME OVER:");
				switch (gameover) {
				case OVER_FLARE:
					prntat(AT_MID(-26), AT(20), INK(CLR_RED, CLR_WHITE), "  SHIP INCINERATED IN FLARE");
					break;
				case OVER_CREW_COMBAT:
					prntat(AT_MID(-26), AT(20), INK(CLR_RED, CLR_WHITE), "      CREW DIED IN COMBAT");
					break;
				case OVER_CREW_PLANET:
					prntat(AT_MID(-26), AT(20), INK(CLR_RED, CLR_WHITE), "   CREW DIED ON PLANETSIDE");
					break;
				case OVER_HULL_MELTED:
					prntat(AT_MID(-26), AT(20), INK(CLR_RED, CLR_WHITE), "         HULL MELTED");
					break;
				case OVER_SHIP_DESTROYED:
					prntat(AT_MID(-26), AT(20), INK(CLR_RED, CLR_WHITE), "  SHIP DESTROYED IN COMBAT");
					break;
				case OVER_FUEL:
					prntat(AT_MID(-26), AT(20), INK(CLR_RED, CLR_WHITE), "         OUT OF FUEL");
					break;
				case OVER_CRUSHED:
					prntat(AT_MID(-26), AT(20), INK(CLR_RED, CLR_WHITE), "SHIP CRUSHED BY HIGH GRAVITY");
					break;
				case OVER_FUEL_UNUSED:
					prntat(AT_MID(-26), AT(20), INK(CLR_RED, CLR_WHITE), "         OUT OF FUEL");
					break;
				}
			}
			if (!cansave)
				DLItem(OPT_SAVE, DS_DISABLED);
			dlgdraw(-1);
			palette_reset();
			choice = dlgrun(0L, NULL);
			if (!choice) {
				timer_set_deadline(0, timrd() + t);
				return 1;
			}
		} else
			choice = OPT_LOAD;
		screen_title("Options");
		dlgnew();
		dlgadd(DI_RADIOGRP, 6, DA_VAR, &saveslot,
		    DI_RADIO, AT_MID(-12), AT_MID(-14), "Game 1", DA_KEY, '1', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
		    DI_RADIO, AT_MID(-6), AT_MID(-14), "Game 2", DA_KEY, '2', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
		    DI_RADIO, AT_MID(0), AT_MID(-14), "Game 3", DA_KEY, '3', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
		    DI_RADIO, AT_MID(6), AT_MID(-14), "Game 4", DA_KEY, '4', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
		    DI_RADIO, AT_MID(12), AT_MID(-14), "Game 5", DA_KEY, '5', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
		    DI_RADIO, AT_MID(18), AT_MID(-34), "DON'T SAVE GAME", DA_KEY, 'd', DA_IMG, IMG(TG_ALWAYS, AL_ROUND), 0);
		dlgadd(DI_BUTTON, AT_FAR(-19), AT_MID(-32), "SAVE", DS_EXIT, DA_KEY, '@',
		    DI_BUTTON, AT_FAR(-19), AT_MID(4), "CANCEL", DS_EXIT, DA_CALL, menuexit_set, DA_KEY, '#', 0);
		switch (choice) {
		case OPT_SAVE:
			prntat(AT_MID(-22), AT_MID(-30), INK(CLR_RED, CLR_WHITE), " SAVE GAME AS ");
			DLItem(SLT_NOSAVE, DS_HIDDEN);
			break;
		case OPT_LOAD:
			prntat(AT_MID(-22), AT_MID(-28), INK(CLR_RED, CLR_WHITE), "   LOAD GAME   ");
			DLItem(SLT_OK, DA_TEXT, "LOAD");
			DLItem(SLT_NOSAVE, DS_HIDDEN);
			if (gs_mode == GM_NONE)
				DLItem(SLT_CANCEL, DS_DISABLED);
			break;
		case OPT_NEW:
			prntat(AT_MID(-22), AT_MID(-28), INK(CLR_RED, CLR_WHITE), "CREATE NEW GAME");
			DLItem(SLT_OK, DA_TEXT, "NEW");
			DLItem(SLT_NOSAVE, DS_HIDDEN);
			break;
		case OPT_QUIT:
			prntat(AT_MID(-22), AT_MID(-30), INK(CLR_RED, CLR_WHITE), "  SAVE GAME AS ");
			if (gameover || !cansave) {
				dlgeach(SLT_GAME1, SLT_GAME5, DS_DISABLED);
				saveslot = SLT_NOSAVE;
				DLItem(SLT_NOSAVE, DS_ON);
			}
			DLItem(SLT_OK, DA_TEXT, "QUIT");
			break;
		}
		dlgdraw(-1);
		palette_reset();
		setshow(-1);
		do {
			done = -1;
			dlgrun(0L, NULL);
			if (!menuexit) {
				switch (choice) {
				case OPT_SAVE:
					save_save_game(saveslot - SLT_GAME1);
					break;
				case OPT_LOAD:
					flushbridge();
					save_load_game(saveslot - SLT_GAME1);
					break;
				case OPT_NEW:
					flushbridge();
					setshow(-1);
					tw_init(AT_MID(38), AT(4), 2, 38, 1, -1);
					tw_setcursor(0, 10);
					if (confirm("Discard Game %d?", saveslot))
						new_game(saveslot - SLT_GAME1);
					else
						done = 0;
					tw_clear();
					tw_noop();
					break;
				case OPT_QUIT:
					if (saveslot <= SLT_GAME5)
						save_save_game(saveslot - SLT_GAME1);
					break;
				}
			}
		} while (!done);
		dlgend();
	} while (menuexit);
	gameover = 0;
	end_code = 0;
	timer_set_deadline(0, timrd() + t);
	switch (choice) {
	case OPT_SAVE:
		return 1;
	case OPT_LOAD:
		return 0;
	case OPT_NEW:
		return 0;
	case OPT_QUIT:
		return -1;
	}
}

BYTE artifax_cb(fh)
WORD fh;
{
	return Fread(fh, game_state_ptr(GS_ARTIFACTS), 0x290) == 0x290;
}

WORD encntrs_cb(fh)
WORD fh;
{
	if (Fseek(fh, 0xccL, 0) < 0)
		return 0;
	if (Fread(fh, game_state_ptr(GS_ENCOUNTERS), 0x4f8) != 0x4f8)
		return 0;
	return -1;
}

VOID new_game(slot)
WORD slot;
{
	WORD i, unused;

	save_clear_state();
	cargo_init_holds();
	gs_mode = GM_STARPORT_NEW;
	gs_sub = SP_CONCOURSE;
	gs_walk_y = 6;
	gs_walk_x = 0xc2;
	gs_engine = 1;
	eng_hp = 100;
	gs_hull_cond = 100;
	comm_hp = 100;
	gs_sensor_cond = 100;
	game_state_set_long(GS_CREDITS, 12000L);
	bank_log_transaction(TRT_PURCHASE, -200L);
	for (i = GS_POSTS; i <= GS_POSTS + 2 * POST_DOCTOR; i += 2)
		game_state_set_word(i, -1);
	game_state_bit_set(GS_ANALYSED, 4);
	game_state_bit_set(GS_ANALYSED, 5);
	game_state_bit_set(GS_ANALYSED, 50);
	game_state_bit_set(GS_ANALYSED, 51);
	gal_y = 100;
	gal_x = 125;
	planet_orbit = 3;
	heading = HEAD_N;
	game_state_set_word(GS_ENDDATE, 0x7fff);
	fileproc('A', "artifax.dat", FA_READ, artifax_cb);
	game_state_set_word(GS_DEPOT, 61);
	game_state_set_word((GS_DEPOT + 2), 0);
	game_state_set_word((GS_DEPOT + 4), 0);
	game_state_set_word(GS_HOLD, 0x2b1);
	game_state_set_word((GS_HOLD + 2), 0);
	game_state_set_word((GS_HOLD + 4), 0);
	cargo_select(INV_HOLD);
	cargo_add(OBJ_MINERAL, MIN_ENDURIUM, 200);
	cargo_select(INV_DEPOT);
	cargo_add(OBJ_ARTIFACT, ART_WHINING_ORB);
	cargo_add(OBJ_ARTIFACT, ART_FLAT_DEVICE);
	fileproc('A', "encntrs.dat", FA_READ, encntrs_cb);
	save_save_game(slot);
	game_noop_hook();
	save_noop_hook();
}

/*
 * uiutil: small screen helpers: the one-tick beep, tile-font text, the screen title banner, palette reset, the
 * "bridge is underway" test and the abort-input check.
 *
 * Original: STARFLT.AGO hunk 0, C:0x0F5C..0x1106.  Ghidra names in brackets.
 *
 *   C:00F5C  tickbeep      wait for a tick, sound a short beep on voice 2 for one tick   (snd_beep)
 *   C:00FC0  tiletext      draw a string with the tile font: letters only, tile = upper(c) - 0x27, 8 units apart  (gfx_draw_tile_text)
 *   C:01014  screen_title  clear the screen, draw the banner frame and the title, open the message strip  (ui_draw_screen_title)
 *   C:01076  palette_reset TPallette(0, 0, -1, -1)                                          (gfx_reset_palette)
 *   C:01090  underway      GS.sub is not 10, 1 or 7                                         (bridge_is_underway)
 *   C:010B8  abort_enable  set the abort-input flag                                         (ui_set_abort_enable)
 *   C:010C6  check_abort   refresh the dialog pointer state, then -1 if input is pending    (ui_check_abort)
 */
extern BYTE abortflag;		/* D:0CA7 */

WORD tv_is_busy();

VOID tickbeep()
{
	LONG t;

	sndclik(0);
	t = timrd();
	while (timrd() == t)
		idle_tick();
	sndfrq(2, 0x47, 0x7f);
	while (timrd() == t + 1)
		idle_tick();
	sndfrq(2, 0, 0);
	sndclik((BYTE) -1);
}

VOID tiletext(y, x, s)
WORD y, x;
BYTE *s;
{
	for (; *s; s++, x += 8)
		if (isalpha(*s))
			Tdraw(y, x, TG_ALWAYS, toupper(*s) - ('A' - AL_A));
}

VOID screen_title(s)
BYTE *s;
{
	setshow(0);
	clrscrn(CLR_WHITE);
	Tdraw(AT(0), AT(0), TG_ALWAYS, AL_FRAME);
	Tdraw(AT(8), AT_MID(-80), TG_ALWAYS, AL_OPTIONS);
	tiletext(AT(8), AT_MID(-64), s);
	msgopen(AT_FAR(-7), 2);
	msgcolr(-2);
}

VOID palette_reset()
{
	TPallette(TG_ALWAYS, AL_PALETTE, -1, -1);
}

BYTE underway()
{
	return gs_sub != BM_DOCKED && gs_sub != BM_STARPORT && gs_sub != BM_COMM;
}

VOID abort_enable(v)
BYTE v;
{
	abortflag = v;
}

WORD check_abort(n)
WORD n;
{
	savrect();
	scrfull();
	dlghit();
	resrect();
	if (abortflag) {
		if (kbchk() || (n == 3 && (BYTE) tv_is_busy()))
			return -1;
		return 0;
	}
	return 0;
}

/*
 * gametime: the two software timer channels, the game date and the game clock.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1106..0x13F0.  Ghidra names in brackets.
 *
 * Two channels: A (argument true) and B.  Each has a fire count, an event counter, a period (timrd() ticks, 75 Hz), a deadline
 * (tick) and an event limit; poll reports -1 (and counts a fire) when the event counter reached its limit or the deadline
 * passed (then the deadline moves on by the period).  Channel B (argument 0) is the game clock (one game hour per period, 720 ticks);
 * menu_options saves and restores its remaining time.  The date is the day count GS+0x29E: year 4620 + d/300, month (d%300)/30 + 1,
 * day d%30 + 1.
 *
 *   C:01106  timers_clear     clear both channels and the "last hour / last date" memory      (lib_timers_clear)
 *   C:01146  timers_init      same, with the period/limit of both channels                   (lib_timers_init)
 *   C:01186  timer_fires      fire count of a channel                                        (lib_timer_fire_count)
 *   C:0119E  timer_remaining  deadline minus now (0 if none)                                 (lib_timer_remaining)
 *   C:011E2  timer_set_deadline                                                              (lib_timer_set_deadline)
 *   C:011FE  timer_event      count one event                                                (lib_timer_inc_counter)
 *   C:01216  timer_poll                                                                      (lib_timer_poll)
 *   C:012A2  date_decode      day count (-1 current, -2 the other date) -> year, month, day  (game_date_decode)
 *   C:01310  date_advance     add days to the current date                                   (game_advance_date)
 *   C:0132C  clock_tick       hour tick: fuel, next day; 0 when today is the star's flare date (outside hyperspace, before enddate)(game_clock_tick)
 *   C:0139E  hour_changed     hour or date moved on since the last call                      (game_clock_hour_changed)
 *   C:013D2  day_changed      date moved on since the last call                              (game_clock_day_changed)
 *
 * clock_tick -> date_advance is a bsr.b (same file).
 */
/* data moved here from the data-only modules of the relink */
/* D:0C92 4 bytes - timer stamp of tv_tick_delay_elapsed */
LONG tmr0c92 = 0;

/* D:0C96 2 bytes - last hour reported by hour_changed (init -1) */
BYTE lasthour = -1;

/* D:0C97 1 bytes */
BYTE gametime_pad = 0;

/* D:0C98 2 bytes - last date reported by hour_changed/day_changed (init -1) */
WORD lastdate = -1;

/* D:0C9A 4 bytes - timer channel A deadline (a timrd() tick, 75 Hz); channel B is the game clock */
LONG deadA = 0;

/* D:0C9E 4 bytes - timer channel B deadline */
LONG deadB = 0;

/* D:0CA2 2 bytes - timer channel A event counter */
WORD cntA = 0;

/* D:0CA4 2 bytes - timer channel B event counter */
WORD cntB = 0;

/* D:0CA6 1 bytes - Bridge state must be flushed before save/load (set by O1) */
BYTE bridgedirty = 0;

/* D:0CA7 1 bytes - abort-by-input check enabled (abort_enable / check_abort) */
BYTE abortflag = 255;

extern BYTE lasthour;		/* D:0C96 */
extern WORD lastdate;		/* D:0C98 */
extern WORD fireA, fireB;	/* D:914E, D:9150 */
extern WORD cntA, cntB;		/* D:0CA2, D:0CA4 event counters */
extern WORD periodA, periodB;	/* D:9152, D:9154 */
extern WORD limitA, limitB;	/* D:9156, D:9158 */
extern LONG deadA, deadB;	/* D:0C9A, D:0C9E */

VOID ship_fuel_tick(), date_advance();

VOID timers_clear()
{
	tmr0c92 = 0L;
	lasthour = (BYTE) -1;
	lastdate = -1;
	fireA = 0;
	cntA = 0;
	periodA = 0;
	deadA = 0L;
	limitA = 0;
	fireB = 0;
	cntB = 0;
	periodB = 0;
	deadB = 0L;
	limitB = 0;
}

VOID timers_init(pa, la, pb, lb)
WORD pa, la, pb, lb;
{
	tmr0c92 = 0L;
	lasthour = (BYTE) -1;
	lastdate = -1;
	fireA = 0;
	cntA = 0;
	periodA = pa;
	limitA = la;
	fireB = 0;
	cntB = 0;
	periodB = pb;
	limitB = lb;
}

WORD timer_fires(ch)
BYTE ch;
{
	if (ch)
		return fireA;
	return fireB;
}

LONG timer_remaining(ch)
BYTE ch;
{
	if (ch)
		return deadA ? deadA - timrd() : 0L;
	return deadB ? deadB - timrd() : 0L;
}

VOID timer_set_deadline(ch, t)
BYTE ch;
LONG t;
{
	if (ch)
		deadA = t;
	else
		deadB = t;
}

VOID timer_event(ch)
BYTE ch;
{
	if (ch)
		cntA++;
	else
		cntB++;
}

BYTE timer_poll(ch)
BYTE ch;
{
	if (ch) {
		if (cntA >= limitA) {
			fireA++;
			cntA = 0;
			return -1;
		}
		if (timrd() >= deadA) {
			fireA++;
			cntA = 0;
			deadA = timrd() + periodA;
			return -1;
		}
		return 0;
	}
	if (cntB >= limitB) {
		fireB++;
		cntB = 0;
		return -1;
	}
	if (timrd() >= deadB) {
		fireB++;
		cntB = 0;
		deadB = timrd() + periodB;
		return -1;
	}
	return 0;
}

VOID date_decode(d, py, pm, pd)
WORD d;
WORD *py, *pm, *pd;
{
	if (d < 0) {
		if (d == -2)
			d = bank_date;
		else
			d = game_time;
	}
	*py = d / 300 + 4620;
	d = d % 300;
	*pm = d / 30 + 1;
	*pd = d % 30 + 1;
}

VOID date_advance(n)
WORD n;
{
	game_state_set_word(GS_GAMETIME, game_time + n);
}

WORD clock_tick(m)
WORD m;
{
	if (timer_poll(0)) {
		clock_hour++;
		ship_fuel_tick(m);
		if (clock_hour >= 24) {
			clock_hour = 0;
			date_advance(1);
		}
	}
	if (!(sys_get_flare_date() - game_time) && m != BM_HYPER && ((m != BM_ENCOUNTER && m != BM_COMM) || enc_get_saved_mode() != BM_HYPER) && enddate > game_time)
		return 0;
	return -1;
}

WORD hour_changed()
{
	if (clock_hour > lasthour || game_time > lastdate) {
		lasthour = clock_hour;
		lastdate = game_time;
		return -1;
	}
	return 0;
}

WORD day_changed()
{
	if (game_time > lastdate) {
		lastdate = game_time;
		return -1;
	}
	return 0;
}

/*
 * arena: the bump-allocator memory arena, the GAME OVER cause word and the main view rectangle helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x13F0..0x148C.  Ghidra names in brackets.
 *
 *   C:013F0  arena_init    arena starts at the far-memory pool address (DBaddr); the tag argument is only a label  (mem_arena_init)
 *   C:01404  arena_alloc   take n bytes, return the old pointer; the second argument (a tag string) is ignored   (mem_arena_alloc)
 *   C:01420  arena_reset   set the arena pointer (release everything above it)                                   (mem_arena_reset)
 *   C:0142E  over_set      GAME OVER cause 1..8 shown by the Options menu                                        (game_set_over_reason)
 *   C:0143C  over_get                                                                                            (game_get_over_reason)
 *   C:0144A  mainview_clip set the clip rectangle to the main view (AT(6), AT(4), AT(66), AT(76))              (gfx_clear_main_area)
 *   C:01468  mainview_fill fill the main view rectangle with a colour                                            (gfx_fill_main_area)
 */
extern BYTE arenaflag;		/* D:5234 cleared by arena_init */
extern BYTE *arenaptr;		/* D:915C */

BYTE *DBaddr();

VOID arena_init(tag)
BYTE *tag;
{
	arenaflag = 0;
	arenaptr = DBaddr();
}

VOID *arena_alloc(n, tag)
WORD n;
BYTE *tag;
{
	BYTE *p;

	p = arenaptr;
	arenaptr += n;
	return p;
}

VOID arena_reset(p)
BYTE *p;
{
	arenaptr = p;
}

VOID over_set(v)
WORD v;
{
	gameover = v;
}

BYTE over_get()
{
	return gameover;
}

VOID mainview_clip()
{
	setclip(AT(6), AT(4), AT(66), AT(76));
}

VOID mainview_fill(colour)
WORD colour;
{
	fillrec(AT(6), AT(4), AT(66), AT(76), colour);
}
