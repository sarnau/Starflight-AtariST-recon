/*
 * o0_walk.c - the Starport dispatcher and the geometry of the concourse walk.
 *
 * Original: O00.OVL code hunk, O0:0x17C2..0x1CAA (1256 bytes, six functions; strings and the two tables in the data hunk: +s).
 *
 *   O0:17C2  edge_test         does the point (x,y) lie on the walkable side of one polygon edge?  0 = blocked  (Ghidra: starport_walk_edge_test)
 *   O0:18CE  polygon_test      walk edge_test over the closed polygon; 0 if any edge blocks                  (starport_walk_polygon_test)
 *   O0:199E  building_at       which building rectangle contains the walker?  prints its name at once (both screens);
 *                              0 = none, 8 (Options) is reported as -1                                       (starport_building_at)
 *   O0:1A92  key_to_building   keyboard: first letter of a building name -> its number; ESC -1              (starport_key_to_building)
 *   O0:1B02  walk_direction    eight-way heading from (y,x) to (ty,tx), 0 when standing still (dirto with 0) (starport_walk_direction)
 *   O0:1B7C  starport_main_loop   load TLB "starport", run the screens by number until one returns outside 1..8 (see below);
 *                              it is the overlay entry ov0_starport(prev, entry) (stub D:076C) of main(): the previous mode, GM_STARPORT(_NEW)
 *                                                                                                            (starport_main_loop)
 *
 * The screen numbers (GS.sub): 1 Personnel, 2 Crew Assignment, 3 Ship Configuration, 4 Trade Depot, 5 Bank, 6 Operations,
 * 7 Docking Bay, 8 the concourse; a screen returns the next number.  starport_main_loop returns 2 when it ends with a launch (sub > 0).
 *
 * The two coordinates of the walk (the first is the screen row, drawn as y) are called x and y in the geometry code.
 *
 * Data defined here: walkpoly (D:4192), the walkable polygon of the concourse: a WORD vertex count and {BYTE x, y; WORD c}
 * records; c is the row where the edge starting at that vertex crosses column 0 (used by edge_test).  starport_bldg[] (D:41D8), the eight
 * building hotspots {BYTE x1, y1, x2, y2; BYTE *name} in the concourse's own coordinates; hover state D:9DD4/9DD6.
 */
#include "sf.h"
#include "gs.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "port.h"
#include "tiles.h"

struct bldg {
	BYTE	b_x1, b_y1, b_x2, b_y2;
	BYTE	*b_name;
};

struct {
	WORD	n;
	struct polypt pt[17];
} walkpoly = {
	17, {
	{ -7, -14, -7 }, { -7, 14, -9 }, { -3, 37, -14 }, { 3, 58, -40 }, { 12, 70, 82 }, { 17, 65, 52 },
	{ 25, 50, 40 }, { 28, 40, 33 }, { 32, 7, 32 }, { 32, -7, 33 }, { 28, -40, 39 }, { 25, -51, 51 },
	{ 18, -65, 83 }, { 12, -71, -59 }, { 6, -65, -24 }, { 0, -52, -12 }, { -4, -35, -9 } }
};

struct bldg starport_bldg[] = {
	{ -7, -8, -5, 8, "Personnel" },
	{ 4, 58, 10, 68, "Crew Assignment" },
	{ 30, -8, 32, 10, "Ship Configuration" },
	{ 21, -60, 25, -49, "Trade Depot" },
	{ 21, 49, 25, 60, "Bank" },
	{ 4, -68, 10, -58, "Operations" },
	{ 4, -13, 12, 13, "Docking Bay" },
	{ -6, -32, -3, -21, "Options" }
};

extern WORD bldg_shown;		/* D:9DD4 how long the hovered building's name has been shown */
extern WORD bldg_hover;		/* D:9DD6 building under the walker at the last call */

WORD personnel_screen(), crew_assignment_screen(), shipcfg_screen(), trade_starport_screen();
WORD bank_screen(), ops_screen(), dock_docking_bay_screen(), starport_concourse();

