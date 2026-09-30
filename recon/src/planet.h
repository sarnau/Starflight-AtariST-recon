/*
 * planet.h - the star, planet and box-object records, and the planet log (resident planet generator, O1 scan / landing /
 * hyperspace, O2 surface, creatures and weather).  Layouts are recovered from the offsets the code uses.
 *
 * Where the code reads a byte through a name table, the field is named after what the table prints (the scan prints +1A /
 * +1B through the atmosphere / hydrosphere names, +13 through the density names; the game's own error text calls a box
 * object's +2 "X").
 *
 * Some bytes are read signed by some code and unsigned by other code:
 * each field has the type most of its reads compile with, and the other reads cast it -- a (BYTE) / (UBYTE) cast of a field
 * compiles exactly like a field of that type (tested: loads, arithmetic, array indexes, compares, returns).
 */
#ifndef PLANET_H
#define PLANET_H
#include "sf.h"

#define NORBITS		8		/* the orbits of a star system */

struct star {			/* 12 bytes: one record of the galaxy's star table (hy_stars, D:D35C); D:A1A8 curstar
				   points at one */
	UBYTE st_y;		/* +00 galaxy y (the generator's seed byte) */
	UBYTE st_x;		/* +01 galaxy x */
	BYTE st_class;		/* +02 spectral class / colour letter 'A' 'B' 'F' 'G' 'K' 'M' 'O' */
	UBYTE st_orbits;	/* +03 bit n-1 set: orbit n has a planet */
	BYTE st_planet[NORBITS];	/* +04 planet number of each orbit */
};

struct galplanet {		/* 12 bytes: a planet's record in GALAXY.DAT (hyper_planets); planet_generate starts the
				   struct planet from it (the same first 12 bytes) */
	UBYTE gp_kind;		/* +00 pl_kind */
	UBYTE gp_class;		/* +01 pl_class */
	WORD gp_mass;		/* +02 pl_mass */
	WORD gp_seed;		/* +04 pl_seed */
	WORD gp_mapseed;	/* +06 pl_mapseed */
	UBYTE gp_bio;		/* +08 pl_bio */
	UBYTE gp_min;		/* +09 pl_min */
	UBYTE gp_ruins;		/* +0A pl_ruins */
	UBYTE gp_specchance;	/* +0B pl_specchance */
};

