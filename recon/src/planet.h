/*
 * planet.h - the star, planet and acre-object records, and the planet log (resident planet generator, O1 scan / landing /
 * hyperspace, O2 surface, creatures and weather).  Layouts are recovered from the offsets the code uses.
 *
 * Where the code reads a byte through a name table, the field is named after what the table prints (the scan prints +1A /
 * +1B through the atmosphere / hydrosphere names, +13 through the density names; the game's own error text calls an acre
 * object's +2 "X").
 *
 * Some bytes are read signed by some code and unsigned by other code:
 * each field has the type most of its reads compile with, and the other reads cast it -- a (BYTE) / (UBYTE) cast of a field
 * compiles exactly like a field of that type (tested: loads, arithmetic, array indexes, compares, returns).
 */
#ifndef PLANET_H
#define PLANET_H
#include "sf.h"

struct star {			/* 12 bytes: one record of the galaxy's star table (hy_stars, D:D35C); D:A1A8 curstar points at one */
	UBYTE st_y;		/* +00 galaxy y (the generator's seed byte) */
	UBYTE st_x;		/* +01 galaxy x */
	BYTE st_class;		/* +02 spectral class / colour letter 'A' 'B' 'F' 'G' 'K' 'M' 'O' */
	UBYTE st_orbits;	/* +03 bit n-1 set: orbit n has a planet */
	BYTE st_planet[8];	/* +04 planet number of each orbit */
};

struct planet {			/* 0x1D bytes: the planet record the generator fills in; D:A1AC curplanet points at the current one */
	UBYTE pl_kind;		/* +00 mass kind 0..6: index of the mass range tables kind_mass_min / kind_mass_max */
	UBYTE pl_class;		/* +01 planet class 0..5: the surface type (0 smooth, 1 none, 2 oceans, 3 plains and snow, 4 volcanic,
				   5 sand; the scan's names: crystalline, gas, liquid, frozen, molten, rock); selects the atmosphere /
				   hydrosphere rules of the generator */
	WORD pl_mass;		/* +02 surface gravity x 100, also the mass (the scan: x 6 = 10^19 tons); random in the range of pl_kind;
				   / 70 gives the atmospheric density, / 15 and / 100 the creatures' size and flight */
	WORD pl_seed;		/* +04 seed of the private random sequence (the star's x and the orbit) */
	WORD pl_mapseed;	/* +06 seed of the elevation map and the acres, random non-zero (0 would mean earth.dat) */
	UBYTE pl_bio;		/* +08 biological density 0..255 (template planets only; cleared after the flare); non-zero: life */
	UBYTE pl_min;		/* +09 mineral density, readout 0..255 (the generator: rand2(225) + 30) */
	UBYTE pl_ruins;		/* +0A chance of ruins of the ancient kind (cleared by the generator) */
	UBYTE pl_specchance;	/* +0B chance of special objects (cleared by the generator) */
	UBYTE pl_type;		/* +0C the planet's number in the galaxy (cur_planet_num); >= 0x12 a template planet */
	UBYTE pl_comp0;		/* +0D lithosphere: three materials 1..0x16, never 6 unless forced (name table D:0D60) */
	UBYTE pl_comp1;		/* +0E */
	UBYTE pl_comp2;		/* +0F */
	UBYTE pl_zone1;		/* +10 lowest temperature zone (name table D:4968); the first latitude zone of the ecology */
	UBYTE pl_zone2;		/* +11 highest temperature zone */
	UBYTE pl_weather;	/* +12 global weather 0..4 (none .. extremely violent), from the density; the storm chance index */
	BYTE pl_density;	/* +13 atmospheric density 0..5 (densname[]: none .. very thick), from the mass; 0 no atmosphere */
	WORD pl_nspecies;	/* +14 number of species */
	BYTE pl_carpet;		/* +16 the carpet lifeform's word (lifeword[] "moss-like" ...); < 0 none */
	BYTE pl_ocean;		/* +17 ocean colour 0..4 (oceancolor[]), ocean worlds only */
	BYTE pl_color1;		/* +18 surface colour (surfcolor[]), of class 3 the snow colour (snowcolor[]); < 0 no atmosphere */
	BYTE pl_color2;		/* +19 ground (sandcolor[]): 0..3 sands, 4 rock and dirt, 5 cratered rock (no atmosphere) */
	BYTE pl_atmos;		/* +1A atmosphere composition (gasname[]); 0 none (no weather); 15 / 16 breathable */
	BYTE pl_hydro;		/* +1B hydrosphere substance (gasname[]); 0 none, 5 water */
	BYTE pl_orbit;		/* +1C orbit number / slot */
};

