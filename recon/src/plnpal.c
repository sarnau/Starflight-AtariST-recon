/*
 * plnpal.c - planet record creation and the terrain palette helpers.
 * Starflight specific (worker w12).
 *
 * Original: STARFLT.AGO hunk 0, C:0xF544..0xF740 (508 bytes).
 *
 *   C:0F544  planet_generate     (Ghidra: planet_generate) create the planet record of an orbit slot: type >= 0x12 copies a fixed
 *                                12-byte template (src), other types are made from the star position, slot and the random sequence
 *   C:0F648  elev_color          (planet_elev_to_color)    terrain colour of an elevation byte: palette[(e-0x6a)/20 clamped 0..7]
 *   C:0F67E  elev_level          (planet_elev_to_level)    the level 0..7 alone
 *   C:0F6BE  level_color         (planet_level_color)      palette[level]
 *   C:0F6D6  select_palette      (planet_select_palette)   palrow = the 8-byte palette row of the current planet class (0 -> 6)
 *   C:0F706  palette_entry       (planet_palette_entry)    entry i of that row (table D:2A66, 6 rows of 8)
 */
#include "sf.h"
#include "planet.h"

extern struct planet *curplanet;
extern struct star *curstar;
extern BYTE paltab[];		/* D:2A66 */
BYTE *palrow;			/* D:9330 */
extern WORD game_time;		/* D:A46A */

WORD rand2(), planet_get_class(), sys_get_flare_date();
BYTE pg_mass();
WORD pg_temperature();
VOID rand2seed(), memmove_src2dest(), pg_finish();

VOID planet_generate(slot, type, src)
WORD slot, type;
struct planet *src;
{
	curplanet->pl_type = type;
	curplanet->pl_orbit = slot;
	if (curplanet->pl_type >= 0x12) {
		memmove_src2dest(src, curplanet, 12);
		rand2seed(curplanet->pl_seed);
		if (sys_get_flare_date() - game_time <= 0)
			curplanet->pl_bio = 0;
	} else {
		curplanet->pl_seed = (curstar->st_x << 7) + curstar->st_x + (slot << 4);
		rand2seed(curplanet->pl_seed);
		curplanet->pl_kind = src->pl_kind;
		curplanet->pl_class = src->pl_class;
		curplanet->pl_mass = pg_temperature(curplanet->pl_kind);
		curplanet->pl_bio = 0;
		curplanet->pl_ruins = 0;
		curplanet->pl_specchance = 0;
		do {
			curplanet->pl_key = rand2(20000);
		} while (!curplanet->pl_key);
		curplanet->pl_min = pg_mass();
	}
	pg_finish();
}

WORD elev_color(e)
UBYTE e;
{
	register WORD v;

	v = e - 0x6a;
	if (v < 0)
		v = 0;
	v /= 20;
	if (v > 7)
		v = 7;
	return palrow[v];
}

WORD elev_level(e)
UBYTE e;
{
	WORD v;

	v = e;
	v -= 0x6a;
	if (v < 0)
		v = 0;
	if ((v /= 20) > 7)
		v = 7;
	return v;
}

WORD level_color(level)
WORD level;
{
	return palrow[level];
}

VOID select_palette()
{
	WORD c;

	c = planet_get_class();
	if (!c)
		c = 6;
	palrow = paltab + (c - 1) * 8L;
}

WORD palette_entry(i)
WORD i;
{
	WORD c;

	c = planet_get_class();
	if (!c)
		c = 6;
	return paltab[(c - 1) * 8L + i];
}
