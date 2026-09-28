/*
 * o1_land.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o1_land_b, o1_land_c, o1_land_d, o1_land_e, o1_land_f, o1_land_g, o1_land_anim, o1_land_view.
 */
#include "sf.h"
#include "gfx.h"
#include "planet.h"
#include "sys.h"
#include "txt.h"
#include "gs.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

/*
 * o1_land_b: the landing view: star sky, cursor hiding, terrain patch copy (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xBD10..0xBEF6.
 *
 *   O1:BD10  land_dot2            a 2x2 dot                                                                (gfx_plot_dot2)
 *   O1:BD3C  land_starfield       30 random dots (colour 0..14) inside the sky window, from a seed         (gfx_draw_starfield)
 *   O1:BDD0  land_cursor_hide     hide the mouse cursor (true) or show it again                            (gfx_cursor_hide_show)
 *   O1:BDE8  land_patch      copy an 8x8 patch of the planet's surface bytes (with wrap around) through a
 *                            colour conversion into a buffer                                          (land_fn_bde8_o1)
 */
extern VOID land_dot2();

VOID land_dot2(y, x, c)
WORD y, x, c;
{
	fillrec(y, x, y + 1, x + 1, c);
}

VOID land_starfield(seed)
WORD seed;
{
	WORD i, h, w, y0, x0;

	rand2seed(seed);
	scalexy(AT(0), AT(0), &y0, &x0);
	scalexy(AT(60), AT(72), &h, &w);
	mainview_clip();
	for (i = 0; i < 30; i++)
		land_dot2(rand2(h) + y0, rand2(w) + x0, max(0, rand2(25) - 10));
	scrfull();
}

VOID land_cursor_hide(hide)
BYTE hide;
{
	if (hide)
		mainview_clip();
	else
		scrfull();
}

VOID land_patch(src, dst, flags, row, col)
UBYTE *src;
BYTE *dst;
WORD flags, row, col;
{
	WORD i, j, x;
	UBYTE *q;
	register WORD dx, dy, wrap;

	dx = (flags & 1) ? 1 : -1;
	dy = (flags & 2) ? 0x30 : -0x30;
	wrap = (((flags & 2) >> 1) ^ (row >= 0)) ? 0 : 1;
	row = (row >= 0) ? row - 1 : -row;
	i = 0;
	do {
		if (row > 11) {
			dy = 2 - dy;
			src += dy;
			wrap = 0;
			row = wrap;
		}
		row += wrap;
		q = src;
		x = col;
		j = 0;
		do {
			*dst++ = elev_color(*q);
			q += dx;
			x += dx;
			if (x < 0 || x >= 0x30) {
				q -= (flags & 1) ? 0x30 : -0x30;
				x = 0x18;
			}
			j++;
		} while (j < 8);
		src += dy;
		i++;
	} while (i < 8);
}

/*
 * o1_land_c: the landing view: draw an 8x8 patch of the planet surface as coloured quadrilaterals (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xBEF6..0xC39A.
 *
 *   O1:BEF6  land_draw_patch   copy the patch through land_patch, then draw its 64 cells as quadrilaterals with
 *                              gfx_fill_quad_v (polygon fill); four variants mirror the projection in x and / or y
 *                              by the two low bits of the flags.  Returns 0 if interrupted, -1 when done.  (land_fn_bef6_o1)
 */
