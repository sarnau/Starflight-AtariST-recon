/*
 * w18_o2.h - shared declarations of worker w18's O02 modules (planet surface: terrain vehicle, weather, planet description).
 * struct plsurf: the planet record (D:A1AC, "curplanet") with the fields the surface description reads by role.
 */
#ifndef W18_O2_H
#define W18_O2_H
struct plsurf {
	BYTE ps_00;
	UBYTE ps_class;		/* +01 surface type 0..5 (0 smooth, 1 none, 2 oceans, 3 plains and snow, 4 volcanic, 5 sand) */
	WORD ps_02;
	BYTE ps_04[14];
	BYTE ps_weather;	/* +12 weather climate class (index of the storm chance table); 0 = no weather */
	BYTE ps_13[3];
	BYTE ps_carpet;		/* +16 carpet lifeform word index, < 0 none */
	BYTE ps_ocean;		/* +17 ocean colour index */
	BYTE ps_color1;		/* +18 surface / snow colour index, < 0 none */
	BYTE ps_color2;		/* +19 sand colour index */
	BYTE ps_atmos;		/* +1A atmosphere class */
	BYTE ps_hydro;		/* +1B hydrosphere class */
};

/* an object of an acre (12 bytes, handed out by the resident acre lists game_0834c / game_084c4 / game_08506 / game_08520) */
struct acreobj {
	UBYTE ao_type;		/* 1 mineral, 2 item, 3 message, 4 special, 5 ruin, 6 creature, 8 / 9 cargo records */
	UBYTE ao_kind;		/* +01 kind / item id / species number */
	UBYTE ao_x;		/* +02 x in the acre (0..47); the game's own message says "X" for this byte */
	UBYTE ao_y;		/* +03 y in the acre (0..95) */
	WORD ao_w4;		/* +04 quantity */
	BYTE ao_06;
	UBYTE ao_hp;		/* +07 creature hit points (0 = dead) */
	BYTE ao_mode;		/* +08 creature mode: 0 idle, 1 chase, 2 flee */
	BYTE ao_09[3];
};
#endif
