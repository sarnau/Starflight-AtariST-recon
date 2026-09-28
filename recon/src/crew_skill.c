/*
 * crew_skill.c - crew skills by station and the replacement of dead officers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x7A90..0x7DB8 (808 bytes, five functions, inline strings).  Starflight game code.  The error
 * text names "heal-ov.c" (the doctor's overlay has a copy of the skill lookup).
 *
 * The state block holds six station words at 0x248 (Captain, Science, Navigator, Engineer, Comm, Doctor; the value is the byte
 * offset of that officer's 22-byte crew record, relative to the block), so a station is addressed here by its byte offset
 * 0, 2, ..., 10.  Each crew record: +0x22 name, +0x31..+0x35 the five skills, +0x36 the health (0 = dead).
 *
 *   C:07A90  crew_get_skill(skill 1..5, station)   skill value; error "Invalid skill in heal-ov.c"      (Ghidra: crew_get_skill)
 *   C:07BB4  crew_find_best(skill, &station)       best living officer for a skill; returns found       (crew_find_best)
 *   C:07C4A  crew_announce_replacement(a, b)       "%s has been replaced by %s."                        (crew_announce_replacement)
 *   C:07CC0  crew_replace_officer(a, b)            station a gets station b's officer; redraw in mode 5 (crew_replace_officer)
 *   C:07D0C  crew_fill_vacant_posts                replace every dead officer of stations 1..5 and the captain (crew_fill_vacant_posts)
 */
#include "sf.h"
#include "gs.h"
#include "txt.h"

WORD crew_get_skill(skill, station)
UBYTE skill, station;
{
	switch (skill) {
	case 1:
		return gsdata[*(WORD *) &gsdata[station + GS_POSTS] + CREW_SCIENCE];
	case 2:
		return gsdata[*(WORD *) &gsdata[station + GS_POSTS] + CREW_NAVIGATION];
	case 3:
		return gsdata[*(WORD *) &gsdata[station + GS_POSTS] + CREW_ENGINEERING];
	case 4:
		return gsdata[*(WORD *) &gsdata[station + GS_POSTS] + CREW_COMMUNICATION];
	case 5:
		return gsdata[*(WORD *) &gsdata[station + GS_POSTS] + CREW_MEDICINE];
	default:
		Error("Invalid skill in heal-ov.c");
	}
}

BYTE crew_find_best(skill, pstation)
BYTE skill;
BYTE *pstation;
{
	UBYTE off;
	WORD sk;
	BYTE best, i, found;

	off = 0;
	best = 0;
	found = 0;
	*pstation = 0;
	for (i = 0; i <= 5; i++) {
		if (gsdata[*(WORD *) &gsdata[off + GS_POSTS] + CREW_VITALITY] > 0) {
			sk = crew_get_skill(skill, off);
			if (sk >= best) {
				found = -1;
				best = sk;
				*pstation = off;
			}
		}
		off += 2;
	}
	return found;
}

VOID crew_announce_replacement(a, b)
BYTE a, b;
{
	tw_reset_line_count();
	tw_printf("%s has been replaced by %s.\n",
	    game_state_ptr(*(WORD *) &gsdata[a + GS_POSTS] + CREW_NAME),
	    game_state_ptr(*(WORD *) &gsdata[b + GS_POSTS] + CREW_NAME));
}

VOID crew_replace_officer(a, b)
BYTE a, b;
{
	crew_announce_replacement(a, b);
	game_state_set_word(a + GS_POSTS, *(WORD *) &gsdata[b + GS_POSTS]);
	if (gs_sub == 5)
		crew_draw_vitality_panel();
}

BYTE crew_fill_vacant_posts()
{
	UBYTE off, station, skill;
	BYTE flag;

	flag = 0;
	off = 2;
	for (skill = 1; skill <= 5; skill++) {
		if (gsdata[*(WORD *) &gsdata[off + GS_POSTS] + CREW_VITALITY] <= 0) {
			if (crew_find_best(skill, &station))
				crew_replace_officer(off, station);
			else
				flag = -1;
		}
		off += 2;
	}
	if (gsdata[capt_slot[POST_CAPTAIN] + CREW_VITALITY] <= 0 && !flag)
		crew_replace_officer(0, 2);
	return flag;
}
