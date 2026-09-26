/*
 * w16_hyper.h - shared declarations of the hyperspace / galactic map modules (worker w16, overlay O1).
 * Data offsets are data-hunk offsets (D:xxxx).
 */
struct star {
	UBYTE st_x;		/* +00 galaxy x */
	UBYTE st_y;		/* +01 galaxy y */
	BYTE st_class;		/* +02 spectral class letter 'A'..'O' */
	BYTE st_03[9];		/* +03 (12 bytes per record) */
};
struct nebula {
	UBYTE nb_x;		/* +00 centre x */
	UBYTE nb_y;		/* +01 centre y */
	BYTE nb_rad;		/* +02 radius (signed) */
	BYTE nb_03;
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
extern UBYTE sh_heading;	/* D:AD24 ship heading 1..8 */
extern BYTE sh_in_nebula;	/* D:AD36 ship inside a nebula */
