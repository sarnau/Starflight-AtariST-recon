/*
 * o1_sys.c - the star system view (the ship flying inside a system): planets, orbits, ship marker, flight tick.
 *
 * Original: O01.OVL hunk 3, O1:0xF6A4..0x101E6 (2882 bytes, six functions, inline strings, one jump table).  Worker w17.
 * The current star is looked up in the star list by its two coordinate bytes (D:A730/A731); up to 8 planets have a tile in
 * planets[] (0 = none), an orbit (orba/orbb: the two semi-axes) and a position on it (orbx/orby).  The ship position
 * shipx/shipy is in 1/45 units of the system map (0..0xca8 by 0..0x627).
 *
 *   O1:0F6A4  startileget  the tile of the current star                                          (Ghidra: sys_get_star_tile)
 *   O1:0F6B0  sysload      find the star record, its tile and the planet tiles; a planet that another star's record
 *                          (D:AD38..AD3C) marks as visited is blanked                             (sys_load_star_planets)
 *   O1:0F87C  sysinit_o1   place the planets on random orbit positions and the ship by entry direction (1..8, 10 planet
 *                          number, 11 saved position); "illegal dir in system init"                (sys_init)
 *   O1:0FAE0  sysdraw      sysdraw(full, show): the whole view (star, orbits, planets, ship marker) or the ship only  (sys_draw)
 *   O1:0FD54  systick      one tick of system flight: encounter check ("Scanners Indicate Unidentified Object!"), the
 *                          background stars (hashed from the position), planets and star in the window   (sys_tick)
 *   O1:1007A  sysmove      move the ship one step in heading 1..8 (0x30 / 0x18 units), clip, return the planet number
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

extern WORD startile;		/* D:A0D2 */
extern WORD skycolor_var;		/* D:A0D4 */
extern WORD planets[8];		/* D:A0D6 */
extern WORD orbx[8];		/* D:A0E6 */
extern WORD orby[8];		/* D:A0F6 */
extern WORD orba[8];		/* D:A106 */
extern WORD orbb[8];		/* D:A116 */
extern WORD shipx, shipy;	/* D:A126, D:A128 */
extern BYTE shipdirty;		/* D:A12A */
extern BYTE sysredraw;		/* D:A12B */
extern WORD shipcx, shipcy;	/* D:A12C, D:A12E */
extern WORD savex, savey;	/* D:AD26, D:AD28 */
extern WORD visit1, visit2, visit3;	/* D:AD38, D:AD3A, D:AD3C */
extern UBYTE visplan1, visplan2, visplan3;	/* D:AD3E, D:AD3F, D:AD40 */

extern WORD sys_planet_tile();
extern VOID enc_scatter_at_star();

WORD startileget()
{
	return startile;
}

VOID sysload()
{
	BYTE *planet;
	UBYTE *rec;
	WORD sx, sy, e, n, key;

	sx = gal_x;
	sy = gal_y;
	for (hyper_star_iter_first(&rec, &planet, &e, &n); hyper_star_iter_valid(&rec, &planet, &e, &n) && (rec[0] != sx || rec[1] != sy); hyper_star_iter_next(&rec, &planet, &e, &n))
		;
	startile = hyper_star_tile(rec);
	if (in_nebula)
		skycolor_var = CLR_LTGREEN;
	else
		skycolor_var = CLR_BLACK;
	memset(planets, 0x10, 0);
	if (n < 1)
		hyper_star_next_planet(&rec, &planet, &e, &n);
	for (; hyper_star_iter_valid(&rec, &planet, &e, &n) && rec[0] == sx && rec[1] == sy; hyper_star_next_planet(&rec, &planet, &e, &n))
		planets[n - 1] = sys_planet_tile(planet);
	key = (sx << 8) + sy;
	if (key == visit1)
		planets[visplan1 - 1] = 0;
	if (key == visit2)
		planets[visplan2 - 1] = 0;
	if (key == visit3)
		planets[visplan3 - 1] = 0;
	sys_set_flare_date(0x320 - (gal_y << 2));
}

