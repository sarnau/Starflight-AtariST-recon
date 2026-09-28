/*
 * o0_personnel.c - the Personnel screen of the Starport.
 *
 * Original: O00.OVL code hunk, O0:0x29F6..0x30A8 (1714 bytes, one function; strings in the data hunk: +s).
 *
 *   O0:29F6  personnel_screen   browse the crew records (25 max) with the Next / Previous areas; buttons Add (name, race),
 *                               Train (a skill Once / Fully for 300 Mu per session), Delete, Exit; logs the change of the
 *                               balance as a Personnel transaction (bank type 1); returns 8 after Exit           (Ghidra: personnel_screen)
 *
 * The dialog items (port.h): main dialog PSI_* (Add, Train, Delete, Exit, the Next / Previous areas, the image button to
 * leave), race dialog PSR_*, training dialog PTR_* (skill group, the five skills, Done, leave, Once, Fully, Next / Previous).
 */
#include "sf.h"
#include "dlgitem.h"
#include "gs.h"
#include "gfx.h"
#include "port.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

WORD dlgrun();
VOID pers_clear_buttons();
VOID pers_init_new_crew();
VOID pers_update_train_buttons(), pers_train_once(), pers_train_fully();
VOID pers_next_train(), pers_prev_train(), crew_delete_record();

