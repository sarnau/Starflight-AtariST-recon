/*
 * o0_pers_a.c - Personnel, part 1: the record panel frame and the Next / Previous record buttons.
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
#include "w13_gs.h"

WORD pers_cur;		/* D:9DD8 crew record shown */
BYTE pers_wide;		/* D:9DDA panel layout: -1 Personnel screen (with race details), 0 Crew Assignment */
WORD skillok[6];	/* D:9DDC [0] = selected skill (1..5), [1..5] = skill can still be trained */

VOID fillrec(), scalrel(), Tdraw(), prntat(), pers_show_record();

VOID pers_draw_frame()
{
	WORD y0, y1, ph, pw;

	y0 = pers_wide ? 0x2ebc : 0x2ee2;
	y1 = (pers_wide ? 0x4a : 0x24) + y0;
	fillrec(y0 + 4, 0x2e96, y1, 0x2f2a, 9);
	scalrel(y0 + 4, 0x2e96, 1, 1, &ph, &pw);
	fillrec(y0 + 4, 0x2e96, ph, 0x2f2a, 0);
	fillrec(y0 + 4, 0x2e96, y1, pw, 0);
	scalrel(y1, 0x2f2a, 0xf9f, 0xf9f, &ph, &pw);
	fillrec(ph, 0x2e96, y1, 0x2f2a, 0);
	fillrec(y0 + 4, pw, y1, 0x2f2a, 0);
	Tdraw(y0, 0x2ea0, 1, 5);
	prntat(y0, 0x2ea8, 0x90, "File #");
	prntat(y0, 0x2ed8, 0x90, "Next");
	prntat(y0, 0x2ef8, 0x90, "Previous");
	prntat(y0 + 10, 0x2e9c, 0x90, "Skills:");
	prntat(y0 + 0xe, 0x2ea0, 0x90, "Science       :");
	prntat(y0 + 0x12, 0x2ea0, 0x90, "Navigation    :");
	prntat(y0 + 0x16, 0x2ea0, 0x90, "Engineering   :");
	prntat(y0 + 0x1a, 0x2ea0, 0x90, "Communications:");
	prntat(y0 + 0x1e, 0x2ea0, 0x90, "Medicine      :");
	prntat(y0 + 6, 0x2ee8, 0x90, "Vitality:   %%");
	prntat((pers_wide ? 0xa : 0xe) + y0, 0x2ef0, 0x90, "Race:");
	prntat((pers_wide ? 0xe : 0x16) + y0, 0x2ef0, 0x90, "Durability:");
	prntat((pers_wide ? 0x12 : 0x1e) + y0, 0x2ef0, 0x90, "Lrn. Rate :");
	if (pers_wide) {
		prntat(y0 + 0x2e, 0x2e9c, 0x90, "Type    :");
		prntat(y0 + 0x34, 0x2e9c, 0x90, "Avg. Ht.:");
		prntat(y0 + 0x3a, 0x2e9c, 0x90, "Avg. Wt.:");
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
