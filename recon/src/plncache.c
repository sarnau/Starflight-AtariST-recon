/*
 * plncache.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: plnacre2, plndraw, plnsite, gfxframe, plncache.
 */
#include "sf.h"
#include "planet.h"
#include "sys.h"
#include "bridge.h"
#include "gfx.h"
#include "snd.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"

/*
 * plnacre2: generating one acre block into the acre cache (driver of plnacre.c).
 * Starflight specific.
 *
 * Original: STARFLT.AGO hunk 0, C:0x10558..0x1078A (562 bytes).
 * Coordinates: (py, px) are planet coordinates, py in units of 48 along the map rows (24 rows) and px in units of 24 along the
 * map columns (48 columns, the range wraps at 1152).
 *
 *   C:10558  acregenerate (Ghidra: planet_acre_generate)  take the four map values around (py, px) (columns wrap, rows clamp),
 *                                                          put them into the corners of the 49 x 25 grid at buf, interpolate the
 *                                                          edges (acreedges), set the centre to the average of the edge midpoints, then fill
 *   C:106EC  acreblock    (planet_acre_block_gen)          one block: align the coordinates, seed, clear a grid, generate, store to a slot
 *   C:10760  acreblockw   (planet_acre_gen_wrap)           the same after wrapping a negative px
 */
VOID acreedges(), acrefill(), acrestore(), posacre();
VOID acregenerate();

VOID acregenerate(buf, py, px)
UBYTE *buf;
WORD py, px;
{
	WORD c0, c1, c2, c3, row, col, col2, row2;

	acregrid = buf;
	posacre(py, px, &row, &col);
	row2 = row + 1;
	if (row < 0) {
		row = 0;
		row2 = 0;
	}
	if (row >= MAP_H - 1) {
		row = MAP_H - 1;
		row2 = MAP_H - 1;
	}
	if (col < 0)
		col += MAP_W;
	if (col >= MAP_W)
		col -= MAP_W;
	col2 = (col + 1) % MAP_W;
	c0 = acregrid[0] = elevmap[row * 48L + col];
	c1 = acregrid[ACRE_W] = elevmap[row * 48L + col2];
	c2 = acregrid[ACRE_H * ACREGRID_W] = elevmap[row2 * 48L + col];
	c3 = acregrid[ACRE_H * ACREGRID_W + ACRE_W] = elevmap[row2 * 48L + col2];
	acreedges(py, px, c0, c1, c2, c3);
	acregrid[ACRE_H / 2 * ACREGRID_W + ACRE_W / 2] = (acregrid[ACRE_W / 2] + acregrid[ACRE_H / 2 * ACREGRID_W] +
	    acregrid[ACRE_H * ACREGRID_W + ACRE_W / 2] + acregrid[ACRE_H / 2 * ACREGRID_W + ACRE_W]) >> 2;
	seedacre(py, px);
	acrefill(c0, c1, c2, c3);
}

VOID acreblock(seed, py, px, slot)
WORD seed, py, px, slot;
{
	UBYTE buf[ACREGRID_SIZE];

	if (px < 0)
		px += SURF_W;
	planseed = seed;
	lsrand(seed);
	px = px / ACRE_W * ACRE_W;
	py = py / ACRE_H * ACRE_H;
	memset(buf, ACREGRID_SIZE, 0);
	acregenerate(buf, py, px);
	acrestore(buf, slot);
}

VOID acreblockw(py, px, slot, seed)
WORD py, px, slot, seed;
{
	if (px < 0)
		px += SURF_W;
	acreblock(seed, py, px, slot);
}

