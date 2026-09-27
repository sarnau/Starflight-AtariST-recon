/*
 * o2_weather.c - weather on a planet surface: fronts, intensity, storm damage to the crew.
 * Strings and tables in the data hunk (+Q).  Data: wtimer D:6436, wtype D:6438, wintensity D:643A (initialised 0, 2, 100),
 * wmsg[] D:643C (14 messages), hitname[] D:656C, chance[] D:6664 (byte table).
 *
 * Original: O02.OVL, O2:0x247A..0x2AAC (1586 bytes).
 * Weather types: 0 none, 1..5 calm (hazy, clear, overcast, light snow, mist), 6 electrical storm, 7 thunder, 8 earthquake
 * tremors, 9 hail, 10 wind, 11 heavy snow, 12 fog, 13 rain (message table index = type).
 *
 *   O2:247A  weather_init                 type 2, intensity 100, timer 0                             (Ghidra: weather_init)
 *   O2:2492  weather_storm_strike_roll    types 6..11: 30 % chance of a strike                        (weather_storm_strike_roll)
 *   O2:24C6  weather_damage_roll          rand(min(30, max(2, 3 * terrain cost))) + 1                (weather_damage_roll)
 *   O2:24F8  crew_get_vitality_by_offset  vitality of the crew record at the ship-record offset       (crew_get_vitality_by_offset)
 *   O2:251A  weather_report_crew_hit      "Lightning strikes the Terrain Vehicle!" / "<name> is injured!" (weather_report_crew_hit)
 *   O2:25BE  weather_strike_crew_or_tv    damage a random crew member by the weather damage           (weather_strike_crew_or_tv)
 *   O2:26A6  weather_set_intensity        intensity 50 / 75 / 100 by the weather type                 (weather_set_intensity)
 *   O2:26DC  weather_pick_type            new weather type from the surface class (planet class * 2 [+ 1]) and dice (weather_pick_type)
 *   O2:2894  weather_new_front            new timer and type (arg: second table)                      (weather_new_front)
 *   O2:2918  weather_clear                type 0, timer 12                                            (weather_clear)
 *   O2:292A  weather_print_current        print the message of the current type unless 0              (weather_print_current)
 *   O2:2952  weather_print_conditions     "None." without atmosphere, else the current message        (weather_print_conditions)
 *   O2:298E  weather_update               (newfront, quiet): front or clear, intensity, messages, storm strike (weather_update)
 *   O2:29DC  weather_random_storm_damage  types 7..10: 30 % chance of a strike                       (weather_random_storm_damage)
 *   O2:2A08  weather_tick                 per frame: countdown, new weather, reset intensity          (weather_tick)
 *   O2:2A80  weather_is_calm              ENTRY: type <= 5 or > 11                                   (weather_is_calm)
 *   O2:2AA0  weather_get_efficiency       ENTRY: the intensity percent                               (weather_get_efficiency)
 */
#include "sf.h"
#include "planet.h"

extern struct planet *curplanet;	/* D:A1AC */
extern UBYTE gsdata[];			/* D:A1CC */

WORD rand(), max(), min(), abs();
VOID tw_printf(), tw_reset_line_count();
BYTE crew_fill_vacant_posts();
BYTE *game_state_ptr();
BYTE tv_crew_in_vehicle();
WORD crew_random_slot_offset(), tv_terrain_cost_get(), crew_race_stat();
VOID crew_check_all_dead(), tv_calc_terrain_cost();

WORD wtimer = 0;
WORD wtype = 2;
WORD wintensity = 100;
char *wmsg[] = { "None.", "It is hazy.", "It is clear.", "It is overcast.", "It is snowing lightly.", "It is misty.",
    "You are in an electrical storm.", "It is thundering.", "The ground is shaking and rumbling.", "It is hailing.",
    "It is windy.", "It is snowing heavily.", "It is foggy.", "It is raining." };

VOID weather_init()
{
	wtype = 2;
	wintensity = 100;
	wtimer = 0;
}

BYTE weather_storm_strike_roll()
{
	if (wtype >= 6 && wtype <= 11)
		return (rand(100) < 30);
	return 0;
}

WORD weather_damage_roll()
{
	return rand(min(30, max(2, tv_terrain_cost_get() * 3))) + 1;
}

WORD crew_get_vitality_by_offset(off)
WORD off;
{
	return gsdata[*(WORD *) &gsdata[off] + 0x36];
}

