/*
 * hyper.h - shared declarations of the hyperspace / galactic map modules (overlay O1; worker w16, formerly w16_hyper.h).
 * Data offsets are data-hunk offsets (D:xxxx).
 */
#ifndef HYPER_H
#define HYPER_H
#include "planet.h"			/* struct star (the star table's records) */
#include "gs.h"				/* heading, in_nebula, gal_x / gal_y ...: the saved-game block */
struct nebula {
	UBYTE nb_x;		/* +00 centre x */
	UBYTE nb_y;		/* +01 centre y */
	BYTE nb_rad;		/* +02 radius (signed) */
	BYTE nb_spare;
};
struct flux {
	UBYTE fx_x1, fx_y1;	/* first end */
	UBYTE fx_x2, fx_y2;	/* second end */
};
extern struct star *hy_stars;	/* D:D35C star records, sorted by x */
extern struct nebula *hy_neb;	/* D:D360 nebula records, sorted by x */
extern struct flux *hy_flux;	/* D:D364 flux gate records (64) */
extern UBYTE hy_px;		/* D:9FB8 map position x (the ship / the destination) */
extern UBYTE hy_py;		/* D:9FB9 map position y */
extern UBYTE hy_vx;		/* D:9FBA map view origin x */
extern UBYTE hy_vy;		/* D:9FBB map view origin y */
extern BYTE hy_mark;		/* D:9FBC show the position marker */
extern WORD hy_clkx;		/* D:9FBE last map click x (galaxy coordinates) */
extern WORD hy_clky;		/* D:9FC0 last map click y */
extern UBYTE hy_cx;		/* D:D41C ship cell x in hyperspace (28 x 28 sub-cells) */
extern UBYTE hy_cy;		/* D:D41D ship cell y */
extern BYTE hy_sx;		/* D:D41E sub-cell x */
extern BYTE hy_sy;		/* D:D41F sub-cell y */
extern BYTE hy_redraw;		/* D:D420 the local view needs a redraw */
extern BYTE hy_blink;		/* D:5750 toggles at every redraw */

/* functions (moved here from the declarations repeated in the C sources) */
/* o1_hyper_a.c */
extern VOID hyper_map_view();
/* o1_hyper_view.c */
extern BYTE hyper_star_reached(), hyper_flux_entered();
/* o1_hyper_gm.c */
extern VOID hyper_star_iter_first(), hyper_star_next_planet(), hyper_star_iter_next();
extern BYTE hyper_star_iter_valid();
extern WORD hyper_star_tile();

/* variables (moved here from the declarations repeated in the C sources) */
/* uninitialised (bssmaster) */
extern BYTE hy_prev_neb;		/* D:9FC2 */
extern BYTE *hyper_planets;		/* D:D368 0x318 bytes */

#endif