/*
 * plndraw: drawing the planet overview map (48 x 24 cells of 1 x 1 virtual unit) and the site cursor helpers.
 * Starflight specific.  Virtual coordinates: the map occupies rows AT(4).. and columns AT_MID(10).. of the game's
 * virtual screen space (fillrec / gfx_frame_v scale them).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1078A..0x10B02 (888 bytes).
 *
 *   C:1078A  drawmap    (Ghidra: planet_draw_map)          every map cell as one coloured cell through the palette row, then a frame
 *   C:10870  drawlegend (planet_draw_legend)               frame and eight colour bars (palette row reversed)
 *   C:108E6  curcross   (planet_map_cursor_cross)          a cross: one full-height line at x and one full-width line at y (colour 0x82)
 *   C:10936  curbox     (planet_map_cursor_box)            two crosses (old and new position)
 *   C:109CA  curmouse   (planet_cursor_from_mouse)         mouse position -> planet coordinates (0..1151), plus keyboard offsets
 *   C:10AA2  coordmap   (planet_coord_to_minimap)          planet coordinates -> map cell position
 *   C:10ADA  curidle    (planet_cursor_idle_timer)         true once every 0x24 ticks
 * The colour index of drawmap is the elevation macro (e - 0x6a) / 20 clamped to 0..7 expanded in place.
 */
extern LONG curtime;			/* D:9338 */

VOID frame_v();
LONG _ldiv();

VOID drawmap()
{
	WORD row, col, v;

	select_palette();
	for (row = 0; row < MAP_H; row++) {
		for (col = 0; col < MAP_W; col++) {
			v = elevmap[row * 48L + col];
			v = palrow[(v - 0x6a) / 20 <= 0 ? 0 : ((v - 0x6a) / 20 >= 7 ? 7 : (v - 0x6a) / 20)];
			fillrec(row + AT(4), col + AT_MID(10), row + AT(5), col + AT_MID(11), v);
		}
	}
	frame_v(AT(4), AT_MID(10), AT(28), AT_MID(58), CLR_BLACK);
}

VOID drawlegend()
{
	WORD i, y, v;

	select_palette();
	y = AT(4);
	frame_v(AT(4), AT_MID(66), AT(28), AT_MID(74), CLR_BLACK);
	for (i = 0; i < 8; i++, y += 3) {
		v = *(palrow + 7 - i);
		fillrec(y, AT_MID(66), y + 3, AT_MID(74), v);
	}
}

VOID curcross(y, x)
WORD y, x;
{
	y += AT(4);
	x += AT_MID(10);
	fillrec(AT(4), x, AT(28), x + 1, (CLR_XOR | CLR_RED));
	fillrec(y, AT_MID(10), y + 1, AT_MID(58), (CLR_XOR | CLR_RED));
}

VOID curbox(y0, x0, y1, x1)
WORD y0, x0, y1, x1;
{
	y0 += AT(4);
	x0 += AT_MID(10);
	fillrec(AT(4), x0, AT(28), x0 + 1, (CLR_XOR | CLR_RED));
	fillrec(y0, AT_MID(10), y0 + 1, AT_MID(58), (CLR_XOR | CLR_RED));
	y1 += AT(4);
	x1 += AT_MID(10);
	fillrec(AT(4), x1, AT(28), x1 + 1, (CLR_XOR | CLR_RED));
	fillrec(y1, AT_MID(10), y1 + 1, AT_MID(58), (CLR_XOR | CLR_RED));
}

VOID curmouse(py, px)
WORD *py, *px;
{
	WORD my, mx;
	LONG ly, lx;

	moupos(&my, &mx);
	ly = my;
	lx = mx;
	mx = min((WORD) (lx * SURF_W / scaleb), SURF_W - 1);
	my = ly * SURF_H / scalea;
	mx += kbdx * 3;
	my += kbdy * 6;
	if (my >= SURF_H / 2)
		my += 7;
	if (mx > SURF_W / 2)
		mx += 3;
	*py = max(0, min(my, SURF_H - 1));
	*px = max(0, min(mx, SURF_W - 1));
}

VOID coordmap(y, x, oy, ox)
WORD y, x, *oy, *ox;
{
	*oy = (y + (ACRE_H / 2 - 1)) / ACRE_H + AT(4);
	*ox = (x + (ACRE_W / 2 - 1)) / ACRE_W + AT_MID(10);
}

