/*
 * o1_sys.c - the star system view (the ship flying inside a system): planets, orbits, ship marker, flight tick.
 *
 * Original: O01.OVL hunk 3, O1:0xF6A4..0x101E6 (2882 bytes, six functions, inline strings, one jump table).
 * The current star is looked up in the star list by its two coordinate bytes (D:A730/A731); up to 8 planets have a colour in
 * planets[] (0 = none), an orbit (orba/orbb: the two semi-axes) and a position on it (orbx/orby).  The ship position
 * shipx/shipy is in 1/45 units of the system map (0..0xca8 by 0..0x627).
 *
 *   O1:0F6A4  starclassget  the current star's class (1..7, also its colour)                                 (Ghidra: sys_get_star_tile)
 *   O1:0F6B0  sysload      find the star record, its class and the planet colours; a planet the Black Egg destroyed
 *                          (GS_OBLITERATED, oblit_pos1..3 / oblit_orbit1..3) is blanked                             (sys_load_star_planets)
 *   O1:0F87C  sysenter   place the planets on random orbit positions and the ship by entry direction (1..8, SYS_AT_ORBIT
 *                          the orbit planet_orbit, SYS_AT_SAVED the saved position); "illegal dir in system init"                (sys_init)
 *   O1:0FAE0  sysdraw      sysdraw(full, show): the whole view (star, orbits, planets, ship marker) or the ship only  (sys_draw)
 *   O1:0FD54  systick      one tick of system flight: encounter check ("Scanners Indicate Unidentified Object!"), the
 *                          background stars (hashed from the position), planets and star in the window   (sys_tick)
 *   O1:1007A  sysmove      move the ship one step in heading 1..8 (48 / 24 units); the orbit it reached 1..8, 0 none, -1 outside
 *                          (1..8) under it or -1 when outside                                      (sys_move_ship)
 */
#include "sf.h"
#include "bridge.h"
#include "cargo.h"
#include "enc.h"
#include "gfx.h"
#include "gs.h"
#include "hyper.h"
#include "planet.h"
#include "sys.h"
#include "tv.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"

extern WORD starclass;		/* D:A0D2 */
extern WORD skycolor_var;		/* D:A0D4 */
extern WORD planets[8];		/* D:A0D6 the colour of the planet in each orbit, 0 none */
extern WORD orbx[8];		/* D:A0E6 */
extern WORD orby[8];		/* D:A0F6 */
extern WORD orba[8];		/* D:A106 */
extern WORD orbb[8];		/* D:A116 */
extern WORD shipx, shipy;	/* D:A126, D:A128 */
extern BYTE shipdirty;		/* D:A12A */
extern BYTE sysredraw;		/* D:A12B */
extern WORD shipcx, shipcy;	/* D:A12C, D:A12E */
extern WORD savex, savey;	/* D:AD26, D:AD28 */
extern WORD oblit_pos1, oblit_pos2, oblit_pos3;	/* D:AD38, D:AD3A, D:AD3C */
extern UBYTE oblit_orbit1, oblit_orbit2, oblit_orbit3;	/* D:AD3E, D:AD3F, D:AD40 */

extern WORD sys_planet_color();
extern VOID enc_scatter_at_star();

WORD starclassget()
{
	return starclass;
}

VOID sysload()
{
	BYTE *planet;
	struct star *star;
	WORD sy, sx, e, n, key;

	sy = gal_y;
	sx = gal_x;
	for (hyper_star_iter_first(&star, &planet, &e, &n); hyper_star_iter_valid(&star, &planet, &e, &n) && (star->st_y != sy || star->st_x != sx); hyper_star_iter_next(&star, &planet, &e, &n))
		;
	starclass = hyper_star_class(star);
	if (in_nebula)
		skycolor_var = CLR_LTGREEN;
	else
		skycolor_var = CLR_BLACK;
	memset(planets, 0x10, 0);
	if (n < 1)
		hyper_star_next_planet(&star, &planet, &e, &n);
	for (; hyper_star_iter_valid(&star, &planet, &e, &n) && star->st_y == sy && star->st_x == sx; hyper_star_next_planet(&star, &planet, &e, &n))
		planets[n - 1] = sys_planet_color(planet);
	key = (sy << 8) + sx;
	if (key == oblit_pos1)
		planets[oblit_orbit1 - 1] = 0;
	if (key == oblit_pos2)
		planets[oblit_orbit2 - 1] = 0;
	if (key == oblit_pos3)
		planets[oblit_orbit3 - 1] = 0;
	sys_set_flare_date(800 - (gal_x << 2));
}

