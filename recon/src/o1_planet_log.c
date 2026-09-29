/*
 * o1_planet_log.c - the planet log (recommendations for colonization).
 *
 * Original: O01.OVL (unit O1), 0x1504..0x1A2A.  Strings in the data hunk (+Q).
 * The log lives in the game state (10 entries of 28 bytes, game_state_ptr(GS_EVAL)); a bitmap at 0xc8e marks the planets of the
 * galaxy that were logged (indexed by the planet's global index, see planet_global_index).
 *
 *   O1:1504  planet_global_index        index of the current planet in the galaxy's planet iteration (-1 if it is in the log)
 *   O1:160E  planet_is_logged           true if the current planet is in the log or marked in the bitmap
 *   O1:16AA  planet_log_find_free       first free log entry via *pp; 0 if the log is full
 *   O1:16F0  planet_log_pay           pay the reward or fine (GS_CREDITS, bank entry TRT_OPERATIONS) for a new log entry
 *   O1:1802  planet_log_colonization    "Recommend this planet for colonization?" ... "Name of this Planet: "
 *   O1:18EC  planet_rate_colonization   suitability flag bits and score from the planet record
 * Ghidra names: planet_global_index, planet_is_logged, planet_log_find_free, planet_fn_16f0_o1, planet_log_colonization,
 * planet_rate_colonization.
 */
#include "sf.h"
#include "planet.h"
#include "gs.h"
#include "hyper.h"
#include "txt.h"
#include "bridge.h"

/* data moved here from the data-only modules of the relink */
/* D:4F34 2 bytes */
WORD fuel_tenths = 0;

extern VOID planet_rate_colonization();

WORD planet_global_index(y, x, c)
WORD y, x, c;
{
	WORD j, i;
	BYTE *p8;
	struct star *star;
	WORD w, orb;
	struct plog *log;

	i = 0;
	log = (struct plog *) game_state_ptr(GS_EVAL);
	for (; log->pg_sx > 0 && i < 10; log++) {
		i++;
		if (log->pg_sx == gal_x && log->pg_sy == gal_y && log->pg_orbit == planet_orbit)
			return -1;
	}
	j = 0;
	c = planet_orbit;
	x = gal_x;
	y = gal_y;
	for (hyper_star_iter_first(&star, &p8, &w, &orb);
	    hyper_star_iter_valid(&star, &p8, &w, &orb) && (star->st_y != y || star->st_x != x || orb != c);
	    j++, hyper_star_next_planet(&star, &p8, &w, &orb))
		;
	return j;
}

BYTE planet_is_logged()
{
	struct plog *log;
	WORD i;

	i = 0;
	log = (struct plog *) game_state_ptr(GS_EVAL);
	for (; log->pg_sx > 0 && i < 10; log++) {
		i++;
		if (log->pg_sx == gal_x && log->pg_sy == gal_y && log->pg_orbit == planet_orbit)
			return -1;
	}
	if (game_state_bit_test(GS_EVALDONE, planet_global_index(gal_y, gal_x, planet_orbit)))
		return -1;
	return 0;
}

BYTE planet_log_find_free(pp)
struct plog **pp;
{
	WORD i;

	i = 0;
	*pp = (struct plog *) game_state_ptr(GS_EVAL);
	for (; (*pp)->pg_sx > 0; (*pp)++)
		i++;
	if (i >= 10)
		return 0;
	return -1;
}

VOID planet_log_pay(e)
struct plog *e;
{
	LONG old;
	WORD n;
	LONG v;

	old = game_state_get_long(GS_CREDITS);
	if (e->pg_flags == 0) {
		v = (LONG) e->pg_score * 5000;
		game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) + v);
	} else {
		n = 0;
		if (e->pg_flags & 1)
			n++;
		if (e->pg_flags & 2)
			n++;
		if (e->pg_flags & 4)
			n++;
		if (e->pg_flags & 8)
			n++;
		if (e->pg_flags & 0x10)
			n++;
		if (e->pg_flags & 0x20)
			n++;
		if (!gs_warned)
			game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - 100);
		else {
			v = (LONG) n * 10000;
			game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - v);
		}
	}
	bank_log_transaction(TRT_OPERATIONS, game_state_get_long(GS_CREDITS) - old);
}

VOID planet_log_colonization()
{
	struct plog *e;

	if (!planet_log_find_free(&e)) {
		tw_printf("You cannot log any more planets on this trip.\n");
		return;
	}
	if (confirm("Recommend this planet for colonization?")) {
		if (planet_is_logged())
			tw_printf("This planet has already been logged.\n");
		else {
			tw_clear();
			planet_rate_colonization(e, &e->pg_score);
			e->pg_index = planet_global_index(e->pg_sy, e->pg_sx, e->pg_orbit);
			e->pg_sx = gal_x;
			e->pg_sy = gal_y;
			e->pg_orbit = planet_orbit;
			tw_input("Name of this Planet: ", e->pg_name, 12);
			e->pg_time = game_time;
			planet_log_pay(e);
			tw_printf("Recommendation Logged.\n");
		}
	} else
		tw_printf("Request Cancelled.\n");
}

VOID planet_rate_colonization(flags, score)
WORD *flags, *score;
{
	*flags = 0;
	*score = 0;
	if (curplanet->pl_zone1 > 3)
		*flags |= 1;
	else
		(*score)++;
	if (curplanet->pl_zone2 < 2)
		*flags |= 2;
	else
		(*score)++;
	if (curplanet->pl_mass > 69)
		(*score)++;
	if (curplanet->pl_mass < 131)
		(*score)++;
	if (curplanet->pl_mass > 200)
		*flags |= 4;
	if (curplanet->pl_weather < 3)
		(*score)++;
	if (curplanet->pl_weather < 2)
		(*score)++;
	if (curplanet->pl_weather > 2)
		*flags |= 8;
	if (curplanet->pl_atmos < GAS_NITROGEN_OXYGEN || curplanet->pl_atmos >= GAS_OXYGEN_CO2 + 1	/* not N/O or O/CO2 */
	    || curplanet->pl_hydro == GAS_OXYGEN)
		*flags |= 0x10;
	if (curplanet->pl_hydro != GAS_WATER || curplanet->pl_atmos == GAS_OXYGEN_HYDROGEN)
		*flags |= 0x20;
	if (curplanet->pl_bio > 0)
		(*score)++;
	*score += curplanet->pl_min / 60;
}