struct planet {			/* 0x1D bytes: the planet record the generator fills in; D:A1AC curplanet points at the
				   current one */
	UBYTE pl_kind;		/* +00 mass kind: 0 small, 1 medium, 2 large, 3 huge, 4 gas giant; 5 the Crystal Planet,
				   6 Earth (templates);
				   index of the mass range tables kind_mass_min / kind_mass_max */
	UBYTE pl_class;		/* +01 planet class, CLASS_*: the surface type (crystal: smooth, gas: no surface, liquid: oceans,
				   frozen: plains and snow, molten: volcanic,
				    rock: sand); selects the atmosphere / hydrosphere rules
				   of the generator */
	WORD pl_mass;		/* +02 surface gravity x 100, also the mass (the scan: x 6 = 10^19 tons); random in the
				   range of pl_kind;
				   / 70 gives the atmospheric density, / 15 and / 100 the creatures' size and flight */
	WORD pl_seed;		/* +04 seed of the private random sequence (the star's x and the orbit) */
	WORD pl_mapseed;	/* +06 seed of the elevation map and the acres, random non-zero (0 would mean earth.dat) */
	UBYTE pl_bio;		/* +08 biological density 0..255 (template planets only; cleared after the flare);
				   non-zero: life */
	UBYTE pl_min;		/* +09 mineral density, readout 0..255 (the generator: rand2(225) + 30) */
	UBYTE pl_ruins;		/* +0A chance of ruins of the ancient kind (cleared by the generator) */
	UBYTE pl_specchance;	/* +0B chance of special objects (cleared by the generator) */
	UBYTE pl_type;		/* +0C the planet's number in the galaxy (cur_planet_num, PLANET_*); >= PLANET_TEMPLATE
				   hand-made */
	UBYTE pl_comp0;		/* +0D lithosphere: three minerals MIN_*, never MIN_ENDURIUM unless forced (mineralname[]) */
	UBYTE pl_comp1;		/* +0E */
	UBYTE pl_comp2;		/* +0F */
	UBYTE pl_zone1;		/* +10 the coldest temperature class, TEMP_*; the first latitude zone of the ecology */
	UBYTE pl_zone2;		/* +11 the hottest temperature class, TEMP_* */
	UBYTE pl_weather;	/* +12 global weather, WEATHER_*, from the density; the storm chance index */
	BYTE pl_density;	/* +13 atmospheric density, DENS_*, from the mass; DENS_NONE: no atmosphere */
	WORD pl_nspecies;	/* +14 number of species */
	BYTE pl_carpet;		/* +16 the carpet lifeform's word (lifeword[] "moss-like" ...); < 0 none */
	BYTE pl_ocean;		/* +17 ocean colour 0..4 (oceancolor[]), ocean worlds only */
	BYTE pl_color1;		/* +18 surface colour (surfcolor[]), of class 3 the snow colour (snowcolor[]); < 0 no
				   atmosphere */
	BYTE pl_color2;		/* +19 ground (sandcolor[]): 0..3 sands, 4 rock and dirt, 5 cratered rock (no atmosphere) */
	BYTE pl_atmos;		/* +1A atmosphere composition (chemname[]); 0 none (no weather); 15 / 16 breathable */
	BYTE pl_hydro;		/* +1B hydrosphere substance (chemname[]); 0 none, 5 water */
	BYTE pl_orbit;		/* +1C orbit number / slot */
};

/* the Crystal Planet's control nexus: the Crystal Cone shows it, the Black Egg must be armed within 10 of it */
#define NEXUS_Y		275
#define NEXUS_X		720

/* land_crash_message's type */
#define CRASH_NOFUEL	1		/* out of fuel: the emergency locator transmission */
#define CRASH_GRAVITY	2		/* (any other type) crushed by extreme gravity */

/* terrain heights (0..255) and the gravity (pl_mass, gravity x 100) */
#define ELEV_SEA	125		/* above: land (below: water or ice) */
#define ELEV_BASE	106		/* the terrain colours: level (e - ELEV_BASE) / ELEV_STEP, clamped to 0..7 */
#define ELEV_STEP	20
#define ELEV_LEVELS	8		/* the terrain colours of a planet */
#define ELEV_HIGH	205		/* below it and above ELEV_SEA: the midlands */
#define GRAV_CRUSH	799		/* above it the ship is crushed on landing */
#define GRAV_SOFT	800		/* above 8.00 G the effective gravity grows with the square root */

/*
 * The surface geometry.  Rows are the latitude (planet y, py), columns the longitude (planet x, px, wrapping around).
 * The planet map (elevmap, mapptr) has one elevation byte per map cell; each map cell is one acre of terrain bytes, one
 * byte per planet unit, generated on demand into the acre cache (acrecache, plncache.c): slots 0..3 are the 2 x 2 block
 * around the position (slot bit 1 = lower row, bit 0 = right column), stored as 96 rows of CACHE_ROW bytes, slots 4..7
 * single acres of ACRE_H rows of ACRE_W bytes after it.  acrewin[slot] holds each slot's origin (py, px).
 */