VOID sysinit_o1(dir)
WORD dir;
{
	WORD i, a, b, c, r, d, k;

	sysload();
	for (i = 0; i < 8; i++) {
		if (planets[i]) {
			a = (i + 1) * 4 + 2;
			b = (i + 1) * 2;
			r = rand(a);
			c = b * b * 100;
			d = (lib_isqrt_long((LONG) c - (LONG) c * r * r / (a * a)) + 5) / 10;
			orba[i] = a;
			orbb[i] = b;
			orbx[i] = (1 - (rand(2) << 1)) * r + 0x24;
			orby[i] = (1 - (rand(2) << 1)) * d + 0x11;
		}
	}
	enc_scatter_at_star();
	switch (dir) {
	case SYS_AT_ORBIT:
		k = planet_orbit - 1;
		shipx = orbx[k] * 0x2d + 0x14;
		shipy = orby[k] * 0x2d + 0x28;
		break;
	case SYS_AT_SAVED:
		shipx = savex;
		shipy = savey;
		break;
	case 7:
		shipx = 0x2d;
		shipy = 0x2d;
		break;
	case 6:
		shipx = 0x2d;
		shipy = 0x2e6;
		break;
	case 5:
		shipx = 0x2d;
		shipy = 0x5cd;
		break;
	case 4:
		shipx = 0x654;
		shipy = 0x5cd;
		break;
	case 3:
		shipx = 0xc7b;
		shipy = 0x5cd;
		break;
	case 2:
		shipx = 0xc7b;
		shipy = 0x2e6;
		break;
	case 1:
		shipx = 0xc7b;
		shipy = 0x2d;
		break;
	case 8:
		shipx = 0x654;
		shipy = 0x2d;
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
		gfx_ellipse_v(b, a, 3, 3, startile);
		for (i = 0; i < 8; i++) {
			if (planets[i]) {
				gfx_ellipse_v2(b, a, orbb[i] + EX_HALF, orba[i] + EX_HALF, CLR_GREY);
				if (numplan() == 1 && pixshft() == 3)
					gfx_ellipse_v(orby[i] + AT(3), orbx[i] + AT_MID(4), 2, 2, CLR_WHITE);
				else
					gfx_ellipse_v(orby[i] + AT(3), orbx[i] + AT_MID(4), 2, 2, planets[i]);
			}
		}
		shipcx = shipx / 0x2d;
		shipcy = shipy / 0x2d;
		gfx_ellipse_v(shipcy + AT(3), shipcx + AT_MID(4), 1, 1, CLR_INVERT);
		scrfull();
	} else if (shipdirty) {
		setclip(AT(3), AT_MID(4), AT(37), AT_MID(76));
		gfx_ellipse_v(shipcy + AT(3), shipcx + AT_MID(4), 1, 1, CLR_INVERT);
		shipcx = shipx / 0x2d;
		shipcy = shipy / 0x2d;
		gfx_ellipse_v(shipcy + AT(3), shipcx + AT_MID(4), 1, 1, CLR_INVERT);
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
	if ((BYTE) hour_changed() && enc_move_and_detect(gal_x, gal_y, shipy * 8 / 0x627, shipx * 8 / 0xca8, 0x9000, cargo_hold_amount(OBJ_ARTIFACT, ART_DODECAHEDRON))) {
		tw_printf_sel(show, "Scanners Indicate Unidentified Object!\n");
		enc_begin();
		bridge_refresh_panel_and_menu(show);
		return;
	}
	if (full || sysredraw) {
		mainview_clip();
		mainview_fill(skycolor_var);
		ax = shipx / 0x48;
		ay = shipy / 0x3c;
		for (i = 0; i < 2; i++)
			for (j = 0; j < 2; j++) {
				rand2seed(((ay + j) << 7) + ax + i);
				for (k = 0; k < 3; k++) {
					px = rand2(0x48) + i * 0x48 - (shipx - ax * 0x48);
					py = rand2(0x3c) + j * 0x3c - (shipy - ay * 0x3c);
					scalexy(px + AT(4), py + AT(6), &u, &v);
					fillrec(v, u, v + 1, u + 1, CLR_WHITE);
				}
			}
		ax = CELL(-380) - shipx;
		ay = 0x313 - shipy;
		if (ax > -0x90 && ax < 0x90 && ay > -0x78 && ay < 0x78)
			gfx_ellipse_v(ay + AT(36), ax + AT(40), HALVES(60), HALVES(72), startile);
		for (i = 0; i < 8; i++)
			if (planets[i]) {
				ax = orbx[i] * 0x2d + 0x16 - shipx;
				ay = orby[i] * 0x2d + 0x16 - shipy;
				if (ax > -0x48 && ax < 0x48 && ay > -0x3c && ay < 0x3c)
					gfx_ellipse_v(ay + AT(36), ax + AT(40), HALVES(20), HALVES(24), planets[i]);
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
	if (dir == 2 || dir == 1 || dir == 3)
		shipx += 0x30;
	if (dir == 6 || dir == 7 || dir == 5)
		shipx -= 0x30;
	if (dir == 8 || dir == 1 || dir == 7)
		shipy -= 0x18;
	if (dir == 4 || dir == 3 || dir == 5)
		shipy += 0x18;
	hit = 0;
	if (shipx < 0 || shipx > 0xca8 || shipy < 0 || shipy > 0x627)
		hit = -1;
	for (i = 0; i < 8; i++) {
		if (planets[i]) {
			ax = orbx[i] * 0x2d - 2;
			ay = orby[i] * 0x2d + 2;
			if (shipx > ax && shipx < ax + 0x30 && shipy > ay && shipy < ay + 0x28)
				hit = i + 1;
		}
	}
	game_state_set_word(GS_SYS_X, shipx);
	game_state_set_word(GS_SYS_Y, shipy);
	return hit;
}
