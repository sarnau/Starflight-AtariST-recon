/*
 * o2_desc_look.c - the Look / Scan texts for the terrain vehicle: height, analog names, object descriptions, attack messages.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x70F2..0x775A (1640 bytes, 20 functions).  Strings in the data hunk (+S).
 * Data: roundtbl[4] (D:7D4E, " about" ...) before creature_print_height, nichetbl[8] (D:7EA2, the niche names) before
 * creature_print_scan_details (also used by creature_print_life_summary).
 *
 *   O2:070F2  creature_print_height             "HEIGHT: about 3 m. tall."
 *   O2:07240  creature_aggression_analog_name   " daisy" .. " fireshark"
 *   O2:0732A  creature_intelligence_analog_name " sponge" .. " ape"
 *   O2:073F0  creature_print_scan_details       HEIGHT / NICHE / AGGRESSION ANALOG / INTELLIGENCE ANALOG lines
 *   O2:07476  minerals_print_deposit            "%d cubic meter(s) of %s"
 *   O2:074F6..07592  look_print_*               tv, specimen, item, ruin, ship, message, nothing
 *   O2:075A4  tv_describe_object                by object class; 6 creature, OBJ_TV, 9 specimen, OBJ_SHIP, 5 ruin,
 *                                               1 mineral, 2 item, 3/4 message
 *   O2:07668  tv_look_describe / O2:0768A tv_scan_describe
 *   O2:076AE  creature_msg_attacking / O2:07704 creature_msg_misses
 */
#include "sf.h"
#include "creature.h"
#include "gs.h"
#include "sys.h"
#include "txt.h"
#include "planet.h"

BYTE *creature_describe_species();

BYTE *roundtbl[4] = { " about", " roughly", " approximately", " around" };

VOID creature_print_height(h)
WORD h;
{
	UBYTE cm, m;

	tw_printf("HEIGHT: ");
	cm = h % 100;
	m = h / 100;
	if (rand(2) == 1) {
		if (h < 10)
			tw_printf(" less than 10 cm.");
		else {
			tw_printf("%s ", roundtbl[rand(4)]);
			if (m > 10) {
				m = m / 10 * 10;
				tw_printf("%d m.", m);
			} else if (m == 0) {
				cm = cm / 10 * 10;
				tw_printf("%d cm.", cm);
			} else {
				if (cm > 50)
					m++;
				tw_printf("%d m.", m);
			}
		}
	} else if (h == 0)
		tw_printf(" less than 1 cm.");
	else if (h < 100)
		tw_printf("%d cm.", cm);
	else
		tw_printf("%d m. %d cm.", m, cm);
	tw_printf(" tall.\n");
}

BYTE *creature_aggression_analog_name(v)
UBYTE v;
{
	if (v < 5)
		return " daisy";
	if (v < 10)
		return " tree";
	if (v < 15)
		return " clam";
	if (v < 20)
		return " goldfish";
	if (v < 30)
		return " sheep";
	if (v < 31)
		return " emu";
	if (v < 32)
		return " armadillo";
	if (v < 45)
		return " horse";
	if (v < 60)
		return " bob-cat";
	if (v < 75)
		return " wolf";
	if (v < 85)
		return " rhino";
	if (v < 90)
		return " grizzly";
	if (v < 95)
		return " piranha";
	return " fireshark";
}

BYTE *creature_intelligence_analog_name(v)
UBYTE v;
{
	if (v < 4)
		return " sponge";
	if (v < 8)
		return " slug";
	if (v < 12)
		return " ant";
	if (v < 20)
		return " lizard";
	if (v < 30)
		return " mouse";
	if (v < 31)
		return " emu";
	if (v < 32)
		return " penguin";
	if (v < 45)
		return " rabbit";
	if (v < 60)
		return " cat";
	if (v < 75)
		return " fox";
	if (v < 90)
		return " monkey";
	return " ape";
}

