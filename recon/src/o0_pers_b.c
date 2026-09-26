/*
 * o0_pers_b.c - Personnel, part 2: a new crew member's racial base values, the training cap and the record display.
 *
 * Original: O00.OVL code hunk, O0:0x1FFA..0x25A4 (1450 bytes, three functions; strings in the data hunk: +s).
 * pers_init_new_crew ends with a `bsr.b' to pers_show_record (same source file).
 *
 *   O0:1FFA  pers_init_new_crew  race = item - 2, vitality 100, the five skills from the racial table; redraw
 *                                                                                         (Ghidra: personnel_init_new_crew)
 *   O0:2074  pers_skill_cap      highest value a skill can be trained to for a race (0 when the race cannot learn):
 *                                base 0 -> 100, 10 -> 150, 30 -> 200, 50 -> 250            (personnel_skill_cap)
 *   O0:20D8  pers_show_record    draw the current record: number, name, skills, vitality, race, durability, learn rate (and,
 *                                on the wide panel, type, height, weight and the race picture); mark which skills can still be
 *                                trained in skillok[]                                      (personnel_show_record)
 *
 * The racial table (resident crew_race_stat(race, k), 9 bytes per race): k 0..4 the five base skills, 5 height (BCD-like,
 * tens = m, low nibble = tenths), 6 weight in KG, 7 durability, 8 learn rate.
 */
#include "sf.h"
#include "w13_gs.h"

extern WORD pers_cur;		/* D:9DD8 */
extern BYTE pers_wide;		/* D:9DDA */
extern WORD skillok[];		/* D:9DDC */

WORD crew_race_stat(), strlen(), dlgget();
LONG game_state_get_long();
BYTE *game_state_ptr(), *crew_race_string();
VOID prntat(), fillrec(), Tdraw(), DLItem();
WORD pers_skill_cap();
VOID pers_show_record();

VOID pers_init_new_crew(item)
WORD item;
{
	WORD off, race, i;

	off = pers_cur * CR_SIZE;
	race = item - 2;
	gsdata[off + GS_CREW + 0x15] = race;
	gsdata[off + GS_CREW + 0x14] = 100;
	for (i = 0; i < 5; i++)
		gsdata[off + i + GS_CREW + 0x0f] = crew_race_stat(race, i);
	pers_show_record(0);
}

WORD pers_skill_cap(race, skill)
WORD race, skill;
{
	if (crew_race_stat(race, 8) == 0)
		return 0;
	switch (crew_race_stat(race, skill)) {
	case 0:
		return 100;
	case 10:
		return 150;
	case 30:
		return 200;
	case 50:
		return 250;
	}
	return 0;
}

VOID pers_show_record(flag)
BYTE flag;
{
	WORD y0, race, off, k;

	y0 = pers_wide ? 0x2ebc : 0x2ee2;
	prntat(y0, 0x2ec0, 0x97, "%2d", pers_cur + 1);
	off = pers_cur * CR_SIZE;
	race = gsdata[off + 0x37];
	if (race >= 5)
		race = -1;
	prntat(y0 + 6, 0x2e9c, 0x97, "%s%( %)", game_state_ptr(off + 0x22), 14 - strlen(game_state_ptr(off + 0x22)));
	prntat(y0 + 0xe, 0x2edc, 0x97, "%3d", gsdata[off + 0x31]);
	prntat(y0 + 0x12, 0x2edc, 0x97, "%3d", gsdata[off + 0x32]);
	prntat(y0 + 0x16, 0x2edc, 0x97, "%3d", gsdata[off + 0x33]);
	prntat(y0 + 0x1a, 0x2edc, 0x97, "%3d", gsdata[off + 0x34]);
	prntat(y0 + 0x1e, 0x2edc, 0x97, "%3d", gsdata[off + 0x35]);
	prntat(y0 + 6, 0x2f0c, 0x97, "%3d", gsdata[off + 0x36]);
	prntat((pers_wide ? 0xa : 0xe) + y0, 0x2f08, 0x97, race >= 0 ? crew_race_string(race, 0) : "       ");
	prntat((pers_wide ? 0xe : 0x16) + y0, 0x2f1c, 0x97, race >= 0 ? "%2d" : "  ", crew_race_stat(race, 7));
	prntat((pers_wide ? 0x12 : 0x1e) + y0, 0x2f1c, 0x97, race >= 0 ? "%2d" : "  ", crew_race_stat(race, 8));
	if (pers_wide) {
		fillrec(y0 + 0x18, 0x2ef0, y0 + 0x48, 0x2f24, 9);
		Tdraw(y0 + 0x18, 0x2ef0, 1, race);
		prntat(y0 + 0x2e, 0x2ec4, 0x97, race >= 0 ? crew_race_string(race, 1) : "         ");
		k = crew_race_stat(race, 5);
		prntat(y0 + 0x34, 0x2ec4, 0x97, race >= 0 ? "%d.%d" : "   ", k >> 4, k & 0xf);
		prntat(y0 + 0x34, 0x2ed4, 0x90, "M");
		prntat(y0 + 0x3a, 0x2ec4, 0x97, race >= 0 ? "%d " : "   ", crew_race_stat(race, 6));
		prntat(y0 + 0x3a, (crew_race_stat(race, 6) > 100 ? 4 : 0) + 0x2ed0, 0x90, "KG ");
		if (flag)
			DLItem(1, 0x10);
		if (game_state_get_long(GS_CREDITS) >= 300) {
			k = 0x31;
			do {
				if (gsdata[k + off] < pers_skill_cap(race, k - 0x31)) {
					if (flag && dlgget(1, 0x10)) {
						DLItem(1, 0x18);
						skillok[0] = k - 0x30;
					}
					skillok[k - 0x30] = 0;
				} else
					skillok[k - 0x30] = 1;
				k++;
			} while (k <= 0x35);
		}
		if (flag)
			DLItem(1, 1);
	}
}