WORD personnel_screen()
{
	LONG credits0;
	WORD choice, off;
	BYTE name[15];

	credits0 = game_state_get_long(GS_CREDITS);
	screen_title("Personnel");
	pers_tall = -1;
	pers_draw_frame();
	if (gsdata[GS_CREW])
		pers_cur = 0;
	else
		pers_cur = -1;
	do {
		pers_clear_buttons();
		dlgnew();
		dlgadd(DI_BUTTON, AT_FAR(-9), AT_MID(-72), "Add", DA_KEY, 'a', DS_CLOSE,
		    DI_BUTTON, AT_FAR(-9), AT_MID(-32), "Train", DA_KEY, 't', DS_CLOSE,
		    DI_BUTTON, AT_FAR(-9), AT_MID(8), "Delete", DA_KEY, 'd', DS_CLOSE,
		    DI_BUTTON, AT_FAR(-9), AT_MID(48), "Exit", DA_KEY, 'e', DS_CLOSE,
		    0);
		dlgadd(DI_AREA, AT_MID(-36), AT_MID(-16), 4, 32, DA_CALL, pers_next_record, DA_KEY, K_RIGHT, DA_KEY2, 'n',
		    DI_AREA, AT_MID(-36), AT_MID(24), 4, 32, DA_CALL, pers_prev_record, DA_KEY, K_LEFT, DA_KEY2, 'p',
		    DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE,
		    0);
		if (gsdata[GS_CREW + 24 * CR_SIZE])
			DLItem(PSI_ADD, DS_DISABLED);
		DLItem(PSI_TRAIN, DS_DISABLED);
		if (pers_cur < 0)
			DLItem(PSI_DELETE, DS_DISABLED);
		else
			pers_show_record(-1);
		dlgdraw(-1);
		palette_reset();
		setshow(-1);
		choice = dlgrun(0L, NULL);
		switch (choice) {
		case PSI_ADD:
			for (pers_cur = 0; gsdata[pers_cur * CR_SIZE + GS_CREW]; pers_cur++)
				;
			gsdata[pers_cur * CR_SIZE + GS_CREW + CR_RACE] = -1;
			pers_show_record(0);
			off = pers_cur * CR_SIZE;
			pers_clear_buttons();
			msgopen(AT_FAR(-8), 4);
			msgcolr(-2);
			name[1] = 0;
			name[0] = 0;
			if (inpline("Crew member's Name:", name, 14)) {
				game_state_set_string(off + GS_CREW, 15, name);
				pers_clear_buttons();
				pers_init_new_crew(PSR_HUMAN);
				dlgnew();
				dlgadd(DI_BUTTON, AT_FAR(-9), AT_FAR(-36), "OK", DA_KEY, '@', DS_CLOSE,
				    DI_RADIOGRP, 5,
				    DI_RADIO, AT_FAR(-10), AT_MID(-70), "Human", DA_CALL, pers_init_new_crew, DA_KEY, 'h',
				    DI_RADIO, AT_FAR(-6), AT_MID(-70), "Velox", DA_CALL, pers_init_new_crew, DA_KEY, 'v',
				    DI_RADIO, AT_FAR(-10), AT_MID(-38), "Thrynn", DA_CALL, pers_init_new_crew, DA_KEY, 't',
				    DI_RADIO, AT_FAR(-6), AT_MID(-38), "Elowan", DA_CALL, pers_init_new_crew, DA_KEY, 'e',
				    DI_RADIO, AT_FAR(-10), AT_MID(-2), "Android", DA_CALL, pers_init_new_crew, DA_KEY, 'a',
				    0);
				dlgadd(DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE, 0);
				if (dlgrun(0L, NULL)) {
					choice = 4;	/* any value above PSI_EXIT: leave (not an item) */
					gsdata[off + GS_CREW] = 0;
				}
			} else
				pers_cur--;
			msgclose();
			break;
		case PSI_TRAIN:
			pers_clear_buttons();
			prntat(AT_FAR(-50), AT_MID(-68), INK(CLR_BLACK, CLR_GREY), "Cost: 300 Mu/Session");
			prntat(AT_FAR(-20), AT_MID(-68), INK(CLR_BLACK, CLR_GREY), "Balance: %8l Mu", game_state_get_long(GS_CREDITS));
			dlgnew();
			dlgadd(DI_RADIOGRP, 5, DA_VAR, skilldone,
			    DI_RADIO, AT_MID(-22), AT_MID(-70), "", DA_H, 30, DA_KEY, 's', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
			    DI_RADIO, AT_MID(-18), AT_MID(-70), "", DA_H, 30, DA_KEY, 'n', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
			    DI_RADIO, AT_MID(-14), AT_MID(-70), "", DA_H, 30, DA_KEY, 'e', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
			    DI_RADIO, AT_MID(-10), AT_MID(-70), "", DA_H, 30, DA_KEY, 'c', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
			    0);
			dlgadd(DI_RADIO, AT_MID(-6), AT_MID(-70), "", DA_H, 30, DA_KEY, 'm', DA_IMG, IMG(TG_ALWAYS, AL_ROUND),
			    DI_BUTTON, AT_FAR(-9), AT_MID(44), "Done", DA_KEY, 'd', DS_CLOSE,
			    DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE,
			    DI_BUTTON, AT_FAR(-9), AT_MID(-20), "Once", DA_KEY, 'o', DA_CALL, pers_train_once,
			    DI_BUTTON, AT_FAR(-9), AT_MID(12), "Fully", DA_KEY, 'f', DA_CALL, pers_train_fully,
			    0);
			dlgadd(DI_AREA, AT_MID(-36), AT_MID(-16), 4, 32, DA_CALL, pers_next_train, DA_KEY, K_RIGHT, DA_KEY2, 'n',
			    DI_AREA, AT_MID(-36), AT_MID(24), 4, 32, DA_CALL, pers_prev_train, DA_KEY, K_LEFT, DA_KEY2, 'p',
			    0);
			pers_update_train_buttons();
			if (dlgrun(0L, NULL) == PTR_OPTIONS)
				choice = 4;	/* any value above PSI_EXIT: leave (not an item) */
			pers_show_record(0);
			fillrec(AT_FAR(-50), AT_MID(-68), AT_FAR(-50), AT_MID(12), CLR_GREY);
			fillrec(AT_FAR(-20), AT_MID(-68), AT_FAR(-16), AT_MID(12), CLR_GREY);
			fillrec(AT_MID(-22), AT_MID(-70), AT_MID(-2), AT_MID(-64), CLR_GREY);
			break;
		case PSI_DELETE:
			pers_clear_buttons();
			msgopen(AT_FAR(-8), 4);
			msgcolr(-2);
			if (confirm_at(AT_FAR(-8), AT(8), "Delete this crew member?")) {
				crew_delete_record(pers_cur);
				if (!gsdata[pers_cur * CR_SIZE + GS_CREW])
					pers_cur--;
				if (pers_cur < 0)
					pers_draw_frame();
			}
			msgclose();
			break;
		}
		if (choice < PSI_EXIT) {
			scrcopy();
			setshow(0);
		}
	} while (choice < PSI_EXIT);
	msgclose();
	bank_log_transaction(1, game_state_get_long(GS_CREDITS) - credits0);
	return choice == PSI_EXIT ? 8 : 0;
}