#define MAP_W		48		/* planet map columns (a row of elevmap is 48 bytes) */
#define MAP_H		24		/* planet map rows */
#define NET_N		11		/* the landing's topography net: 11 x 11 points (o1_land.c altrange, land_grid; o1_land_surf.c) */
#define ACRE_H		48		/* terrain rows of an acre: planet y units per map row */
#define ACRE_W		24		/* terrain columns of an acre: planet x units per map column */
#define ACRE_SIZE	(ACRE_H * ACRE_W)	/* 1152 bytes: one single-acre slot 4..7 */
#define SURF_H		(MAP_H * ACRE_H)	/* 1152 terrain rows, pole to pole: py 0..1151 */
#define SURF_W		(MAP_W * ACRE_W)	/* 1152 terrain columns around the planet: px wraps here */
#define CACHE_ROW	(2 * ACRE_W)	/* 48 bytes: row stride of the 2 x 2 block (two acres side by side) */
#define CACHE_LOWER	(ACRE_H * CACHE_ROW)	/* 2304 (0x900): offset of the block's lower acres (slots 2, 3), one row
						   of acres */
#define CACHE_BLOCK	(2 * CACHE_LOWER)	/* 4608 (0x1200): the whole 2 x 2 block; slot n >= 4 starts at n * ACRE_SIZE */
#define CACHE_BLOCK_SLOTS 4		/* slots 0..3: the 2 x 2 block (block numbers) */
#define CACHE_SLOTS	8		/* slots 4..7: single acres */
#define QUAD_RIGHT	1		/* a slot of the 2 x 2 block (blockptr), a quarter of the globe (land_patch):
					   the right half */
#define QUAD_LOWER	2		/* the lower half */
#define ACREWIN_EMPTY	0x7fff		/* acrewin[] origin of an empty slot */
#define ACREGRID_W	(ACRE_W + 1)	/* 25: the generator's grid (acregrid) has one more column, the right neighbour's edge, */
#define ACREGRID_H	(ACRE_H + 1)	/* 49: and one more row, the lower neighbour's edge */
#define ACREGRID_SIZE	(ACREGRID_H * ACREGRID_W)	/* 1225 bytes */
#define NBOXES		288		/* the object database's boxes: 12 rows x 24 columns of 96 x 48 units (creature_db.c) */
#define BOX_H		96		/* a box: 96 rows (two map rows) */
#define BOX_W		48		/* by 48 columns (two map columns) */
#define BOX_COLS	24		/* boxes around the planet (SURF_W / BOX_W) */

/* chemname[] entries (names.c) that the code tests: pl_atmos and pl_hydro are indices into that table */
#define CHEM_NONE	0
#define CHEM_OXYGEN	2
#define CHEM_WATER	5
#define CHEM_CHLORINE_COMP 7		/* "Chlorine Compounds" */
#define CHEM_FLUORINE_COMP 12		/* "Fluorine Compounds" */
#define CHEM_NITROGEN_OXYGEN 15
#define CHEM_OXYGEN_CO2	16		/* the other breathable atmosphere */
#define CHEM_FLUORINE_CHLORINE 19	/* "Fluorine, Chlorine" */
#define CHEM_OXYGEN_HYDROGEN 21

/* pl_class, the surface class (surfname[]); it also picks the planet's palette row (paltab) and screen palette */
#define CLASS_CRYSTAL	0		/* "crystalline": only the Crystal Planet */
#define CLASS_GAS	1
#define CLASS_LIQUID	2
#define CLASS_FROZEN	3
#define CLASS_MOLTEN	4
#define CLASS_ROCK	5

/* star_color_index: a star's heat by its spectral class, for the planets' temperature zones (plngen.c) */
#define STAR_M		1
#define STAR_K		2
#define STAR_G		3
#define STAR_F		4
#define STAR_A		5
#define STAR_B		6
#define STAR_O		7

/* temperature classes (tempname_planet[]): pl_zone1 the coldest zone, pl_zone2 the hottest, ze_temp a zone's own */
#define TEMP_SUBFREEZING 0
#define TEMP_ARCTIC	1
#define TEMP_TEMPERATE	2
#define TEMP_TROPICAL	3
#define TEMP_SEARING	4
#define TEMP_FURNACE	5

/* pl_weather (wethname[]) */
#define WEATHER_NONE	0
#define WEATHER_CALM	1
#define WEATHER_MODERATE 2
#define WEATHER_VIOLENT	3
#define WEATHER_EXTREME	4		/* "extremely violent" */

