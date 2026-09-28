/*
 * o0_pers_panel.c - Personnel, part 1: the record panel frame and the Next / Previous record buttons.
 *
 * Original: O00.OVL code hunk, O0:0x1CAA..0x1FFA (848 bytes, three functions; strings in the data hunk: +s).
 * The panel is shared by the Personnel screen (pers_wide = -1: the panel sits higher and shows the racial details Type, Avg. Ht.,
 * Avg. Wt. and the race picture, and the training button logic runs) and the Crew Assignment screen (pers_wide = 0).
 * pers_cur (D:9DD8) is the record shown (0..24, -1 none).
 *
 *   O0:1CAA  pers_draw_frame   frame of the record panel and its labels                   (Ghidra: personnel_draw_record_frame)
 *   O0:1F68  pers_next_record  next used record, wrapping to 0; redraw                     (personnel_next_record)
 *   O0:1FB4  pers_prev_record  previous used record, wrapping to the last; redraw          (personnel_prev_record)
 */
#include "sf.h"
#include "gs.h"
#include "gfx.h"
#include "port.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"



VOID pers_draw_frame()
{
	WORD y0, y1, ph, pw;

	y0 = pers_wide ? AT_MID(-36) : AT_MID(2);
	y1 = (pers_wide ? 0x4a : 0x24) + y0;
	fillrec(y0 + 4, AT_MID(-74), y1, AT_MID(74), CLR_GREY);
	scalrel(y0 + 4, AT_MID(-74), 1, 1, &ph, &pw);
	fillrec(y0 + 4, AT_MID(-74), ph, AT_MID(74), CLR_BLACK);
	fillrec(y0 + 4, AT_MID(-74), y1, pw, CLR_BLACK);
	scalrel(y1, AT_MID(74), HALVES(-1), HALVES(-1), &ph, &pw);
	fillrec(ph, AT_MID(-74), y1, AT_MID(74), CLR_BLACK);
	fillrec(y0 + 4, pw, y1, AT_MID(74), CLR_BLACK);
	Tdraw(y0, AT_MID(-64), TG_SCREEN, PORT_TABS);
	prntat(y0, AT_MID(-56), INK(CLR_BLACK, CLR_GREY), "File #");
	prntat(y0, AT_MID(-8), INK(CLR_BLACK, CLR_GREY), "Next");
	prntat(y0, AT_MID(24), INK(CLR_BLACK, CLR_GREY), "Previous");
	prntat(y0 + 10, AT_MID(-68), INK(CLR_BLACK, CLR_GREY), "Skills:");
	prntat(y0 + 0xe, AT_MID(-64), INK(CLR_BLACK, CLR_GREY), "Science       :");
	prntat(y0 + 0x12, AT_MID(-64), INK(CLR_BLACK, CLR_GREY), "Navigation    :");
	prntat(y0 + 0x16, AT_MID(-64), INK(CLR_BLACK, CLR_GREY), "Engineering   :");
	prntat(y0 + 0x1a, AT_MID(-64), INK(CLR_BLACK, CLR_GREY), "Communications:");
	prntat(y0 + 0x1e, AT_MID(-64), INK(CLR_BLACK, CLR_GREY), "Medicine      :");
	prntat(y0 + 6, AT_MID(8), INK(CLR_BLACK, CLR_GREY), "Vitality:   %%");
	prntat((pers_wide ? 0xa : 0xe) + y0, AT_MID(16), INK(CLR_BLACK, CLR_GREY), "Race:");
	prntat((pers_wide ? 0xe : 0x16) + y0, AT_MID(16), INK(CLR_BLACK, CLR_GREY), "Durability:");
	prntat((pers_wide ? 0x12 : 0x1e) + y0, AT_MID(16), INK(CLR_BLACK, CLR_GREY), "Lrn. Rate :");
	if (pers_wide) {
		prntat(y0 + 0x2e, AT_MID(-68), INK(CLR_BLACK, CLR_GREY), "Type    :");
		prntat(y0 + 0x34, AT_MID(-68), INK(CLR_BLACK, CLR_GREY), "Avg. Ht.:");
		prntat(y0 + 0x3a, AT_MID(-68), INK(CLR_BLACK, CLR_GREY), "Avg. Wt.:");
	}
}

VOID pers_next_record(arg)
WORD arg;
{
	if (pers_cur >= 0) {
		if (pers_cur < 25 && gsdata[(pers_cur + 1) * CR_SIZE + GS_CREW])
			pers_cur++;
		else
			pers_cur = 0;
		pers_show_record(arg >= 0 ? 1 : 0);
	}
}

VOID pers_prev_record(arg)
WORD arg;
{
	if (pers_cur >= 0) {
		if (pers_cur > 0)
			pers_cur--;
		else
			for (pers_cur = 24; !gsdata[pers_cur * CR_SIZE + GS_CREW]; pers_cur--)
				;
		pers_show_record(-1);
	}
}
