/*
 * o2_planet_draw.c - draw the objects of a box as icons (or as small boxes) on the surface map.
 * Inline strings (the two Error messages).  struct boxobj: planet.h; struct species: creature.h.
 *
 * Original: O02.OVL, O2:0x3A94..0x41D0 (1852 bytes, one function).  The map is drawn with Tdraw(y, x, 2, icon) (tile set 2 = the
 * icon tiles) or, for mode VM_FAR, as boxes with fillrec.  The screen position of a cell (cy, cx) is
 *     y = (cy - y0 + 1) * dy + sy0        x = (cx - x0) * dx + sx0
 *
 *   O2:3A94  planet_draw_objects   ENTRY: planet_draw_objects(y0, x0, hy, wx, sy0, sx0, dy, dx, mode): draw the TV marker (icon
 *                                  25) and every object of the box that lies in the window [y0, y0 + hy) x [x0, x0 + wx).
 *                                  Icon numbers: creature 19 dead / species icon / 17 / 18 (by mode), item 21 / 27,
 *                                  ruin 23 / 24, 22 (type 2; type 7 is never made), specimen 20; +32 (IC_SMALL) when
 *                                  mode is non-zero.
 */
#include "sf.h"
#include "planet.h"
#include "creature.h"
#include "gfx.h"
#include "sys.h"
#include "tv.h"
#include "txt.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"

#define YPOS(c)		(((c) - y0 + 1) * dy + sy0)
#define XPOS(c)		(((c) - x0) * dx + sx0)
#define OFS		(mode ? IC_SMALL : 0)

VOID planet_draw_objects(y0, x0, hy, wx, sy0, sx0, dy, dx, mode)
WORD y0, x0, hy, wx, sy0, sx0, dy, dx, mode;
{
	register struct boxobj *p;
	register WORD cx, cy;
	WORD box;
	WORD tvbox;
	WORD icon;
	struct boxobj *obj;
	struct species *sp;
	BYTE hidden;
	WORD tx;
	WORD ty;

#ifdef AMIGA				/* the Amiga's debug checks: the area must stay inside one box */
	if (y0 % BOX_H + hy > BOX_H)
		Error("drawhigh %d %d %d %d", y0, x0, hy, wx);
	if (x0 % BOX_W + wx > BOX_W)
		Error("drawwide %d %d %d %d", y0, x0, hy, wx);
#endif
	if (y0 < 0) {
		hy += y0;
		if (hy < 0)
			return;
		y0 = 0;
#ifdef AMIGA
	} else if (y0 > SURF_H - 1)
		return;
	if (x0 < 0)
		x0 += SURF_W;
	else if (x0 >= SURF_W)
		x0 = x0 % SURF_W;
#else
	} else if (y0 >= SURF_H)
		return;
	if (x0 < 0)
		x0 += SURF_W;
	else if (x0 >= SURF_W)
		x0 -= SURF_W;
#endif
	if (!creature_box_from_xy(y0, x0, &box))
		return;
	x0 = x0 % BOX_W;
	y0 = y0 % BOX_H;
	mainview_clip();
	ship_get_map_pos(&ty, &tx);
	if (!creature_box_from_xy(ty, tx, &tvbox)) {
		Tnoclip();
		return;
	}
	if (tvbox == box) {
		tx = tx % BOX_W;
		ty = ty % BOX_H;
		if (x0 <= tx && tx < x0 + wx && ty >= y0 && ty < y0 + hy)
			Tdraw(YPOS(ty), XPOS(tx), TG_MAP, OFS + IC_TV);
	}
	for (p = creature_box_first(box); creature_box_more(p); p = creature_record_next(p)) {
		if (p->ao_type == OBJ_NONE) {
			Error("BAD ICON class = 0");
			Tnoclip();
			return;
		}
		cx = tx = p->ao_x;
		cy = ty = p->ao_y;
		if (x0 <= cx && cx < x0 + wx && cy >= y0 && cy < y0 + hy) {
			switch (p->ao_type) {
			case OBJ_CREATURE:
				obj = p;
				sp = creature_species_ptr(obj->ao_kind);
				if (obj->ao_hp == 0)
					hidden = -1;
				else
					hidden = 0;
				if (mode <= VM_MID) {
					if (hidden)
						Tdraw(YPOS(cy), XPOS(cx), TG_MAP, OFS + IC_DEAD);
					else {
						switch (obj->ao_mode) {
						case MOVE_WALK:
							Tdraw(YPOS(cy), XPOS(cx), TG_MAP, (UBYTE) sp->sp_icon + OFS);
							break;
						case MOVE_FLY:
							Tdraw(YPOS(cy), XPOS(cx), TG_MAP, OFS + IC_FLYING);
							break;
						case MOVE_FLOAT:
							Tdraw(YPOS(cy), XPOS(cx), TG_MAP, OFS + IC_FLOATING);
							break;
						default:
							Error("error : move_mode = %d\n", obj->ao_mode);
						}
					}
				} else {
					scalexy(YPOS(cy), XPOS(cx), &ty, &tx);
					fillrec(ty - 1, tx + 1, ty, tx + 2, CLR_WHITE);
				}
				break;
			case OBJ_SPECIMEN:
				if (mode <= VM_MID)
					Tdraw(YPOS(cy), XPOS(cx), TG_MAP, OFS + IC_SPECIMEN);
				else {
					scalexy(YPOS(cy), XPOS(cx), &ty, &tx);
					fillrec(ty - 1, tx, ty, tx + 1, CLR_WHITE);
				}
				break;
			case OBJ_MINERAL:
				if (mode <= VM_MID) {
					if (p->ao_kind == MIN_ENDURIUM)
						Tdraw(YPOS(cy), XPOS(cx), TG_MAP, OFS + IC_ENDURIUM);
					else
						Tdraw(YPOS(cy), XPOS(cx), TG_MAP, OFS + IC_MINERAL);
				} else {
					scalexy(YPOS(cy), XPOS(cx), &ty, &tx);
					if (p->ao_kind == MIN_ENDURIUM)
						fillrec(ty, tx, ty + 1, tx + 1, CLR_ORANGE);
					else
						fillrec(ty, tx, ty + 1, tx + 1, CLR_BLACK);
				}
				break;
			case OBJ_RUIN:
				if (p->ao_kind & 1)
					icon = IC_RUIN_RECENT;
				else
					icon = IC_RUIN_ANCIENT;
				Tdraw(YPOS(p->ao_y), XPOS(p->ao_x), TG_MAP, OFS + icon);
				break;
			case OBJ_MESSAGE:
				break;
			case OBJ_SPECIAL:
				break;
			case OBJ_ARTIFACT:
			case 7:
				icon = IC_ITEM;
				if (mode <= VM_MID)
					Tdraw(YPOS(p->ao_y), XPOS(p->ao_x), TG_MAP, OFS + icon);
				else {
					scalexy(YPOS(p->ao_y), XPOS(p->ao_x), &ty, &tx);
					fillrec(ty - 1, tx, ty, tx + 1, CLR_BLACK);
				}
				break;
			default:
				Error("BAD ICON: %d;BOX:%d,X:%d,Y:%d", p->ao_type, box, p->ao_x, p->ao_y);
			}
		}
	}
	Tnoclip();
}
