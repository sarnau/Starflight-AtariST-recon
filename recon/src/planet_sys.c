/*
 * planet_sys.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: tv_pos, sys_flare, planet_sys, sys_locate, crew_skill.
 */
#include "sf.h"
#include "tv.h"
#include "gfx.h"
#include "gs.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "planet.h"
#include "bridge.h"
#include "cargo.h"
#include "hyper.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"

/*
 * tv_pos: the terrain vehicle's map position (two words) and the "mark" word of the bridge.
 *
 * Original: STARFLT.AGO hunk 0, C:0x72AE..0x7366 (184 bytes, six functions).  Starflight game code.
 *
 *   C:072AE  tv_get_pos      (&y, &x) = D:BEA2, D:BEA4                                             (Ghidra: tv_get_pos)
 *   C:072C6  ship_get_map_pos     (&y, &x) = D:BEA6, D:BEA8: the ship's position                           (ship_get_map_pos)
 *   C:072DE  ship_set_map_pos     (y, x)                                                                (ship_set_map_pos)
 *   C:072F2  tv_set_pos      (y, x) clamped to 0..1151 (the map is 1152 units); y is then moved by one
 *                            depending on whether the ship's y is 1152                                 (tv_set_pos)
 *   C:0734C  sys_set_flare_date / C:0735A sys_get_flare_date   a word (bridge entry: 800 - 4 * galaxy x)
 */
extern WORD flare_date;	/* D:92D0 */

VOID tv_get_pos(py, px)
WORD *py, *px;
{
	*py = tv_y;
	*px = tv_x;
}

VOID ship_get_map_pos(py, px)
WORD *py, *px;
{
	*py = shipmy;
	*px = shipmx;
}

VOID ship_set_map_pos(y, x)
WORD y, x;
{
	shipmy = y;
	shipmx = x;
}

VOID tv_set_pos(y, x)
WORD y, x;
{
	tv_x = x <= 0 ? 0 : (x >= 1151 ? 1151 : x);
	tv_y = y <= 0 ? 0 : (y >= 1151 ? 1151 : y);
	if (shipmy != 1152)
		tv_y++;
	else
		tv_y--;
}

VOID sys_set_flare_date(v)
WORD v;
{
	flare_date = v;
}

WORD sys_get_flare_date()
{
	return flare_date;
}

/*
 * sys_flare: the star flare that destroys the ship.
 *
 * Original: STARFLT.AGO hunk 0, C:0x7366..0x7534 (462 bytes, two functions, inline strings).  Starflight game code.
 *
 *   C:07366  sys_flare_flash            flash the main view through the colour sequence 0 3 2 3 4 1 3 4 1, three rounds,
 *                                       5 ticks per colour, then restore the draw page                       (Ghidra: sys_flare_flash)
 *   C:07430  sys_star_flare_kills_ship  flash, message "Star System %d %d Flared on Stardate ..." and "The ISS %s and Crew
 *                                       were incinerated.", game over reason 1                               (sys_star_flare_kills_ship)
 */
VOID sys_flare_flash()
{
	BYTE save;
	WORD n, i, colour;
	LONG t;

	save = scrback();
	setshow(-1);
	t = timrd();
	for (n = 3; --n >= 0;) {
		for (i = 0; i <= 8; i++) {
			switch (i) {
			case 0:
				colour = CLR_BLACK;
				break;
			case 1:
			case 3:
			case 6:
				colour = CLR_ORANGE;
				break;
			case 2:
				colour = CLR_RED;
				break;
			case 4:
			case 7:
				colour = CLR_YELLOW;
				break;
			case 5:
			case 8:
				colour = CLR_WHITE;
				break;
			}
			mainview_fill(colour);
			while (timrd() < t + 5)
				;
			t = timrd();
		}
	}
	setshow(save);
}

