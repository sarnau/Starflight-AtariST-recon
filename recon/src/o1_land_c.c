/*
 * o1_land_c.c - the landing view: draw an 8x8 patch of the planet surface as coloured quadrilaterals (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xBEF6..0xC39A.
 *
 *   O1:BEF6  land_draw_patch   copy the patch through land_patch, then draw its 64 cells as quadrilaterals with
 *                              game_0d60e (polygon fill); four variants mirror the projection in x and / or y
 *                              by the two low bits of the flags.  Returns 0 if interrupted, -1 when done.  (land_fn_bef6_o1)
 */
#include "sf.h"

extern VOID land_patch(), gfx_fill_quad_v();
extern WORD check_abort();
extern UBYTE land_tab9[9][9];	/* D:575C 9 x 9 projected corner table */
extern UBYTE land_row9[];	/* D:57AD 9 projected row positions */

WORD land_draw_patch(src, div, flags, row, col)
UBYTE *src;
UWORD div;
WORD flags, row, col;
{
	WORD i, j;
	UBYTE buf[64];
	register UBYTE *ra, *rb, *rc;

	land_patch(src, buf, flags, row, col);
	ra = land_row9;
	rc = buf;
	if (flags & 1) {
		if (flags & 2) {
			for (i = 0; i < 8; i++) {
				if ((BYTE) check_abort(2))
					return 0;
				rb = land_tab9[i];
				for (j = 0; j < 8; j++) {
					gfx_fill_quad_v(ra[0] / div + 0x1f64, rb[0] / div + 0x1f68,
					    ra[0] / div + 0x1f64, rb[1] / div + 0x1f68,
					    ra[1] / div + 0x1f64, rb[10] / div + 0x1f68,
					    ra[1] / div + 0x1f64, rb[9] / div + 0x1f68, *rc++);
					rb++;
				}
				ra++;
			}
		} else {
			for (i = 0; i < 8; i++) {
				if ((BYTE) check_abort(2))
					return 0;
				rb = land_tab9[i];
				for (j = 0; j < 8; j++) {
					gfx_fill_quad_v(0x1f64 - ra[0] / div, rb[0] / div + 0x1f68,
					    0x1f64 - ra[1] / div, rb[9] / div + 0x1f68,
					    0x1f64 - ra[1] / div, rb[10] / div + 0x1f68,
					    0x1f64 - ra[0] / div, rb[1] / div + 0x1f68, *rc++);
					rb++;
				}
				ra++;
			}
		}
	} else {
		if (flags & 2) {
			for (i = 0; i < 8; i++) {
				if ((BYTE) check_abort(2))
					return 0;
				rb = land_tab9[i];
				for (j = 0; j < 8; j++) {
					gfx_fill_quad_v(ra[0] / div + 0x1f64, 0x1f68 - rb[0] / div,
					    ra[1] / div + 0x1f64, 0x1f68 - rb[9] / div,
					    ra[1] / div + 0x1f64, 0x1f68 - rb[10] / div,
					    ra[0] / div + 0x1f64, 0x1f68 - rb[1] / div, *rc++);
					rb++;
				}
				ra++;
			}
		} else {
			for (i = 0; i < 8; i++) {
				if ((BYTE) check_abort(2))
					return 0;
				rb = land_tab9[i];
				for (j = 0; j < 8; j++) {
					gfx_fill_quad_v(0x1f64 - ra[0] / div, 0x1f68 - rb[0] / div,
					    0x1f64 - ra[0] / div, 0x1f68 - rb[1] / div,
					    0x1f64 - ra[1] / div, 0x1f68 - rb[10] / div,
					    0x1f64 - ra[1] / div, 0x1f68 - rb[9] / div, *rc++);
					rb++;
				}
				ra++;
			}
		}
	}
	return -1;
}