/* the weather on the surface now (wtype, o2_weather.c): the index of its message in wmsg[]; the storms are
   WT_ELECTRICAL .. WT_HEAVY_SNOW */
#define WT_NONE		0
#define WT_HAZY		1
#define WT_CLEAR	2
#define WT_OVERCAST	3
#define WT_LIGHT_SNOW	4
#define WT_MIST		5
#define WT_ELECTRICAL	6
#define WT_THUNDER	7
#define WT_QUAKE	8
#define WT_HAIL		9
#define WT_WIND		10
#define WT_HEAVY_SNOW	11
#define WT_FOG		12
#define WT_RAIN		13

/* pl_density, the atmospheric density (densname[]) */
#define DENS_NONE	0
#define DENS_VERY_THIN	1
#define DENS_THIN	2
#define DENS_MODERATE	3
#define DENS_THICK	4
#define DENS_VERY_THICK	5

/*
 * The galaxy's planet numbers (pl_type, cur_planet_num, sys_get_planet_num()): the 1-based record of galaxy.dat's planet
 * block (66 records of 12 bytes).  1..0x11 are the generic kinds: 1-4 molten, 5-8 rock, 9-12 liquid, 13-16 frozen (each
 * small, medium, large, huge), 17 gas giant (only kind and class are used, the rest is random).  PLANET_TEMPLATE..0x3F are
 * the hand-made planets, each at exactly one orbit of one star (0x40..0x42 are unused copies of 0x3E).  Identified by the
 * star (x,y) and orbit that own the number in galaxy.dat's star table, the objects ARTIFAX.DAT places there, the fixed
 * encounters of ENCNTRS.DAT, the game texts that name those coordinates, and the PC data tables (docs/sf1data.xls), which
 * agree with galaxy.dat star for star.  Planet "n" of a system in the texts counts the occupied orbits.  MSGTEXT [n] is
 * the 0-based entry of MSGTEXT.BTX (ARTIFAX's message kind is n + 1).
 * Other templates: 0x13 Mardan 2 (217,88 orbit 2), 0x16 recent ruins with a Black Egg (238,189 / 6), 0x18 New Scotland
 * (180,124 / 3: MSGTEXT [21..25], the Rod Device), 0x19 the Old Empire base, the Staff's downspin ice planet (180,120 / 4:
 * MSGTEXT [26], the Institute report), 0x1B the Tesseract (18,50 / 8), 0x1F Arth's orbit 5, the system's third planet (OPTEXT
 * 10-01-4620: "some ruins on the third planet of our own system"; MSGTEXT [31], the Black Egg microfilm), 0x20 (123,101
 * / 2: the Starport notice's "second planet of the neighboring K-class system", MSGTEXT [32]),
 * 0x23 the Old Empire base in Veloxi territory (143,115 / 5, 28N X 4E: a Black Egg, MSGTEXT [34] the reconnaissance report
 * to Mardan 2), 0x26 the City of the Ancients (56,144 / 3: the innermost planet, in a nebula in Spemin space, 15 ruins),
 * 0x29 (164,85 / 7), 0x2A Gaal (164,85 / 8: MSGTEXT [38] "Gaal Memorial Research Station"), 0x2B Akteron 6, the Institute
 * (165,84 / 8: MSGTEXT [39] Project Teleport), 0x31 (144,44 / 1: the cluebook's "potential colony world at 144,44"),
 * 0x33 (177,11 / 3), 0x36 (52,56 / 1), 0x37 (45,151 / 2), 0x3A Arth (125,100 / 3, the Starport), 0x3B the former Uhlek
 * homeworld (7,118 / 7), the Nomad probe's planet reports (MINSTREL.BTX [11..16]): 0x2D the molten 59980GJ
 * (149,133 / 1), 0x30 34762RM (163,119 / 4), 0x34 78964TL (94,42 / 5), 0x39 47298BG (179,195 / 6), 0x3C 4823789PR
 * (17,213 / 3).  0x3D..0x3F are generic rock planets in the PC data: 0x3D the Crystal Cone planet (20,198 / 3, the first
 * planet; the cluebook: "The first planet of the system 20,198 contained the crystal cone"), 0x3E Mars (215,86 / 4:
 * MSGTEXT [13] the "Starflight Navigational Research Station" sign, the Ring Device at 90N X 0), 0x3F Arth's innermost
 * planet (125,100 / 1; the first briefing: "a high density of minerals in the mountainous regions of the innermost
 * planet of our system").
 */
