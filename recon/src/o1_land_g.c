/*
 * o1_land_g.c - the landing view: perspective projection of the terrain mesh and its drawing (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xC9A4..0xCE9C (the end of the range; lib_delay_loop follows).
 *
 *   O1:C9A4  land_quad      clip-test a projected quadrilateral against +-0x1FB4 / +-0x2030, fill its two triangles
 *                           when they face front and outline one of them                                (land_fn_c9a4_o1)
 *   O1:CB12  land_rotation  build the 3 x 3 rotation matrix (D:9FD0..9FF0, scaled 512) from yaw and pitch and the
 *                           viewing distance (<< 9)                                                     (land_set_rotation)
 *   O1:CBC8  land_project   rotate and perspective-project a point; c = depth, screen = 180 * v / c        (land_project_point)
 *   O1:CCCC  land_grid      project an 11 x 11 grid of terrain heights (scaled by the zoom class)        (land_fn_cccc_o1)
 *   O1:CDC4  land_mesh      draw the 10 x 10 cells of the projected grid through land_quad               (land_fn_cdc4_o1)
 */
#include "sf.h"

extern LONG sin_deg(), cos_deg();
extern BYTE tri_front();
extern WORD elev_color(), elev_level(), level_color(), max();
extern VOID filltri(), line_pair(), land_cursor_hide(), land_project(), land_quad();

extern LONG land_rot_hx, land_rot_hy, land_rot_vz, land_rot_dz, land_rot_vx, land_rot_dx, land_rot_vy, land_rot_dy, land_eye_dist;	/* D:9FD0 .. D:9FF0 */

VOID land_quad(a0, b0, a1, b1, a2, b2, a3, b3, colour)
WORD a0, b0, a1, b1, a2, b2, a3, b3, colour;
{
	WORD z, c;

	if (!(a0 <= 0x1fb4 && a0 >= -0x1fb4 && a1 <= 0x1fb4 && a1 >= -0x1fb4 &&
	    a2 <= 0x1fb4 && a2 >= -0x1fb4 && a3 <= 0x1fb4 && a3 >= -0x1fb4))
		return;
	if (!(b0 <= 0x2030 && b0 >= -0x2030 && b1 <= 0x2030 && b1 >= -0x2030 &&
	    b2 <= 0x2030 && b2 >= -0x2030 && b3 <= 0x2030 && b3 >= -0x2030))
		return;
	c = elev_color(colour);
	if (tri_front(a1, b1, a2, b2, a3, b3))
		filltri(a1, b1, a2, b2, a3, b3, c);
	if (tri_front(a0, b0, a1, b1, a3, b3)) {
		filltri(a0, b0, a1, b1, a3, b3, c);
		z = elev_level(colour);
		line_pair(a3, b3, a0, b0, a1, b1, level_color(z < 7 ? z + 1 : 6));
	}
}

VOID land_rotation(yaw, pitch, dist)
WORD yaw, pitch;
LONG dist;
{
	land_rot_hx = -sin_deg(yaw);
	land_rot_hy = cos_deg(yaw);
	land_rot_vz = sin_deg(pitch);
	land_rot_dz = -cos_deg(pitch);
	land_rot_vx = land_rot_hy * land_rot_dz / 512;
	land_rot_dx = -(land_rot_hy * land_rot_vz) / 512;
	land_rot_vy = -(land_rot_hx * land_rot_dz) / 512;
	land_rot_dy = land_rot_hx * land_rot_vz / 512;
	land_eye_dist = dist << 9;
}

VOID land_project(x, y, z, pv, ph)
WORD x, y, z;
WORD *pv, *ph;
{
	LONG a, b, c;

	a = x * land_rot_hx + y * land_rot_hy;
	b = x * land_rot_vx + y * land_rot_vy + z * land_rot_vz;
	c = x * land_rot_dx + y * land_rot_dy + z * land_rot_dz + land_eye_dist;
	if (c <= 0)
		c = 1;
	*ph = a * 180 / c + 0x1f68;
	b = b * 180 / c;
	*pv = b + b + 0x1f64;
}

VOID land_grid(src, lo, hi, xs, ys)
UBYTE *src;
WORD lo, hi;
WORD *xs, *ys;
{
	WORD s, i, j;
	WORD *pa, *pb;
	WORD wy, z0, v;
	UBYTE *q;

	v = hi - lo;
	s = (v < 30) ? ((v < 10) ? 4 : 3) : ((v > 40) ? 1 : 2);
	wy = -1475;
	for (i = 0; i < 11; i++) {
		z0 = -1475;
		q = src;
		pa = xs;
		pb = ys;
		for (j = 0; j < 11; j++) {
			v = *q;
			v = max(0, v - lo);
			v = v << s;
			land_project(wy, z0, v, pa, pb);
			q++;
			pa++;
			pb++;
			z0 += 0x127;
		}
		wy += 0x127;
		xs += 12;
		ys += 12;
		src += 11;
	}
}

VOID land_mesh(xs, ys, off, col)
WORD *xs, *ys;
WORD off;
UBYTE *col;
{
	WORD i, j;
	WORD *a, *b;
	UBYTE *c;

	land_cursor_hide(-1);
	for (i = 0; i < 10; i++) {
		a = xs;
		b = ys;
		c = col;
		for (j = 0; j < 10; j++) {
			land_quad(a[0] + off, b[0], a[1] + off, b[1], a[13] + off, b[13], a[12] + off, b[12], *c);
			c++;
			a++;
			b++;
		}
		xs += 12;
		ys += 12;
		col += 11;
	}
	land_cursor_hide(0);
}
