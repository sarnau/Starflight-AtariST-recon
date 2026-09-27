/*
 * o2_crew_vitality.c - the CREW VITALITY panel of the surface screen.
 *
 * Original: O02.OVL, O2:0x11C8..0x1388 (448 bytes; includes the empty function at 0x1380).  Inline strings.
 * crew slot i: the ship record (D:A1CC) holds at 0x248 + 2*i the offset of the crew member's record; +0x22 is the name,
 * +0x36 the vitality (0..100).
 *
 *   O2:11C8  crew_draw_vitality_value  print 100% / .NN% / ..N% / Dead at row y; returns 0 for a dead crew member   (Ghidra: crew_draw_vitality_value)
 *   O2:1276  crew_get_vitality_slot                                                                                  (crew_get_vitality_slot)
 *   O2:12A8  crew_get_name_slot                                                                                      (crew_get_name_slot)
 *   O2:12D8  crew_draw_vitality_panel  ENTRY: name and vitality of the six crew members                              (crew_draw_vitality_panel)
 *   O2:1380  nullproc_o2               empty                                                                         (tv_fn_1380_o2)
 * crew_get_name_slot -> crew_draw_vitality_panel is a bsr.b: one source file.
 */
#include "sf.h"

extern UBYTE gsdata[];			/* D:A1CC */

VOID prntat();
BYTE *game_state_ptr();

WORD crew_draw_vitality_value(y, v)
WORD y, v;
{
	if (v >= 100)
		prntat(y, 0x2f1c, -2, "100%%");
	else if (v >= 10)
		prntat(y, 0x2f1c, -2, ".%2d%%", v);
	else if (v >= 1)
		prntat(y, 0x2f1c, -2, "..%1d%%", v);
	else {
		prntat(y, 0x2f1c, -2, "Dead");
		return 0;
	}
	return -1;
}

WORD crew_get_vitality_slot(i)
WORD i;
{
	i *= 2;
	return gsdata[*(WORD *) &gsdata[i + 0x248] + 0x36];
}

BYTE *crew_get_name_slot(i)
WORD i;
{
	i *= 2;
	return game_state_ptr(*(WORD *) &gsdata[i + 0x248] + 0x22);
}

VOID crew_draw_vitality_panel()
{
	WORD i;
	WORD y;

	prntat(0x1f69, 0x2ee8, -2, "  CREW VITALITY  ");
	y = 0x1f70;
	for (i = 0; i <= 5; i++) {
		prntat(y, 0x2ee4, -2, "..............");
		prntat(y, 0x2ee4, -2, "%s", crew_get_name_slot(i));
		crew_draw_vitality_value(y, crew_get_vitality_slot(i));
		y += 4;
	}
}

VOID nullproc_o2()
{
}
