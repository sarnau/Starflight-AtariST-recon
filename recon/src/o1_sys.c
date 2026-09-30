/*
 * o1_sys.c - the star system view (the ship flying inside a system): planets, orbits, ship marker, flight tick.
 *
 * Original: O01.OVL hunk 3, O1:0xF6A4..0x101E6 (2882 bytes, six functions, inline strings, one jump table).
 * The current star is looked up in the star list by its two coordinate bytes (gs.gal_y, gs.gal_x); up to 8 planets have a colour in
 * planets[] (0 = none), an orbit (orba/orbb: the two semi-axes) and a position on it (orbx/orby).  The ship position
 * shipx/shipy is in SYSMAP_UNIT (45) units per pixel of the system map: 0..SYSMAP_W by 0..SYSMAP_H (3240 x 1575).
 *
 *   O1:0F6A4  starclassget  the current star's class (1..7, also its colour)
 *   O1:0F6B0  sysload      find the star record, its class and the planet colours; a planet the Black Egg destroyed
 *                          (GS_OBLITERATED, gs.oblit_pos[0]..3 / gs.oblit_orbit[0]..3) is blanked
 *   O1:0F87C  sysenter   place the planets on random orbit positions and the ship by entry direction (1..8, SYS_AT_ORBIT
 *                          the orbit planet_orbit, SYS_AT_SAVED the saved position); "illegal dir in system init"
 *   O1:0FAE0  sysdraw      sysdraw(full, show): the whole view (star, orbits, planets, ship marker) or the ship only
 *   O1:0FD54  systick      one tick of system flight: encounter check ("Scanners Indicate Unidentified Object!"), the
 *                          background stars (hashed from the position), planets and star in the window
 *   O1:1007A  sysmove      move the ship one step in heading 1..8 (48 / 24 units); the orbit it reached 1..8, 0 none, -1 outside
 *                          (1..8) under it or -1 when outside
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

#define SYSMAP_UNIT	45		/* ship position units per pixel of the system map (72 x 35 pixels) */
#define SYSMAP_W		(72 * SYSMAP_UNIT)	/* 3240: the system's width in position units */
#define SYSMAP_H		(35 * SYSMAP_UNIT)	/* 1575 */
#define VIEW_HW		72		/* the flight view: +-72 x +-60 units around the ship; the background stars */
#define VIEW_HH		60		/* come in cells of the same size, three to a cell */
#define SYSMAP_ENTRY_S	(SYSMAP_H - 2 * SYSMAP_UNIT)	/* the ship enters at y SYSMAP_UNIT (north) .. this (south), */
							/* at x SYSMAP_UNIT .. SYSMAP_W - SYSMAP_UNIT */
#define SYSMAP_STEP_X	48		/* one move (sysmove) */
#define SYSMAP_STEP_Y	24

WORD starclassget()
{
	return starclass;
}

VOID sysload()
{
	BYTE *planet;
	struct star *star;
	WORD sy, sx, e, n, key;

	sy = gs.gal_y;
	sx = gs.gal_x;
	for (hyper_star_iter_first(&star, &planet, &e, &n); hyper_star_iter_valid(&star, &planet, &e, &n)
	    && (star->st_y != sy || star->st_x != sx); hyper_star_iter_next(&star, &planet, &e, &n))
		;
	starclass = hyper_star_class(star);
	if (gs.in_nebula)
		skycolor_var = CLR_LTGREEN;
	else
		skycolor_var = CLR_BLACK;
	memset(planets, sizeof(planets), 0);
	if (n < 1)
		hyper_star_next_planet(&star, &planet, &e, &n);
	for (; hyper_star_iter_valid(&star, &planet, &e, &n) && star->st_y == sy
	    && star->st_x == sx; hyper_star_next_planet(&star, &planet, &e, &n))
		planets[n - 1] = sys_planet_color(planet);
	key = (sy << 8) + sx;
	if (key == gs.oblit_pos[0])
		planets[gs.oblit_orbit[0] - 1] = 0;
	if (key == gs.oblit_pos[1])
		planets[gs.oblit_orbit[1] - 1] = 0;
	if (key == gs.oblit_pos[2])
		planets[gs.oblit_orbit[2] - 1] = 0;
	sys_set_flare_date(FLARE_DAY(gs.gal_x));
}

