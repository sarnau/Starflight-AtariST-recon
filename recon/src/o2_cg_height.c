/*
 * o2_cg_height.c - creature generator: height, size words of the parts, intelligence and the body's size word.
 * Strings and the height tables are in the data hunk (+Q).  struct species: creature.h.
 * Height tables (cm, 10 size classes): cg_hmax0 D:6A0A, cg_hmin0 D:6A1E (niche & 3 == 0), cg_hmax1 D:6A32, cg_hmin1 D:6A46
 * (niche & 3 != 0).  cg_sizeword[] (D:666C, " tiny" ... " gargantuan") is defined in o2_cg_gen.c.
 *
 * Original: O02.OVL, O2:0x4AB0..0x4D86 (726 bytes).  bsr.b: part_size_words -> part_size_word.
 *
 *   O2:4AB0  creature_gen_height          sp_height = random height of the size class; sp_volume = max(1, height / sp_volume) (Ghidra: creature_gen_height)
 *   O2:4B88  creature_gen_part_size_word  (size, part, &out): a random size word up to `size' for an existing part, else "" (creature_gen_part_texture)
 *   O2:4BC2  creature_gen_part_size_words the size words of the four parts (+0x22 -> +0x9E, +0x1C -> +0x86, +0x18 -> +0x56, +0x14 -> +0x6E) (creature_gen_part_textures)
 *   O2:4C56  creature_gen_intelligence    sp_intelligence by niche (2 4 6 8 10 12 14); message otherwise                  (creature_gen_intelligence)
 *   O2:4D4E  creature_gen_body_sizeword    sp_body_sizeword = cg_sizeword[size - 1]                                    (creature_gen_body_sizeword)
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"
#include "txt.h"

extern char *cg_sizeword[];		/* D:666C */


WORD cg_hmax0[] = { 10, 35, 80, 180, 300, 600, 1033, 1366, 1733, 2133 };
WORD cg_hmin0[] = { 1, 11, 36, 81, 181, 301, 601, 1034, 1367, 1734 };
WORD cg_hmax1[] = { 20, 70, 220, 700, 1800, 3700, 5866, 8733, 12433, 17066 };
WORD cg_hmin1[] = { 1, 21, 71, 221, 701, 1801, 3701, 5867, 8734, 12434 };

VOID creature_gen_height(sp)
struct species *sp;
{
	WORD lo;
	WORD hi;
	UWORD h;
	BYTE s;

	s = sp->sp_size;
	s--;
	if (sp->sp_niche & (NICHE_CARPET | NICHE_PRODUCER)) {
		lo = cg_hmin1[s];
		hi = cg_hmax1[s];
	} else {
		lo = cg_hmin0[s];
		hi = cg_hmax0[s];
	}
	h = rand(hi - lo + 1) + lo;
	sp->sp_height = h;
	if (!sp->sp_volume)
		sp->sp_volume = 1;
	sp->sp_volume = max(1, h / (UBYTE) sp->sp_volume);
}

VOID creature_gen_part_size_word(size, part, out)
BYTE size;
BYTE *part;
BYTE **out;
{
	if (*part)
		*out = cg_sizeword[rand(size)];
	else
		*out = "";
}

VOID creature_gen_part_size_words(sp)
struct species *sp;
{
	BYTE s;

	s = sp->sp_size - 1;
	if (s < 0)
		s = 0;
	creature_gen_part_size_word(s, sp->sp_limb, &sp->sp_limb_sizeword);
	creature_gen_part_size_word(s, sp->sp_flight, &sp->sp_flight_sizeword);
	creature_gen_part_size_word(s, sp->sp_head, &sp->sp_head_sizeword);
	creature_gen_part_size_word(s, sp->sp_weapon, &sp->sp_weapon_sizeword);
}

VOID creature_gen_intelligence(sp)
struct species *sp;
{
	switch ((UBYTE) sp->sp_niche) {
	case NICHE_PRODUCER:
		sp->sp_intelligence = rand(13);
		break;
	case NICHE_HERBIVORE:
		sp->sp_intelligence = rand(19) + 13;
		break;
	case NICHE_HERB_PRODUCER:
		sp->sp_intelligence = rand(32);
		break;
	case NICHE_CARNIVORE:
		sp->sp_intelligence = rand(44) + 33;
		break;
	case NICHE_CARN_PRODUCER:
		sp->sp_intelligence = rand(41) + 20;
		break;
	case NICHE_OMNIVORE:
		sp->sp_intelligence = rand(24) + 76;
		break;
	case NICHE_OMNI_PRODUCER:
		sp->sp_intelligence = rand(41) + 20;
		break;
	default:
		tw_printf("error in intelligence: invalid niche \n");
	}
}

VOID creature_gen_body_sizeword(sp)
struct species *sp;
{
	BYTE s;

	s = (BYTE) sp->sp_size - 1;
	if (s <= 0)
		s = 0;
	sp->sp_body_sizeword = cg_sizeword[s];
}