char *hitname[] = { "Lightning strikes", "Lightning strikes", "A boulder strikes", "Hail bombards", "Gale winds rock",
    "Snow pounds down on" };

VOID weather_report_crew_hit(slot, tv)
WORD slot;
BYTE tv;
{
	tw_reset_line_count();
	tw_printf("%s the ", hitname[wtype - 6]);
	if (tv_crew_in_vehicle())
		tw_printf("Terrain Vehicle!\n");
	else
		tw_printf("crew!\n");
	tw_printf("%s is ", game_state_ptr(*(WORD *) &gsdata[slot] + 0x22));
	if (crew_get_vitality_by_offset(slot)) {
		if (tv)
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
	WORD slot;
	BYTE hurt;

	slot = crew_random_slot_offset();
	dmg = max(1, weather_damage_roll() / crew_race_stat(slot, 7));
	v = abs(tv_terrain_cost_get() * 3);
	v = max(1, v / max(1, wintensity));
	dmg = dmg * v;
	v = crew_get_vitality_by_offset(slot);
	if (v < 100)
		hurt = -1;
	else
		hurt = 0;
	gsdata[*(WORD *) &gsdata[slot] + 0x36] = min(100, max(0, v - dmg));
	weather_report_crew_hit(slot, hurt);
	crew_fill_vacant_posts();
}

VOID weather_set_intensity()
{
	if (wtype > 3) {
		if (wtype >= 6 && wtype <= 11)
			wintensity = 0x32;
		else
			wintensity = 0x4b;
	} else
		wintensity = 100;
}

WORD weather_pick_type(surf)
BYTE surf;
{
	BYTE r;

	switch (surf) {
	case 0:
		return 2;
	case 1:
		return 10;
	case 2:
		return 0;
	case 3:
		return 0;
	case 4:
		r = rand(4);
		switch (r) {
		case 0:
			return 1;
		case 1:
			return 2;
		case 2:
			return 3;
		case 3:
			return 5;
		}
	case 5:
		r = rand(5);
		switch (r) {
		case 0:
			return 6;
		case 1:
			return 7;
		case 2:
			return 10;
		case 3:
			return 12;
		case 4:
			return 13;
		}
	case 6:
		return rand(5) + 1;
	case 7:
		r = rand(5);
		switch (r) {
		case 0:
			return 6;
		case 1:
			return 7;
		case 2:
			return 9;
		case 3:
			return 10;
		case 4:
			return 11;
		}
	case 8:
		return 1;
	case 9:
		return rand(3) + 6;
	case 10:
		return rand(2) + 1;
	case 11:
		r = rand(3);
		switch (r) {
		case 0:
			return 6;
		case 1:
			return 7;
		case 2:
			return 10;
		}
	default:
		tw_printf("error in storm sel, surf: %d : %d\n", curplanet->pl_class, surf);
	}
}

VOID weather_new_front(second)
BYTE second;
{
	BYTE n;

	n = rand((5 - curplanet->pl_weather) * 3) + 1;
	wtimer = max(1, min(12, n));
	if (second)
		wtype = weather_pick_type((BYTE) (curplanet->pl_class << 1) + 1);
	else
		wtype = weather_pick_type((BYTE) curplanet->pl_class << 1);
}

VOID weather_clear()
{
	wtype = 0;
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

VOID weather_update(newfront, quiet)
BYTE newfront, quiet;
{
	if (curplanet->pl_weather)
		weather_new_front(newfront);
	else
		weather_clear();
	weather_set_intensity();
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
	if (wtype > 6 && wtype < 11 && rand(100) < 30)
		weather_strike_crew_or_tv();
}

BYTE chance[] = { 0, 20, 40, 60, 85 };

VOID weather_tick()
{
	if (curplanet->pl_atmos) {
		if (wtimer)
			wtimer--;
		else {
			if (chance[(BYTE) curplanet->pl_weather] > rand(100))
				weather_update(-1, 0);
			else {
				weather_update(0, 0);
				wintensity = 100;
			}
			tv_calc_terrain_cost();
		}
	} else {
		wtype = 0;
		wtimer = 0;
		wintensity = 100;
	}
}

BYTE weather_is_calm()
{
	return (wtype <= 5 || wtype > 11);
}

WORD weather_get_efficiency()
{
	return wintensity;
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:6669 1 bytes */
BYTE weather_pad = 0;
