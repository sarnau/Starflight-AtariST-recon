/*
 * o2_cg_gen.c - creature generator, first part: body build, part build words, aggression, stat rolls, the sprite (icon) number
 * and the colour words.  Strings and the word tables are in the data hunk (+Q).  struct species: creature.h.  The generator
 * fills the species record of a planet from random rolls: every "word" is a string that starts with a blank (they are printed
 * one after another in the description).  A colour word is a name from cg_colour[] (D:6884, 27 names) optionally followed by a
 * shade word: cg_shade[] (D:6806: dark, bright, light) or cg_glow[] (D:6828: blinding ... shimmering); only the seven basic
 * colours get a shade.  The build word tables: cg_sizeword[] D:666C (" tiny" ...), cg_buildword[] D:66DC (" flattened" ...).
 *
 * Original: O02.OVL, O2:0x438C..0x4AB0 (1828 bytes).  One source file: the string data of creature_gen_float_rating /
 * creature_icon_animal and of creature_gen_icon / creature_is_colour_word follow each other without alignment padding in the
 * data hunk (proved by comparing the data hunk: a module boundary after an odd-sized pool shows as a pad byte), and bsr.b joins
 * creature_gen_part_builds -> creature_gen_part_build and creature_gen_hit_points /
 * creature_gen_stamina -> creature_calc_stat.
 *
 *   O2:438C  creature_gen_body_build    the body build from gravity: index 0..12 -> sp_volume, sp_body_build = its word            (Ghidra: creature_gen_body_build)
 *   O2:4422  creature_gen_part_build    (part, &out): a random build word for a part that exists and is not " tail"  (creature_gen_part_size_adj)
 *   O2:445E  creature_gen_part_builds   the build words of the three parts (+0x18 -> +0x52, +0x14 -> +0x6A, +0x22 -> +0x9A) (creature_gen_part_sizes)
 *   O2:44A0  creature_gen_aggression    sp_aggression by niche (2 4 6 8 10 12 14); Error "aggrlev: niche %d" otherwise   (creature_gen_aggression)
 *   O2:45A4  creature_calc_stat         (rand(85) + size * 18 + aggression / 2) / 3                          (creature_calc_stat)
 *   O2:45EE  creature_gen_hit_points       sp_hit_points = calc_stat                                                    (creature_gen_hit_points)
 *   O2:4606  creature_gen_stamina       sp_stamina = calc_stat                                                    (creature_gen_stamina)
 *   O2:461E  creature_gen_float_rating  sp_air_rating = 5 floating / 10 other movement word / 0 none                 (creature_gen_float_rating)
 *   O2:4668  creature_icon_radial_sph   icon 12 / 13 / 14 by limb count sp_limbn (0, 1, more)                   (creature_icon_radial_sph)
 *   O2:4690  creature_icon_irregular    16 with limbs, else 15                                               (creature_icon_irregular)
 *   O2:46A8  creature_icon_plant        bilateral plants: 0..5 from the size and a coin toss                  (creature_icon_plant)
 *   O2:4704  creature_icon_animal       bilateral animals: 6 / 7 without limbs (" elongated" build), 8..11 by limbs(creature_icon_animal)
 *   O2:476C  creature_gen_icon          sp_icon by shape word (radial, spherical / amorphous, irregular / a plant / an animal) (creature_gen_icon)
 *   O2:4828  creature_is_colour_word     the word is one of " red" " orange" " yellow" " violet" " green" " blue" " purple" (Ghidra: creature_is_colour_word)
 *   O2:48B4  creature_gen_shade_word   (colour, &shade): a random shade word for a basic colour, else ""   (creature_gen_shade_word)
 *   O2:4934  creature_gen_body_colour    body colour: random index in [sp_col_lo, sp_col_hi] -> sp_body_colour (+ shade sp_body_shade) (creature_gen_body_colour)
 *   O2:499A  creature_gen_part_colour    colour and shade of one part if it exists, else "" and ""             (creature_gen_part_colour)
 *   O2:49E6  creature_gen_part_colours   one random colour index for the four parts (sp_flight, sp_limb, sp_head, sp_weapon)  (creature_gen_part_colours)
 * Icon numbers: 0..5 bilateral by size, 6..11 elongated by limb count, 12..14 radial / spherical, 15 / 16 irregular / amorphous.
 */
