/*
 * o0_crew.c - the Crew Assignment screen of the Starport.
 *
 * Original: O00.OVL code hunk, O0:0x30A8..0x3452 (938 bytes, four functions; strings in the data hunk: +s).
 * Six posts (Captain, Science Officer, Navigator, Engineer, Communications, Doctor), each holding the byte offset of a crew
 * record (GS+0x248, -1 = vacant).  The record panel (o0_pers_panel / o0_pers_record, the short layout) shows the chosen crew member.
 *
 *   O0:30A8  crew_show_assignments  the names of the six post holders                       (Ghidra: crew_show_assignments)
 *   O0:3124  crew_select_position   radio callback: show the crew member of the selected post   (crew_select_position)
 *   O0:317C  crew_assign_selected   Assign button: the record on display takes the selected post   (crew_assign_selected)
 *   O0:31D4  crew_assignment_screen  the dialog; returns 8 after Quit (or when nobody is on file)  (crew_assignment_screen)
 */
#include "sf.h"
#include "dlgitem.h"
#include "gs.h"
#include "gfx.h"
#include "port.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

/* the items of the Crew Assignment dialog */
#define CRW_POSTS	0	/* radio group of the posts (di_w: 1 Captain .. 6 Doctor) */
#define CRW_CAPTAIN	1	/* the post radios: Captain */
#define CRW_SCIENCE	2	/* Science Officer */
#define CRW_NAVIGATOR	3	/* Navigator */
#define CRW_ENGINEER	4	/* Engineer */
#define CRW_COMMS	5	/* Communications */
#define CRW_DOCTOR	6	/* Doctor */
#define CRW_ASSIGN	7	/* Assign button */
#define CRW_QUIT	8	/* Quit button */
#define CRW_NEXT	9	/* Next record area */
#define CRW_PREV	10	/* Previous record area */
#define CRW_OPTIONS	11	/* the image button (leave) */

WORD dlgrun();
VOID crew_show_assignments(), crew_select_position(), crew_assign_selected();

VOID crew_show_assignments()
{
	WORD i, rec;
	BYTE *name;

	for (i = 0; i < 6; i++) {
		rec = POST_CREW_AT(i + i);
		if (rec >= 0) {
			name = game_state_ptr(rec + GS_CREW);
			prntat(i * 6 + AT_MID(-36), AT_MID(16), TX_INVERSE, "%s%( %)", name, 14 - strlen(name));
		}
	}
}

VOID crew_select_position(item)
WORD item;
{
	WORD k;

	k = DLGet(CRW_POSTS, DA_W) - CRW_CAPTAIN;
	k = POST_CREW_AT(k + k);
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

	k = DLGet(CRW_POSTS, DA_W) - CRW_CAPTAIN;
	game_state_set_word(k + k + GS_POSTS, pers_cur * CR_SIZE);
	crew_show_assignments();
	DLItem(k < 5 ? k + 2 : CRW_CAPTAIN, DM_RUN);	/* the radio of the next post */
}

WORD crew_assignment_screen()
{
	WORD r;

	screen_title("Crew Assignment");
	pers_tall = 0;
	pers_cur = POST_CREW(POST_CAPTAIN) / CR_SIZE;
	if (pers_cur < 0)
		pers_cur = 0;
	pers_draw_frame();
	if (gsdata[GS_CREW]) {
		pers_show_record(0);
		dlgnew();
		dlgadd(DI_RADIOGRP, 6,
		    DI_RADIO, AT_MID(-36), AT_MID(-62), "Captain", DA_H, 8, DA_CALL, crew_select_position, DA_KEY, 'c',
		    DI_RADIO, AT_MID(-30), AT_MID(-62), "Science Officer", DA_CALL, crew_select_position, DA_KEY, 's',
		    DI_RADIO, AT_MID(-24), AT_MID(-62), "Navigator", DA_H, 4, DA_CALL, crew_select_position, DA_KEY, 'n',
		    0);
		dlgadd(DI_RADIO, AT_MID(-18), AT_MID(-62), "Engineer", DA_H, 6, DA_CALL, crew_select_position, DA_KEY, 'e',
		    DI_RADIO, AT_MID(-12), AT_MID(-62), "Communications", DA_CALL, crew_select_position, DA_KEY, 'o',
		    DI_RADIO, AT_MID(-6), AT_MID(-62), "Doctor", DA_H, 10, DA_CALL, crew_select_position, DA_KEY, 'd',
		    0);
		dlgadd(DI_BUTTON, AT_FAR(-9), AT_MID(-68), "Assign", DA_CALL, crew_assign_selected, DA_KEY, '@', DA_KEY2, 'a',
		    DI_BUTTON, AT_FAR(-9), AT_MID(44), "Quit", DA_KEY, 'q', DS_CLOSE,
		    DI_AREA, AT_MID(2), AT_MID(-16), 4, 32, DA_CALL, pers_next_record, DA_KEY, K_RIGHT,
		    DI_AREA, AT_MID(2), AT_MID(24), 4, 32, DA_CALL, pers_prev_record, DA_KEY, K_LEFT,
		    DI_BUTTON, AT(8), AT_MID(-80), NULL, DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_CLOSE,
		    0);
		crew_show_assignments();
		dlgdraw(-1);
		palette_reset();
		setshow(-1);
		r = (dlgrun(0L, NULL) == CRW_QUIT);
	} else {
		msgopen(AT_FAR(-11), 2);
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