extern VOID land_patch(), gfx_fill_quad_v();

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
					gfx_fill_quad_v(ra[0] / div + AT(36), rb[0] / div + AT(40),
					    ra[0] / div + AT(36), rb[1] / div + AT(40),
					    ra[1] / div + AT(36), rb[10] / div + AT(40),
					    ra[1] / div + AT(36), rb[9] / div + AT(40), *rc++);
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
					gfx_fill_quad_v(AT(36) - ra[0] / div, rb[0] / div + AT(40),
					    AT(36) - ra[1] / div, rb[9] / div + AT(40),
					    AT(36) - ra[1] / div, rb[10] / div + AT(40),
					    AT(36) - ra[0] / div, rb[1] / div + AT(40), *rc++);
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
					gfx_fill_quad_v(ra[0] / div + AT(36), AT(40) - rb[0] / div,
					    ra[1] / div + AT(36), AT(40) - rb[9] / div,
					    ra[1] / div + AT(36), AT(40) - rb[10] / div,
					    ra[0] / div + AT(36), AT(40) - rb[1] / div, *rc++);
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
					gfx_fill_quad_v(AT(36) - ra[0] / div, AT(40) - rb[0] / div,
					    AT(36) - ra[0] / div, AT(40) - rb[1] / div,
					    AT(36) - ra[1] / div, AT(40) - rb[10] / div,
					    AT(36) - ra[1] / div, AT(40) - rb[9] / div, *rc++);
					rb++;
				}
				ra++;
			}
		}
	}
	return -1;
}

/*
 * o1_land_d: the landing view: zoom level and the planet globe (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xC39A..0xC674.
 *
 *   O1:C39A  land_zoom        zoom level 1..18 from the altitude: (alt - 60) / 30 + 1, 0 below 60   (land_zoom_from_altitude)
 *   O1:C3F2  land_seg         one grid segment scaled to the zoom                                    (land_fn_c3f2_o1)
 *   O1:C43C  land_globe       render the surface at (lat, lon, zoom) as four patches plus the grid
 *                             segments; the arguments are clamped; returns 0 if interrupted          (land_draw_globe)
 */
extern WORD land_draw_patch();
extern WORD land_nebula_color();
extern VOID land_seg();

WORD land_zoom(alt)
WORD alt;
{
	if (alt < 60)
		return 0;
	return CLAMP((alt - 60) / 30 + 1, 1, 18);
}

VOID land_seg(a, b, c, d, e)
WORD a, b;
UWORD c, d, e;
{
	gfx_ellipse_v2(a, b, land_row9[8] * c / e, land_tab9[0][8] * d / e, land_nebula_color());
}

WORD land_globe(lat, lon, zoom)
WORD lat, lon, zoom;
{
	UBYTE *base;
	WORD k, h, y, x;

	zoom = CLAMP(zoom, 1, 25);
	lat = CLAMP(lat, 0, 23);
	lon = CLAMP(lon, 0, 47);
	base = (LONG) (lat * 0x30) + lon + mapptr;
	lat -= 11;
	land_cursor_hide(-1);
	for (k = 0; k < 4; k++) {
		if ((BYTE) check_abort(2) || !(BYTE) land_draw_patch(base, zoom, k, lat, lon)) {
			land_cursor_hide(0);
			return 0;
		}
	}
	if (zoom > 4) {
		scalexy(AT(36), AT(40), &y, &x);
		scalexy(AT(37), AT(41), &k, &h);
		k -= y;
		h -= x;
		land_seg(y, x, k, h, zoom);
		land_seg(y, x + 1, k, h, zoom);
		if ((BYTE) check_abort()) {
			land_cursor_hide(0);
			return 0;
		}
		land_seg(y, x + 2, k, h, zoom);
		land_seg(y + 1, x, k, h, zoom);
		if ((BYTE) check_abort()) {
			land_cursor_hide(0);
			return 0;
		}
		land_seg(y, x - 1, k, h, zoom);
		land_seg(y, x - 2, k, h, zoom);
		if ((BYTE) check_abort()) {
			land_cursor_hide(0);
			return 0;
		}
		land_seg(y - 1, x, k, h, zoom);
	}
	land_cursor_hide(0);
	return -1;
}

