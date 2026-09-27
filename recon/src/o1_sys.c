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
 *   O1:0F87C  sysinit      place the planets on random orbit positions and the ship by entry direction (1..8, 10 planet
 *                          number, 11 saved position); "illegal dir in system init"                (sys_init)
 *   O1:0FAE0  sysdraw      sysdraw(full, show): the whole view (star, orbits, planets, ship marker) or the ship only  (sys_draw)
 *   O1:0FD54  systick      one tick of system flight: encounter check ("Scanners Indicate Unidentified Object!"), the
 *                          background stars (hashed from the position), planets and star in the window   (sys_tick)
 *   O1:1007A  sysmove      move the ship one step in heading 1..8 (0x30 / 0x18 units), clip, return the planet number
 *                          (1..8) under it or -1 when outside                                      (sys_move_ship)
 */
#include "sf.h"

extern UBYTE gal_x, gal_y;	/* D:A730, D:A731 */
extern WORD startile;		/* D:A0D2 */
extern WORD skycolor;		/* D:A0D4 */
extern WORD planets[8];		/* D:A0D6 */
extern WORD orbx[8];		/* D:A0E6 */
extern WORD orby[8];		/* D:A0F6 */
extern WORD orba[8];		/* D:A106 */
extern WORD orbb[8];		/* D:A116 */
extern WORD shipx, shipy;	/* D:A126, D:A128 */
extern BYTE shipdirty;		/* D:A12A */
extern BYTE sysredraw;		/* D:A12B */
extern WORD shipcx, shipcy;	/* D:A12C, D:A12E */
extern UBYTE heading;		/* D:AD24 */
extern UBYTE planet_orbit;		/* D:AD25 */
extern WORD savex, savey;	/* D:AD26, D:AD28 */
extern WORD visit1, visit2, visit3;	/* D:AD38, D:AD3A, D:AD3C */
extern UBYTE visplan1, visplan2, visplan3;	/* D:AD3E, D:AD3F, D:AD40 */
extern BYTE in_nebula;		/* D:AD36 */

extern VOID starfirst(), starnext(), planfirst(), sysparam(), memset_n(), Error();
extern BYTE starmore();
extern WORD startileof(), plantile(), rnd(), dice(), isqrt();
extern VOID encinit(), scrcopy(), setshow(), scrflip(), scrclip(), scrnoclip(), fillrec(), fillmain(), vidclear(), drawtile();
extern VOID drawring(), Tdim(), scalexy(), rand2seed(), msgshow(), encstart(), encmode(), setvar(), game_set_var_1066();
extern WORD numplan(), plane_max(), rand2();
extern BYTE encdue(), encounter();

WORD startileget()
{
	return startile;
}

VOID sysload()
{
	LONG p4;
	UBYTE *rec;
	WORD sx, sy, e, n, key;

	sx = gal_x;
	sy = gal_y;
	for (starfirst(&rec, &p4, &e, &n); starmore(&rec, &p4, &e, &n) && (rec[0] != sx || rec[1] != sy); starnext(&rec, &p4, &e, &n))
		;
	startile = startileof(rec);
	if (in_nebula)
		skycolor = 5;
	else
		skycolor = 0;
	memset_n(planets, 0x10, 0);
	if (n < 1)
		planfirst(&rec, &p4, &e, &n);
	for (; starmore(&rec, &p4, &e, &n) && rec[0] == sx && rec[1] == sy; planfirst(&rec, &p4, &e, &n))
		planets[n - 1] = plantile(p4);
	key = (sx << 8) + sy;
	if (key == visit1)
		planets[visplan1 - 1] = 0;
	if (key == visit2)
		planets[visplan2 - 1] = 0;
	if (key == visit3)
		planets[visplan3 - 1] = 0;
	sysparam(0x320 - (gal_y << 2));
}

