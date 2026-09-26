/*
 * w14_planet.h - the planet record as the O01 code (sensor scan, colonization) reads it.  D:A1AC (curplanet) points to it.
 * Field types come from how the code loads them (moveq #0/move.b = UBYTE, ext.w/ext.l = BYTE).  Names by role; the offsets
 * are the ones of the code.  See recon/notes/w14.md.
 */
struct plrec {
	BYTE pr_00;
	UBYTE pr_surface;	/* +01 predominant surface (name table D:4890) */
	WORD pr_mass;		/* +02 mass basis (x6 = mass in units of 10^19 tons ...) */
	BYTE pr_04[4];
	UBYTE pr_bio;		/* +08 biological readout (0..255) */
	UBYTE pr_min;		/* +09 mineral / energy readout (0..255) */
	BYTE pr_0a[3];
	BYTE pr_litho0;		/* +0D lithosphere composition 1 (name table D:0D60) */
	BYTE pr_litho1;		/* +0E */
	BYTE pr_litho2;		/* +0F */
	UBYTE pr_templo;	/* +10 temperature index low (name table D:4968) */
	UBYTE pr_temphi;	/* +11 temperature index high */
	BYTE pr_weather;	/* +12 global weather (name table D:49DE) */
	BYTE pr_density;	/* +13 atmospheric density (name table D:48FA) */
	BYTE pr_14[6];
	BYTE pr_atmos;		/* +1A atmosphere (name table D:0D04) */
	BYTE pr_hydro;		/* +1B hydrosphere (name table D:0D04) */
	BYTE pr_orbit;		/* +1C orbit number */
};

/* the same record for the code that compares the weather / density bytes unsigned (planet_rate_colonization) */
struct plrecu {
	BYTE pu_00;
	UBYTE pu_surface;
	WORD pu_mass;
	BYTE pu_04[4];
	UBYTE pu_bio;
	UBYTE pu_min;
	BYTE pu_0a[3];
	BYTE pu_litho[3];
	UBYTE pu_templo;
	UBYTE pu_temphi;
	UBYTE pu_weather;
	UBYTE pu_density;
	BYTE pu_14[6];
	BYTE pu_atmos;
	BYTE pu_hydro;
	BYTE pu_orbit;
};

/* one entry of the planet log (10 entries of 28 bytes, at game_06d08(0xb76)) */
struct plog {
	WORD pg_flags;		/* +00 suitability flag bits 0..5 (see planet_rate_colonization) */
	WORD pg_score;		/* +02 suitability score */
	BYTE pg_name[16];	/* +04 name given by the player (12 characters) */
	WORD pg_time;		/* +14 game time of the entry */
	UBYTE pg_sy;		/* +16 star position (matches D:A731; 0 = entry unused) */
	UBYTE pg_sx;		/* +17 star position (matches D:A730) */
	UBYTE pg_orbit;		/* +18 orbit number (matches D:AD25) */
	BYTE pg_19;
	WORD pg_index;		/* +1A global planet index */
};
