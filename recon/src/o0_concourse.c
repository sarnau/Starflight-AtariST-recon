/*
 * o0_concourse.c - the Starport concourse: the player walks a sprite over the concourse picture to a building.
 *
 * Original: O00.OVL code hunk, O0:0x4462..0x4946 (1252 bytes, one function; the last two bytes of the hunk, 0x4946..0x4948,
 * are linker padding and not part of the module).
 *
 *   O0:4462  starport_concourse   draw the concourse, then loop every 8 ticks: the walker (pose tile 0x1f + direction, +9 in the
 *                                 second half of the step cycle) takes one step towards the mouse pointer (or stays when the pointer
 *                                 has not moved yet) if the walk polygon allows it; the moving picture, the fixed foreground and
 *                                 the animated windows are redrawn inside the clip rectangle of the walker's old and new
 *                                 place; the name of the building under the walker is shown; ends on a click or key with a building
 *                                 number (see building_at, o0_walk.c); the walker position is saved in GS+2 / GS+3
 *                                                                                   (Ghidra: starport_concourse)
 * The argument says the walker starts at (8, 0) (in front of the Docking Bay ...); otherwise it resumes from GS+2/GS+3.
 * Coordinates: wy / wx are the walker's logical offsets from the screen centre (AT_MID(0)), first / second coordinate of the walk
 * polygon.  Rectangles (top, left, bottom, right): cur_* the walker sprite as drawn now (Trect), prev_* in the last frame,
 * clip_* their union.
 */
#include "sf.h"
#include "gs.h"
#include "gfx.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "port.h"
#include "coords.h"
#include "tiles.h"

extern struct {
	WORD	n;
	struct polypt pt[17];
} walkpoly;			/* D:4192 (o0_walk.c) */

BYTE polygon_test();
WORD walk_direction(), building_at(), key_to_building();
VOID Tclip();

WORD starport_concourse(docked)
BYTE docked;
{
	LONG t;
	WORD cy, cx, wy, wx, my, mx;
	WORD cur_top, cur_left, cur_bottom, cur_right;		/* the walker as drawn now (Trect) */
	WORD prev_top, prev_left, prev_bottom, prev_right;	/* ... in the last frame */
	WORD clip_top, clip_left, clip_bottom, clip_right;	/* their union, the area to redraw */
	WORD frame, anim, still, dwy, dwx, bld, dir;
	BYTE clicked, blink, beep;

	setshow(0);
	Tdraw(AT(0), AT(0), TG_SCREEN, PORT_CONCOURSE);
	TPallette(TG_SCREEN, PORT_CONCOURSE_PALETTE, -1, 0);
	moudef(NULL);
	msgopen(AT(0), 0);
	scrcopy();
	building_at(-1000, -1000);
	if (docked) {
		wy = 8;
		wx = 0;
	} else {
		wy = (UBYTE) gs_walk_y;
		wx = (UBYTE) gs_walk_x;
		if (wy > 0x7f)
			wy -= 0x100;
		if (wx > 127)
			wx -= 256;
	}
	cur_right = prev_right = 0;
	cur_bottom = prev_bottom = 0;
	cur_left = prev_left = 0;
	cur_top = prev_top = 0;
	frame = anim = still = 0;
	beep = 0;
	t = timrd();
	moupos(&my, &mx);
	unscale(AT_MID(0), AT_MID(0), my, mx, &my, &mx);
	do {
		if (cur_top) {
			if (prev_top) {
				clip_top = min(cur_top, prev_top);
				clip_left = min(cur_left, prev_left);
				clip_bottom = max(cur_bottom, prev_bottom);
				clip_right = max(cur_right, prev_right);
			} else {
				clip_top = cur_top;
				clip_left = cur_left;
				clip_bottom = cur_bottom;
				clip_right = cur_right;
			}
			Tclip(clip_top, clip_left, clip_bottom, clip_right);
			Tdraw(AT(0), AT(0), TG_SCREEN, PORT_CONCOURSE);
			Tnoclip();
		}
		clicked = mouschk(7, &cy, &cx);
		unscale(AT_MID(0), AT_MID(0), cy, cx, &cy, &cx);
		if (cy == my && cx == mx) {
			cy = wy;
			cx = wx;
		} else
			my = 10000;
		dwy = 0;
		if (cy != wy) {
			if (cy < wy)
				dwy = -1;
			else
				dwy = 1;
			if (!polygon_test(&walkpoly, wy + dwy, wx))
				dwy = 0;
		}
		dwx = 0;
		if (cx != wx) {
			if (cx < wx)
				dwx = max(cx - wx, -2);
			else
				dwx = min(2, cx - wx);
			if (!polygon_test(&walkpoly, wy + dwy, wx + dwx))
				dwx = 0;
		}
		anim++;
		blink = anim & 8;
		Tdraw(AT(27), AT(72), TG_SCREEN, blink ? PORT_LIGHT + 2 : PORT_LIGHT_DIM + 2);
		Tdraw(AT(40), AT(8), TG_SCREEN, blink ? PORT_LIGHT_DIM + 1 : PORT_LIGHT + 1);
		Tdraw(AT(41), AT(144), TG_SCREEN, blink ? PORT_LIGHT_DIM + 3 : PORT_LIGHT + 3);
		frame++;
		dir = walk_direction(wy, wx, wy + dwy, wx + dwx);
		if (dir)
			still = 0;
		else {
			still++;
			if (still < 25)
				frame = 0;
			else if (still > 35)
				still = 0;
		}
		dir += PORT_ASTRONAUT;		/* the tile for the heading (0: standing) */
		if (frame & 2)
			dir += PORT_ASTRONAUT_STEP;
		wy += dwy;
		wx += dwx;
		prev_top = cur_top;
		prev_left = cur_left;
		prev_bottom = cur_bottom;
		prev_right = cur_right;
		Trect(wy + CO_HALFMID, wx + CO_HALFMID, TG_SCREEN, dir, &cur_top, &cur_left, &cur_bottom, &cur_right);
		Tblit(wy + CO_HALFMID, wx + CO_HALFMID, TG_SCREEN, dir, TB_MASKED);
		Tdraw(AT(71), AT(128), TG_SCREEN, blink ? PORT_LIGHT + 4 : PORT_LIGHT_DIM + 4);
		Tdraw(AT(72), AT(16), TG_SCREEN, blink ? PORT_LIGHT : PORT_LIGHT_DIM);
		Tdraw(AT(80), AT(72), TG_SCREEN, blink ? PORT_LIGHT_DIM + 5 : PORT_LIGHT + 5);
		bld = building_at(wy, wx);
		scrflip();
		if (beep) {
			tickbeep();
			beep = 0;
		}
		if ((frame & 3) == 3)
			beep = -1;
		if (dir = key_to_building()) {
			bld = dir;
			clicked = -1;
		}
		while (timrd() < t + 8)
			;
		t = timrd();
	} while (!clicked || !bld);
	gs_walk_y = wy;
	gs_walk_x = wx;
	msgclose();
	return bld;
}
