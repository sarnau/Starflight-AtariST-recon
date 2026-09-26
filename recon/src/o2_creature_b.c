/*
 * o2_creature_b.c - the creature generator: size class and colour range.
 *
 * Original: O02.OVL code, O2:0xAB9E..0xADA6 (520 bytes, string constants in the data segment: +S).
 *
 *   O2:0AB9E  gen_size_class      size class 1..n from the planet's temperature (orbit distance)    (Ghidra: creature_gen_size_class_b)
 *   O2:0ABEE  star_spectral_index star colour letter -> 1..27 ("bad spectcolor %d")               (eco_star_spectral_index)
 *   O2:0AC6E  colour_range_for_star  lower / upper colour index from the star                     (creature_colour_range_for_star)
 *   O2:0ACC2  pick_colour_range   the two colour indices of a species in a range                  (creature_pick_colour_range)
 *   O2:0AD34  gen_colour_range    choose the range by niche and a coin toss                        (creature_gen_colour_range)
 */
#include "w20_creature.h"

extern struct wplanet *curplanet;
extern struct wstar *curstar;
extern WORD rand2(), rand(), min(), max();
extern VOID Error();
extern BYTE niche_test(), star_spectral_index();

VOID gen_size_class(sp)
struct species *sp;
{
	WORD t;
	WORD n;

	t = curplanet->wp_temp / 15;
	t = 54 - t;
	n = max(1, t / 6);
	sp->sp_size = rand2(n) + 1;
}

BYTE star_spectral_index()
{
	switch (curstar->ws_color) {
	case 'M':
		return 1;
	case 'K':
		return 9;
	case 'G':
		return 11;
	case 'F':
		return 24;
	case 'A':
		return 15;
	case 'B':
		return 19;
	case 'O':
		return 27;
	default:
		Error("bad spectcolor %d", curstar->ws_color);
		break;
	}
}

VOID colour_range_for_star(lo, hi)
BYTE *lo;
BYTE *hi;
{
	BYTE idx;

	idx = star_spectral_index();
	if (idx < 13) {
		*lo = 14;
		*hi = 22;
	} else if (idx < 11) {
		*lo = 1;
		*hi = 10;
	} else {
		*lo = 8;
		*hi = 19;
	}
}

VOID pick_colour_range(sp, lo, hi)
struct species *sp;
BYTE lo;
BYTE hi;
{
	BYTE c;
	BYTE top;

	c = lo + (BYTE) rand2(hi - lo);
	sp->sp_col_lo = c;
	hi++;
	top = min(hi, 27);
	sp->sp_col_hi = c + (BYTE) rand2(top - c);
}

VOID gen_colour_range(sp)
struct species *sp;
{
	BYTE lo;
	BYTE hi;

	if (!niche_test(sp->sp_niche)) {
		lo = 1;
		hi = 26;
	} else if (rand2(2) == 1) {
		lo = 23;
		hi = 26;
	} else
		colour_range_for_star(&lo, &hi);
	pick_colour_range(sp, lo, hi);
}