VOID sysinit(dir)
WORD dir;
{
	WORD i, a, b, c, r, d, k;

	sysload();
	for (i = 0; i < 8; i++) {
		if (planets[i]) {
			a = (i + 1) * 4 + 2;
			b = (i + 1) * 2;
			r = rnd(a);
			c = b * b * 100;
			d = (isqrt((LONG) c - (LONG) c * r * r / (a * a)) + 5) / 10;
			orba[i] = a;
			orbb[i] = b;
			orbx[i] = (1 - (rnd(2) << 1)) * r + 0x24;
			orby[i] = (1 - (rnd(2) << 1)) * d + 0x11;
		}
	}
	encinit();
	switch (dir) {
	case 10:
		k = planet_orbit - 1;
		shipx = orbx[k] * 0x2d + 0x14;
		shipy = orby[k] * 0x2d + 0x28;
		break;
	case 11:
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
		scrclip(0x1f43, 0x2ee4, 0x1f65, 0x2f2c);
		fillrec(0x1f43, 0x2ee4, 0x1f65, 0x2f2c, skycolor);
		a = 0x2f08;
		b = 0x1f54;
		drawtile(b, a, 3, 3, startile);
		for (i = 0; i < 8; i++) {
			if (planets[i]) {
				drawring(b, a, orbb[i] + 0xfa0, orba[i] + 0xfa0, 9);
				if (numplan() == 1 && plane_max() == 3)
					drawtile(orby[i] + 0x1f43, orbx[i] + 0x2ee4, 2, 2, 1);
				else
					drawtile(orby[i] + 0x1f43, orbx[i] + 0x2ee4, 2, 2, planets[i]);
			}
		}
		shipcx = shipx / 0x2d;
		shipcy = shipy / 0x2d;
		drawtile(shipcy + 0x1f43, shipcx + 0x2ee4, 1, 1, 0x81);
		scrnoclip();
	} else if (shipdirty) {
		scrclip(0x1f43, 0x2ee4, 0x1f65, 0x2f2c);
		drawtile(shipcy + 0x1f43, shipcx + 0x2ee4, 1, 1, 0x81);
		shipcx = shipx / 0x2d;
		shipcy = shipy / 0x2d;
		drawtile(shipcy + 0x1f43, shipcx + 0x2ee4, 1, 1, 0x81);
		shipdirty = 0;
		scrnoclip();
	}
	if (show) {
		scrflip();
		setshow(-1);
	}
	game_set_var_1066(3);
}

VOID systick(full, show)
BYTE full, show;
{
	WORD ax, ay, i, j, k, px, py, u, v;

	if (show) {
		scrcopy();
		setshow(0);
	}
	if (encdue() && encounter(gal_x, gal_y, shipy * 8 / 0x627, shipx * 8 / 0xca8, 0x9000, dice(2, 12))) {
		msgshow(show, "Scanners Indicate Unidentified Object!\n");
		encstart();
		encmode(show);
		return;
	}
	if (full || sysredraw) {
		vidclear();
		fillmain(skycolor);
		ax = shipx / 0x48;
		ay = shipy / 0x3c;
		for (i = 0; i < 2; i++)
			for (j = 0; j < 2; j++) {
				rand2seed(((ay + j) << 7) + ax + i);
				for (k = 0; k < 3; k++) {
					px = rand2(0x48) + i * 0x48 - (shipx - ax * 0x48);
					py = rand2(0x3c) + j * 0x3c - (shipy - ay * 0x3c);
					scalexy(px + 0x1f44, py + 0x1f46, &u, &v);
					fillrec(v, u, v + 1, u + 1, 1);
				}
			}
		ax = 0x654 - shipx;
		ay = 0x313 - shipy;
		if (ax > -0x90 && ax < 0x90 && ay > -0x78 && ay < 0x78)
			drawtile(ay + 0x1f64, ax + 0x1f68, 0xfdc, 0xfe8, startile);
		for (i = 0; i < 8; i++)
			if (planets[i]) {
				ax = orbx[i] * 0x2d + 0x16 - shipx;
				ay = orby[i] * 0x2d + 0x16 - shipy;
				if (ax > -0x48 && ax < 0x48 && ay > -0x3c && ay < 0x3c)
					drawtile(ay + 0x1f64, ax + 0x1f68, 0xfb4, 0xfb8, planets[i]);
			}
		Tdim(0x1f64, 0x1f68, 2, heading + 1);
		sysredraw = 0;
		scrnoclip();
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
	setvar(0xb5a, shipx);
	setvar(0xb5c, shipy);
	return hit;
}