BYTE curidle()
{
	if (curtime < timrd()) {
		curtime = timrd() + 0x24;
		return -1;
	}
	return 0;
}

/*
 * plnsite: interactive landing-site selection on the planet overview map.
 * Starflight specific.
 *
 * Original: STARFLT.AGO hunk 0, C:0x10B02..0x10DC2 (704 bytes, inline strings).
 *
 *   C:10B02  cursel     (Ghidra: planet_cursor_select)   the cursor loop: arrow keys (each press moves the cursor by one key step) or the
 *                                                        mouse; prints "%2d%c x %3d%c" (latitude / longitude) at the bottom of the
 *                                                        map, redraws the site box when the map cell changed and flashes the artifact
 *                                                        marker while the cursor rests; Return or a mouse button ends it.  The result
 *                                                        is the planet coordinate pair (py, px).
 *   C:10D1C  sitechoose (land_choose_site_ui)            prompt "Move mouse to choose site, then press any mouse button.", run cursel,
 *                                                        store the position in the two planet position registers
 * Globals: kbdx/kbdy key offsets (D:2A52/2A54), oldx/oldy the cursor cell drawn last (D:2A56/2A58), newx/newy the cell now
 * (D:2A5A/2A5C), scalea/scaleb the screen size (D:9334/9336).
 */
/* data moved here from the data-only modules of the relink */
/* D:2A52 2 bytes - site cursor: keyboard offset in map columns (Right/Left keys); cleared at the start of the selection */
WORD kbdx = 0;

/* D:2A54 2 bytes - site cursor: keyboard offset in map rows (Up/Down keys) */
WORD kbdy = 0;

/* D:2A56 2 bytes - site cursor: map cell column drawn last (initial 24) */
WORD oldx = MAP_W / 2;

/* D:2A58 2 bytes - site cursor: map cell row drawn last (initial 12) */
WORD oldy = MAP_H / 2;

/* D:2A5A 2 bytes - site cursor: map cell column now (scratch) */
WORD newx = MAP_W / 2;

/* D:2A5C 2 bytes - site cursor: map cell row now (scratch) */
WORD newy = MAP_H / 2;

/* D:2A5E 8 bytes - seed of the local LCG lseed = lseed*0x7abd+0x1b0f (initial 0xFFFB) */
UWORD lseed[4] = { 65531, 1546, 270, 1280 };

/* D:2A66 48 bytes - terrain palette rows: 6 planet classes x 8 colours (elevation level 0..7) */
BYTE paltab[48] = { 15, 14, 13, 12, 11, 4, 10, 1, 7, 15, 14, 13, 12, 11, 10, 1, 7, 15, 14, 13, 12, 11, 10, 1, 15, 14, 13, 12, 11, 10, 4, 1, 7, 15, 14, 13, 12, 11, 10, 1, 14, 14, 14, 14, 14, 14, 14, 14 };

/* D:2A96 10 bytes - midpoint displacement range per recursion depth of the planet map (5f 3c 27 19 0f 09 05 03 01 01) */
BYTE spread[10] = { 95, 60, 39, 25, 15, 9, 5, 3, 1, 1 };

/* D:2AA0 8 bytes - the same for the acre grid (22 14 0d 09 06 06 06 00) */
BYTE acrespread[8] = { 34, 20, 13, 9, 6, 6, 6, 0 };

extern WORD oldx, oldy;		/* D:2A56, D:2A58 */
extern WORD newx, newy;		/* D:2A5A, D:2A5C */

VOID curcross(), curbox(), curmouse();