BYTE *nichetbl[8] = {
	" carpet lifeform", " producer", " herbivore", " herbivorous producer", " carnivore",
	" carnivorous producer", " omnivore", " omnivorous producer"
};

VOID creature_print_scan_details(o)
struct acreobj *o;
{
	struct species *s;

	s = creature_species_ptr(o->ao_kind);
	creature_print_height(s->sp_height);
	tw_printf("NICHE: %s\n", nichetbl[(UBYTE) s->sp_niche >> 1]);
	tw_printf("AGGRESSION ANALOG: %s\n", creature_aggression_analog_name(o->ao_aggression));
	tw_printf("INTELLIGENCE ANALOG: %s\n", creature_intelligence_analog_name(s->sp_intelligence));
}

VOID minerals_print_deposit(o)
struct acreobj *o;
{
	UBYTE n;

	n = max(o->ao_amount / 10, 1);
	if (n == 1)
		tw_printf("%d cubic meter of %s\n", n, mineralname[o->ao_kind]);
	else
		tw_printf("%d cubic meters of %s\n", n, mineralname[o->ao_kind]);
}

VOID look_print_tv()
{
	tw_printf("Your Terrain Vehicle\n");
}

VOID look_print_specimen(o)
struct acreobj *o;
{
	tw_printf("A Specimen\n");
}

VOID look_print_item(o)
struct acreobj *o;
{
	tw_printf("%s\n", artifact_name(o->ao_kind));
}

VOID look_print_ruin(kind)
BYTE kind;
{
	if (kind == RUIN_RECENT_SPECIAL || kind == RUIN_RECENT_STORY)
		tw_printf("A Recent Ruin\n");
	else
		tw_printf("An Ancient Ruin\n");
}

VOID look_print_ship()
{
	tw_printf("Your Ship\n");
}

VOID look_print_message(o)
struct acreobj *o;
{
	tw_printf("A Message\n");
}

VOID look_print_nothing()
{
	tw_printf("There is nothing there.\n");
}

VOID tv_describe_object(type, o, scan, w)
UBYTE type;
struct acreobj *o;
BYTE scan;
WORD w;
{
	switch (type) {
	case OBJ_CREATURE:
		if (scan)
			creature_print_scan_details(o);
		else
			tw_printf("   %s", creature_describe_species(o, w));
		break;
	case OBJ_TV:
		look_print_tv();
		break;
	case OBJ_SPECIMEN:
		look_print_specimen(o);
		break;
	case OBJ_SHIP:
		look_print_ship();
		break;
	case OBJ_RUIN:
		look_print_ruin(o->ao_kind);
		break;
	case OBJ_MINERAL:
		minerals_print_deposit(o);
		break;
	case OBJ_ARTIFACT:
		look_print_item(o);
		break;
	case OBJ_MESSAGE:
	case OBJ_SPECIAL:
		look_print_message(o);
		break;
	default:
		look_print_nothing();
	}
}

VOID tv_look_describe(type, o, w)
UBYTE type;
struct acreobj *o;
WORD w;
{
	tv_describe_object(type, o, 0, w);
}

VOID tv_scan_describe(type, o, w)
UBYTE type;
struct acreobj *o;
WORD w;
{
	tv_describe_object(type, o, -1, w);
}

VOID creature_msg_attacking(s, crew)
struct species *s;
BYTE *crew;
{
	tw_reset_line_count();
	tw_printf("The");
	if (*s->sp_body)
		tw_printf("%s", s->sp_body);
	else
		tw_printf("%s", s->sp_shape);
	tw_printf(" lifeform is attacking %s!\n", crew);
}

VOID creature_msg_misses(s, crew)
struct species *s;
BYTE *crew;
{
	tw_reset_line_count();
	tw_printf("The");
	if (*s->sp_body)
		tw_printf("%s", s->sp_body);
	else
		tw_printf("%s", s->sp_shape);
	tw_printf(" lifeform tries to attack %s, but misses.\n", crew);
}
