/*
 * planet.h - the star, planet and acre-object records, and the planet log (resident planet generator, O1 scan / landing /
 * hyperspace, O2 surface, creatures and weather).  Layouts are recovered from the offsets the code uses.
 *
 * Merged from the views of six workers who each reconstructed the records they needed: w9 (w9_planet.h), w12 (the planet
 * generator, w12_planet.h, notes/w12.md), w14 (sensor scan, colonization: w14_planet.h, notes/w14.md), w16 (hyperspace, the
 * star table), w18 (planet surface: w18_o2.h), w19 / w20 (creatures, ecology: struct oplan / ostar / wplanet / wstar / aobj).
 * Lined up by offset they agree; where they named a byte differently, the name follows the strongest evidence (the scan
 * prints +1A / +1B through the atmosphere / hydrosphere name tables, the game's own error text calls an acre object's +2 "X")
 * and the comment keeps the other readings.
 *
 * Some bytes are read signed by some code and unsigned by other code (w14 kept two whole views of the planet record for it):
 * each field has the type most of its reads compile with, and the other reads cast it -- a (BYTE) / (UBYTE) cast of a field
 * compiles exactly like a field of that type (tested: loads, arithmetic, array indexes, compares, returns).
 */
#ifndef PLANET_H
#define PLANET_H
#include "sf.h"

struct star {			/* 12 bytes: one record of the galaxy's star table (hy_stars, D:D35C); D:A1A8 curstar points at one */
	UBYTE st_x;		/* +00 galaxy x (the generator's seed byte) */
	UBYTE st_y;		/* +01 galaxy y */
	BYTE st_class;		/* +02 spectral class / colour letter 'A' 'B' 'F' 'G' 'K' 'M' 'O' */
	UBYTE st_orbits;	/* +03 bit n-1 set: orbit n has a planet */
	BYTE st_planet[8];	/* +04 planet number of each orbit */
};

struct planet {			/* 0x1D bytes: the planet record the generator fills in; D:A1AC curplanet points at the current one */
	UBYTE pl_kind;		/* +00 star colour class of the orbit (index of the temperature tables) */
	UBYTE pl_class;		/* +01 planet class 0..5: the surface type (0 smooth, 1 none, 2 oceans, 3 plains and snow, 4 volcanic,
				   5 sand; name table D:4890); selects the atmosphere / hydrosphere rules of the generator */
	WORD pl_mass;		/* +02 mass basis: x6 = mass in 10^19 tons (scan), gravity x 100 (w9); the generator derives it from
				   the orbit (w12, w20: temperature basis, /70, /15, /100 give the size and flying classes) */
	WORD pl_seed;		/* +04 seed of the private random sequence (star position, orbit) */
	WORD pl_key;		/* +06 random non-zero word */
	UBYTE pl_bio;		/* +08 biological density, readout 0..255; non-zero: the planet bears life (w12: "special world") */
	UBYTE pl_min;		/* +09 mineral density, readout 0..255 (the generator: rand2(225) + 30) */
	UBYTE pl_ruins;		/* +0A chance of ruins of the ancient kind (cleared by the generator) */
	UBYTE pl_specchance;	/* +0B chance of special objects (cleared by the generator) */
	UBYTE pl_type;		/* +0C planet type 0x12..0x38 */
	UBYTE pl_comp0;		/* +0D lithosphere: three materials 1..0x16, never 6 unless forced (name table D:0D60) */
	UBYTE pl_comp1;		/* +0E */
	UBYTE pl_comp2;		/* +0F */
	UBYTE pl_zone1;		/* +10 lowest temperature zone (name table D:4968); the first latitude zone of the ecology */
	UBYTE pl_zone2;		/* +11 highest temperature zone */
	UBYTE pl_weather;	/* +12 global weather class, index of the storm chance table; 0 none (name table D:49DE; w12: density) */
	BYTE pl_size;		/* +13 size class 1..5 (the scan: atmospheric density, name table D:48FA) */
	WORD pl_nspecies;	/* +14 number of species */
	BYTE pl_lifezone;	/* +16 life zone / carpet lifeform word index; < 0 none */
	BYTE pl_ocean;		/* +17 ocean colour index (w12: atmosphere) */
	BYTE pl_color1;		/* +18 surface / snow colour index, < 0 none (w12: hydrosphere) */
	BYTE pl_color2;		/* +19 sand colour index (w12: second hydrosphere byte) */
	BYTE pl_atmos;		/* +1A atmosphere class (name table D:0D04; w12: life) */
	BYTE pl_hydro;		/* +1B hydrosphere class (name table D:0D04; w12: special) */
	BYTE pl_orbit;		/* +1C orbit number / slot */
};