/* planets the story singles out (sys_get_planet_num()); the last three by what destroying them with the Black Egg prints */
/* land_crash_message's type */
#define CRASH_NOFUEL	1		/* out of fuel: the emergency locator transmission */
#define CRASH_GRAVITY	2		/* (any other type) crushed by extreme gravity */

/* terrain heights (0..255) and the gravity (pl_mass, gravity x 100) */
#define ELEV_SEA	125		/* above: land (below: water or ice) */
#define ELEV_HIGH	205		/* below it and above ELEV_SEA: the midlands */
#define GRAV_SOFT	800		/* above 8.00 G the effective gravity grows with the square root */

#define PLANET_CRYSTAL	0x17		/* the Crystal Planet: hull heat in orbit without the Crystal Orb, the Egg's target */
#define PLANET_VOICES	0x25		/* "millions of voices ... suddenly silenced" */
#define PLANET_SILENT	0x27		/* destroyed without a message */
#define PLANET_MECHAN	0x22		/* the Mechans' planet: destroying it ends their encounters */
#define PLANET_COMMS	0x28		/* "all alien communications in the vicinity have ceased" (the Uhlek Brain World?) */

/* an acre object's type (ao_type), also the type of a cargo record (cargo_add(), cargo_cur_type()) */
#define OBJ_NONE	0		/* invalid: planet_add_object() reports "AddP", planet_draw_objects() "BAD ICON class = 0" */
#define OBJ_MINERAL	1		/* a mineral deposit; ao_kind the element */
#define OBJ_ARTIFACT	2		/* an artifact; ao_kind its number */
#define OBJ_MESSAGE	3		/* a message; picked up, an OBJ_SPECIAL becomes one */
#define OBJ_SPECIAL	4
#define OBJ_RUIN	5		/* ao_kind RUIN_*: odd a recent ruin, even an ancient one */
#define RUIN_RECENT_SPECIAL	1	/* a recent ruin with a special object beside it (pl_specchance) */
#define RUIN_ANCIENT_ENDURIUM	2	/* an ancient ruin with an Endurium deposit beside it (pl_ruins) */
#define RUIN_RECENT_STORY	3	/* a recent ruin beside a message or artifact of the story (artifact table) */
#define RUIN_ANCIENT_STORY	4	/* an ancient ruin of the artifact table (ARTIFAX.DAT: all its ruins) */
#define RUIN_ANCIENT_MINED	6	/* a table ruin whose Endurium was placed: not again when the acre is rebuilt */
#define OBJ_CREATURE	6
#define OBJ_BIODATA	8		/* cargo only: bio data */
#define OBJ_SPECIMEN	9
#define OBJ_TV		0x62		/* look targets only (tv_look_describe): the terrain vehicle */
#define OBJ_SHIP	0x63		/* and the landed ship */

#define MOVE_WALK	0		/* ao_mode: a creature walking (stuck when in water), */
#define MOVE_FLY	1		/* flying (two steps a move), */
#define MOVE_FLOAT	2		/* floating */

struct acreobj {		/* 12 bytes: an object of an acre (mineral deposit, item, message, ruin, creature ...), from the
				   resident acre lists (creature_record_alloc, creature_box_first / _more / creature_record_next) */
	UBYTE ao_type;		/* +00 OBJ_* */
	UBYTE ao_kind;		/* +01 kind / item id / species number */
	UBYTE ao_x;		/* +02 x in the acre 0..47, drawn at XPOS ("X" in the game's own "BAD ICON" message) */
	UBYTE ao_y;		/* +03 y in the acre 0..95 */
	WORD ao_amount;		/* +04 a mineral's quantity, an artifact's or a creature's volume, a specimen's (volume / 2) << 8 | value / 10 */
	BYTE ao_creature_spare;
	UBYTE ao_hp;		/* +07 creature hit points, 0 = dead */
	BYTE ao_mode;		/* +08 a creature's movement (MOVE_*) */
	BYTE ao_stamina;	/* +09 stun reserve: the stunner takes 10..30, <= 0 stunned, recovering 1 a tick up to sp_stamina */
	UBYTE ao_aggression;	/* +0A current aggression (starts at sp_aggression; the scan's "AGGRESSION ANALOG") */
	UBYTE ao_flags;		/* +0B bit0 attacking, bit1 wandering, bit2 edge, bit4 moved this update, bit5 hit, bit6 aware */
};

