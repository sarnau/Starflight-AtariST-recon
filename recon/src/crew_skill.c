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

extern UBYTE gamestate[];	/* D:A1CC */
extern UBYTE ship_mode;		/* D:A1CD */
extern WORD capt_slot;		/* D:A414 = gamestate+0x248: the captain's crew record */

extern VOID Error(), txt_reset_line_count(), txt_printf(), game_state_set_word(), ov2_012d8();
extern BYTE *game_state_ptr();

WORD crew_get_skill(skill, station)
UBYTE skill, station;
{
	switch (skill) {
	case 1:
		return gamestate[*(WORD *) &gamestate[station + 0x248] + 0x31];
	case 2:
		return gamestate[*(WORD *) &gamestate[station + 0x248] + 0x32];
	case 3:
		return gamestate[*(WORD *) &gamestate[station + 0x248] + 0x33];
	case 4:
		return gamestate[*(WORD *) &gamestate[station + 0x248] + 0x34];
	case 5:
		return gamestate[*(WORD *) &gamestate[station + 0x248] + 0x35];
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
		if (gamestate[*(WORD *) &gamestate[off + 0x248] + 0x36] > 0) {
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
	txt_reset_line_count();
	txt_printf("%s has been replaced by %s.\n",
	    game_state_ptr(*(WORD *) &gamestate[a + 0x248] + 0x22),
	    game_state_ptr(*(WORD *) &gamestate[b + 0x248] + 0x22));
}

VOID crew_replace_officer(a, b)
BYTE a, b;
{
	crew_announce_replacement(a, b);
	game_state_set_word(a + 0x248, *(WORD *) &gamestate[b + 0x248]);
	if (ship_mode == 5)
		ov2_012d8();
}

BYTE crew_fill_vacant_posts()
{
	UBYTE off, station, skill;
	BYTE flag;

	flag = 0;
	off = 2;
	for (skill = 1; skill <= 5; skill++) {
		if (gamestate[*(WORD *) &gamestate[off + 0x248] + 0x36] <= 0) {
			if (crew_find_best(skill, &station))
				crew_replace_officer(off, station);
			else
				flag = -1;
		}
		off += 2;
	}
	if (gamestate[capt_slot + 0x36] <= 0 && !flag)
		crew_replace_officer(0, 2);
	return flag;
}
