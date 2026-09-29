/*
 * o2_weather.c - weather on a planet surface: fronts, the vehicle's efficiency, storm damage to the crew.
 * Strings and tables in the data hunk (+Q).  Data: wtimer D:6436, wtype D:6438, wefficiency D:643A (initialised 0, 2, 100),
 * wmsg[] D:643C (14 messages), hitname[] D:656C, storm_chance[] D:6664 (byte table: percent chance that a new front is stormy, by pl_weather).
 *
 * Original: O02.OVL, O2:0x247A..0x2AAC (1586 bytes).
 * Weather types: 0 none, 1..5 calm (hazy, clear, overcast, light snow, mist), 6 electrical storm, 7 thunder, 8 earthquake
 * tremors, 9 hail, 10 wind, 11 heavy snow, 12 fog, 13 rain (message table index = type).
 *
 *   O2:247A  weather_init                 type 2, efficiency 100, timer 0                             (Ghidra: weather_init)
 *   O2:2492  weather_storm_strike_roll    types 6..11: 30 % chance of a strike                        (weather_storm_strike_roll)
 *   O2:24C6  weather_damage_roll          rand(min(30, max(2, 3 * terrain cost))) + 1                (weather_damage_roll)
 *   O2:24F8  crew_get_vitality_by_offset  vitality of the crew record at the ship-record offset       (crew_get_vitality_by_offset)
 *   O2:251A  weather_report_crew_hit      "Lightning strikes the Terrain Vehicle!" / "<name> is injured!" (weather_report_crew_hit)
 *   O2:25BE  weather_strike_crew_or_tv    damage a random crew member by the weather damage           (weather_strike_crew_or_tv)
 *   O2:26A6  weather_set_efficiency        vehicle efficiency 50 (storms 6..11) / 75 (4, 5, 12, 13) / 100 (0..3)                 (weather_set_efficiency)
 *   O2:26DC  weather_pick_type            new weather type from surf_storm (planet class * 2 + stormy: odd rows are storms) and dice (weather_pick_type)
 *   O2:2894  weather_new_front            (stormy): timer 1..12 hours and a calm or stormy type                      (weather_new_front)
 *   O2:2918  weather_clear                type 0, timer 12                                            (weather_clear)
 *   O2:292A  weather_print_current        print the message of the current type unless 0              (weather_print_current)
 *   O2:2952  weather_print_conditions     "None." without atmosphere, else the current message        (weather_print_conditions)
 *   O2:298E  weather_update               (stormy, quiet): front or clear, efficiency, messages, storm strike (weather_update)
 *   O2:29DC  weather_random_storm_damage  types 7..10: 30 % chance of a strike                       (weather_random_storm_damage)
 *   O2:2A08  weather_tick                 once a game hour: countdown, new weather, efficiency      (weather_tick)
 *   O2:2A80  weather_is_calm              ENTRY: type <= 5 or > 11                                   (weather_is_calm)
 *   O2:2AA0  weather_get_efficiency       ENTRY: the vehicle efficiency percent                               (weather_get_efficiency)
 */
#include "sf.h"
#include "planet.h"
#include "gs.h"
#include "sys.h"
#include "tv.h"
#include "txt.h"
#include "bridge.h"

WORD tv_terrain_cost_get();

WORD wtimer = 0;
WORD wtype = WT_CLEAR;
WORD wefficiency = 100;
char *wmsg[] = { "None.", "It is hazy.", "It is clear.", "It is overcast.", "It is snowing lightly.", "It is misty.",
    "You are in an electrical storm.", "It is thundering.", "The ground is shaking and rumbling.", "It is hailing.",
    "It is windy.", "It is snowing heavily.", "It is foggy.", "It is raining." };

VOID weather_init()
{
	wtype = WT_CLEAR;
	wefficiency = 100;
	wtimer = 0;
}

BYTE weather_storm_strike_roll()
{
	if (wtype >= WT_ELECTRICAL && wtype <= WT_HEAVY_SNOW)
		return (rand(100) < 30);
	return 0;
}

WORD weather_damage_roll()
{
	return rand(min(30, max(2, tv_terrain_cost_get() * 3))) + 1;
}

WORD crew_get_vitality_by_offset(slot_off)
WORD slot_off;
{
	return gsdata[GSW(slot_off) + CREW_VITALITY];
}

char *hitname[] = { "Lightning strikes", "Lightning strikes", "A boulder strikes", "Hail bombards", "Gale winds rock",
    "Snow pounds down on" };

VOID weather_report_crew_hit(slot_off, was_injured)
WORD slot_off;
BYTE was_injured;
{
	tw_reset_line_count();
	tw_printf("%s the ", hitname[wtype - 6]);
	if (tv_crew_in_vehicle())
		tw_printf("Terrain Vehicle!\n");
	else
		tw_printf("crew!\n");
	tw_printf("%s is ", game_state_ptr(GSW(slot_off) + CREW_NAME));
	if (crew_get_vitality_by_offset(slot_off)) {
		if (was_injured)
			tw_printf("injured again!\n");
		else
			tw_printf("injured!\n");
	} else
		tw_printf("dead!\n");
	crew_check_all_dead();
}