/* planets the story singles out (sys_get_planet_num()); the last three by what destroying them with the Black Egg prints */
#define PLANET_CRYSTAL	0x17		/* the Crystal Planet: hull heat in orbit without the Crystal Orb, the Egg's target */
#define PLANET_VOICES	0x25		/* "millions of voices ... suddenly silenced" */
#define PLANET_SILENT	0x27		/* destroyed without a message */
#define PLANET_COMMS	0x28		/* "all alien communications in the vicinity have ceased" (the Uhlek Brain World?) */

/* an acre object's type (ao_type), also the type of a cargo record (cargo_add(), cargo_cur_type()) */
#define OBJ_MINERAL	1		/* a mineral deposit; ao_kind the element */
#define OBJ_ARTIFACT	2		/* an artifact; ao_kind its number */
#define OBJ_MESSAGE	3		/* a message; picked up, an OBJ_SPECIAL becomes one */
#define OBJ_SPECIAL	4
#define OBJ_RUIN	5		/* ao_kind odd: a recent ruin, even: an ancient one */
#define OBJ_CREATURE	6
#define OBJ_BIODATA	8		/* cargo only: bio data */
#define OBJ_SPECIMEN	9

#define MOVE_WALK	0		/* ao_mode: a creature walking (stuck when in water), */
#define MOVE_FLY	1		/* flying (two steps a move), */
#define MOVE_FLOAT	2		/* floating */

struct acreobj {		/* 12 bytes: an object of an acre (mineral deposit, item, message, ruin, creature ...), from the
				   resident acre lists (game_0834c, game_084c4 / 08506 / 08520) */
	UBYTE ao_type;		/* +00 1 mineral, 2 item, 3 message, 4 special, 5 ruin, 6 creature, 8 / 9 cargo records */
	UBYTE ao_kind;		/* +01 kind / item id / species number */
	UBYTE ao_x;		/* +02 0..47, "X" in the game's own "BAD ICON" message (w19 read it as the row) */
	UBYTE ao_y;		/* +03 0..95 (w19: the column) */
	WORD ao_w4;		/* +04 quantity / creature energy */
	BYTE ao_creature_spare;
	UBYTE ao_hp;		/* +07 creature hit points, 0 = dead */
	BYTE ao_mode;		/* +08 a creature's movement (MOVE_*) */
	BYTE ao_stamina;	/* +09 */
	UBYTE ao_mood;		/* +0A */
	UBYTE ao_flags;		/* +0B bit0 attacking, bit2 edge, bit4 busy, bit5 hit, bit6 aware */
};

struct plog {			/* 28 bytes: one planet evaluation / planet log entry (10 of them, GS+0xB76 = GS_EVAL) */
	WORD pg_flags;		/* +00 hazard / suitability bits: 1 heat 2 cold 4 gravity 8 storms 0x10 no oxygen 0x20 no water */
	WORD pg_score;		/* +02 colonisation rating (<= 8: suitable, more: optimal) */
	BYTE pg_name[16];	/* +04 name given by the player (12 characters) */
	WORD pg_time;		/* +14 game date of the entry */
	UBYTE pg_sy;		/* +16 star position, compared with / set from D:A731 gal_y; 0 = entry unused (Operations prints it
				   first, "SYSTEM: %d %d") */
	UBYTE pg_sx;		/* +17 star position, compared with / set from D:A730 gal_x */
	UBYTE pg_orbit;		/* +18 orbit number (D:AD25 planet_orbit) */
	BYTE pg_align_pad;
	WORD pg_index;		/* +1A global planet index (its bit in GS_EVALDONE) */
};