/*
 * o1_land_e: integer sine / cosine (degrees) and a pseudo-angle (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xC674..0xC79C.
 *
 *   O1:C674  sin_deg      sine of 0..359 degrees from a 91-entry quarter table at D:57DA (LONG values)   (lib_sin_deg)
 *   O1:C6EC  cos_deg      cosine as sin_deg(angle + 90)                                                 (lib_cos_deg)
 *   O1:C712  pseudo_angle monotonic angle-like number of the vector (x0,y0) -> (x1,y1): (dx << 9) / (|dx| + |dy|)
 *                         mirrored by quadrant (0x400 - r for dy < 0, + 0x800 for dx < 0)               (lib_pseudo_angle)
 */
extern LONG sintab[];		/* D:57DA sine of 0..90 degrees */

LONG sin_deg(a)
WORD a;
{
	WORD i;
	BYTE pos;

	a = max(0, a);
	pos = (a < 180) ? 1 : 0;
	i = 90 - abs(90 - a % 180);
	return pos ? sintab[i] : -sintab[i];
}

LONG cos_deg(a)
WORD a;
{
	a += 90;
	if (a >= 360)
		a -= 360;
	return sin_deg(a);
}

LONG pseudo_angle(x0, y0, x1, y1)
WORD x0, y0, x1, y1;
{
	WORD dx, dy;
	LONG r;

	dx = x1 - x0;
	dy = y1 - y0;
	if (!dy && !dx)
		r = 0;
	else
		r = (dx << 9) / (abs(dx) + abs(dy));
	if (dy < 0)
		r = 0x400 - r;
	else if (dx < 0)
		r += 0x800;
	return r;
}

/*
 * o1_land_f: triangle helpers of the landing view: edge angles, vertex order, facing test, line pair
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
extern LONG pseudo_angle();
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

/*
 * o1_land_g: the landing view: perspective projection of the terrain mesh and its drawing (Starflight overlay O1).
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
extern LONG cos_deg();
extern BYTE tri_front();
extern VOID filltri(), line_pair(), land_project(), land_quad();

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

/*
 * o1_land_anim: the landing and take-off animation of the planet globe (overlay O01, the bridge/planet overlay).
 *
 * Original: O01.OVL hunk 3, O1:0xCE9C..0xD3A6 (1290 bytes, seven functions).
 *
 *   O1:0CE9C  delay       busy wait of n iterations                               (Ghidra name: lib_delay_loop)
 *   O1:0CEB8  globedraw   set the rotation, project the 11x11 grid, draw the mesh  (land_fn_ceb8_o1)
 *   O1:0CF02  globeshow   as globedraw, but with a fresh backdrop, drawn to the hidden screen and copied (land_fn_cf02_o1)
 *   O1:0CF74  skyband     the atmosphere bands above and below the globe            (land_fn_cf74_o1)
 *   O1:0CFBA  altrange    sample the 11x11 altitudes around (y,x); grid[121] and min/max    (land_altitude_range)
 *   O1:0D06E  descend     the landing animation (three phases of spinning, zooming frames)  (land_descend_anim)
 *   O1:0D212  ascend      the take-off animation (the same in reverse)                       (land_ascend_anim)
 */
extern VOID land_rotation(), land_grid(), land_mesh();
extern VOID galcoords();
extern WORD land_atmosphere_color();


VOID delay(n)
WORD n;
{
	WORD i;

	for (i = 0; i < n; i++)
		;
}

VOID globedraw(lon, lat, scale, tilt, grid, altmin, altmax)
WORD lon, lat;
LONG scale;
WORD tilt;
BYTE *grid;
WORD altmin, altmax;
{
	WORD xs[144];
	WORD ys[144];

	land_rotation(lon, lat, scale);
	land_grid(grid, altmin, altmax, xs, ys);
	land_mesh(xs, ys, tilt, grid, 0);
}

VOID globeshow(lon, lat, scale, tilt, grid, altmin, altmax)
WORD lon, lat;
LONG scale;
WORD tilt;
BYTE *grid;
WORD altmin, altmax;
{
	WORD xs[144];
	WORD ys[144];

	mainview_fill(elev_color(backdrop));
	scrfcpy();
	land_rotation(lon, lat, scale);
	land_grid(grid, altmin, altmax, xs, ys);
	setshow(-1);
	land_mesh(xs, ys, tilt, grid, -1);
	scrcopy();
	setshow(0);
}

