/*
 * o1_planet_log.c - the planet log (recommendations for colonization).
 *
 * Original: O01.OVL (unit O1), 0x1504..0x1A2A.  Strings in the data hunk (+Q).
 * The log lives in the game state (gs.eval: NPLOG struct plog of 28 bytes, game_state_ptr(GS_EVAL)); the bitmap gs.evaldone
 * marks the planets of the galaxy that were logged (indexed by the planet's global index, see planet_global_index).
 *
 *   O1:1504  planet_global_index        index of the current planet in the galaxy's planet iteration (-1 if it is in the log)
 *   O1:160E  planet_is_logged           true if the current planet is in the log or marked in the bitmap
 *   O1:16AA  planet_log_find_free       first free log entry via *pp; 0 if the log is full
 *   O1:16F0  planet_log_pay           pay the reward or fine (GS_CREDITS, bank entry TRT_OPERATIONS) for a new log entry
 *   O1:1802  planet_log_colonization    "Recommend this planet for colonization?" ... "Name of this Planet: "
 *   O1:18EC  planet_rate_colonization   suitability flag bits and score from the planet record
 */
#include "sf.h"
#include "planet.h"
#include "gs.h"
#include "hyper.h"
#include "txt.h"
#include "bridge.h"

#define COL_MASS_LOW	69		/* pl_mass above this (0.70 G and more) scores a point, */
#define COL_MASS_HIGH	131		/* below this (1.30 G and less) another; */
#define COL_MASS_CRUSH	200		/* above this (over 2 G) is the gravity hazard */

VOID planet_rate_colonization();

#if SF_FIX_PLANET_INDEX_ARGS
WORD planet_global_index()		/* sf.h: the ship's position; the arguments were never read */
{
	WORD y, x, c;
#else
WORD planet_global_index(y, x, c)
WORD y, x, c;
{
#endif
	WORD j, i;
	BYTE *p8;
	struct star *star;
	WORD w, orb;
	struct plog *log;

	i = 0;
	log = (struct plog *) game_state_ptr(GS_EVAL);
	for (; log->pg_sx > 0 && i < NPLOG; log++) {
		i++;
		if (log->pg_sx == gs.gal_x && log->pg_sy == gs.gal_y && log->pg_orbit == gs.planet_orbit)
			return -1;
	}
	j = 0;
	c = gs.planet_orbit;
	x = gs.gal_x;
	y = gs.gal_y;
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
	for (; log->pg_sx > 0 && i < NPLOG; log++) {
		i++;
		if (log->pg_sx == gs.gal_x && log->pg_sy == gs.gal_y && log->pg_orbit == gs.planet_orbit)
			return -1;
	}
	if (game_state_bit_test(GS_EVALDONE, planet_global_index(
#if !SF_FIX_PLANET_INDEX_ARGS
	    gs.gal_y, gs.gal_x, gs.planet_orbit
#endif
	    )))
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
	if (i >= NPLOG)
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
		v = (LONG) e->pg_score * PLOG_PAY_POINT;
		game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) + v);
	} else {
		n = 0;
		if (e->pg_flags & PGF_HEAT)
			n++;
		if (e->pg_flags & PGF_COLD)
			n++;
		if (e->pg_flags & PGF_GRAVITY)
			n++;
		if (e->pg_flags & PGF_STORMS)
			n++;
		if (e->pg_flags & PGF_NO_OXYGEN)
			n++;
		if (e->pg_flags & PGF_NO_WATER)
			n++;
		if (!gs.warned)
			game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - PLOG_WARNING);
		else {
			v = (LONG) n * PLOG_FINE_HAZARD;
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
			planet_rate_colonization(&e->pg_flags, &e->pg_score);
#if SF_FIX_PLANET_INDEX_ARGS
			e->pg_index = planet_global_index();
#else
			e->pg_index = planet_global_index(e->pg_sy, e->pg_sx, e->pg_orbit);
#endif
			e->pg_sx = gs.gal_x;
			e->pg_sy = gs.gal_y;
			e->pg_orbit = gs.planet_orbit;
			tw_input("Name of this Planet: ", e->pg_name, 12);
			e->pg_time = gs.game_time;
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
	if (curplanet->pl_temp_cold > TEMP_TROPICAL)
		*flags |= PGF_HEAT;
	else
		(*score)++;
	if (curplanet->pl_temp_hot < TEMP_TEMPERATE)
		*flags |= PGF_COLD;
	else
		(*score)++;
	if (curplanet->pl_mass > COL_MASS_LOW)
		(*score)++;
	if (curplanet->pl_mass < COL_MASS_HIGH)
		(*score)++;
	if (curplanet->pl_mass > COL_MASS_CRUSH)
		*flags |= PGF_GRAVITY;
	if (curplanet->pl_weather < WEATHER_VIOLENT)
		(*score)++;
	if (curplanet->pl_weather < WEATHER_MODERATE)
		(*score)++;
	if (curplanet->pl_weather > WEATHER_MODERATE)
		*flags |= PGF_STORMS;
	if (curplanet->pl_atmos < CHEM_NITROGEN_OXYGEN || curplanet->pl_atmos >= CHEM_OXYGEN_CO2 + 1	/* not N/O or O/CO2 */
	    || curplanet->pl_hydro == CHEM_OXYGEN)
		*flags |= PGF_NO_OXYGEN;
	if (curplanet->pl_hydro != CHEM_WATER || curplanet->pl_atmos == CHEM_OXYGEN_HYDROGEN)
		*flags |= PGF_NO_WATER;
	if (curplanet->pl_bio > 0)
		(*score)++;
	*score += curplanet->pl_min / 60;
}
