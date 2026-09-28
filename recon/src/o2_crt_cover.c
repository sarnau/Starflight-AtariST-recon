/*
 * o2_crt_cover.c - the "-like" animal word for a species.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x53A8..0x5534 (396 bytes, one function).  The strings live in the data
 * hunk (module compiled with +S).
 *
 *   O2:053A8  creature_pick_animal_likeness  species covering/parts -> " dinosaur-like", " turtle-like", " bird-like",
 *                                        " snail-like", " bear-like" ...      (Ghidra: creature_pick_animal_covering)
 */
#include "sf.h"
#include "sys.h"
#include "creature.h"


BYTE *creature_pick_animal_likeness(s, n)
struct species *s;
BYTE n;
{
	if (stricmp(s->sp_cover, " scales")) {
		if (s->sp_size > 3)
			return " dinosaur-like";
		if (stricmp(s->sp_head, " shell"))
			return " turtle-like";
		return " reptilian";
	}
	if (stricmp(s->sp_cover, " feathery") && stricmp(s->sp_flight, " wing"))
		return " bird-like";
	if (stricmp(s->sp_pattern, " mucousy")) {
		if (stricmp(s->sp_head, " shell"))
			return " snail-like";
		return " slug-like";
	}
	if (stricmp(s->sp_cover, " fur")) {
		if (s->sp_size < 3)
			return " rodent-like";
		if (stricmp(s->sp_limb, " leg") && (s->sp_limbn == 3 || s->sp_limbn == 4)) {
			if (stricmp(s->sp_body_build, " thick") || stricmp(s->sp_body_build, " squat"))
				return " bear-like";
			if (n > 8)
				return " antelope-like";
			return "";
		}
		return "";
	}
	return "";
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:7A27 1 bytes */
BYTE crt_cover_pad = 0;