VOID skyband()
{
	fillrec(AT(6), AT(4), AT(21), AT(76), land_atmosphere_color());
	fillrec(AT(21), AT(4), AT(66), AT(76), elev_color(backdrop));
}

VOID altrange(py, px, grid, pmin, pmax)
WORD py, px;
BYTE *grid;
WORD *pmin, *pmax;
{
	WORD i, j, v, lo, hi;

	hi = 0;
	lo = 2000;
	for (i = 0; i < 11; i++)
		for (j = 0; j < 11; j++) {
			v = (UBYTE) terrainat(py + i, px + j);
			*grid++ = v = max(0x7d, v);
			if (v < lo)
				lo = v;
			if (v > hi)
				hi = v;
		}
	*pmax = max(0x7d, hi);
	*pmin = max(0x7d, lo);
}

VOID descend(py, px)
WORD py, px;
{
	WORD rot, lat, i, tilt, lo, hi;
	LONG scale;
	BYTE grid[121];

	altrange(py, px, grid, &lo, &hi);
	scrcopy();
	setshow(0);
	galcoords();
	rot = 90;
	lat = 180;
	scale = 0xdac;
	tilt = 2;
	globeshow(rot, lat, scale, tilt, grid, lo, hi);
	i = 0;
	do {
		scale -= 0xe6;
		tilt += 4;
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 2);
	lat++;
	i = 0;
	do {
		scale -= 0xe6;
		lat -= 6;
		tilt -= 3;
		rot -= 7;
		if (rot < 0)
			rot += 0x168;
		skyband();
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 6);
	i = 0;
	do {
		scale -= 0x5f;
		tilt += i;
		lat -= 5;
		rot -= 5;
		if (rot < 0)
			rot += 0x168;
		skyband();
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 8);
	skyband();
	globedraw(rot, lat, scale, tilt, grid, lo, hi);
	scrflip();
	setshow(-1);
}

VOID ascend(py, px)
WORD py, px;
{
	WORD rot, lat, i, tilt, lo, hi;
	LONG scale;
	BYTE grid[121];

	scrcopy();
	setshow(0);
	galcoords();
	altrange(py, px, grid, &lo, &hi);
	rot = 8;
	scale = 0x384;
	tilt = 4;
	lat = 0x69;
	skyband(lo);
	globedraw(rot, lat, scale, tilt, grid, lo, hi);
	scrflip();
	i = 0;
	do {
		scale -= -0x5f;
		tilt -= 9 - i;
		lat -= -5;
		rot -= -5;
		if (rot > 0x168)
			rot -= 0x168;
		skyband();
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 8);
	i = 0;
	do {
		scale -= -0xe6;
		rot -= -7;
		lat -= -6;
		tilt -= (i >= 6) ? -3 : i - 8;
		skyband();
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 6);
	i = 0;
	do {
		scale -= -0xe6;
		tilt += 8;
		globedraw(rot, lat, scale, tilt, grid, lo, hi);
		scrflip();
	} while (++i < 2);
	setshow(-1);
}

/*
 * o1_land_view: the zooming globe view of the planet map (the "Locking in topography net" approach and the departure).
 *
 * Original: O01.OVL hunk 3, O1:0xD3A6..0xD94A (1444 bytes, seven functions).
 * The globe view has a position (viewy: the row, 48 units each, 24 rows; viewx: the column, 24 units each, 48 columns that
 * wrap around) and a zoom
 * step 0..10 whose size comes from zoomtab[].  Zoom clamps are written as a macro that repeats its argument.
 *
 *   O1:0D3A6  viewwin    the window and the step sizes to go from (y, x) to the current view       (Ghidra: land_fn_d3a6_o1)
 *   O1:0D490  zoomin     render frames while approaching the target view ("Locking in topography net.")  (land_fn_d490_o1)
 *   O1:0D5E0  zoomstep   the step sizes of the departure                                          (land_fn_d5e0_o1)
 *   O1:0D684  zoomout    render frames while leaving                                              (land_fn_d684_o1)
 *   O1:0D836  rotstep    draw the globe and move the view one row                                  (land_rotate_step)
 *   O1:0D89C  setmap     select the planet map, its zoom and the initial view; optional backdrop redraw (land_set_planet_map)
 *   O1:0D942  nop1       empty                                                                      (land_nop)
 */
