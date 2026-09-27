/*
 * o2_desc_species.c - the long text description of a creature ("An <name> ... creature, with ...  It has ...").
 *
 * Original: O02.OVL (hunk 5) code offsets 0x65DE..0x70F2 (2836 bytes, one function).  Strings in the data hunk (+S).
 *
 *   O2:065DE  creature_describe_species  build the text in desctext (D:BEAA, a buffer of the resident program) and
 *                                        return it: article, name, an occasional slang adjective, shape, body word,
 *                                        "lifeform"/"creature", the covering, the limbs / parts with counts, then
 *                                        "It appears to be" dead / afraid of the edge / stunned / attacking / sessile ...
 *                                        (Ghidra: creature_describe_species)
 */
#include "sf.h"
#include "creature.h"

extern BYTE *desctext;
extern BYTE *adjtbl[];

struct species *creature_species_ptr();
BYTE niche_test(), planet_cell_is_land();
WORD stricmp(), strlen(), rand();
VOID strcpy(), strcat(), memset(), Error(), tw_printf(), creature_box_to_xy();
VOID desc_article_upper(), desc_article_lower(), desc_append_separator(), desc_append_part(), desc_append_plural_s();
VOID desc_append_count();
BYTE creature_part_needs_no_s(), creature_pick_skin();