VOID sysenter(dir)
WORD dir;
{
	WORD i, semi_x, semi_y, semi_y_sq, off_x, off_y, k;	/* each orbit an ellipse: a random x offset and the y on it */

	sysload();
	for (i = 0; i < NORBITS; i++) {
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
		k = gs.planet_orbit - 1;
		shipx = orbx[k] * SYSMAP_UNIT + 20;
		shipy = orby[k] * SYSMAP_UNIT + 40;
		break;
	case SYS_AT_SAVED:
		shipx = gs.savex;
		shipy = gs.savey;
		break;
	case HEAD_NW:
		shipx = SYSMAP_UNIT;
		shipy = SYSMAP_UNIT;
		break;
	case HEAD_W:
		shipx = SYSMAP_UNIT;
		shipy = SYSMAP_ENTRY_S / 2;
		break;
	case HEAD_SW:
		shipx = SYSMAP_UNIT;
		shipy = SYSMAP_ENTRY_S;
		break;
	case HEAD_S:
		shipx = SYSMAP_W / 2;
		shipy = SYSMAP_ENTRY_S;
		break;
	case HEAD_SE:
		shipx = SYSMAP_W - SYSMAP_UNIT;
		shipy = SYSMAP_ENTRY_S;
		break;
	case HEAD_E:
		shipx = SYSMAP_W - SYSMAP_UNIT;
		shipy = SYSMAP_ENTRY_S / 2;
		break;
	case HEAD_NE:
		shipx = SYSMAP_W - SYSMAP_UNIT;
		shipy = SYSMAP_UNIT;
		break;
	case HEAD_N:
		shipx = SYSMAP_W / 2;
		shipy = SYSMAP_UNIT;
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
		for (i = 0; i < NORBITS; i++) {
			if (planets[i]) {
				gfx_draw_ellipse_v(b, a, orbb[i] + EX_HALF, orba[i] + EX_HALF, CLR_GREY);
				if (numplan() == 1 && pixshft() == 3)
					gfx_fill_ellipse_v(orby[i] + AT(3), orbx[i] + AT_MID(4), 2, 2, CLR_WHITE);
				else
					gfx_fill_ellipse_v(orby[i] + AT(3), orbx[i] + AT_MID(4), 2, 2, planets[i]);
			}
		}
		shipcx = shipx / SYSMAP_UNIT;
		shipcy = shipy / SYSMAP_UNIT;
		gfx_fill_ellipse_v(shipcy + AT(3), shipcx + AT_MID(4), 1, 1, CLR_INVERT);
		scrfull();
	} else if (shipdirty) {
		setclip(AT(3), AT_MID(4), AT(37), AT_MID(76));
		gfx_fill_ellipse_v(shipcy + AT(3), shipcx + AT_MID(4), 1, 1, CLR_INVERT);
		shipcx = shipx / SYSMAP_UNIT;
		shipcy = shipy / SYSMAP_UNIT;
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
	if (hour_changed() && enc_move_and_detect(gs.gal_y, gs.gal_x, shipy * 8 / SYSMAP_H, shipx * 8 / SYSMAP_W,
	    ENC_MOVE_SYSTEM, cargo_hold_amount(OBJ_ARTIFACT, ART_DODECAHEDRON))) {
		tw_printf_sel(show, "Scanners Indicate Unidentified Object!\n");
		enc_begin();
		bridge_refresh_panel_and_menu(show);
		return;
	}
	if (full || sysredraw) {
		mainview_clip();
		mainview_fill(skycolor_var);
		ax = shipx / VIEW_HW;
		ay = shipy / VIEW_HH;
		for (i = 0; i < 2; i++)
			for (j = 0; j < 2; j++) {
				rand2seed(((ay + j) << 7) + ax + i);
				for (k = 0; k < 3; k++) {
					px = rand2(VIEW_HW) + i * VIEW_HW - (shipx - ax * VIEW_HW);
					py = rand2(VIEW_HH) + j * VIEW_HH - (shipy - ay * VIEW_HH);
					scalexy(px + AT(4), py + AT(6), &u, &v);
					fillrec(v, u, v + 1, u + 1, CLR_WHITE);
				}
			}
		ax = CELL(-380) - shipx;
		ay = 787 - shipy;
		if (ax > -2 * VIEW_HW && ax < 2 * VIEW_HW && ay > -2 * VIEW_HH && ay < 2 * VIEW_HH)
			gfx_fill_ellipse_v(ay + AT(36), ax + AT(40), HALVES(60), HALVES(72), starclass);
		for (i = 0; i < NORBITS; i++)
			if (planets[i]) {
				ax = orbx[i] * SYSMAP_UNIT + 22 - shipx;
				ay = orby[i] * SYSMAP_UNIT + 22 - shipy;
				if (ax > -VIEW_HW && ax < VIEW_HW && ay > -VIEW_HH && ay < VIEW_HH)
					gfx_fill_ellipse_v(ay + AT(36), ax + AT(40), HALVES(20), HALVES(24), planets[i]);
			}
		Tdraw(AT(36), AT(40), TG_MAP, gs.heading + STARS_SHIP);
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
	gs.heading = dir;
	if (dir == HEAD_E || dir == HEAD_NE || dir == HEAD_SE)
		shipx += SYSMAP_STEP_X;
	if (dir == HEAD_W || dir == HEAD_NW || dir == HEAD_SW)
		shipx -= SYSMAP_STEP_X;
	if (dir == HEAD_N || dir == HEAD_NE || dir == HEAD_NW)
		shipy -= SYSMAP_STEP_Y;
	if (dir == HEAD_S || dir == HEAD_SE || dir == HEAD_SW)
		shipy += SYSMAP_STEP_Y;
	hit = SYS_STAY;
	if (shipx < 0 || shipx > SYSMAP_W || shipy < 0 || shipy > SYSMAP_H)
		hit = SYS_LEAVE;
	for (i = 0; i < NORBITS; i++) {
		if (planets[i]) {
			ax = orbx[i] * SYSMAP_UNIT - 2;
			ay = orby[i] * SYSMAP_UNIT + 2;
			if (shipx > ax && shipx < ax + 48 && shipy > ay && shipy < ay + 40)
				hit = i + 1;
		}
	}
	game_state_set_word(GS_SYS_X, shipx);
	game_state_set_word(GS_SYS_Y, shipy);
	return hit;
}