VOID sys_star_flare_kills_ship()
{
	WORD x, y, z;

	sys_flare_flash();
	mainview_fill(CLR_BLACK);
	panelfill(CLR_BLACK);
	if (gs_sub == BM_SYSTEM || gs_sub == BM_ORBIT)
		bridge_set_panel_kind(PANEL_FLARE);
	tw_printf("Star System %d %d Flared on Stardate", gal_x, gal_y);
	date_decode(-1, &x, &y, &z);
	tw_printf(" %02d.%02d-%02d-%04d.\n", z, clock_hour, y, x);
	tw_printf("The ISS %s and Crew were incinerated.\n", game_state_ptr(GS_SHIPNAME));
	tw_more();
	over_set(OVER_FLARE);
}

/*
 * planet_sys: latitude zones, the fuel tick, integer square roots, the gravity read-out, planet record getters.
 *
 * Original: STARFLT.AGO hunk 0, C:0x7534..0x795C (1064 bytes, 12 functions, inline strings).  Starflight game code.
 *
 *   C:07534  planet_lat_zone       zone 0..n of the terrain vehicle's map position, symmetric about 576, from the
 *                                  planet's zone range (record bytes +0x10/+0x11)                           (Ghidra: planet_lat_zone)
 *   C:07628  ship_fuel_tick        hourly: in space burn 0.01 m^3 of Endurium (cargo_hold_amount(1, 6)) while the shields are up, else
 *                                  "You are Out of Fuel!"; on a planet the crew replacement check          (ship_fuel_tick)
 *   C:076DE  planet_get_gravity_raw / C:076EE planet_get_class / C:0794C planet_get_map_seed   record getters
 *   C:07700  lib_isqrt_long        Newton iteration on a long (n < 4 -> 1)                                 (lib_isqrt_long)
 *   C:07772  lib_isqrt_word        Newton iteration on a word, register variables                          (lib_isqrt_word)
 *   C:077C2  hyper_dist_from_home isqrt((a-100)^2 + (b-125)^2)                                          (hyper_dist_from_home)
 *   C:0782E  planet_print_gravity  "GRAVITY: n.n G" if rand(200) < the science skill, else "Not Certain"; above 8.0 G (GRAV_SOFT) only the
 *                                  square root of the excess is shown (x10)                                (planet_print_gravity)
 *   C:07906  sys_set_planet_palette  the planet class's palette (SHIP_PALETTE + class - 1)                              (sys_set_planet_palette)
 *   C:07940  sys_get_planet_num     D:A1B0                                                                  (sys_get_word_21b2)
 */
/* data moved here from the data-only modules of the relink */
/* D:105C 1 byte (D:105D pad) - ship_fuel_tick hour counter: every 8th tick calls ship_heal_tick */
BYTE fuel_counter = 0;

/* D:105D 1 bytes */
BYTE planet_sys_pad = 0;

extern BYTE fuel_counter;		/* D:105C */
extern WORD sci_slot;			/* D:A416 = gamestate+0x24a: the crew record offset of the Science Officer */

extern BYTE isplanet();
extern VOID ship_heal_tick(), ship_repair_tick(), crew_heal_tick();

WORD planet_lat_zone()
{
	WORD span, band, zone, row, col, step, beyond;

	tv_get_pos(&row, &col);
	row = max(0, min(row, SURF_H));
	span = curplanet->pl_zone2 - curplanet->pl_zone1 + 1;
	step = SURF_H / span;
	if (row < SURF_H / 2) {
		beyond = SURF_H / 2 - row - (step >> 1);
		if (beyond <= 0)
			return 0;
		band = beyond / step + 1;
		zone = min(span, band * 2 - 1);
	} else {
		beyond = row - SURF_H / 2 - (step >> 1);
		if (beyond <= 0)
			return 0;
		band = beyond / step + 1;
		zone = min(span, band * 2);
	}
	return zone;
}

VOID ship_fuel_tick()
{
	if (!isplanet()) {
		if (underway()) {
			if (shields_up) {
				if (cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM))
					ship_burn_fuel(1);
				else {
					tw_printf("You are Out of Fuel!  The Shields have Gone Down!!\n");
					shields_up = 0;
					bridge_nav_menu_shields_down();
				}
			}
			if (fuel_counter++ >= 7) {
				fuel_counter = 0;
				ship_heal_tick();
			}
			ship_repair_tick();
		}
	} else {
		if (weather_is_calm()) {
			if (!crew_fill_vacant_posts())
				crew_heal_tick();
			crew_check_all_dead();
		}
	}
}