/* data moved here from the data-only modules of the relink */
/* D:5754 2 bytes */
WORD zoomsize = 2;

/* D:5756 2 bytes */
WORD zoomstep = 0;

/* D:5758 4 bytes */
WORD zoomalt = -9;

/* D:575A 2 bytes */
BYTE land_view_spare[2] = { 0, 0 };

/* D:575C 81 bytes - 9x9 projected corner table of a surface patch */
UBYTE land_tab9[9][9] = { { 0, 25, 74, 119, 159, 193, 217, 233, 238 }, { 0, 24, 73, 118, 158, 192, 217, 232, 238 }, { 0, 22, 69, 112, 150, 183, 206, 221, 227 }, { 0, 19, 61, 100, 134, 164, 185, 198, 204 }, { 0, 15, 51, 84, 113, 138, 156, 167, 172 }, { 0, 11, 40, 67, 90, 110, 124, 133, 136 }, { 0, 7, 28, 46, 63, 76, 86, 92, 95 }, { 0, 4, 15, 27, 36, 44, 49, 53, 55 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 } };

/* D:57AD 9 bytes - 9 projected row positions of a patch */
UBYTE land_row9[9] = { 0, 20, 58, 94, 125, 151, 171, 183, 187 };

/* D:57B6 36 bytes */
WORD zoomtab[] = { 21, 19, 17, 15, 13, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 1, 1 };

/* D:57DA 364 bytes - sine of 0..90 degrees * 512 (LONG, 91 entries) */
LONG sintab[91] = { 0, 4, 9, 13, 18, 22, 27, 31, 36, 40, 44, 49, 53, 58, 62, 66, 71, 75, 79, 83, 88, 92, 96, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 139, 143, 147, 150, 154, 158, 161, 165, 168, 171, 175, 178, 181, 184, 187, 190, 193, 196, 199, 202, 204, 207, 210, 212, 215, 217, 219, 222, 224, 226, 228, 230, 232, 234, 236, 237, 239, 241, 242, 243, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 254, 255, 255, 255, 256, 256, 256, 256 };

extern WORD land_zoom();
extern WORD land_globe();

extern WORD viewy;		/* D:9FC8  view row (units of 48), 0..23 */
extern WORD viewx;		/* D:9FCA  view column (units of 24), 0..47 */
extern WORD zoomtab[];		/* D:57B6  globe sizes per zoom step */
extern WORD zoomsize;		/* D:5754  zoomtab[zoomstep] */
extern WORD zoomstep;		/* D:5756 */
extern WORD zoomalt;		/* D:5758  the altitude the zoom step comes from */

VOID viewwin(y, x, py, px, pdy, pdx, pz, pw, pn)
WORD y, x;
WORD *py, *px, *pdy, *pdx, *pz, *pw, *pn;
{
	WORD n, k, dy, dx, sz;

	*py = viewy * 0x30;
	dy = y - *py;
	*px = viewx * 0x18;
	dx = x - *px;
	sz = zoomtab[zoomstep];
	k = sz - 1;
	*pw = sz << 4;
	n = max(k, abs(dx / 0x18));
	*pn = n = CLAMP(n, 10, 20);
	*pdy = dy / (n - 2);
	*pdx = dx / (n - 2);
	*pz = (k << 4) / n;
}

