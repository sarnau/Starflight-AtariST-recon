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
 * Coordinates: wy / wx are the walker's logical offsets from the screen centre (0x2EE0), first / second coordinate of the walk
 * polygon.  Rectangles: r1..r4 the bounds of the walker sprite as drawn now (Trect), p1..p4 those of the last frame.
 */
#include "sf.h"
#include "gs.h"

struct polypt {
	BYTE	pp_x, pp_y;
	WORD	pp_x_intercept;
};
extern struct {
	WORD	n;
	struct polypt pt[17];
} walkpoly;			/* D:4192 (o0_walk.c) */

BYTE kbchk();
LONG timrd();
BYTE polygon_test();
WORD mouschk(), max(), min(), walk_direction(), building_at(), key_to_building();
VOID setshow(), Tdraw(), TPallette(), moudef(), msgopen(), scrcopy(), moupos(), unscale(), Tclip(), Tnoclip(), Trect();
BYTE Tblit();
VOID scrflip(), tickbeep(), msgclose();

WORD starport_concourse(arg)
BYTE arg;
{
	LONG t;
	WORD cy, cx, wy, wx, my, mx;
	WORD r1, r2, r3, r4, p1, p2, p3, p4, u1, u2, u3, u4;
	WORD frame, anim, still, dwy, dwx, bld, dir;
	BYTE clicked, blink, beep;

	setshow(0);
	Tdraw(0x1f40, 0x1f40, 1, 0x1e);
	TPallette(1, 0x1d, -1, 0);
	moudef(0L);
	msgopen(0x1f40, 0);
	scrcopy();
	building_at(-1000, -1000);
	if (arg) {
		wy = 8;
		wx = 0;
	} else {
		wy = gsdata[2];
		wx = gsdata[3];
		if (wy > 0x7f)
			wy -= 0x100;
		if (wx > 0x7f)
			wx -= 0x100;
	}
	r4 = p4 = 0;
	r3 = p3 = 0;
	r2 = p2 = 0;
	r1 = p1 = 0;
	frame = anim = still = 0;
	beep = 0;
	t = timrd();
	moupos(&my, &mx);
	unscale(0x2ee0, 0x2ee0, my, mx, &my, &mx);
	do {
		if (r1) {
			if (p1) {
				u1 = min(r1, p1);
				u2 = min(r2, p2);
				u3 = max(r3, p3);
				u4 = max(r4, p4);
			} else {
				u1 = r1;
				u2 = r2;
				u3 = r3;
				u4 = r4;
			}
			Tclip(u1, u2, u3, u4);
			Tdraw(0x1f40, 0x1f40, 1, 0x1e);
			Tnoclip();
		}
		clicked = mouschk(7, &cy, &cx);
		unscale(0x2ee0, 0x2ee0, cy, cx, &cy, &cx);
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
		Tdraw(0x1f5b, 0x1f88, 1, blink ? 0x33 : 0x39);
		Tdraw(0x1f68, 0x1f48, 1, blink ? 0x38 : 0x32);
		Tdraw(0x1f69, 0x1fd0, 1, blink ? 0x3a : 0x34);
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
		dir += 0x1f;
		if (frame & 2)
			dir += 9;
		wy += dwy;
		wx += dwx;
		p1 = r1;
		p2 = r2;
		p3 = r3;
		p4 = r4;
		Trect(wy + 0x2ee0, wx + 0x2ee0, 1, dir, &r1, &r2, &r3, &r4);
		Tblit(wy + 0x2ee0, wx + 0x2ee0, 1, dir, 2);
		Tdraw(0x1f87, 0x1fc0, 1, blink ? 0x35 : 0x3b);
		Tdraw(0x1f88, 0x1f50, 1, blink ? 0x31 : 0x37);
		Tdraw(0x1f90, 0x1f88, 1, blink ? 0x3c : 0x36);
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
	gsdata[2] = wy;
	gsdata[3] = wx;
	msgclose();
	return bld;
}