#define PLANET_TEMPLATE	0x12		/* the first hand-made planet: from here the 12 record bytes are copied (plnpal.c) */
#define PLANET_EARTH	0x12		/* 215,86 orbit 3 (Sol): map seed 0, the map is earth.dat; MSGTEXT [0..12] lie there */
#define PLANET_MARDAN4	0x14		/* 217,88 orbit 4: the "Mardan 4 Mining Station" signs (MSGTEXT [17..19]) lie there */
#define PLANET_PHLEGMAK_BASE 0x15	/* 234,20 orbit 4, the 2nd planet: a Black Egg at 35S X 99E, the Veloxi's
					   "Phlegmak base at
					   35S X 99E on second planet in handle of Axe" */
#define PLANET_CRYSTAL	0x17		/* the Crystal Planet (192,152 orbit 5, the Veloxi's Great Egg): hull heat in
					   orbit without the
					   Crystal Orb, the Egg's target; the Crystal Cone shows its control nexus */
#define PLANET_ELOWAN_HOME 0x1a		/* the Elowan's former homeworld, 129,33 orbit 2: "The orange star of our birth,
					   at 129,33 ...
					   upon the second planet did we dwell,
					    and they upon the fourth" (the Thrynn: their homeworld
					   and fixed encounter are orbit 4 of the same star) */
#define PLANET_HARRISON	0x1c		/* Harrison's secondary base, 81,98 orbit 1: "relocated at 44S X 137W on the
					   first planet of
					   System 81,98" (MSGTEXT [22]), the Ellipsoid there */
#define PLANET_KOANN3	0x1d		/* Koann-3, 112,200 orbit 5 (3rd planet): the Red Cylinder at 59N X 64W (Thrynn,
					   MSGTEXT [27]) */
#define PLANET_GAZ_NEBULA 0x1e		/* 68,66 orbit 1, in a nebula: ancient and recent ruins, the Gazurtoid's fixed
					   encounter, the
					   Shimmering Ball ("in a Gazurtoid nebula"), the stolen cloak's trail (MSGTEXT [33]) */
#define PLANET_COLONY_CTRL 0x21		/* 118,146 orbit 5: "Colony Control at 16S X 20W, Planet 4, System 118,146"
					   (MSGTEXT [32]);
					   recent ruins, the Dodecahedron at 16S X 20W */
#define PLANET_HEAVEN	0x22		/* Heaven, 145,107 orbit 4: the Mechans' terraformed "colony world of Heaven,
					   the 4th planet";
					   destroying it ends their encounters */
#define PLANET_NOAH9_WRECK 0x24		/* Lasthope, the Noah 9 wreck site, 175,94 orbit 3: the derelict's fixed encounter, the
					   distress call, the Noah 9 log (MSGTEXT [35..37]) at 22N X 97W */
#define PLANET_ELAN	0x25		/* Elan, the Elowan homeworld, 148,63 orbit 4: "millions of voices ... suddenly
					   silenced" */
#define PLANET_SPHEXI	0x27		/* Sphexi, 132,165 orbit 1, the Veloxi's sacred planet (the Crystal Orb, the
					   Most Magnificent
					   Hexagon): destroyed without a message */
#define PLANET_UHLEK_BRAIN 0x28		/* the Uhlek Brain World (the Uhl Mind Ganglion), 55,32 orbit 4 (Spemin: "the
					   life-bearing planet
					   in the system 55,32"): "all alien communications in the vicinity have ceased" */