VOID weather_strike_crew_or_tv()
{
	WORD dmg;
	WORD v;
	WORD slot_off;
	BYTE was_injured;

	slot_off = crew_random_slot_offset();
	dmg = max(1, weather_damage_roll() / crew_race_stat(slot_off, RSTAT_DURABILITY));
	v = abs(tv_terrain_cost_get() * 3);
	v = max(1, v / max(1, wefficiency));
	dmg = dmg * v;
	v = crew_get_vitality_by_offset(slot_off);
	if (v < 100)
		was_injured = -1;
	else
		was_injured = 0;
	gsdata[GSW(slot_off) + CREW_VITALITY] = min(100, max(0, v - dmg));
	weather_report_crew_hit(slot_off, was_injured);
	crew_fill_vacant_posts();
}

VOID weather_set_efficiency()
{
	if (wtype > WT_OVERCAST) {
		if (wtype >= WT_ELECTRICAL && wtype <= WT_HEAVY_SNOW)
			wefficiency = 50;
		else
			wefficiency = 75;
	} else
		wefficiency = 100;
}

/* weather_pick_type's argument: the planet class and whether a storm is due */
#define SURF_CALM(cls)	((cls) << 1)
#define SURF_STORM(cls)	(((cls) << 1) + 1)

WORD weather_pick_type(surf_storm)
BYTE surf_storm;
{
	BYTE roll;

	switch (surf_storm) {
	case SURF_CALM(CLASS_CRYSTAL):
		return WT_CLEAR;
	case SURF_STORM(CLASS_CRYSTAL):
		return WT_WIND;
	case SURF_CALM(CLASS_GAS):
		return WT_NONE;
	case SURF_STORM(CLASS_GAS):
		return WT_NONE;
	case SURF_CALM(CLASS_LIQUID):
		roll = rand(4);
		switch (roll) {
		case 0:
			return WT_HAZY;
		case 1:
			return WT_CLEAR;
		case 2:
			return WT_OVERCAST;
		case 3:
			return WT_MIST;
		}
	case SURF_STORM(CLASS_LIQUID):
		roll = rand(5);
		switch (roll) {
		case 0:
			return WT_ELECTRICAL;
		case 1:
			return WT_THUNDER;
		case 2:
			return WT_WIND;
		case 3:
			return WT_FOG;
		case 4:
			return WT_RAIN;
		}
	case SURF_CALM(CLASS_FROZEN):
		return rand(5) + WT_HAZY;
	case SURF_STORM(CLASS_FROZEN):
		roll = rand(5);
		switch (roll) {
		case 0:
			return WT_ELECTRICAL;
		case 1:
			return WT_THUNDER;
		case 2:
			return WT_HAIL;
		case 3:
			return WT_WIND;
		case 4:
			return WT_HEAVY_SNOW;
		}
	case SURF_CALM(CLASS_MOLTEN):
		return WT_HAZY;
	case SURF_STORM(CLASS_MOLTEN):
		return rand(3) + WT_ELECTRICAL;
	case SURF_CALM(CLASS_ROCK):
		return rand(2) + WT_HAZY;
	case SURF_STORM(CLASS_ROCK):
		roll = rand(3);
		switch (roll) {
		case 0:
			return WT_ELECTRICAL;
		case 1:
			return WT_THUNDER;
		case 2:
			return WT_WIND;
		}
	default:
		tw_printf("error in storm sel, surf: %d : %d\n", curplanet->pl_class, surf_storm);
	}
}

VOID weather_new_front(stormy)
BYTE stormy;
{
	BYTE hours;

	hours = rand((5 - curplanet->pl_weather) * 3) + 1;
	wtimer = max(1, min(12, hours));
	if (stormy)
		wtype = weather_pick_type((BYTE) (curplanet->pl_class << 1) + 1);
	else
		wtype = weather_pick_type((BYTE) curplanet->pl_class << 1);
}

VOID weather_clear()
{
	wtype = WT_NONE;
	wtimer = 12;
}

VOID weather_print_current()
{
	if (wtype)
		tw_printf("%s\n", wmsg[wtype]);
}

VOID weather_print_conditions()
{
	if (!curplanet->pl_atmos)
		tw_printf("%s\n", wmsg[0]);
	else
		tw_printf("%s\n", wmsg[wtype]);
}

VOID weather_update(stormy, quiet)
BYTE stormy, quiet;
{
	if (curplanet->pl_weather)
		weather_new_front(stormy);
	else
		weather_clear();
	weather_set_efficiency();
	if (quiet)
		return;
	if (!curplanet->pl_atmos)
		return;
	weather_print_current();
	if (weather_storm_strike_roll())
		weather_strike_crew_or_tv();
}

VOID weather_random_storm_damage()
{
	if (wtype > WT_ELECTRICAL && wtype < WT_HEAVY_SNOW && rand(100) < 30)
		weather_strike_crew_or_tv();
}

BYTE storm_chance[] = { 0, 20, 40, 60, 85 };

VOID weather_tick()
{
	if (curplanet->pl_atmos) {
		if (wtimer)
			wtimer--;
		else {
			if (storm_chance[(BYTE) curplanet->pl_weather] > rand(100))
				weather_update(-1, 0);
			else {
				weather_update(0, 0);
				wefficiency = 100;
			}
			tv_calc_terrain_cost();
		}
	} else {
		wtype = WT_NONE;
		wtimer = 0;
		wefficiency = 100;
	}
}

BYTE weather_is_calm()
{
	return (wtype <= WT_MIST || wtype > WT_HEAVY_SNOW);
}

WORD weather_get_efficiency()
{
	return wefficiency;
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:6669 1 bytes */
BYTE weather_pad = 0;
