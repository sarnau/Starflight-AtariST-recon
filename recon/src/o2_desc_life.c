/*
 * o2_desc_life.c - the one-line species description of the LIFE SUMMARY list.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x775A..0x7B2C (978 bytes, one function).  Strings in the data hunk (+S).
 *
 *   O2:0775A  creature_print_life_summary  "<size> <colour> <body> <niche>s with <limbs>, <flight organs> and <weapon>." (msg_printf)
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"
#include "txt.h"

extern BYTE *nichetbl[];

WORD stricmp();

VOID creature_print_life_summary(s)
struct species *s;
{
	BYTE buf[400];

	strcpy(desctext, "");
	strcat(desctext, s->sp_body_sizeword);
	if (s->sp_body_colour && *s->sp_body_colour)
		desc_append_part(desctext, s->sp_body_colour);
	desc_append_separator(desctext);
	if (!s->sp_body || !*s->sp_body) {
		if (!(stricmp(s->sp_shape, " bilateral") && niche_is_plant(s->sp_niche)))
			strcat(desctext, s->sp_shape);
	} else
		strcat(desctext, s->sp_body);
	strcat(desctext, nichetbl[(UBYTE) s->sp_niche >> 1]);
	strcat(desctext, "s");
	if ((s->sp_limb && *s->sp_limb) || (s->sp_flight && *s->sp_flight) || (s->sp_weapon && *s->sp_weapon)) {
		desc_append_part(desctext, " with");
		memset(buf, 400, 0);
		if (s->sp_limb && *s->sp_limb) {
			if (!stricmp(s->sp_limb, " feet") && !stricmp(s->sp_limb, " cilia"))
				desc_append_plural_s(s->sp_limb, s->sp_limbn);
			if (!buf[0])
				desc_append_count(s->sp_limbn, desctext, s->sp_limb);
			else {
				desc_append_count(s->sp_limbn, desctext, buf);
				strcat(desctext, buf);
			}
			desc_append_part(desctext, s->sp_limb);
		}
		if (s->sp_flight && *s->sp_flight) {
			if (s->sp_limb && *s->sp_limb) {
				if (s->sp_weapon && *s->sp_weapon)
					strcat(desctext, ",");
				else
					strcat(desctext, " and");
			}
			desc_append_plural_s(s->sp_flight, s->sp_flightn);
			desc_append_count(s->sp_flightn, desctext, s->sp_flight);
			desc_append_part(desctext, s->sp_flight);
		}
		if (s->sp_weapon && *s->sp_weapon) {
			if ((s->sp_limb && *s->sp_limb) || (s->sp_flight && *s->sp_flight)) {
				if (s->sp_limb && *s->sp_limb && s->sp_flight && *s->sp_flight)
					desc_append_part(desctext, ", and");
				else
					desc_append_part(desctext, " and");
			}
			desc_append_plural_s(s->sp_weapon, s->sp_weaponn);
			desc_append_count(s->sp_weaponn, desctext, s->sp_weapon);
			desc_append_part(desctext, s->sp_weapon);
		}
	} else
		strcat(desctext, " with no weapons and no mobility");
	strcat(desctext, ".");
	strcat(desctext, "\n");
	tw_printf(desctext);
}
