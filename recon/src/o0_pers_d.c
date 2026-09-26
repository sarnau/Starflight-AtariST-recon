/*
 * o0_pers_d.c - the Personnel screen of the Starport.
 *
 * Original: O00.OVL code hunk, O0:0x29F6..0x30A8 (1714 bytes, one function; strings in the data hunk: +s).
 *
 *   O0:29F6  personnel_screen   browse the crew records (25 max) with the Next / Previous areas; buttons Add (name, race),
 *                               Train (a skill Once / Fully for 300 Mu per session), Delete, Exit; logs the change of the
 *                               balance as a Personnel transaction (bank type 1); returns 8 after Exit           (Ghidra: personnel_screen)
 *
 * The dialog result numbers: main dialog 0 Add, 1 Train, 2 Delete, 3 Exit, 4 / 5 the Next / Previous areas, 6 the image button
 * (leave); training dialog: 0 skill group, 1..5 the skills, 6 Done, 7 leave, 8 Once, 9 Fully.
 */
#include "sf.h"
#include "w13_ui.h"
#include "w13_gs.h"

extern WORD pers_cur;		/* D:9DD8 */
extern BYTE pers_wide;		/* D:9DDA */
extern WORD skillok[];		/* D:9DDC */

BYTE inpline();
WORD dlgrun(), ui_confirm_at();
LONG game_state_get_long();
VOID screen_title(), pers_draw_frame(), pers_clear_panel(), dlgnew(), dlgadd(), DLItem(), pers_show_record(), dlgdraw();
VOID palette_reset(), setshow(), msgopen(), msgcolr(), game_state_set_string(), pers_init_new_crew(), prntat();
VOID pers_update_train_buttons(), pers_train_once(), pers_train_fully(), pers_next_record(), pers_prev_record();
VOID pers_next_train(), pers_prev_train(), fillrec(), crew_delete_record(), msgclose(), scrcopy(), bank_log_transaction();

