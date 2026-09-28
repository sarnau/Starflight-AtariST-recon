/*
 * o0_pers_record.c - Personnel, part 2: a new crew member's racial base values, the training cap and the record display.
 *
 * Original: O00.OVL code hunk, O0:0x1FFA..0x25A4 (1450 bytes, three functions; strings in the data hunk: +s).
 * pers_init_new_crew ends with a `bsr.b' to pers_show_record (same source file).
 *
 *   O0:1FFA  pers_init_new_crew  race = item - PSR_HUMAN, vitality 100, the five skills from the racial table; redraw
 *                                                                                         (Ghidra: personnel_init_new_crew)
 *   O0:2074  pers_skill_cap      highest value a skill can be trained to for a race (0 when the race cannot learn):
 *                                base 0 -> 100, 10 -> 150, 30 -> 200, 50 -> 250 (the manual's Inherent Aptitude:
 *                                Poor, Average, Good, Excellent)            (personnel_skill_cap)
 *   O0:20D8  pers_show_record    draw the current record: number, name, skills, vitality, race, durability, learn rate (and,
 *                                on the wide panel, type, height, weight and the race picture); mark which skills can still be
 *                                trained in skilldone[]                                      (personnel_show_record)
 *
 * The racial table (resident crew_race_stat(race, k), 9 bytes per race): k 0..4 the five base skills, 5 height (BCD-like,
 * high nibble = metres, low nibble = tenths), 6 weight in KG, 7 durability, 8 learn rate.
 */
#include "sf.h"
#include "gs.h"
#include "dlgitem.h"
#include "gfx.h"
#include "port.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "race.h"

BYTE *crew_race_string();

VOID pers_init_new_crew(item)
WORD item;
{
	WORD off, race, i;

	off = pers_cur * CR_SIZE;
	race = item - PSR_HUMAN;
	gsdata[off + GS_CREW + CR_RACE] = race;
	gsdata[off + GS_CREW + CR_VITALITY] = 100;
	for (i = 0; i < 5; i++)
		gsdata[off + i + GS_CREW + CR_SCIENCE] = crew_race_stat(race, i);
	pers_show_record(0);
}

WORD pers_skill_cap(race, skill)
WORD race, skill;
{
	if (crew_race_stat(race, RSTAT_LEARN) == 0)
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

VOID pers_show_record(trainbtn)
BYTE trainbtn;
{
	WORD y0, race, off, k;

	y0 = pers_tall ? AT_MID(-36) : AT_MID(2);
	prntat(y0, AT_MID(-32), INK(CLR_DKBLUE, CLR_GREY), "%2d", pers_cur + 1);
	off = pers_cur * CR_SIZE;
	race = gsdata[off + CREW_RACE];
	if (race >= NCRACE)
		race = -1;
	prntat(y0 + 6, AT_MID(-68), INK(CLR_DKBLUE, CLR_GREY), "%s%( %)", game_state_ptr(off + CREW_NAME), 14 - strlen(game_state_ptr(off + CREW_NAME)));
	prntat(y0 + 14, AT_MID(-4), INK(CLR_DKBLUE, CLR_GREY), "%3d", gsdata[off + CREW_SCIENCE]);
	prntat(y0 + 18, AT_MID(-4), INK(CLR_DKBLUE, CLR_GREY), "%3d", gsdata[off + CREW_NAVIGATION]);
	prntat(y0 + 22, AT_MID(-4), INK(CLR_DKBLUE, CLR_GREY), "%3d", gsdata[off + CREW_ENGINEERING]);
	prntat(y0 + 26, AT_MID(-4), INK(CLR_DKBLUE, CLR_GREY), "%3d", gsdata[off + CREW_COMMUNICATION]);
	prntat(y0 + 30, AT_MID(-4), INK(CLR_DKBLUE, CLR_GREY), "%3d", gsdata[off + CREW_MEDICINE]);
	prntat(y0 + 6, AT_MID(44), INK(CLR_DKBLUE, CLR_GREY), "%3d", gsdata[off + CREW_VITALITY]);
	prntat((pers_tall ? 10 : 14) + y0, AT_MID(40), INK(CLR_DKBLUE, CLR_GREY), race >= 0 ? crew_race_string(race, 0) : "       ");
	prntat((pers_tall ? 14 : 22) + y0, AT_MID(60), INK(CLR_DKBLUE, CLR_GREY), race >= 0 ? "%2d" : "  ", crew_race_stat(race, RSTAT_DURABILITY));
	prntat((pers_tall ? 18 : 30) + y0, AT_MID(60), INK(CLR_DKBLUE, CLR_GREY), race >= 0 ? "%2d" : "  ", crew_race_stat(race, RSTAT_LEARN));
	if (pers_tall) {
		fillrec(y0 + 24, AT_MID(16), y0 + 72, AT_MID(68), CLR_GREY);
		Tdraw(y0 + 24, AT_MID(16), TG_SCREEN, race);
		prntat(y0 + 46, AT_MID(-28), INK(CLR_DKBLUE, CLR_GREY), race >= 0 ? crew_race_string(race, 1) : "         ");
		k = crew_race_stat(race, RSTAT_HEIGHT);
		prntat(y0 + 52, AT_MID(-28), INK(CLR_DKBLUE, CLR_GREY), race >= 0 ? "%d.%d" : "   ", k >> 4, k & 0xf);
		prntat(y0 + 52, AT_MID(-12), INK(CLR_BLACK, CLR_GREY), "M");
		prntat(y0 + 58, AT_MID(-28), INK(CLR_DKBLUE, CLR_GREY), race >= 0 ? "%d " : "   ", crew_race_stat(race, RSTAT_WEIGHT));
		prntat(y0 + 58, (crew_race_stat(race, RSTAT_WEIGHT) > 100 ? 4 : 0) + AT_MID(-16), INK(CLR_BLACK, CLR_GREY), "KG ");
		if (trainbtn)
			DLItem(PSI_TRAIN, DS_DISABLED);
		if (game_state_get_long(GS_CREDITS) >= 300) {
			k = CREW_SCIENCE;
			do {
				if (gsdata[k + off] < pers_skill_cap(race, k - CREW_SCIENCE)) {
					if (trainbtn && DLGet(PSI_TRAIN, DS_DISABLED)) {
						DLItem(PSI_TRAIN, DC_DISABLED);
						skilldone[0] = k - (CREW_SCIENCE - PTR_SKILL1);
					}
					skilldone[k - (CREW_SCIENCE - PTR_SKILL1)] = 0;
				} else
					skilldone[k - (CREW_SCIENCE - PTR_SKILL1)] = 1;
				k++;
			} while (k <= CREW_MEDICINE);
		}
		if (trainbtn)
			DLItem(PSI_TRAIN, DM_DRAW);
	}
}