/* functions (moved here from the declarations repeated in the C sources) */
/* o1_land.c */
extern VOID land_starfield(), land_cursor_hide();
extern LONG sin_deg();
/* o2_planet_dir.c */
extern VOID planet_dir_vector();
/* o2_planet_draw.c */
extern VOID planet_draw_objects();
/* o2_planet_obj.c */
extern VOID planet_add_object();
/* o2_pln_pop.c */
extern VOID planet_populate_box();
/* o2_pln_view.c */
extern VOID planet_calc_neighbour_acres();
/* o2_terrain.c */
extern BYTE planet_cell_is_land(), planet_cell_out_of_view(), planet_pixel_to_map_cell();
extern VOID planet_view_to_map(), planet_map_to_view(), gfx_fill_cell(), planet_draw_view_rect(), planet_set_scan_msg_flag(),
	planet_redraw_cell_at(), tv_update_cursor_box(), planet_redraw_view(), tv_draw_coordinates(), tv_draw_center_marker();
extern WORD tv_get_view_mode();
/* o2_weather.c */
extern BYTE weather_is_calm();
/* planet_sys.c */
extern WORD planet_lat_zone(), planet_get_class(), lib_isqrt_long(), hyper_dist_from_origin(), sys_get_planet_num(),
	planet_get_word6();
extern VOID planet_print_gravity();
/* plncache.c */
extern VOID acreblock(), acreblockw(), latlong();
/* plnfrac.c */
extern UBYTE midcell();
/* plnmap.c */
extern VOID seedacre();
/* plnpal.c */
extern WORD elev_color(), elev_level(), level_color();
extern VOID select_palette();
/* plnrand.c */
extern UWORD lrand();
extern VOID lsrand();
extern WORD lrange();
/* plnterr.c */
extern WORD cmp3(), terrainat();
extern UBYTE *terrainptr();

/* variables (moved here from the declarations repeated in the C sources) */
/* o1_land.c */
extern UBYTE land_row9[];		/* D:57AD 9 projected row positions */
extern UBYTE land_tab9[9][9];		/* D:575C 9 x 9 projected corner table */
/* o2_terrain.c */
extern WORD acrewin[][2];		/* D:9126 9128 */
extern BYTE cellsize[3][2];		/* D:9120  origin (cells) of each acre cache slot */
extern BYTE scan_msg;		/* D:9147 */
extern BYTE viewdim[3][2];		/* D:911A */
/* uninitialised (globals.c) */
extern BYTE *acrecache;		/* D:C37A  the allocated block */
extern UBYTE *acregrid;		/* D:932C, the 25 x 25 grid being generated */
extern WORD acrex;		/* D:D424 */
extern WORD acrey;		/* D:D426 */
extern WORD backdrop;		/* D:9FCE  the colour/elevation of the globe backdrop (terrain byte under the ship, minus 20 when >= 20) */
extern WORD kbdx;		/* D:2A52 cursor key offset, columns */
extern WORD kbdy;		/* D:2A54 cursor key offset, rows */
extern WORD land_starfield_seed;		/* D:9FCC */
extern UBYTE *mapptr;		/* D:9FC4 the planet's surface bytes (48 x 24) */
extern BYTE marker_hidden;		/* D:D422 */
extern WORD planseed;		/* D:932A */
extern WORD scalea;		/* D:9334 screen height */
extern WORD scaleb;		/* D:9336 screen width */
extern BYTE viewmode;		/* D:C37E  view/zoom mode */

/* v limited to lo..hi (the landing view, o1_land.c / o1_land.c) */
#define CLAMP(v, lo, hi)	((v) <= (lo) ? (lo) : ((v) >= (hi) ? (hi) : (v)))

#endif
