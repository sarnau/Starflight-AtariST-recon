/*
 * o0_crew.c - the Crew Assignment screen of the Starport.
 *
 * Original: O00.OVL code hunk, O0:0x30A8..0x3452 (938 bytes, four functions; strings in the data hunk: +s).
 * Six posts (Captain, Science Officer, Navigator, Engineer, Communications, Doctor), each holding the byte offset of a crew
 * record (GS+0x248, -1 = vacant).  The record panel (o0_pers_a / o0_pers_b, the narrow layout) shows the chosen crew member.
 *
 *   O0:30A8  crew_show_assignments  the names of the six post holders                       (Ghidra: crew_show_assignments)
 *   O0:3124  crew_select_position   radio callback: show the crew member of the selected post   (crew_select_position)
 *   O0:317C  crew_assign_selected   Assign button: the record on display takes the selected post   (crew_assign_selected)
 *   O0:31D4  crew_assignment_screen  the dialog; returns 8 after Quit (or when nobody is on file)  (crew_assignment_screen)
 */
#include "sf.h"
#include "w13_ui.h"
#include "w13_gs.h"

extern WORD pers_cur;		/* D:9DD8 */
extern BYTE pers_wide;		/* D:9DDA */

BYTE *game_state_ptr();
WORD dlgget(), strlen(), dlgrun();
VOID prntat(), pers_show_record(), pers_next_record(), game_state_set_word(), DLItem(), screen_title(), pers_draw_frame();
VOID dlgnew(), dlgadd(), dlgdraw(), palette_reset(), setshow(), msgopen(), msgcolr(), msg(), msgclose(), kbwait();
VOID crew_show_assignments(), crew_select_position(), crew_assign_selected(), pers_prev_record();

VOID crew_show_assignments()
{
	WORD i, rec;
	BYTE *name;

	for (i = 0; i < 6; i++) {
		rec = *(WORD *) &gsdata[i + i + GS_POSTS];
		if (rec >= 0) {
			name = game_state_ptr(rec + GS_CREW);
			prntat(i * 6 + 0x2ebc, 0x2ef0, -2, "%s%( %)", name, 14 - strlen(name));
		}
	}
}

VOID crew_select_position(item)
WORD item;
{
	WORD k;

	k = dlgget(0, 0x24) - 1;
	k = *(WORD *) &gsdata[k + k + GS_POSTS];
	if (k >= 0) {
		pers_cur = k / CR_SIZE;
		pers_show_record(0);
	} else
		pers_next_record(-1);
}

VOID crew_assign_selected(item)
WORD item;
{
	WORD k;

	k = dlgget(0, 0x24) - 1;
	game_state_set_word(k + k + GS_POSTS, pers_cur * CR_SIZE);
	crew_show_assignments();
	DLItem(k < 5 ? k + 2 : 1, 4);
}

WORD crew_assignment_screen()
{
	WORD r;

	screen_title("Crew Assignment");
	pers_wide = 0;
	pers_cur = *(WORD *) &gsdata[GS_POSTS] / CR_SIZE;
	if (pers_cur < 0)
		pers_cur = 0;
	pers_draw_frame();
	if (gsdata[GS_CREW]) {
		pers_show_record(0);
		dlgnew();
		dlgadd(DI_RADIOGRP, 6,
		    DI_RADIO, 0x2ebc, 0x2ea2, "Captain", DA_H, 8, DA_CALL, crew_select_position, DA_KEY, 'c',
		    DI_RADIO, 0x2ec2, 0x2ea2, "Science Officer", DA_CALL, crew_select_position, DA_KEY, 's',
		    DI_RADIO, 0x2ec8, 0x2ea2, "Navigator", DA_H, 4, DA_CALL, crew_select_position, DA_KEY, 'n',
		    0);
		dlgadd(DI_RADIO, 0x2ece, 0x2ea2, "Engineer", DA_H, 6, DA_CALL, crew_select_position, DA_KEY, 'e',
		    DI_RADIO, 0x2ed4, 0x2ea2, "Communications", DA_CALL, crew_select_position, DA_KEY, 'o',
		    DI_RADIO, 0x2eda, 0x2ea2, "Doctor", DA_H, 0xa, DA_CALL, crew_select_position, DA_KEY, 'd',
		    0);
		dlgadd(DI_BUTTON, 0x2707, 0x2e9c, "Assign", DA_CALL, crew_assign_selected, DA_KEY, '@', DA_KEY2, 'a',
		    DI_BUTTON, 0x2707, 0x2f0c, "Quit", DA_KEY, 'q', DS_CLOSE,
		    DI_AREA, 0x2ee2, 0x2ed0, 4, 0x20, DA_CALL, pers_next_record, DA_KEY, 0x102,
		    DI_AREA, 0x2ee2, 0x2ef8, 4, 0x20, DA_CALL, pers_prev_record, DA_KEY, 0x106,
		    DI_BUTTON, 0x1f48, 0x2e90, (BYTE *) 0, DA_IMG, 0x34, DA_KEY, '#', DS_CLOSE,
		    0);
		crew_show_assignments();
		dlgdraw(-1);
		palette_reset();
		setshow(-1);
		r = (dlgrun(0L, 0L) == 8);
	} else {
		msgopen(0x2705, 2);
		msgcolr(-2);
		msg("Please report to Personnel: There are");
		msgclose();
		msg("no living crew members on file!");
		palette_reset();
		setshow(-1);
		kbwait();
		r = 1;
	}
	msgclose();
	return r ? 8 : 0;
}
