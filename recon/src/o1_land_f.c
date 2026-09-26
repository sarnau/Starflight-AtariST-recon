/*
 * o1_land_f.c - triangle helpers of the landing view: edge angles, vertex order, facing test, line pair
 * (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xC79C..0xC9A4.
 *
 *   O1:C79C  tri_angles   pseudo-angles of the two edges from vertex 0 to vertices 1 and 2         (land_fn_c79c_o1)
 *   O1:C7FA  tri_rotate   rotate three x and three y values one place                              (land_fn_c7fa_o1)
 *   O1:C85A  tri_sort     order the vertices by x (then y) with rotations                          (land_fn_c85a_o1)
 *   O1:C8FC  tri_front    0 if degenerate, 1 if the triangle's edges turn one way                  (land_fn_c8fc_o1)
 *   O1:C968  line_pair    two line segments (x0,y0)-(x1,y1)-(x2,y2)                                (gfx_line_pair)
 */
#include "sf.h"

extern LONG pseudo_angle();
extern VOID drwline();
extern VOID tri_angles(), tri_rotate(), tri_sort();

VOID tri_angles(xs, ys, out)
WORD *xs, *ys;
LONG *out;
{
	WORD i;

	for (i = 1; i < 3; i++)
		(out + i)[-1] = pseudo_angle(xs[0], ys[0], xs[i], ys[i]);
}

VOID tri_rotate(xs, ys)
WORD *xs, *ys;
{
	WORD t;

	t = xs[0];
	xs[0] = xs[1];
	xs[1] = xs[2];
	xs[2] = t;
	t = ys[0];
	ys[0] = ys[1];
	ys[1] = ys[2];
	ys[2] = t;
}

VOID tri_sort(xs, ys)
WORD *xs, *ys;
{
	WORD i;

	for (i = 0; i < 2; i++) {
		if (xs[0] > xs[1] || (xs[1] == xs[0] && ys[0] > ys[1]))
			tri_rotate(xs, ys);
	}
	if (xs[0] > xs[2] || (xs[2] == xs[0] && ys[0] > ys[2])) {
		tri_rotate(xs, ys);
		tri_rotate(xs, ys);
	}
}

BYTE tri_front(x0, y0, x1, y1, x2, y2)
WORD x0, y0, x1, y1, x2, y2;
{
	LONG ang[2];
	WORD xs[3];
	WORD ys[3];

	xs[0] = x0;
	xs[1] = x1;
	xs[2] = x2;
	ys[0] = y0;
	ys[1] = y1;
	ys[2] = y2;
	tri_sort(xs, ys);
	tri_angles(xs, ys, ang);
	if (ang[0] == ang[1])
		return 0;
	return (ang[0] < ang[1]) ? 1 : 0;
}

VOID line_pair(x0, y0, x1, y1, x2, y2, colour)
WORD x0, y0, x1, y1, x2, y2, colour;
{
	drwline(x0, y0, x1, y1, colour);
	drwline(x1, y1, x2, y2, colour);
}