WORD planet_get_gravity_raw()
{
	return curplanet->pl_mass;
}

WORD planet_get_class()
{
	return curplanet->pl_class;
}

WORD lib_isqrt_long(n)
LONG n;
{
	UWORD x, y;

	if (n < 4)
		return 1;
	if (n > 0x1f400L)
		x = 0xfa00;
	else
		x = n >> 1;
	y = x + 2;
	while (y - x > 1) {
		y = x;
		x = (n / x + x) >> 1;
	}
	return x;
}

WORD lib_isqrt_word(n)
register WORD n;
{
	register WORD g, p, h;

	if (n > 3) {
		h = n >> 1;
		g = h >> 1;
		do {
			p = g;
			g = p - (p >> 1) + h / p;
		} while (g - p > 1 || g - p < -1);
		return g;
	}
	return 1;
}

WORD hyper_dist_from_home(y, x)
WORD y, x;
{
	WORD dx, dy;

	dx = x - 125;
	if (dx < 0)
		dx *= -1;
	dx = dx * dx;
	dy = y - 100;
	if (dy < 0)
		dy *= -1;
	dy = dy * dy;
	return lib_isqrt_word(dx + dy);
}

VOID planet_print_gravity()
{
	WORD g, frac;

	tw_printf("GRAVITY: ");
	if (gsdata[sci_slot + CREW_SCIENCE] > rand(200)) {
		if (curplanet->pl_mass > GRAV_SOFT) {
			g = curplanet->pl_mass - GRAV_SOFT;
			g = lib_isqrt_word(g);
			g = g * 10 + GRAV_SOFT;
		} else
			g = curplanet->pl_mass;
		frac = g % 100;
		g /= 100;
		tw_printf("%d.%d G\n", g, frac);
	} else
		tw_printf("Not Certain\n");
}

VOID sys_set_planet_palette()
{
	WORD c;

	c = planet_get_class();
	if (c <= CLASS_CRYSTAL)
		c = 0;
	else
		c--;
	TPallette(TG_SCREEN, c + SHIP_PALETTE, -1, -1);
}

WORD sys_get_planet_num()
{
	return cur_planet_num;
}

WORD planet_get_map_seed()
{
	return curplanet->pl_mapseed;
}

/*
 * sys_locate: find the star and planet records of the ship's galaxy position.
 *
 * Original: STARFLT.AGO hunk 0, C:0x795C..0x7A90 (308 bytes, one function).  Starflight game code.
 *
 *   C:0795C  sys_locate_current_star  walks the star list (overlay 1 iterator: 04456 start, 04482 valid, 0454e next) until the
 *            record matches the galaxy coordinates (D:A730/A731), then the planet list of the star until the orbit (D:AD25)
 *            matches; copies the two 12-byte records to D:A1B4 (the planet) and D:A1C0 (the star)     (Ghidra: sys_locate_current_star)
 */

VOID sys_locate_current_star()
{
	UBYTE *planet;
	struct star *star;
	WORD y, x, orb;

	y = gal_y;
	x = gal_x;
	orb = planet_orbit;
	for (hyper_star_iter_first(&star, &planet, &cur_planet_num, &cur_planet_orbit);
	    hyper_star_iter_valid(&star, &planet, &cur_planet_num, &cur_planet_orbit) && (star->st_y != y || star->st_x != x);
	    hyper_star_iter_next(&star, &planet, &cur_planet_num, &cur_planet_orbit))
		;
	if (cur_planet_orbit < 1)
		hyper_star_next_planet(&star, &planet, &cur_planet_num, &cur_planet_orbit);
	for (; hyper_star_iter_valid(&star, &planet, &cur_planet_num, &cur_planet_orbit) && star->st_y == y && star->st_x == x && cur_planet_orbit != orb;
	    hyper_star_next_planet(&star, &planet, &cur_planet_num, &cur_planet_orbit))
		;
	memmove_src2dest(planet, curplanet_rec, 12);
	memmove_src2dest(star, curstar_rec, 12);
}