#define PLANET_CORNER	0x2c		/* 249,0 orbit 2, the galaxy's corner: tiny (0.03 G), mineral density and ruins
					   255; no text */
#define PLANET_VELOXI_STUDY4 0x2e	/* 149,133 orbit 4 and 5: "many interesting lifes on planets in 149,133 system.
					   Veloxi is */
#define PLANET_VELOXI_STUDY5 0x2f	/* study" */
#define PLANET_T32_ICE	0x32		/* 78,123 orbit 3: a frozen planet with life; no text (starflt.com lists it
					   colonizable) */
#define PLANET_67826AK	0x35		/* 163,46 orbit 6: the Nomad probe's "PLANET 67826AK - THIRD PLANET OF FOUR - 163,46" */
#define PLANET_SPEMIN_OCEAN 0x38	/* 105,165 orbit 5: an ocean world with life in Spemin space (their encounters); no text
					   (starflt.com lists it colonizable) */

/* a box object's type (ao_type), also the type of a cargo record (cargo_add(), cargo_cur_type()) */
#define OBJ_NONE	0		/* invalid: planet_add_object() reports "AddP", planet_draw_objects() "BAD ICON
					   class = 0" */
#define OBJ_MINERAL	1		/* a mineral deposit; ao_kind the element */
#define OBJ_ARTIFACT	2		/* an artifact; ao_kind its number */
#define OBJ_MESSAGE	3		/* a message; picked up, an OBJ_SPECIAL becomes one */
#define OBJ_SPECIAL	4
#define OBJ_RUIN	5		/* ao_kind RUIN_*: odd a recent ruin, even an ancient one */
#define RUIN_RECENT_SPECIAL	1	/* a recent ruin with a special object beside it (pl_specchance) */
#define RUIN_ANCIENT_ENDURIUM	2	/* an ancient ruin with an Endurium deposit beside it (pl_ruins) */
#define RUIN_RECENT_STORY	3	/* a recent ruin beside a message or artifact of the story (artifact table) */
#define RUIN_ANCIENT_STORY	4	/* an ancient ruin of the artifact table (ARTIFAX.DAT: all its ruins) */
#define RUIN_ANCIENT_MINED	6	/* a table ruin whose Endurium was placed: not again when the box is repopulated */
#define OBJ_CREATURE	6
#define OBJ_BIODATA	8		/* cargo only: bio data */
#define OBJ_SPECIMEN	9
#define OBJ_TV		0x62		/* look targets only (tv_look_describe): the terrain vehicle */
#define OBJ_SHIP	0x63		/* and the landed ship */

#define MOVE_WALK	0		/* ao_mode: a creature walking (stuck when in water), */
#define MOVE_FLY	1		/* flying (two steps a move), */
#define MOVE_FLOAT	2		/* floating */

struct boxobj {		/* 12 bytes: an object of an object-database box (mineral deposit, item, message, ruin, creature
			   ...), from the
				   resident box lists (creature_record_alloc,
				    creature_box_first / _more / creature_record_next) */
	UBYTE ao_type;		/* +00 OBJ_* */
	UBYTE ao_kind;		/* +01 kind / item id / species number */
	UBYTE ao_x;		/* +02 x in the box 0..47, drawn at XPOS ("X" in the game's own "BAD ICON" message) */
	UBYTE ao_y;		/* +03 y in the box 0..95 */
	WORD ao_amount;		/* +04 a mineral's quantity, an artifact's or a creature's volume, a specimen's (volume
				   / 2) << 8 | value / 10 */
	BYTE ao_creature_spare;
	UBYTE ao_hp;		/* +07 creature hit points, 0 = dead */
	BYTE ao_mode;		/* +08 a creature's movement (MOVE_*) */
	BYTE ao_stamina;	/* +09 stun reserve: the stunner takes 10..30, <= 0 stunned; recovers 1 a tick only while stunned,
				   so it comes back to 1, not to sp_stamina */
	UBYTE ao_aggression;	/* +0A current aggression (starts at sp_aggression; the scan's "AGGRESSION ANALOG") */
	UBYTE ao_flags;		/* +0B AOF_* */
};
#define AOF_ATTACKING	0x01		/* ao_flags: the creature attacks the vehicle */
#define AOF_WANDERING	0x02
#define AOF_EDGE	0x04		/* it stands at the edge of the loaded terrain */
#define AOF_MOVED	0x10		/* it moved this update */
#define AOF_HIT		0x20		/* it was hit */
#define AOF_AWARE	0x40		/* it has noticed the vehicle */

