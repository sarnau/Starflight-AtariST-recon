/*
 * o2_cg_pick.c - creature generator: the body-likeness word of plants and of animals (" tree-like", " insectoid" ...).
 * Strings in the data hunk (+Q).  struct species: creature.h.
 *
 * Original: O02.OVL, O2:0x5174..0x53A8 (564 bytes).  Both return a word (starts with a blank) or "" (the last literal, D:796C).
 *
 *   O2:5174  creature_pick_plant_body    plants: " plant-like" / " tree-like" (leaves), " balloon-like" (float sac), " anemone-like"
 *                                        (tentacles), else 80 % " fungoid"                  (Ghidra: creature_pick_plant_body)
 *   O2:5220  creature_pick_animal_body  " rock-like" (irregular, hard covering), " starfish-like", " insectoid" (exoskeleton),
 *                                        " spider-like", " humanoid", else ""                (creature_pick_animal_body)
 * Some tests never match the words they compare with (" leaves" is a head word, not a limb; " hard" / " rough" are pattern
 * words, " elongated" a build and " exoskeleton" a covering word): kept as the bytes are.
 * The neighbouring module o2_crt_cover (from O2:53A8) continues this creature generator.
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"

WORD stricmp();

BYTE *creature_pick_plant_body(sp)
struct species *sp;
{
	if (stricmp(sp->sp_limb, " leaves")) {
		if (sp->sp_size < 5)
			return " plant-like";
		return " tree-like";
	}
	if (stricmp(sp->sp_flight, " float sac") && sp->sp_flightn == 1)
		return " balloon-like";
	if (stricmp(sp->sp_limb, " tentacle") && sp->sp_limbn > 5)
		return " anemone-like";
	if (rand(100) > 20)
		return " fungoid";
	return " plant-like";
}

BYTE *creature_pick_animal_body(sp)
struct species *sp;
{
	if (stricmp(sp->sp_shape, " irregular") &&
	    (stricmp(sp->sp_cover, " hard") || stricmp(sp->sp_cover, " rough") || stricmp(sp->sp_cover, " coarse") ||
	    stricmp(sp->sp_cover, " crusty") || stricmp(sp->sp_cover, " cracked")))
		return " rock-like";
	if (stricmp(sp->sp_shape, " elongated") && !sp->sp_limbn)
		return " starfish-like";
	if (stricmp(sp->sp_shape, " exoskeleton") && sp->sp_limbn < 7 && sp->sp_limbn > 3)
		return " insectoid";
	if (stricmp(sp->sp_body_build, " narrow") && stricmp(sp->sp_limb, " leg") && sp->sp_limbn > 4)
		return " spider-like";
	if (stricmp(sp->sp_limb, " leg") && stricmp(sp->sp_head, " arm") && stricmp(sp->sp_shape, " bilateral"))
		return " humanoid";
	return "";
}