BYTE *creature_describe_species(o, w)
struct acreobj *o;
WORD w;
{
	struct species *s;
	BYTE buf[400];
	WORD xoff, yoff;
	BYTE hasparts;

	s = creature_species_ptr(o->ao_kind);
	strcpy(desctext, "");
	desc_article_upper(desctext, s->sp_name);
	strcat(desctext, s->sp_name);
	if (rand(100) < 40) {
		desc_append_separator(desctext);
		strcat(desctext, s->sp_body_build);
	}
	desc_append_separator(desctext);
	if (!s->sp_body || !*s->sp_body) {
		if (!(stricmp(s->sp_shape, " bilateral") && niche_test(s->sp_niche)))
			strcat(desctext, s->sp_shape);
	} else
		strcat(desctext, s->sp_body);
	if (niche_test(s->sp_niche))
		strcat(desctext, " lifeform");
	else
		strcat(desctext, " creature");
	if (s->sp_cover && *s->sp_cover) {
		strcat(desctext, ", with");
		memset(buf, 400, 0);
		if (s->sp_pattern && *s->sp_pattern) {
			desc_append_separator(buf);
			strcat(buf, s->sp_pattern);
		}
		if (s->sp_body_colour && *s->sp_body_colour && rand(100) > 50) {
			desc_append_part(buf, s->sp_body_shade);
			desc_append_part(buf, s->sp_body_colour);
		}
		if (!creature_part_needs_no_s(s->sp_cover) && !creature_pick_skin(s->sp_cover)) {
			if (!buf[0])
				desc_article_lower(desctext, s->sp_cover);
			else
				desc_article_lower(desctext, buf);
		}
		desc_append_part(desctext, buf);
		desc_append_part(desctext, s->sp_cover);
	}
	desc_append_part(desctext, ".");
	if (strlen(desctext) > 300)
		Error("Desc string %d long", strlen(desctext));
	hasparts = (s->sp_limb && *s->sp_limb) || (s->sp_flight && *s->sp_flight) || (s->sp_head && *s->sp_head) || (s->sp_weapon && *s->sp_weapon);
	if (hasparts)
		desc_append_part(desctext, "  It has");
	memset(buf, 400, 0);
	if (s->sp_limb && *s->sp_limb) {
		if (rand(100) < 3)
			desc_append_part(buf, adjtbl[rand(20)]);
		desc_append_part(buf, s->sp_limb_sizeword);
		desc_append_part(buf, s->sp_limb_build);
		if (rand(100) > 50) {
			desc_append_part(buf, s->sp_limb_shade);
			desc_append_part(buf, s->sp_limb_colour);
		}
		desc_append_part(buf, s->sp_limb_form);
		if (!stricmp(s->sp_limb, " feet") && !stricmp(s->sp_limb, " cilia"))
			desc_append_plural_s(s->sp_limb, s->sp_feet);
		if (!buf[0])
			desc_append_count(s->sp_feet, desctext, s->sp_limb);
		else {
			desc_append_count(s->sp_feet, desctext, buf);
			strcat(desctext, buf);
		}
		desc_append_part(desctext, s->sp_limb);
	}
	if (s->sp_flight && *s->sp_flight) {
		if (s->sp_limb && *s->sp_limb) {
			if ((s->sp_head && *s->sp_head) || (s->sp_weapon && *s->sp_weapon))
				strcat(desctext, ",");
			else
				strcat(desctext, ", and");
		}
		memset(buf, 400, 0);
		if (rand(100) < 3)
			desc_append_part(buf, adjtbl[rand(20)]);
		desc_append_part(buf, s->sp_flight_sizeword);
		desc_append_part(buf, s->sp_flight_build);
		if (rand(100) > 50) {
			desc_append_part(buf, s->sp_flight_shade);
			desc_append_part(buf, s->sp_flight_colour);
		}
		desc_append_part(buf, s->sp_flight_form);
		desc_append_plural_s(s->sp_flight, s->sp_flyclass);
		if (!buf[0])
			desc_append_count(s->sp_flyclass, desctext, s->sp_flight);
		else {
			desc_append_count(s->sp_flyclass, desctext, buf);
			strcat(desctext, buf);
		}
		desc_append_part(desctext, s->sp_flight);
	}
	if (s->sp_head && *s->sp_head) {
		if ((s->sp_limb && *s->sp_limb) || (s->sp_flight && *s->sp_flight)) {
			if (s->sp_weapon && *s->sp_weapon)
				strcat(desctext, ",");
			else
				strcat(desctext, ", and");
		}
		memset(buf, 400, 0);
		if (rand(100) < 3)
			desc_append_part(buf, adjtbl[rand(20)]);
		desc_append_part(buf, s->sp_head_sizeword);
		desc_append_part(buf, s->sp_head_build);
		if (rand(100) > 50) {
			desc_append_part(buf, s->sp_head_shade);
			desc_append_part(buf, s->sp_head_colour);
		}
		desc_append_part(buf, s->sp_head_form);
		if (!stricmp(s->sp_head, " bark")) {
			desc_append_plural_s(s->sp_head, s->sp_headn);
			if (!buf[0])
				desc_append_count(s->sp_headn, desctext, s->sp_head);
			else {
				desc_append_count(s->sp_headn, desctext, buf);
				strcat(desctext, buf);
			}
		} else if (!buf[0])
			strcat(desctext, buf);
		desc_append_part(desctext, s->sp_head);
	}
	if (s->sp_weapon && *s->sp_weapon) {
		if ((s->sp_limb && *s->sp_limb) || (s->sp_flight && *s->sp_flight) || (s->sp_head && *s->sp_head))
			desc_append_part(desctext, ", and");
		memset(buf, 400, 0);
		if (rand(100) < 3)
			desc_append_part(buf, adjtbl[rand(20)]);
		desc_append_part(buf, s->sp_weapon_sizeword);
		desc_append_part(buf, s->sp_weapon_build);
		if (rand(100) > 50) {
			desc_append_part(buf, s->sp_weapon_shade);
			desc_append_part(buf, s->sp_weapon_colour);
		}
		desc_append_part(buf, s->sp_weapon_form);
		desc_append_plural_s(s->sp_weapon, s->sp_armed);
		if (!buf[0])
			desc_append_count(s->sp_armed, desctext, s->sp_weapon);
		else {
			desc_append_count(s->sp_armed, desctext, buf);
			strcat(desctext, buf);
		}
		desc_append_part(desctext, s->sp_weapon);
	}
	if (hasparts)
		strcat(desctext, ".");
	if (strlen(desctext) > 300)
		Error("Desc string %d long", strlen(desctext));
	strcat(desctext, "  It appears to be");
	if (o->ao_hp <= 0)
		strcat(desctext, " dead");
	else if ((o->ao_flags >> 2) & 1)
		strcat(desctext, " afraid of falling off the edge of the world");
	else if (o->ao_stamina <= 0)
		strcat(desctext, " stunned");
	else {
		creature_box_to_xy(w, &xoff, &yoff);
		if (o->ao_flags & 1)
			strcat(desctext, " attacking");
		else {
			switch (o->ao_mode) {
			case 0:
				if (planet_cell_is_land(o->ao_y + xoff, o->ao_x + yoff)) {
					if (s->sp_loco && *s->sp_loco)
						strcat(desctext, s->sp_loco);
					else
						strcat(desctext, " sessile");
				} else
					strcat(desctext, " stuck in water");
				break;
			case 1:
				strcat(desctext, " flying");
				break;
			case 2:
				strcat(desctext, " floating");
				break;
			default:
				tw_printf("ERROR: ILLEGAL MOVE_MODE\n");
			}
		}
	}
	strcat(desctext, ".\n");
	if (strlen(desctext) > 300)
		Error("Desc string %d long", strlen(desctext));
	return desctext;
}