#include "sf.h"
#include "planet.h"
#include "creature.h"
#include "tiles.h"
#include "sys.h"
#include "txt.h"
#include "bridge.h"


char *cg_sizeword[] = {
	" tiny", " small", " big", " large", " very large", " huge", " massive", " humongous", " gargantuan"
};

char *cg_buildword[] = {
	" flattened", " flat", " wide", " thick", " squat", " elongated", " narrow", " slender", " graceful",
	" thin", " spindly", " willowy", " delicate"
};

BYTE creature_gen_body_build(sp)
struct species *sp;
{
	WORD size;
	WORD a;
	WORD b;

	a = min(curplanet->pl_mass / 100, 6);
	a = 6 - max(1, a);
	b = a;
	size = rand(13 - b) + b;
	size = max(min(size, 12), 0);
	sp->sp_body_build = cg_buildword[size];
	sp->sp_volume = size;
	return size;
}

VOID creature_gen_part_build(part, out)
BYTE *part;
BYTE **out;
{
	if (*part && !stricmp(part, " tail"))
		*out = cg_buildword[rand(13)];
}

VOID creature_gen_part_builds(sp)
struct species *sp;
{
	creature_gen_part_build(sp->sp_head, &sp->sp_head_build);
	creature_gen_part_build(sp->sp_weapon, &sp->sp_weapon_build);
	creature_gen_part_build(sp->sp_limb, &sp->sp_limb_build);
}

VOID creature_gen_aggression(sp)
struct species *sp;
{
	switch ((UBYTE) sp->sp_niche) {
	case NICHE_PRODUCER:
		sp->sp_aggression = rand(16);
		break;
	case NICHE_HERBIVORE:
		sp->sp_aggression = rand(30) + 16;
		break;
	case NICHE_HERB_PRODUCER:
		sp->sp_aggression = rand(16);
		break;
	case NICHE_CARNIVORE:
		sp->sp_aggression = rand(54) + 46;
		break;
	case NICHE_CARN_PRODUCER:
		sp->sp_aggression = rand(14) + 32;
		break;
	case NICHE_OMNIVORE:
		sp->sp_aggression = rand(54) + 46;
		break;
	case NICHE_OMNI_PRODUCER:
		sp->sp_aggression = rand(30) + 16;
		break;
	default:
		Error("aggrlev: niche %d", (UBYTE) sp->sp_niche);
	}
}

UBYTE creature_calc_stat(sp)
struct species *sp;
{
	UBYTE n;

	n = rand(0x55) + sp->sp_size * 18 + (sp->sp_aggression >> 1);
	return n / 3;
}

VOID creature_gen_hit_points(sp)
struct species *sp;
{
	sp->sp_hit_points = creature_calc_stat(sp);
}

VOID creature_gen_stamina(sp)
struct species *sp;
{
	sp->sp_stamina = creature_calc_stat(sp);
}

VOID creature_gen_float_rating(sp)
struct species *sp;
{
	if (*sp->sp_flying) {
		if (stricmp(sp->sp_flying, " floating"))
			sp->sp_air_rating = 5;
		else
			sp->sp_air_rating = 10;
	} else
		sp->sp_air_rating = 0;
}

WORD creature_icon_radial_sph(sp)
struct species *sp;
{
	if (!sp->sp_limbn)
		return IC_RADIAL;
	if (sp->sp_limbn == 1)
		return IC_RADIAL_1LIMB;
	return IC_RADIAL_LIMBS;
}

WORD creature_icon_irregular(sp)
struct species *sp;
{
	if (sp->sp_limbn)
		return IC_IRREGULAR_LIMBS;
	return IC_IRREGULAR;
}

BYTE creature_icon_plant(sp)
struct species *sp;
{
	BYTE r;

	r = rand(2);
	if (sp->sp_size >= 7)
		return (r ? IC_PLANT_LARGE : IC_PLANT_LARGE2);
	if (sp->sp_size >= 4)
		return (r ? IC_PLANT_MEDIUM : IC_PLANT_MEDIUM2);
	return (r ? IC_PLANT_SMALL : IC_PLANT_SMALL2);
}

