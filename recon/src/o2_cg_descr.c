/*
 * o2_cg_descr.c - creature generator: the descriptive word of every part by its kind.
 * Strings and the word tables are in the data hunk (+Q).  struct species: creature.h.  Each table lists the words for
 * one kind of part (all words start with a blank); a part kind is a string in a species field: sp_flight float sac / wing,
 * sp_limb tentacle / leg (limb), sp_weapon tusk / beak / horn, sp_head snout .. mouth.  The word goes to a separate field.
 * Tables (D:6A82..77CE): cg_leg 6A82 (8), cg_tentacle 6AF8 (9), cg_wing 6B74 (19), cg_floatsac 6C88 (12), cg_horn 6D40 (16),
 * cg_beak 6E26 (10), cg_tusk 6EAE (10), cg_snout 6F3A (9), cg_feeler 6FB6 (8), cg_shell 7024 (19), cg_projection 7144 (13),
 * cg_crest 71FA (8), cg_ear 726E (9), cg_eye 72F2 (7), cg_flower 735A (16), cg_fruit 7464 (14), cg_leaf 7528 (32),
 * cg_head 7714 (8), cg_mouth 7786 (5).
 *
 * Original: O02.OVL, O2:0x4D86..0x5174 (1006 bytes, one function).
 *
 *   O2:4D86  creature_gen_part_descriptors   sp_flight: " float sac" -> sp_flight_form = cg_floatsac[..] else
 *                                            cg_wing[..];  sp_limb: tentacle ->
 *            sp_limb_form = cg_tentacle, leg -> cg_leg;  sp_weapon: tusk -> sp_weapon_form = cg_tusk, beak -> cg_beak,
 *            horn -> cg_horn;
 *            sp_head: snout, feeler, shell, projection / protrusion, crest, ear, eye, flowers, fruits, leaves, head, mouth ->
 *            sp_head_form = the table of that kind
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"


BYTE *cg_leg[] = {
	" stalk-like", " long", " multi-jointed", " jointed", " muscular", " powerful looking", " stubby",
	" short"
};

BYTE *cg_tentacle[] = {
	" gelatinous", " whip-like", " sinewy", " gnarled", " spiny", " membranous", " branched", " muscular",
	" stubby"
};

BYTE *cg_wing[] = {
	" bat", " butterfly", " vestigial", " fin-like", " floppy", " fan-shaped", " webbed", " sweeping",
	" curved", " leaf-like", " feathery", " rigid", " irregularly-shaped", " membranous", " jointed",
	" muscular", " intricate", " powerful looking", " stubby"
};

BYTE *cg_floatsac[] = {
	" sphere-shaped", " globular", " dome-shaped", " tear-shaped", " bulbous", " rigid",
	" irregularly-shaped", " spiny", " membranous", " feathery", " bulging", " leaf-like"
};

BYTE *cg_horn[] = {
	" spiral-shaped", " spiked", " blunt", " conical", " hooked", " razor sharp", " sharp", " pronged",
	" pointed", " intricate", " needle-shaped", " sweeping", " curved", " irregularly-shaped", " gnarled",
	" stubby"
};

BYTE *cg_beak[] = {
	" blunt", " conical", " hooked", " razor-sharp", " sharp", " pointed", " curved", " gnarled",
	" powerful-looking", " stubby"
};

BYTE *cg_tusk[] = {
	" protruding", " fang-like", " hooked", " pronged", " pointed", " sweeping", " curved", " gnarled",
	" spiral-shaped", " pointed"
};

BYTE *cg_snout[] = {
	" protruding", " blunt", " conical", " pointed", " bulbous", " prehensile", " membranous",
	" muscular", " stubby"
};

BYTE *cg_feeler[] = {
	" protruding", " blunt", " conical", " pointed", " bulbous", " prehensile", " membranous", " stubby"
};

BYTE *cg_shell[] = {
	" scalloped", " cuboid", " round", " octagonal", " oval", " bowl-shaped", " dish-shaped",
	" disk-shaped", " saucer-shaped", " gnarled", " spiral-shaped", " conical", " dome-shaped",
	" intricate", " irregularly-shaped", " spiked", " tear-shaped", " spiny", " jointed"
};

BYTE *cg_projection[] = {
	" globular", " bulging", " bulbous", " fin-like", " leaf-like", " feathery", " gelatinous", " spiny",
	" membranous", " stalk-like", " gnarled", " branched", " stubby"
};

BYTE *cg_crest[] = {
	" finely sculpted", " armored", " spiked", " fin-like", " leaf-like", " spiny", " membranous",
	" feathery"
};

BYTE *cg_ear[] = {
	" hole-like", " bowl-shaped", " cupped", " pointed", " floppy", " fan-shaped", " feathery",
	" membranous", " protruding"
};

BYTE *cg_eye[] = {
	" deep set", " pupil-less", " hole-like", " oval", " protruding", " saucer-shaped", " bulging"
};

BYTE *cg_flower[] = {
	" heart-shaped", " hexagonal", " octagonal", " bowl-shaped", " cupped", " disk-shaped",
	" retractable", " saucer-shaped", " spherical", " tear-shaped", " fan-shaped", " finely sculpted",
	" membranous", " dish-shaped", " feathery", " spiral-shaped"
};

BYTE *cg_fruit[] = {
	" cuboid", " round", " oval", " disk-shaped", " saucer-shaped", " spherical", " globular",
	" tear-shaped", " bulbous", " curved", " rod-shaped", " gelatinous", " gnarled", " spiny"
};

BYTE *cg_leaf[] = {
	" diamond-shaped", " square", " hexagonal", " circular", " triangular", " scalloped", " round",
	" octagonal", " oval", " bowl-shaped", " cupped", " dish-shaped", " spiral-shaped", " razor sharp",
	" spear-shaped", " rod-shaped", " pointed", " globular", " floppy", " intricate", " curved",
	" irregularly-shaped", " spiny", " membranous", " feathery", " heart-shaped", " saucer-shaped",
	" disk-shaped", " needle-shaped", " tear-shaped", " fan-shaped", " rigid"
};

BYTE *cg_head[] = {
	" triangular", " oval", " retractable", " conical", " globular", " dome-shaped", " bulbous",
	" gnarled"
};

BYTE *cg_mouth[] = {
	" cavernous", " gaping", " slash-like", " circular", " triangular"
};

VOID creature_gen_part_descriptors(sp)
struct species *sp;
{
	if (stricmp(sp->sp_flight, " float sac"))
		sp->sp_flight_form = cg_floatsac[rand(NITEMS(cg_floatsac))];
	else
		sp->sp_flight_form = cg_wing[rand(NITEMS(cg_wing))];
	if (stricmp(sp->sp_limb, " tentacle"))
		sp->sp_limb_form = cg_tentacle[rand(NITEMS(cg_tentacle))];
	else if (stricmp(sp->sp_limb, " leg"))
		sp->sp_limb_form = cg_leg[rand(NITEMS(cg_leg))];
	if (stricmp(sp->sp_weapon, " tusk"))
		sp->sp_weapon_form = cg_tusk[rand(NITEMS(cg_tusk))];
	else if (stricmp(sp->sp_weapon, " beak"))
		sp->sp_weapon_form = cg_beak[rand(NITEMS(cg_beak))];
	else if (stricmp(sp->sp_weapon, " horn"))
		sp->sp_weapon_form = cg_horn[rand(NITEMS(cg_horn))];
	if (stricmp(sp->sp_head, " snout"))
		sp->sp_head_form = cg_snout[rand(NITEMS(cg_snout))];
	else if (stricmp(sp->sp_head, " feeler"))
		sp->sp_head_form = cg_feeler[rand(NITEMS(cg_feeler))];
	else if (stricmp(sp->sp_head, " shell"))
		sp->sp_head_form = cg_shell[rand(NITEMS(cg_shell))];
	else if (stricmp(sp->sp_head, " projection") || stricmp(sp->sp_head, " protrusion"))
		sp->sp_head_form = cg_projection[rand(NITEMS(cg_projection))];
	else if (stricmp(sp->sp_head, " crest"))
		sp->sp_head_form = cg_crest[rand(NITEMS(cg_crest))];
	else if (stricmp(sp->sp_head, " ear"))
		sp->sp_head_form = cg_ear[rand(NITEMS(cg_ear))];
	else if (stricmp(sp->sp_head, " eye"))
		sp->sp_head_form = cg_eye[rand(NITEMS(cg_eye))];
	else if (stricmp(sp->sp_head, " flowers"))
		sp->sp_head_form = cg_flower[rand(NITEMS(cg_flower))];
	else if (stricmp(sp->sp_head, " fruits"))
		sp->sp_head_form = cg_fruit[rand(NITEMS(cg_fruit))];
	else if (stricmp(sp->sp_head, " leaves"))
		sp->sp_head_form = cg_leaf[rand(NITEMS(cg_leaf))];
	else if (stricmp(sp->sp_head, " head"))
		sp->sp_head_form = cg_head[rand(NITEMS(cg_head))];
	else if (stricmp(sp->sp_head, " mouth"))
		sp->sp_head_form = cg_mouth[rand(NITEMS(cg_mouth))];
}
