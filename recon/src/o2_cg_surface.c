/*
 * o2_cg_surface.c - the creature generator: feet / cilia and the surface pattern words.
 *
 * Original: O02.OVL code, O2:0xC0BA..0xC33A (640 bytes, string constants in the data segment: +S).  The module's initialised data
 * are eight tables of pattern words (D:8798 surface_pat[39], D:896E skin_pat[32], D:8AE4 hair_pat[12], D:8B6E fur_pat[11],
 * D:8BEC feather_pat[13], D:8C84 scales_pat[29], D:8DE0 armor_pat[21], D:8EDE exoskel_pat[20]), each followed by its strings.
 *
 *   O2:0C0BA  gen_limb_count          feet / cilia symmetry index of the limb word; no limbs = sessile
 *   O2:0C164  pick_surface_pattern    a pattern word for the covering (patterned surface: none)
 */
#include "creature.h"
#include "sys.h"

VOID gen_limb_count(sp)
struct species *sp;
{
	if (*sp->sp_limb) {
		if (!stricmp(" feet", sp->sp_limb) && !stricmp(" cilia", sp->sp_limb))
			sp->sp_limbn = (BYTE) pick_part_count(sp->sp_shape);
		else
			sp->sp_limbn = -1;
		if (!sp->sp_limbn) {
			sp->sp_loco = " sessile";
			sp->sp_speed = GAIT_SESSILE;
			sp->sp_limb = "";
		}
	} else {
		sp->sp_limbn = 0;
		sp->sp_loco = " sessile";
		sp->sp_speed = GAIT_SESSILE;
	}
}

BYTE *surface_pat[] = {
	" soft", " waxy", " downy", " filmy", " dull", " shivering", " metallic", " serrated", " bristly",
	" fuzzy", " hairy", " warty", " rubbery", " plastic-like", " hard", " fleshy", " leathery",
	" spongy", " fibrous", " oily", " thorny", " veined", " pocked", " bumpy", " jagged", " dripping",
	" cracked", " shiny", " smooth", " sticky", " gooey", " gummy", " dry", " horny", " mucousy",
	" soft", " glassy", " crystalline", " gnarly"
};

BYTE *skin_pat[] = {
	" waxy", " filmy", " dull", " leafy", " mucousy", " hairy", " warty", " horny", " plastic-like",
	" hard", " fleshy", " dry", " spongy", " oily", " veined", " pocked", " coarse", " bumpy",
	" crusty", " slick", " cracked", " shiny", " wet", " rough", " soft", " dripping", " sticky",
	" gooey", " gummy", " chitinous", " leathery", " rubbery"
};

BYTE *hair_pat[] = {
	" flowing", " wiry", " tangled", " matted", " bristly", " fuzzy", " oily", " curly", " shiny",
	" smooth", " soft", " coarse"
};

BYTE *fur_pat[] = {
	" wiry", " tangled", " curly", " matted", " bristly", " fuzzy", " oily", " coarse", " shiny",
	" smooth", " soft"
};

BYTE *feather_pat[] = {
	" soft", " curly", " matted", " downy", " bristly", " bristly", " fuzzy", " fleshy", " leathery",
	" coarse", " shiny", " soft", " leafy"
};

BYTE *scales_pat[] = {
	" soft", " filmy", " dull", " boney", " chitenous", " leafy", " serrated", " fuzzy", " rubbery",
	" horny", " plastic-like", " hard", " fleshy", " leathery", " dry", " spongy", " oily", " gnarly",
	" striated", " bumpy", " crusty", " slick", " jagged", " glassy", " shiny", " crystalline",
	" rough", " soft", " smooth"
};

BYTE *armor_pat[] = {
	" soft", " filmy", " dull", " boney", " chitenous", " horny", " plastic-like", " hard",
	" leathery", " dry", " thorny", " gnarly", " striated", " pocked", " bumpy", " crusty", " shiny",
	" crystalline", " rocky", " rough", " smooth"
};

BYTE *exoskel_pat[] = {
	" soft", " filmy", " dull", " boney", " chitenous", " horny", " plastic-like", " hard",
	" leathery", " dry", " thorny", " gnarly", " striated", " pocked", " bumpy", " crusty", " shiny",
	" crystalline", " rough", " smooth"
};


VOID pick_surface_pattern(sp)
struct species *sp;
{
	if (stricmp(sp->sp_cover, " patterned surface")) {
		sp->sp_pattern = "";
	} else if (stricmp(sp->sp_cover, " exoskeleton")) {
		sp->sp_pattern = exoskel_pat[rand2(NITEMS(exoskel_pat))];
	} else if (stricmp(sp->sp_cover, " armor")) {
		sp->sp_pattern = armor_pat[rand2(NITEMS(armor_pat))];
	} else if (stricmp(sp->sp_cover, " scales")) {
		sp->sp_pattern = scales_pat[rand2(NITEMS(scales_pat))];
	} else if (stricmp(sp->sp_cover, " feathered surface")) {
		sp->sp_pattern = feather_pat[rand2(NITEMS(feather_pat))];
	} else if (stricmp(sp->sp_cover, " fur")) {
		sp->sp_pattern = fur_pat[rand2(NITEMS(fur_pat))];
	} else if (stricmp(sp->sp_cover, " hair")) {
		sp->sp_pattern = hair_pat[rand2(NITEMS(hair_pat))];
	} else if (stricmp(sp->sp_cover, " skin")) {
		sp->sp_pattern = skin_pat[rand2(NITEMS(skin_pat))];
	} else if (stricmp(sp->sp_cover, " surface")) {
		sp->sp_pattern = surface_pat[rand2(NITEMS(surface_pat))];
	}
}
