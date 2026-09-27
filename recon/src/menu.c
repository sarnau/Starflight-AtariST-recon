/*
 * menu.c - the Options screen and the game start / save helpers.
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
#include "w7_gs.h"
#include "dlgitem.h"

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
extern WORD gameover;		/* D:0C8E GAME OVER cause 1..8 (0 = none) */
extern WORD saveslot;		/* D:914C current game slot 1..5 (6 = DON'T SAVE) */
extern WORD end_code;	/* D:5236 */
extern BYTE gs_sensor_cond;		/* D:A736 */
extern BYTE gal_x, gal_y, planet_orbit, heading;

VOID snd_enable(), enc_end(), ship_repair_heal_reset();
LONG timer_remaining(), timrd();
VOID screen_title(), dlgnew(), dlgadd(), DLItem(), dlgeach(), dlgdraw(), palette_reset(), dlgend(), setshow();
VOID prntat(), timer_set_deadline(), tw_init(), tw_setcursor(), tw_clear(), tw_noop();
VOID save_save_game(), save_load_game(), save_clear_state(), cargo_init_holds(), cargo_select(), cargo_add(), fileproc();
VOID start_song(), game_state_set_long(), game_state_set_word(), game_state_bit_set(), bank_log_transaction(), game_noop_hook(), game_noop_hook_6bf6();
LONG dlgrun(), game_state_ptr();
BYTE confirm();
VOID new_game();
WORD Fread();
LONG Fseek();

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

	m = (UBYTE) gsdata[0];
	if (m != 1 && m != 4 && m != 3 && m != 6 && m != 0x7f) {
		if (bridgedirty)
			enc_end();
		ship_repair_heal_reset();
	}
	bridgedirty_clear();
}