VOID cursel(ppy, ppx)
WORD *ppy, *ppx;
{
	WORD b, a, t, ns, ew, lon, lat, pb, pa, key;

	pb = -1;
	pa = -1;
	b = 0;
	a = 0;
	kbdx = 0;
	kbdy = 0;
	key = 0;
	mourest();
	scalea = scrhigh();
	scaleb = scrwide();
	setshow(-1);
	curcross(oldy, oldx);
	for (;;) {
		if (mouflag())
			break;
		if (kbd_stat()) {
			switch (key = keyget()) {
			case K_RIGHT:
				kbdx++;
				break;
			case K_LEFT:
				kbdx--;
				break;
			case K_UP:
				kbdy--;
				break;
			case K_DOWN:
				kbdy++;
				break;
			case K_RETURN:
				break;
			default:
				bonk();
				break;
			}
		}
		if (key == K_RETURN)
			break;
		curmouse(&a, &b);
		if (a == pa && b == pb) {
			if (curidle())
				planet_artifact_flash();
		}
		lat = a;
		lon = b;
		latlong(&lat, &lon, &ns, &ew);
		prntat(AT(33), AT_MID(12), TX_INVERSE, "%2d%c x %3d%c", lat, lat == 0 ? ' ' : (ns ? 'N' : 'S'),
		    lon, lon == 0 ? ' ' : (ew ? 'W' : 'E'));
		newy = (a + (ACRE_H / 2 - 1)) / ACRE_H;
		newx = (b + (ACRE_W / 2 - 1)) / ACRE_W;
		if (oldx != newx || oldy != newy) {
			setshow(0);
			scrcopy();
			curbox(oldy, oldx, newy, newx);
			scrflip();
			setshow(-1);
		}
		oldy = newy;
		oldx = newx;
		pa = a;
		pb = b;
	}
	curcross(oldy, oldx);
	mouschk(7, &t, &t);
	moudraw();
	*ppy = a;
	*ppx = b;
}

VOID sitechoose(ppy, ppx)
WORD *ppy, *ppx;
{
	WORD b, a;

	b = SURF_W / 2;
	a = SURF_H / 2;
	tw_clear();
	tw_printf("Move mouse to choose site,\n");
	tw_printf("then press any mouse button.\n");
	scrcopy();
	cursel(&a, &b);
	setshow(-1);
	ship_set_map_pos(a, b);
	tv_set_pos(a, b);
	*ppy = a;
	*ppx = b;
}

/*
 * gfxframe: a rectangular frame in virtual coordinates.
 * Starflight specific.
 *
 * Original: STARFLT.AGO hunk 0, C:0x10DC2..0x10E7A (184 bytes).
 *
 *   C:10DC2  frame_v   (Ghidra: gfx_frame_v)   frame_v(y0, x0, y1, x1, colour): scale both corners to screen coordinates, then draw
 *                                              the four bars (1 / 2 pixels wide) around the rectangle with fillrec
 */
VOID frame_v(y0, x0, y1, x1, colour)
WORD y0, x0, y1, x1, colour;
{
	scalexy(y0, x0, &y0, &x0);
	scalexy(y1, x1, &y1, &x1);
	fillrec(y0 - 1, x0 - 2, y0, x1 + 2, colour);
	fillrec(y0, x0 - 2, y1, x0, colour);
	fillrec(y1, x0 - 2, y1 + 1, x1 + 2, colour);
	fillrec(y0, x1, y1, x1 + 2, colour);
}

/*
 * plncache: the acre cache: 8 slots of 48 x 24 terrain bytes around the ship's planet position, loaded on demand.
 * Starflight specific.
 *
 * Original: STARFLT.AGO hunk 0, C:0x10E7A..0x11264 (1002 bytes, inline error strings).
 * Slots 0..3 hold the 2 x 2 block around the position, slots 4..7 are single acres loaded when the ship moves out of the block.
 * acrewin[slot] is the planet position (y, x) of the acre's corner, ACREWIN_EMPTY (0x7fff) = empty.
 *
 *   C:10E7A  cachereset (Ghidra: planet_acre_cache_reset)   all origins empty
 *   C:10EB6  loadblock  (planet_acre_load_block)            choose the block origin from the position and the per-mode acre size,
 *                                                           generate the four acres (acreblockw), optionally hand each to an overlay
 *                                                           function (planet_populate_box)
 *   C:1103C  posacre    (planet_pos_to_acre)                y / ACRE_H, x / ACRE_W: the map cell
 *   C:11064  latlong    (planet_pos_to_latlong)             planet position -> degrees (latitude 0..90, longitude 0..180) + flags
 *                                                           (1 = north / west side); the arguments are pointers, updated in place
 *   C:11106  blockptr   (planet_acre_block_ptr)             pointer into the 2 x 2 block (flags bit 1 = lower row, bit 0 = right column)
 *   C:111DA  slotptr    (planet_acre_slot_ptr)              pointer into a cache slot
 */