VOID sysenter(dir)
WORD dir;
{
	WORD i, semi_x, semi_y, semi_y_sq, off_x, off_y, k;	/* each orbit an ellipse: a random x offset and the y on it */

	sysload();
	for (i = 0; i < 8; i++) {
		if (planets[i]) {
			semi_x = (i + 1) * 4 + 2;
			semi_y = (i + 1) * 2;
			off_x = rand(semi_x);
			semi_y_sq = semi_y * semi_y * 100;
			off_y = (lib_isqrt_long((LONG) semi_y_sq - (LONG) semi_y_sq * off_x * off_x / (semi_x * semi_x)) + 5) / 10;
			orba[i] = semi_x;
			orbb[i] = semi_y;
			orbx[i] = (1 - (rand(2) << 1)) * off_x + 36;
			orby[i] = (1 - (rand(2) << 1)) * off_y + 17;
		}
	}
	enc_scatter_at_star();
	switch (dir) {
	case SYS_AT_ORBIT:
		k = planet_orbit - 1;
		shipx = orbx[k] * 45 + 20;
		shipy = orby[k] * 45 + 40;
		break;
	case SYS_AT_SAVED:
		shipx = savex;
		shipy = savey;
		break;
	case HEAD_NW:
		shipx = 45;
		shipy = 45;
		break;
	case HEAD_W:
		shipx = 45;
		shipy = 742;
		break;
	case HEAD_SW:
		shipx = 45;
		shipy = 1485;
		break;
	case HEAD_S:
		shipx = 1620;
		shipy = 1485;
		break;
	case HEAD_SE:
		shipx = 3195;
		shipy = 1485;
		break;
	case HEAD_E:
		shipx = 3195;
		shipy = 742;
		break;
	case HEAD_NE:
		shipx = 3195;
		shipy = 45;
		break;
	case HEAD_N:
		shipx = 1620;
		shipy = 45;
		break;
	default:
		Error("illegal dir in system init");
		break;
	}
	sysredraw = -1;
	shipdirty = -1;
}

VOID sysdraw(full, show)
BYTE full, show;
{
	WORD i, a, b;

	if (show) {
		scrcopy();
		setshow(0);
	}
	if (full) {
		setclip(AT(3), AT_MID(4), AT(37), AT_MID(76));
		fillrec(AT(3), AT_MID(4), AT(37), AT_MID(76), skycolor_var);
		a = AT_MID(40);
		b = AT(20);
		gfx_fill_ellipse_v(b, a, 3, 3, starclass);
		for (i = 0; i < 8; i++) {
			if (planets[i]) {
				gfx_draw_ellipse_v(b, a, orbb[i] + EX_HALF, orba[i] + EX_HALF, CLR_GREY);
				if (numplan() == 1 && pixshft() == 3)
					gfx_fill_ellipse_v(orby[i] + AT(3), orbx[i] + AT_MID(4), 2, 2, CLR_WHITE);
				else
					gfx_fill_ellipse_v(orby[i] + AT(3), orbx[i] + AT_MID(4), 2, 2, planets[i]);
			}
		}
		shipcx = shipx / 45;
		shipcy = shipy / 45;
		gfx_fill_ellipse_v(shipcy + AT(3), shipcx + AT_MID(4), 1, 1, CLR_INVERT);
		scrfull();
	} else if (shipdirty) {
		setclip(AT(3), AT_MID(4), AT(37), AT_MID(76));
		gfx_fill_ellipse_v(shipcy + AT(3), shipcx + AT_MID(4), 1, 1, CLR_INVERT);
		shipcx = shipx / 45;
		shipcy = shipy / 45;
		gfx_fill_ellipse_v(shipcy + AT(3), shipcx + AT_MID(4), 1, 1, CLR_INVERT);
		shipdirty = 0;
		scrfull();
	}
	if (show) {
		scrflip();
		setshow(-1);
	}
	bridge_set_panel_kind(PANEL_SHIP);
}