WORD menu_options(flag)
BYTE flag;
{
	WORD choice;
	BYTE done;
	LONG t;

	t = timer_remaining(0);
	do {
		if (gsdata[0] != 0x7f) {
			screen_title("Options");
			dlgnew();
			menuexit_clear();
			dlgadd(DI_BUTTON, 0x2ecc, 0x2ed4, "RESUME", DS_CLOSE, DA_KEY, 'r',
			    DI_BUTTON, 0x2ed4, 0x2ed4, "SAVE", DS_CLOSE, DA_KEY, 's',
			    DI_BUTTON, 0x2edc, 0x2ed4, "LOAD", DS_CLOSE, DA_KEY, 'l',
			    DI_BUTTON, 0x2ee4, 0x2ed4, "NEW", DS_CLOSE, DA_KEY, 'n',
			    DI_BUTTON, 0x2eec, 0x2ed4, "QUIT", DS_CLOSE, DA_KEY, 'q', 0);
			dlgadd(DI_CHECK, 0x2ef8, 0x2ece, "SOUND ON", DA_CALL, sndtoggle, DA_KEY, 19, 0);
			if (soundon)
				DLItem(5, DS_ON);
			if (gameover) {
				start_song(6);
				dlgeach(0, 1, DS_DISABLED);
				prntat(0x2ec2, 0x2ebc, 18, "    GAME OVER:");
				switch (gameover) {
				case 1:
					prntat(0x2ec6, 0x1f54, 18, "  SHIP INCINERATED IN FLARE");
					break;
				case 2:
					prntat(0x2ec6, 0x1f54, 18, "      CREW DIED IN COMBAT");
					break;
				case 3:
					prntat(0x2ec6, 0x1f54, 18, "   CREW DIED ON PLANETSIDE");
					break;
				case 4:
					prntat(0x2ec6, 0x1f54, 18, "         HULL MELTED");
					break;
				case 5:
					prntat(0x2ec6, 0x1f54, 18, "  SHIP DESTROYED IN COMBAT");
					break;
				case 6:
					prntat(0x2ec6, 0x1f54, 18, "         OUT OF FUEL");
					break;
				case 7:
					prntat(0x2ec6, 0x1f54, 18, "SHIP CRUSHED BY HIGH GRAVITY");
					break;
				case 8:
					prntat(0x2ec6, 0x1f54, 18, "         OUT OF FUEL");
					break;
				}
			}
			if (!flag)
				DLItem(1, DS_DISABLED);
			dlgdraw(-1);
			palette_reset();
			choice = dlgrun(0L, 0L);
			if (!choice) {
				timer_set_deadline(0, timrd() + t);
				return 1;
			}
		} else
			choice = 2;
		screen_title("Options");
		dlgnew();
		dlgadd(DI_RADIOGRP, 6, DA_VAR, &saveslot,
		    DI_RADIO, 0x2ed4, 0x2ed2, "Game 1", DA_KEY, '1', DA_IMG, 21,
		    DI_RADIO, 0x2eda, 0x2ed2, "Game 2", DA_KEY, '2', DA_IMG, 21,
		    DI_RADIO, 0x2ee0, 0x2ed2, "Game 3", DA_KEY, '3', DA_IMG, 21,
		    DI_RADIO, 0x2ee6, 0x2ed2, "Game 4", DA_KEY, '4', DA_IMG, 21,
		    DI_RADIO, 0x2eec, 0x2ed2, "Game 5", DA_KEY, '5', DA_IMG, 21,
		    DI_RADIO, 0x2ef2, 0x2ebe, "DON'T SAVE GAME", DA_KEY, 'd', DA_IMG, 21, 0);
		dlgadd(DI_BUTTON, 0x26fd, 0x2ec0, "SAVE", DS_EXIT, DA_KEY, '@',
		    DI_BUTTON, 0x26fd, 0x2ee4, "CANCEL", DS_EXIT, DA_CALL, menuexit_set, DA_KEY, '#', 0);
		switch (choice) {
		case 1:
			prntat(0x2eca, 0x2ec2, 18, " SAVE GAME AS ");
			DLItem(6, DS_HIDDEN);
			break;
		case 2:
			prntat(0x2eca, 0x2ec4, 18, "   LOAD GAME   ");
			DLItem(7, DA_TEXT, "LOAD");
			DLItem(6, DS_HIDDEN);
			if (gsdata[0] == 0x7f)
				DLItem(8, DS_DISABLED);
			break;
		case 3:
			prntat(0x2eca, 0x2ec4, 18, "CREATE NEW GAME");
			DLItem(7, DA_TEXT, "NEW");
			DLItem(6, DS_HIDDEN);
			break;
		case 4:
			prntat(0x2eca, 0x2ec2, 18, "  SAVE GAME AS ");
			if (gameover || !flag) {
				dlgeach(1, 5, DS_DISABLED);
				saveslot = 6;
				DLItem(6, DS_ON);
			}
			DLItem(7, DA_TEXT, "QUIT");
			break;
		}
		dlgdraw(-1);
		palette_reset();
		setshow(-1);
		do {
			done = -1;
			dlgrun(0L, 0L);
			if (!menuexit) {
				switch (choice) {
				case 1:
					save_save_game(saveslot - 1);
					break;
				case 2:
					flushbridge();
					save_load_game(saveslot - 1);
					break;
				case 3:
					flushbridge();
					setshow(-1);
					tw_init(0x2f06, 0x1f44, 2, 38, 1, -1);
					tw_setcursor(0, 10);
					if (confirm("Discard Game %d?", saveslot))
						new_game(saveslot - 1);
					else
						done = 0;
					tw_clear();
					tw_noop();
					break;
				case 4:
					if (saveslot <= 5)
						save_save_game(saveslot - 1);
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
	case 1:
		return 1;
	case 2:
		return 0;
	case 3:
		return 0;
	case 4:
		return -1;
	}
}

BYTE artifax_cb(fh)
WORD fh;
{
	return Fread(fh, game_state_ptr(0x2a2), 0x290) == 0x290;
}

WORD encntrs_cb(fh)
WORD fh;
{
	if (Fseek(fh, 0xccL, 0) < 0)
		return 0;
	if (Fread(fh, game_state_ptr(0xcf6), 0x4f8) != 0x4f8)
		return 0;
	return -1;
}

VOID new_game(slot)
WORD slot;
{
	WORD i, unused;

	save_clear_state();
	cargo_init_holds();
	gsdata[0] = 4;
	gs_sub = 8;
	gs_walk_x = 6;
	gs_walky = 0xc2;
	gs_engine = 1;
	eng_hp = 100;
	gs_armor_cond = 100;
	comm_hp = 100;
	gs_sensor_cond = 100;
	game_state_set_long(0x1e, 12000L);
	bank_log_transaction(2, -200L);
	for (i = 0x248; i <= 0x252; i += 2)
		game_state_set_word(i, -1);
	game_state_bit_set(0x55b, 4);
	game_state_bit_set(0x55b, 5);
	game_state_bit_set(0x55b, 50);
	game_state_bit_set(0x55b, 51);
	gal_x = 100;
	gal_y = 125;
	planet_orbit = 3;
	heading = 8;
	game_state_set_word(0xcf4, 0x7fff);
	fileproc('A', "artifax.dat", 0, artifax_cb);
	game_state_set_word(0x56c, 61);
	game_state_set_word(0x56e, 0);
	game_state_set_word(0x570, 0);
	game_state_set_word(0x5ec, 0x2b1);
	game_state_set_word(0x5ee, 0);
	game_state_set_word(0x5f0, 0);
	cargo_select(0);
	cargo_add(1, 6, 200);
	cargo_select(1);
	cargo_add(2, 4);
	cargo_add(2, 5);
	fileproc('A', "encntrs.dat", 0, encntrs_cb);
	save_save_game(slot);
	game_noop_hook();
	game_noop_hook_6bf6();
}