WORD creature_icon_animal(sp)
struct species *sp;
{
	if (!sp->sp_limbn) {
		if (stricmp(sp->sp_body_build, " elongated"))
			return IC_ANIMAL_ELONGATED;
		return IC_ANIMAL_LIMBLESS;
	}
	switch (sp->sp_limbn) {
	case 1:
		return IC_ANIMAL_1LIMB;
	case 2:
		return IC_ANIMAL_2LIMBS;
	case 3:
	case 4:
		return IC_ANIMAL_4LIMBS;
	default:
		return IC_ANIMAL_MANYLIMBS;
	}
}

VOID creature_gen_icon(sp)
struct species *sp;
{
	if (stricmp(sp->sp_shape, " radial") || stricmp(sp->sp_shape, " spherical"))
		sp->sp_icon = creature_icon_radial_sph(sp);
	else if (stricmp(sp->sp_shape, " amorphous") || stricmp(sp->sp_shape, " irregular"))
		sp->sp_icon = creature_icon_irregular(sp);
	else if (sp->sp_niche & (NICHE_CARPET | NICHE_PRODUCER))
		sp->sp_icon = creature_icon_plant(sp);
	else
		sp->sp_icon = creature_icon_animal(sp);
}

BYTE creature_is_colour_word();

BYTE creature_is_colour_word(s)
BYTE *s;
{
	if (stricmp(s, " red") || stricmp(s, " orange") || stricmp(s, " yellow") || stricmp(s, " violet") ||
	    stricmp(s, " green") || stricmp(s, " blue") || stricmp(s, " purple"))
		return -1;
	return 0;
}

char *cg_shade[] = {
	" dark", " bright", " light"
};

char *cg_glow[] = {
	" blinding", " bright", " glowing", " luminescent", " translucent", " shimmering"
};

VOID creature_gen_shade_word(colour, out)
BYTE *colour;
BYTE **out;
{
	if (creature_is_colour_word(colour)) {
		if (rand(2))
			*out = cg_shade[rand(3)];
		else if (rand(2))
			*out = cg_glow[rand(6)];
		else
			*out = "";
	} else
		*out = "";
}

char *cg_colour[] = {
	" red", " maroon", " rust-colored", " pink", " reddish orange", " brown", " beige", " copper-colored",
	" orange", " yellowish orange", " yellow", " lemon yellow", " yellowish green", " brownish green",
	" green", " lime green", " blue-green", " turquoise", " blue", " lavender", " violet", " purple",
	" white", " multi-colored", " grey", " black", " very blue"
};

VOID creature_gen_body_colour(sp)
struct species *sp;
{
	BYTE c;

	c = rand((UBYTE) sp->sp_col_hi - (UBYTE) sp->sp_col_lo + 1) + (UBYTE) sp->sp_col_lo;
	sp->sp_body_colour = cg_colour[c];
	creature_gen_shade_word(sp->sp_body_colour, &sp->sp_body_shade);
}

VOID creature_gen_part_colour(c, shade, colour, part)
BYTE c;
BYTE **shade;
BYTE **colour;
BYTE *part;
{
	if (*part) {
		*colour = cg_colour[c];
		creature_gen_shade_word(*colour, shade);
	} else {
		*colour = "";
		*shade = "";
	}
}

VOID creature_gen_part_colours(sp)
struct species *sp;
{
	BYTE c;

	c = rand((UBYTE) sp->sp_col_hi + 1 - (UBYTE) sp->sp_col_lo) + (UBYTE) sp->sp_col_lo;
	creature_gen_part_colour(c, &sp->sp_flight_shade, &sp->sp_flight_colour, sp->sp_flight);
	creature_gen_part_colour(c, &sp->sp_limb_shade, &sp->sp_limb_colour, sp->sp_limb);
	creature_gen_part_colour(c, &sp->sp_head_shade, &sp->sp_head_colour, sp->sp_head);
	creature_gen_part_colour(c, &sp->sp_weapon_shade, &sp->sp_weapon_colour, sp->sp_weapon);
}