struct plog {			/* 28 bytes: one planet evaluation / planet log entry (10 of them, GS+0xB76 = GS_EVAL) */
	WORD pg_flags;		/* +00 hazard / suitability bits: 1 heat 2 cold 4 gravity 8 storms 0x10 no oxygen 0x20 no water */
	WORD pg_score;		/* +02 colonisation rating (<= 8: suitable, more: optimal) */
	BYTE pg_name[16];	/* +04 name given by the player (12 characters) */
	WORD pg_time;		/* +14 game date of the entry */
	UBYTE pg_sx;		/* +16 star position, compared with / set from D:A731 gal_x; 0 = entry unused (Operations prints it
				   first, "SYSTEM: %d %d") */
	UBYTE pg_sy;		/* +17 star position, compared with / set from D:A730 gal_y */
	UBYTE pg_orbit;		/* +18 orbit number (D:AD25 planet_orbit) */
	BYTE pg_align_pad;
	WORD pg_index;		/* +1A global planet index (its bit in GS_EVALDONE) */
};

/* functions (moved here from the declarations repeated in the C sources) */
/* o1_land.c */
extern VOID land_starfield(), land_clip();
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
extern WORD planet_lat_zone(), planet_get_class(), lib_isqrt_long(), hyper_dist_from_home(), sys_get_planet_num(),
	planet_get_map_seed();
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
extern BYTE cellsize[3][2];		/* D:9120  the pixel size of a view cell per view mode */
extern BYTE scan_msg;		/* D:9147 */
extern BYTE viewdim[3][2];		/* D:911A */
/* uninitialised (globals.c) */
extern BYTE *acrecache;		/* D:C37A  the allocated block */
extern UBYTE *acregrid;		/* D:932C, the 49 x 25 grid being generated */
extern WORD contour_w;		/* D:D424 a quarter of a view cell in device pixels: a contour segment's thickness */
extern WORD contour_h;		/* D:D426 */
extern WORD backdrop;		/* D:9FCE  the colour/elevation of the globe backdrop (terrain byte under the ship, minus 20 when >= 20) */
extern WORD kbdx;		/* D:2A52 cursor key offset, columns */
extern WORD kbdy;		/* D:2A54 cursor key offset, rows */
extern WORD land_starfield_seed;		/* D:9FCC */
extern UBYTE *mapptr;		/* D:9FC4 the planet's surface bytes (48 x 24) */
extern BYTE marker_hidden;		/* D:D422 */
extern WORD planseed;		/* D:932A */
extern WORD scalea;		/* D:9334 screen height */
extern WORD scaleb;		/* D:9336 screen width */
extern BYTE viewmode;		/* D:C37E  zoom level of the terrain view (VM_*): the index of viewdim[] / cellsize[] */
#define VM_NEAR		0		/* 15 x 9 cells of 4 x 8: contours, full-size icons (acresinit, the TV's start) */
#define VM_MID		1		/* 30 x 18 cells of 2 x 4: small icons, no contours */
#define VM_FAR		2		/* 60 x 36 cells of 1 x 2: objects as dots, the TV cannot move, full redraw only */
#define VM_ZOOM_OUT	(-1)		/* tv_change_zoom() argument: viewmode + 1 (more cells, smaller) */
#define VM_ZOOM_IN	(-2)		/* tv_change_zoom() argument: viewmode - 1 */

/* v limited to lo..hi (the landing view, o1_land.c / o1_land.c) */
#define CLAMP(v, lo, hi)	((v) <= (lo) ? (lo) : ((v) >= (hi) ? (hi) : (v)))

extern BYTE *palrow;			/* D:9330 the terrain palette row (plnpal.c, plncache.c) */

#endif