WORD personnel_screen()
{
	LONG credits0;
	WORD choice, off;
	BYTE name[15];

	credits0 = game_state_get_long(GS_CREDITS);
	screen_title("Personnel");
	pers_wide = -1;
	pers_draw_frame();
	if (gsdata[GS_CREW])
		pers_cur = 0;
	else
		pers_cur = -1;
	do {
		pers_clear_panel();
		dlgnew();
		dlgadd(DI_BUTTON, 0x2707, 0x2e98, "Add", DA_KEY, 'a', DS_CLOSE,
		    DI_BUTTON, 0x2707, 0x2ec0, "Train", DA_KEY, 't', DS_CLOSE,
		    DI_BUTTON, 0x2707, 0x2ee8, "Delete", DA_KEY, 'd', DS_CLOSE,
		    DI_BUTTON, 0x2707, 0x2f10, "Exit", DA_KEY, 'e', DS_CLOSE,
		    0);
		dlgadd(DI_AREA, 0x2ebc, 0x2ed0, 4, 0x20, DA_CALL, pers_next_record, DA_KEY, 0x102, DA_KEY2, 'n',
		    DI_AREA, 0x2ebc, 0x2ef8, 4, 0x20, DA_CALL, pers_prev_record, DA_KEY, 0x106, DA_KEY2, 'p',
		    DI_BUTTON, 0x1f48, 0x2e90, (BYTE *) 0, DA_IMG, 0x34, DA_KEY, '#', DS_CLOSE,
		    0);
		if (gsdata[GS_CREW + 24 * CR_SIZE])
			DLItem(0, 0x10);
		DLItem(1, 0x10);
		if (pers_cur < 0)
			DLItem(2, 0x10);
		else
			pers_show_record(-1);
		dlgdraw(-1);
		palette_reset();
		setshow(-1);
		choice = dlgrun(0L, 0L);
		switch (choice) {
		case 0:
			for (pers_cur = 0; gsdata[pers_cur * CR_SIZE + GS_CREW]; pers_cur++)
				;
			gsdata[pers_cur * CR_SIZE + GS_CREW + 0x15] = -1;
			pers_show_record(0);
			off = pers_cur * CR_SIZE;
			pers_clear_panel();
			msgopen(0x2708, 4);
			msgcolr(-2);
			name[1] = 0;
			name[0] = 0;
			if (inpline("Crew member's Name:", name, 14)) {
				game_state_set_string(off + GS_CREW, 15, name);
				pers_clear_panel();
				pers_init_new_crew(2);
				dlgnew();
				dlgadd(DI_BUTTON, 0x2707, 0x26ec, "OK", DA_KEY, '@', DS_CLOSE,
				    DI_RADIOGRP, 5,
				    DI_RADIO, 0x2706, 0x2e9a, "Human", DA_CALL, pers_init_new_crew, DA_KEY, 'h',
				    DI_RADIO, 0x270a, 0x2e9a, "Velox", DA_CALL, pers_init_new_crew, DA_KEY, 'v',
				    DI_RADIO, 0x2706, 0x2eba, "Thrynn", DA_CALL, pers_init_new_crew, DA_KEY, 't',
				    DI_RADIO, 0x270a, 0x2eba, "Elowan", DA_CALL, pers_init_new_crew, DA_KEY, 'e',
				    DI_RADIO, 0x2706, 0x2ede, "Android", DA_CALL, pers_init_new_crew, DA_KEY, 'a',
				    0);
				dlgadd(DI_BUTTON, 0x1f48, 0x2e90, (BYTE *) 0, DA_IMG, 0x34, DA_KEY, '#', DS_CLOSE, 0);
				if (dlgrun(0L, 0L)) {
					choice = 4;
					gsdata[off + GS_CREW] = 0;
				}
			} else
				pers_cur--;
			msgclose();
			break;
		case 1:
			pers_clear_panel();
			prntat(0x26de, 0x2e9c, 0x90, "Cost: 300 Mu/Session");
			prntat(0x26fc, 0x2e9c, 0x90, "Balance: %8l Mu", game_state_get_long(GS_CREDITS));
			dlgnew();
			dlgadd(DI_RADIOGRP, 5, DA_VAR, skillok,
			    DI_RADIO, 0x2eca, 0x2e9a, "", DA_H, 0x1e, DA_KEY, 's', DA_IMG, 0x15,
			    DI_RADIO, 0x2ece, 0x2e9a, "", DA_H, 0x1e, DA_KEY, 'n', DA_IMG, 0x15,
			    DI_RADIO, 0x2ed2, 0x2e9a, "", DA_H, 0x1e, DA_KEY, 'e', DA_IMG, 0x15,
			    DI_RADIO, 0x2ed6, 0x2e9a, "", DA_H, 0x1e, DA_KEY, 'c', DA_IMG, 0x15,
			    0);
			dlgadd(DI_RADIO, 0x2eda, 0x2e9a, "", DA_H, 0x1e, DA_KEY, 'm', DA_IMG, 0x15,
			    DI_BUTTON, 0x2707, 0x2f0c, "Done", DA_KEY, 'd', DS_CLOSE,
			    DI_BUTTON, 0x1f48, 0x2e90, (BYTE *) 0, DA_IMG, 0x34, DA_KEY, '#', DS_CLOSE,
			    DI_BUTTON, 0x2707, 0x2ecc, "Once", DA_KEY, 'o', DA_CALL, pers_train_once,
			    DI_BUTTON, 0x2707, 0x2eec, "Fully", DA_KEY, 'f', DA_CALL, pers_train_fully,
			    0);
			dlgadd(DI_AREA, 0x2ebc, 0x2ed0, 4, 0x20, DA_CALL, pers_next_train, DA_KEY, 0x102, DA_KEY2, 'n',
			    DI_AREA, 0x2ebc, 0x2ef8, 4, 0x20, DA_CALL, pers_prev_train, DA_KEY, 0x106, DA_KEY2, 'p',
			    0);
			pers_update_train_buttons();
			if (dlgrun(0L, 0L) == 7)
				choice = 4;
			pers_show_record(0);
			fillrec(0x26de, 0x2e9c, 0x26de, 0x2eec, 9);
			fillrec(0x26fc, 0x2e9c, 0x2700, 0x2eec, 9);
			fillrec(0x2eca, 0x2e9a, 0x2ede, 0x2ea0, 9);
			break;
		case 2:
			pers_clear_panel();
			msgopen(0x2708, 4);
			msgcolr(-2);
			if (ui_confirm_at(0x2708, 0x1f48, "Delete this crew member?")) {
				crew_delete_record(pers_cur);
				if (!gsdata[pers_cur * CR_SIZE + GS_CREW])
					pers_cur--;
				if (pers_cur < 0)
					pers_draw_frame();
			}
			msgclose();
			break;
		}
		if (choice < 3) {
			scrcopy();
			setshow(0);
		}
	} while (choice < 3);
	msgclose();
	bank_log_transaction(1, game_state_get_long(GS_CREDITS) - credits0);
	return choice == 3 ? 8 : 0;
}