VOID systick(full, show)
BYTE full, show;
{
	WORD ax, ay, i, j, k, px, py, u, v;

	if (show) {
		scrcopy();
		setshow(0);
	}
	if ((BYTE) hour_changed() && enc_move_and_detect(gal_y, gal_x, shipy * 8 / 1575, shipx * 8 / 3240, ENC_MOVE_SYSTEM, cargo_hold_amount(OBJ_ARTIFACT, ART_DODECAHEDRON))) {
		tw_printf_sel(show, "Scanners Indicate Unidentified Object!\n");
		enc_begin();
		bridge_refresh_panel_and_menu(show);
		return;
	}
	if (full || sysredraw) {
		mainview_clip();
		mainview_fill(skycolor_var);
		ax = shipx / 72;
		ay = shipy / 60;
		for (i = 0; i < 2; i++)
			for (j = 0; j < 2; j++) {
				rand2seed(((ay + j) << 7) + ax + i);
				for (k = 0; k < 3; k++) {
					px = rand2(72) + i * 72 - (shipx - ax * 72);
					py = rand2(60) + j * 60 - (shipy - ay * 60);
					scalexy(px + AT(4), py + AT(6), &u, &v);
					fillrec(v, u, v + 1, u + 1, CLR_WHITE);
				}
			}
		ax = CELL(-380) - shipx;
		ay = 787 - shipy;
		if (ax > -144 && ax < 144 && ay > -120 && ay < 120)
			gfx_fill_ellipse_v(ay + AT(36), ax + AT(40), HALVES(60), HALVES(72), starclass);
		for (i = 0; i < 8; i++)
			if (planets[i]) {
				ax = orbx[i] * 45 + 22 - shipx;
				ay = orby[i] * 45 + 22 - shipy;
				if (ax > -72 && ax < 72 && ay > -60 && ay < 60)
					gfx_fill_ellipse_v(ay + AT(36), ax + AT(40), HALVES(20), HALVES(24), planets[i]);
			}
		Tdraw(AT(36), AT(40), TG_MAP, heading + STARS_SHIP);
		sysredraw = 0;
		scrfull();
	}
	if (show) {
		scrflip();
		setshow(-1);
	}
}

WORD sysmove(dir)
WORD dir;
{
	WORD i, hit, ax, ay;

	sysredraw = -1;
	shipdirty = -1;
	heading = dir;
	if (dir == HEAD_E || dir == HEAD_NE || dir == HEAD_SE)
		shipx += 48;
	if (dir == HEAD_W || dir == HEAD_NW || dir == HEAD_SW)
		shipx -= 48;
	if (dir == HEAD_N || dir == HEAD_NE || dir == HEAD_NW)
		shipy -= 24;
	if (dir == HEAD_S || dir == HEAD_SE || dir == HEAD_SW)
		shipy += 24;
	hit = 0;
	if (shipx < 0 || shipx > 3240 || shipy < 0 || shipy > 1575)
		hit = -1;
	for (i = 0; i < 8; i++) {
		if (planets[i]) {
			ax = orbx[i] * 45 - 2;
			ay = orby[i] * 45 + 2;
			if (shipx > ax && shipx < ax + 48 && shipy > ay && shipy < ay + 40)
				hit = i + 1;
		}
	}
	game_state_set_word(GS_SYS_X, shipx);
	game_state_set_word(GS_SYS_Y, shipy);
	return hit;
}