struct plog {			/* 28 bytes: one planet evaluation / planet log entry (NPLOG of them: gs.eval, GS_EVAL) */
	WORD pg_flags;		/* +00 the hazards, PGF_*; 0: suitable */
	WORD pg_score;		/* +02 colonisation rating (<= 8: suitable, more: optimal) */
	BYTE pg_name[16];	/* +04 name given by the player (12 characters) */
	WORD pg_time;		/* +14 game date of the entry */
	UBYTE pg_sx;		/* +16 star position, compared with / set from D:A731 gal_x; 0 = entry unused
				   (Operations prints it
				   first, "SYSTEM: %d %d") */
	UBYTE pg_sy;		/* +17 star position, compared with / set from D:A730 gal_y */
	UBYTE pg_orbit;		/* +18 orbit number (D:AD25 planet_orbit) */
	BYTE pg_align_pad;
	WORD pg_index;		/* +1A global planet index (its bit in GS_EVALDONE) */
};

#define NPLOG		10		/* planet log entries in gs.eval */

/* pg_flags: the hazards planet_rate_colonization finds, in the words of the Operations report (o0_opseval.c) */
#define PGF_HEAT	0x01		/* "extreme heat": the coldest zone is searing or furnace */
#define PGF_COLD	0x02		/* "extreme cold": the hottest zone is subfreezing or arctic */
#define PGF_GRAVITY	0x04		/* "crushing gravity": above 2.00 G */
#define PGF_STORMS	0x08		/* "violent storms": weather violent or worse */
#define PGF_NO_OXYGEN	0x10		/* "lack of oxygen": neither N/O nor O/CO2, or an oxygen sea */
#define PGF_NO_WATER	0x20		/* "lack of water": no water sea, or an oxygen/hydrogen atmosphere */

/* functions (moved here from the declarations repeated in the C sources) */
/* o1_land.c */
extern VOID land_starfield(), land_clip(), delay(), netdraw(), skyband(), altrange(), zoomin(), zoomout(), descend(), ascend();
extern LONG sin_deg();
/* o1_land_check.c */
extern WORD land_space_color(), land_atmosphere_color();
extern VOID land_crash_message();
extern BYTE land_check();
/* o2_planet_desc.c */
extern VOID planet_describe();
/* o2_planet_dir.c */
extern VOID planet_dir_vector();
/* o2_planet_draw.c */
extern VOID planet_draw_objects();
/* o2_planet_life.c */
extern VOID planet_scan_init(), list_life_at_latitude();
/* o2_planet_obj.c */
extern VOID planet_add_object(), planet_del_object();
/* o2_pln_pop.c */
extern VOID planet_populate_box(), planet_reset_special_count(), tv_abandon_cargo_at_cell();
/* o2_pln_view.c */
extern VOID planet_calc_neighbour_boxes(), tv_flash_item_markers();
/* o2_terrain.c */
extern BYTE planet_cell_is_land(), planet_cell_out_of_view(), planet_pixel_to_map_cell();
extern VOID planet_view_to_map(), planet_map_to_view(), gfx_fill_cell(), planet_draw_view_rect(), planet_set_scan_msg_flag(),
	planet_redraw_cell_at(), tv_update_cursor_box(), planet_redraw_view(), tv_draw_coordinates(), tv_draw_center_marker();
