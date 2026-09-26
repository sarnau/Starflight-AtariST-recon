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
#include "w19_creature.h"

extern BYTE *desctext;
extern BYTE *adjtbl[];

struct species *getspecies();
BYTE eco_niche_test_a886(), planet_cell_is_land();
WORD streqi(), strlen(), rand();
VOID strcpy(), strcat(), memset_n(), Error(), msg_printf(), acre_origin();
VOID desc_article_upper(), desc_article_lower(), desc_append_separator(), desc_append_part(), desc_append_plural_s();
VOID desc_append_count();
BYTE creature_part_needs_no_s(), creature_pick_skin();

BYTE *creature_describe_species(o, w)
struct aobj *o;
WORD w;
{
	struct species *s;
	BYTE buf[400];
	WORD xoff, yoff;
	BYTE hasparts;

	s = getspecies(o->ao_kind);
	strcpy(desctext, "");
	desc_article_upper(desctext, s->sp_name);
	strcat(desctext, s->sp_name);
	if (rand(100) < 40) {
		desc_append_separator(desctext);
		strcat(desctext, s->sp_3e);
	}
	desc_append_separator(desctext);
	if (!s->sp_body || !*s->sp_body) {
		if (!(streqi(s->sp_shape, " bilateral") && eco_niche_test_a886(s->sp_niche)))
			strcat(desctext, s->sp_shape);
	} else
		strcat(desctext, s->sp_body);
	if (eco_niche_test_a886(s->sp_niche))
		strcat(desctext, " lifeform");
	else
		strcat(desctext, " creature");
	if (s->sp_cover && *s->sp_cover) {
		strcat(desctext, ", with");
		memset_n(buf, 400, 0);
		if (s->sp_10 && *s->sp_10) {
			desc_append_separator(buf);
			strcat(buf, s->sp_10);
		}
		if (s->sp_a2 && *s->sp_a2 && rand(100) > 50) {
			desc_append_part(buf, s->sp_a6);
			desc_append_part(buf, s->sp_a2);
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
	hasparts = (s->sp_22 && *s->sp_22) || (s->sp_1c && *s->sp_1c) || (s->sp_18 && *s->sp_18) || (s->sp_14 && *s->sp_14);
	if (hasparts)
		desc_append_part(desctext, "  It has");
	memset_n(buf, 400, 0);
	if (s->sp_22 && *s->sp_22) {
		if (rand(100) < 3)
			desc_append_part(buf, adjtbl[rand(20)]);
		desc_append_part(buf, s->sp_9e);
		desc_append_part(buf, s->sp_9a);
		if (rand(100) > 50) {
			desc_append_part(buf, s->sp_8e);
			desc_append_part(buf, s->sp_8a);
		}
		desc_append_part(buf, s->sp_96);
		if (!streqi(s->sp_22, " feet") && !streqi(s->sp_22, " cilia"))
			desc_append_plural_s(s->sp_22, s->sp_2e);
		if (!buf[0])
			desc_append_count(s->sp_2e, desctext, s->sp_22);
		else {
			desc_append_count(s->sp_2e, desctext, buf);
			strcat(desctext, buf);
		}
		desc_append_part(desctext, s->sp_22);
	}
	if (s->sp_1c && *s->sp_1c) {
		if (s->sp_22 && *s->sp_22) {
			if ((s->sp_18 && *s->sp_18) || (s->sp_14 && *s->sp_14))
				strcat(desctext, ",");
			else
				strcat(desctext, ", and");
		}
		memset_n(buf, 400, 0);
		if (rand(100) < 3)
			desc_append_part(buf, adjtbl[rand(20)]);
		desc_append_part(buf, s->sp_86);
		desc_append_part(buf, s->sp_82);
		if (rand(100) > 50) {
			desc_append_part(buf, s->sp_76);
			desc_append_part(buf, s->sp_72);
		}
		desc_append_part(buf, s->sp_7e);
		desc_append_plural_s(s->sp_1c, s->sp_21);
		if (!buf[0])
			desc_append_count(s->sp_21, desctext, s->sp_1c);
		else {
			desc_append_count(s->sp_21, desctext, buf);
			strcat(desctext, buf);
		}
		desc_append_part(desctext, s->sp_1c);
	}
	if (s->sp_18 && *s->sp_18) {
		if ((s->sp_22 && *s->sp_22) || (s->sp_1c && *s->sp_1c)) {
			if (s->sp_14 && *s->sp_14)
				strcat(desctext, ",");
			else
				strcat(desctext, ", and");
		}
		memset_n(buf, 400, 0);
		if (rand(100) < 3)
			desc_append_part(buf, adjtbl[rand(20)]);
		desc_append_part(buf, s->sp_56);
		desc_append_part(buf, s->sp_52);
		if (rand(100) > 50) {
			desc_append_part(buf, s->sp_46);
			desc_append_part(buf, s->sp_42);
		}
		desc_append_part(buf, s->sp_4e);
		if (!streqi(s->sp_18, " bark")) {
			desc_append_plural_s(s->sp_18, s->sp_20);
			if (!buf[0])
				desc_append_count(s->sp_20, desctext, s->sp_18);
			else {
				desc_append_count(s->sp_20, desctext, buf);
				strcat(desctext, buf);
			}
		} else if (!buf[0])
			strcat(desctext, buf);
		desc_append_part(desctext, s->sp_18);
	}
	if (s->sp_14 && *s->sp_14) {
		if ((s->sp_22 && *s->sp_22) || (s->sp_1c && *s->sp_1c) || (s->sp_18 && *s->sp_18))
			desc_append_part(desctext, ", and");
		memset_n(buf, 400, 0);
		if (rand(100) < 3)
			desc_append_part(buf, adjtbl[rand(20)]);
		desc_append_part(buf, s->sp_6e);
		desc_append_part(buf, s->sp_6a);
		if (rand(100) > 50) {
			desc_append_part(buf, s->sp_5e);
			desc_append_part(buf, s->sp_5a);
		}
		desc_append_part(buf, s->sp_66);
		desc_append_plural_s(s->sp_14, s->sp_0f);
		if (!buf[0])
			desc_append_count(s->sp_0f, desctext, s->sp_14);
		else {
			desc_append_count(s->sp_0f, desctext, buf);
			strcat(desctext, buf);
		}
		desc_append_part(desctext, s->sp_14);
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
		acre_origin(w, &xoff, &yoff);
		if (o->ao_flags & 1)
			strcat(desctext, " attacking");
		else {
			switch (o->ao_mode) {
			case 0:
				if (planet_cell_is_land(o->ao_x + xoff, o->ao_y + yoff)) {
					if (s->sp_26 && *s->sp_26)
						strcat(desctext, s->sp_26);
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
				msg_printf("ERROR: ILLEGAL MOVE_MODE\n");
			}
		}
	}
	strcat(desctext, ".\n");
	if (strlen(desctext) > 300)
		Error("Desc string %d long", strlen(desctext));
	return desctext;
}