VOID zoomin(y, x)
WORD y, x;
{
	WORD py, px, i, dy, dx, dz, ze, n, stop;

	scrcopy();
	setshow(0);
	viewwin(y, x, &py, &px, &dy, &dx, &dz, &ze, &n);
	stop = n - 2;
	for (i = 0; i < n; i++) {
		Tmouse(TG_ALWAYS, AL_BUSY);
		if ((BYTE) land_globe(py / 0x30, px / 0x18, ze / 0x10))
			scrflip();
		else {
			setshow(-1);
			return;
		}
		ze -= dz;
		if (i < stop) {
			px += dx;
			if (px >= 0x480)
				px = 0;
			if (px < 0)
				px = 0x47f;
			py += dy;
		}
	}
	viewy = y / 0x30;
	viewx = x / 0x18;
	zoomstep = 15;
	zoomsize = zoomtab[zoomstep];
	if ((BYTE) land_globe(y / 0x30, x / 0x18, zoomsize))
		scrflip();
	setshow(-1);
}

VOID zoomstep2(alt, pdy, pdz, pn)
WORD alt;
WORD *pdy, *pdz, *pn;
{
	WORD n, k, d;

	d = 0x240 - alt;
	k = zoomtab[CLAMP(land_zoom(zoomalt), 0, 10)] - 1;
	*pn = n = CLAMP(k, 10, 20);
	*pdy = -d / (n - 2);
	*pdz = (k << 4) / n;
}

VOID zoomout(y, x)
WORD y, x;
{
	WORD i, dy, dz, sz, n;

	scrcopy();
	setshow(0);
	zoomstep2(y, &dy, &dz, &n);
	sz = 0x10;
	for (i = 0; i < n; i++) {
		if ((BYTE) land_globe(y / 0x30, x / 0x18, sz / 0x10))
			scrflip();
		else {
			setshow(-1);
			return;
		}
		sz = min(sz + dz, 0xf0);
		if (i > 2) {
			x += 0x18;
			if (x < 0)
				x += 0x480;
			y = CLAMP(y - dy, 0, 0x47f);
			if (in_nebula)
				mainview_fill(CLR_LTGREEN);
			else
				mainview_fill(CLR_BLACK);
			land_starfield(land_starfield_seed);
		}
	}
	zoomstep = land_zoom(zoomalt);
	zoomstep = CLAMP(zoomstep, 0, 10);
	zoomsize = zoomtab[zoomstep];
	if (in_nebula)
		mainview_fill(CLR_LTGREEN);
	else
		mainview_fill(CLR_BLACK);
	land_starfield(land_starfield_seed);
	if ((BYTE) land_globe(y / 0x30, x / 0x18, zoomsize))
		scrflip();
	viewx = x / 0x18;
	setshow(-1);
}

VOID rotstep(show)
BYTE show;
{
	if (show) {
		scrcopy();
		setshow(0);
	}
	if (!(BYTE) land_globe(viewy, viewx, zoomsize)) {
		if (show)
			setshow(-1);
		return;
	}
	viewx--;
	if (viewx < 0)
		viewx = 0x2f;
	if (show) {
		scrflip();
		setshow(-1);
	}
}

VOID setmap(map, alt, redraw)
UBYTE *map;
WORD alt;
BYTE redraw;
{
	zoomalt == alt;
	viewy = 0xc;
	if (viewx < 0 || viewx >= 0x30)
		viewx = 10;
	zoomalt = alt;
	zoomstep = land_zoom(alt);
	zoomstep = CLAMP(zoomstep, 0, 10);
	zoomsize = zoomtab[zoomstep];
	mapptr = map;
	land_starfield_seed = rand();
	if (redraw) {
		if (in_nebula)
			mainview_fill(CLR_LTGREEN);
		else
			mainview_fill(CLR_BLACK);
		land_starfield(land_starfield_seed);
	}
}

VOID nop1()
{
}
