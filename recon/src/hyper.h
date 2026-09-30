/*
 * hyper.h - shared declarations of the hyperspace / galactic map modules (overlay O1).
 * Data offsets are data-hunk offsets (D:xxxx).
 */
#ifndef HYPER_H
#define HYPER_H
#include "planet.h"			/* struct star (the star table's records) */
#include "gs.h"				/* heading, in_nebula, gal_x / gal_y ...: the saved-game block */

#define HY_SUB		28		/* sub-cells of a galaxy unit in hyperspace (hy_sx, hy_sy 0..27) */
#define HY_VIEW_H	30		/* the hyperspace view reaches this many sub-cells above and below the ship, */
#define HY_VIEW_W	36		/* and this many left and right */

/* hyper_move_ship's result (o1_hyper_view.c) */
#define HM_MOVED	(-1)		/* the ship moved one step */
#define HM_BLOCKED	0		/* at the edge of the galaxy: no move */
#define HM_STAR		1		/* a star reached: enter its system */
#define HM_FLUX		2		/* a flux gate entered: the ship jumps */
struct nebula {
	UBYTE nb_y;		/* +00 centre y */
	UBYTE nb_x;		/* +01 centre x */
	BYTE nb_rad;		/* +02 radius (signed) */
	BYTE nb_spare;
};
struct flux {
	UBYTE fx_y1, fx_x1;	/* first end */
	UBYTE fx_y2, fx_x2;	/* second end */
};
#define NSTARS		270		/* star records (hy_stars) */
#define NNEBULAE	70		/* nebula records (hy_neb) */
#define NFLUX		64		/* flux gate records (hy_flux) */
#define NGALPLANETS	66		/* the planet records of GALAXY.DAT (hyper_planets), numbered from 1 */
#define GALPLANET_SIZE	((WORD) sizeof(struct galplanet))	/* bytes of one (the code steps a byte pointer) */

extern struct star *hy_stars;	/* D:D35C star records, sorted by y */
extern struct nebula *hy_neb;	/* D:D360 nebula records, sorted by y */
extern struct flux *hy_flux;	/* D:D364 flux gate records: 64 one-way records, 32 gates listed from both ends; sorted
				   by fx_y1 */
extern UBYTE hy_py;		/* D:9FB8 map position y of the ship (the "Start Pos") */
extern UBYTE hy_px;		/* D:9FB9 map position x */
/* the Galactic Map (o1_galmap.c, o1_galmap_ui.c): a view of GMAP_ROWS x GMAP_COLS galaxy units, one per half cell, its
   bottom-left corner at half cell (GMAP_BOTTOM, GMAP_LEFT); the view origin (hy_vy, hy_vx) is its bottom-left unit */
#define GMAP_ROWS	68
#define GMAP_COLS	140
#define GMAP_TOP	12		/* half cells: the row above the view */
#define GMAP_LEFT	16		/* half cells: the column left of the view */
#define GMAP_BOTTOM	(GMAP_TOP + GMAP_ROWS)
#define GMAP_TICK	5		/* the axis ticks, and the grid the view origin snaps to */
#define GMAP_STEP_Y	40		/* a scroll up or down */
#define GMAP_STEP_X	70		/* a scroll left or right */
#define GMAP_MAX_VY	157		/* the highest view origin (the view then reaches y 224, past the galaxy) */
#define GMAP_MAX_VX	115		/* (x 254) */
#define GMAP_NEB_MARGIN	10		/* the nebulae are searched this far beyond the view (their radius) */
extern UBYTE hy_vy;		/* D:9FBA map view origin y */
extern UBYTE hy_vx;		/* D:9FBB map view origin x */
extern BYTE hy_mark;		/* D:9FBC show the position marker */
extern WORD hy_clky;		/* D:9FBE last map click (the screen point), to skip repeats */
extern WORD hy_clkx;		/* D:9FC0 last map click x */
extern UBYTE hy_cy;		/* D:D41C ship cell y in hyperspace (28 x 28 sub-cells) */
extern UBYTE hy_cx;		/* D:D41D ship cell x */
extern BYTE hy_sy;		/* D:D41E sub-cell y */
extern BYTE hy_sx;		/* D:D41F sub-cell x */
extern BYTE hy_redraw;		/* D:D420 the local view needs a redraw */
extern BYTE hy_blink;		/* D:5750 toggles at every redraw */

/* functions (moved here from the declarations repeated in the C sources) */
/* o1_galmap.c */
extern VOID hyper_map_view();
/* o1_galmap_ui.c */
extern VOID hyper_map_labels(), hyper_map_dialog();
/* o1_hyper_gm.c */
extern VOID hyper_star_iter_first(), hyper_star_next_planet(), hyper_star_iter_next();
extern BYTE hyper_star_iter_valid();
extern WORD hyper_star_class(), sys_planet_color();
/* o1_hyper_view.c */
extern BYTE hyper_star_reached(), hyper_flux_entered();

/* variables (moved here from the declarations repeated in the C sources) */
/* uninitialised (globals.c) */
extern BYTE hy_prev_neb;		/* D:9FC2 */
extern BYTE *hyper_planets;		/* D:D368 NGALPLANETS records of GALPLANET_SIZE */

#endif