BYTE edge_test(x1, y1, x2, y2, c, x, y)
WORD x1, y1, x2, y2, c, x, y;
{
	register WORD t, dy, dx;

	dy = y1 - y2;
	dx = x1 - x2;
	if (dx) {
		if (x >= x1 && x <= x2 || x >= x2 && x <= x1) {
			t = (x - c) * dy;
			if ((t ^ dx) < 0)
				t -= dx >> 1;
			else
				t += dx >> 1;
			t = t / dx;
			if (x1 < x2) {
				if (t < y)
					return 0;
			} else {
				if (t > y)
					return 0;
			}
		}
	}
	if (dy) {
		if (y >= y1 && y <= y2 || y >= y2 && y <= y1) {
			t = dx * y;
			if ((dy ^ t) < 0)
				t -= dy >> 1;
			else
				t += dy >> 1;
			t = t / dy + c;
			if (y1 > y2) {
				if (t < x)
					return 0;
			} else {
				if (t > x)
					return 0;
			}
		}
	}
	return -1;
}

BYTE polygon_test(poly, x, y)
BYTE *poly;
WORD x, y;
{
	BYTE *p;
	WORD n, x1, y1, c;

	p = poly + 2;
	for (n = *(WORD *) poly; --n > 0; ) {
		x1 = p[0];
		y1 = p[1];
		c = *(WORD *) (p + 2);
		p += 4;
		if (!edge_test(x1, y1, p[0], p[1], c, x, y))
			return 0;
	}
	return edge_test(p[0], p[1], poly[2], poly[3], *(WORD *) (p + 2), x, y);
}

WORD building_at(x, y)
WORD x, y;
{
	struct bldg *p;
	WORD i;

	if (x <= -1000 || x >= 1000) {
		bldg_shown = 0;
		bldg_hover = 0;
		return 0;
	}
	for (p = starport_bldg, i = 1; i <= 8; i++, p++) {
		if (x >= p->b_x1 && x <= p->b_x2 && y >= p->b_y1 && y <= p->b_y2)
			break;
	}
	if (i > 8)
		i = 0;
	if (i != bldg_hover) {
		bldg_hover = i;
		bldg_shown = 0;
	}
	if (bldg_shown < 2) {
		if (bldg_hover)
			msg(starport_bldg[bldg_hover - 1].b_name);
		else
			msg("");
		bldg_shown++;
	}
	if (bldg_hover == 8)
		bldg_hover = -1;
	return bldg_hover;
}

WORD key_to_building()
{
	struct bldg *p;
	WORD i;
	BYTE key;

	while (kbd_stat()) {
		key = keyget();
		key = (BYTE) toupper(key);
		if (key == K_ESC)
			return -1;
		for (p = starport_bldg, i = 1; i <= 8; i++, p++) {
			if (key == *p->b_name)
				return i;
		}
	}
	return 0;
}

WORD walk_direction(y, x, ty, tx)
WORD y, x, ty, tx;
{
	if (ty < y) {
		if (tx < x)
			return 7;
		if (tx > x)
			return 1;
		return 8;
	}
	if (ty > y) {
		if (tx < x)
			return 5;
		if (tx > x)
			return 3;
		return 4;
	}
	if (tx < x)
		return 6;
	if (tx > x)
		return 2;
	return 0;
}

BYTE starport_main_loop(prev, entry)
WORD prev, entry;
{
	WORD sub, last;

	TLoad('A', "starport", TG_SCREEN);
	if (prev == GM_BRIDGE || prev == GM_BRIDGE_EMBARK)
		sub = SP_CONCOURSE;
	else
		sub = gs_sub;
	last = SP_CONCOURSE;
	while (sub > 0 && sub <= SP_CONCOURSE) {
		last = sub;
		if (sub != SP_CONCOURSE)
			Tmouse(TG_ALWAYS, AL_POINTER);
		switch (sub) {
		case SP_PERSONNEL:
			sub = personnel_screen();
			break;
		case SP_CREW_ASSIGN:
			sub = crew_assignment_screen();
			break;
		case SP_SHIPCFG:
			sub = shipcfg_screen();
			break;
		case SP_TRADE:
			sub = trade_starport_screen();
			break;
		case SP_BANK:
			sub = bank_screen();
			break;
		case SP_OPS:
			sub = ops_screen();
			break;
		case SP_CONCOURSE:
			sub = starport_concourse(entry == GM_STARPORT && prev == GM_BRIDGE);
			break;
		case SP_DOCK:
			sub = dock_docking_bay_screen();
			break;
		}
		prev = GM_STARPORT;
	}
	gs_sub = last;
	Tfree(TG_SCREEN);
	return sub > 0 ? GM_BRIDGE : GM_OPTIONS;
}