VOID cachereset()
{
	WORD i;

	for (i = 0; i < CACHE_SLOTS; i++) {
		acrewin[i][1] = ACREWIN_EMPTY;
		acrewin[i][0] = ACREWIN_EMPTY;
	}
}

VOID loadblock(seed, py, px, flag)
WORD seed, py, px;
BYTE flag;
{
	WORD i, j, slot, y0, x0;

	if (py < 0)
		py -= ACRE_H;
	y0 = py / ACRE_H * ACRE_H;
	if (py - y0 < viewdim[viewmode][0] / 2)
		y0 -= ACRE_H;
	x0 = px / ACRE_W * ACRE_W;
	if (px - x0 < viewdim[viewmode][1] / 2)
		x0 -= ACRE_W;
	if (x0 < 0)
		x0 += SURF_W;
	if (x0 >= SURF_W)
		x0 -= SURF_W;
	cachereset();
	acrewin[0][0] = y0;
	py = y0;
	acrewin[0][1] = x0;
	px = x0;
	for (i = 0; i < 2; i++) {
		x0 = px;
		for (j = 0; j < 2; j++) {
			slot = i * 2 + j;
			acreblockw(y0, x0, slot, seed);
			x0 += ACRE_W;
			if (x0 >= SURF_W)
				x0 -= SURF_W;
		}
		y0 += ACRE_H;
	}
	if (!flag)
		return;
	y0 = py;
	for (i = 0; i < 2; i++) {
		x0 = px;
		for (j = 0; j < 2; j++) {
			planet_populate_box(y0, x0);
			x0 += ACRE_W;
			if (x0 >= SURF_W)
				x0 -= SURF_W;
		}
		y0 += ACRE_H;
	}
}

VOID posacre(y, x, oy, ox)
WORD y, x, *oy, *ox;
{
	*oy = y / ACRE_H;
	*ox = x / ACRE_W;
}

VOID latlong(pa, pb, pns, pew)
WORD *pa, *pb, *pns, *pew;
{
	WORD t1, t2;

	t1 = *pa;
	t2 = *pb;
	t1 -= SURF_H / 2;
	t2 -= SURF_W / 2;
	if (*pns = t1 < 0)
		t1 = -t1;
	else
		t1++;
	if (*pew = t2 < 0)
		t2 = -t2;
	else
		t2++;
	*pa = min(90, t1 * 5 / 32);
	*pb = min(180, t2 * 5 / 16);
}

BYTE *blockptr(flags, y, x)
WORD flags, y, x;
{
	WORD o1, o2;

	if ((y = y % ACRE_H) < 0)
		y += ACRE_H;
	if ((x = x % ACRE_W) < 0)
		x += ACRE_W;
	o1 = (flags & 2 ? CACHE_LOWER : 0) + y * 2 * ACRE_W;
	o2 = (flags & 1 ? ACRE_W : 0) + x % ACRE_W;
	if (o1 + o2 < 0 || o1 + o2 >= CACHE_BLOCK)
		Error("Invalid acre offset %d", o1 + o2);
	return (LONG) o1 + o2 + acrecache;
}

BYTE *slotptr(slot, y, x)
WORD slot, y, x;
{
	if ((y = y % ACRE_H) < 0)
		y += ACRE_H;
	if ((x = x % ACRE_W) < 0)
		x += ACRE_W;
	if (slot < 0 || slot >= CACHE_SLOTS)
		Error("Invalid acre %d", slot);
	return (LONG) (slot * ACRE_SIZE) + (LONG) (y * ACRE_W) + x + acrecache;
}