extern WORD tv_get_view_mode();
/* o2_weather.c */
extern BYTE weather_is_calm();
extern WORD weather_get_efficiency();
extern VOID weather_print_conditions(), weather_tick(), weather_init();
/* planet_sys.c */
extern WORD planet_lat_zone(), planet_get_class(), lib_isqrt_long(), hyper_dist_from_home(), sys_get_planet_num(),
	planet_get_map_seed(), lib_isqrt_word();
extern VOID planet_print_gravity();
/* plnacre.c */
extern VOID acreedges(), acrefill(), acrestore();
/* plncache.c */
extern VOID acreblock(), acreblockw(), latlong();
extern BYTE *blockptr(), *slotptr();
/* plnfrac.c */
extern UBYTE midcell(), setcell();
extern VOID fractal();
/* plngen.c */
extern BYTE pg_mineral_density();
extern WORD pg_kind_mass();
extern VOID pg_finish();
/* plnmap.c */
extern VOID seedacre();
/* plnpal.c */
extern WORD elev_color(), elev_level(), level_color(), palette_entry();
extern VOID select_palette();
/* plnrand.c */
extern UWORD lrand();
extern VOID lsrand();
extern WORD lrange();
extern UWORD lseed;		/* D:2A5E (plncache.c) the sequence's seed */
/* plnterr.c */
extern WORD rangecmp(), terrainat();
extern UBYTE *terrainptr();

/* variables (moved here from the declarations repeated in the C sources) */
/* o1_land.c */
#define PATCH_CORNERS	9		/* a landing-view patch's corners per row and column (its 8 cells + 1) */
extern UBYTE land_patch_y[];		/* D:57AD the projected y of each corner row */
extern UBYTE land_patch_x[PATCH_CORNERS][PATCH_CORNERS];	/* D:575C the projected x of each corner */
/* o2_terrain.c */
extern WORD acrewin[][2];		/* D:9126 9128 */
extern BYTE cellsize[3][2];		/* D:9120  the pixel size of a view cell per view mode */
extern BYTE scan_msg;		/* D:9147 */
extern BYTE viewdim[3][2];		/* D:911A */
/* plncache.c */
extern BYTE acrespread[];	/* D:2AA0 */
extern BYTE spread[];		/* D:2A96 */
extern BYTE paltab[];		/* D:2A66 */
/* uninitialised (globals.c) */
extern BYTE *acrecache;		/* D:C37A  the allocated block */
extern UBYTE *acregrid;		/* D:932C, the 49 x 25 grid being generated */
extern WORD contour_w;		/* D:D424 a quarter of a view cell in device pixels: a contour segment's thickness */
extern WORD contour_h;		/* D:D426 */
extern WORD backdrop;		/* D:9FCE  the colour/elevation of the globe backdrop (terrain byte under the ship,
				   minus 20 when >= 20) */
extern WORD kbdx;		/* D:2A52 cursor key offset, columns */
extern WORD kbdy;		/* D:2A54 cursor key offset, rows */
extern WORD land_starfield_seed;		/* D:9FCC */
extern UBYTE *mapptr;		/* D:9FC4 the planet's surface bytes (48 x 24) */
extern BYTE marker_hidden;		/* D:D422 */
extern WORD planseed;		/* D:932A */
extern WORD scalea;		/* D:9334 screen height */
extern WORD scaleb;		/* D:9336 screen width */
extern LONG land_rot_hx, land_rot_hy, land_rot_vz, land_rot_dz, land_rot_vx, land_rot_dx, land_rot_vy, land_rot_dy,
	land_eye_dist;		/* D:9FD0 .. D:9FF0 */
extern WORD viewy;		/* D:9FC8  view row (units of 48), 0..23 */
extern WORD viewx;		/* D:9FCA  view column (units of 24), 0..47 */
extern WORD nspecial;
extern BYTE marker_color;		/* D:A17C */
extern LONG curtime;			/* D:9338 */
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