/*
 * crew_skill: crew skills by station and the replacement of dead officers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x7A90..0x7DB8 (808 bytes, five functions, inline strings).  Starflight game code.  The error
 * text names "heal-ov.c" (the doctor's overlay has a copy of the skill lookup).
 *
 * The state block holds six station words at 0x248 (Captain, Science, Navigator, Engineer, Comm, Doctor; the value is the byte
 * offset of that officer's 22-byte crew record, relative to the block), so a station is addressed here by its byte offset
 * 0, 2, ..., 10.  Each crew record: +0x22 name, +0x31..+0x35 the five skills, +0x36 the health (0 = dead).
 *
 *   C:07A90  crew_get_skill(skill 1..5, station)   skill value; error "Invalid skill in heal-ov.c"      (Ghidra: crew_get_skill)
 *   C:07BB4  crew_find_best(skill, &station)       best living officer for a skill; returns found       (crew_find_best)
 *   C:07C4A  crew_announce_replacement(a, b)       "%s has been replaced by %s."                        (crew_announce_replacement)
 *   C:07CC0  crew_replace_officer(a, b)            station a gets station b's officer; redraw in mode 5 (crew_replace_officer)
 *   C:07D0C  crew_fill_vacant_posts                replace every dead officer of stations 1..5 and the captain (crew_fill_vacant_posts)
 */
WORD crew_get_skill(skill, station)
UBYTE skill, station;
{
	switch (skill) {			/* the skill of that post's officer */
	case POST_SCIENCE:
		return gsdata[POST_CREW_AT(station) + CREW_SCIENCE];
	case POST_NAVIGATOR:
		return gsdata[POST_CREW_AT(station) + CREW_NAVIGATION];
	case POST_ENGINEER:
		return gsdata[POST_CREW_AT(station) + CREW_ENGINEERING];
	case POST_COMM:
		return gsdata[POST_CREW_AT(station) + CREW_COMMUNICATION];
	case POST_DOCTOR:
		return gsdata[POST_CREW_AT(station) + CREW_MEDICINE];
	default:
		Error("Invalid skill in heal-ov.c");
	}
}

BYTE crew_find_best(skill, pstation)
BYTE skill;
BYTE *pstation;
{
	UBYTE off;
	WORD sk;
	BYTE best, i, found;

	off = 0;
	best = 0;
	found = 0;
	*pstation = 0;
	for (i = 0; i <= 5; i++) {
		if (gsdata[POST_CREW_AT(off) + CREW_VITALITY] > 0) {
			sk = crew_get_skill(skill, off);
			if (sk >= best) {
				found = -1;
				best = sk;
				*pstation = off;
			}
		}
		off += 2;
	}
	return found;
}

VOID crew_announce_replacement(a, b)
BYTE a, b;
{
	tw_reset_line_count();
	tw_printf("%s has been replaced by %s.\n",
	    game_state_ptr(POST_CREW_AT(a) + CREW_NAME),
	    game_state_ptr(POST_CREW_AT(b) + CREW_NAME));
}

VOID crew_replace_officer(a, b)
BYTE a, b;
{
	crew_announce_replacement(a, b);
	game_state_set_word(a + GS_POSTS, POST_CREW_AT(b));
	if (gs_sub == BM_LANDED)
		crew_draw_vitality_panel();
}

BYTE crew_fill_vacant_posts()
{
	UBYTE off, station, skill;
	BYTE flag;

	flag = 0;
	off = 2;
	for (skill = POST_SCIENCE; skill <= POST_DOCTOR; skill++) {	/* each post below the captain's, by its skill */
		if (gsdata[POST_CREW_AT(off) + CREW_VITALITY] <= 0) {
			if (crew_find_best(skill, &station))
				crew_replace_officer(off, station);
			else
				flag = -1;
		}
		off += 2;
	}
	if (gsdata[post_slot[POST_CAPTAIN] + CREW_VITALITY] <= 0 && !flag)
		crew_replace_officer(0, 2);
	return flag;
}
