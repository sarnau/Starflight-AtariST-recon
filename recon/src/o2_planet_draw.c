/*
 * o2_planet_draw.c - draw the objects of an acre as icons (or as small boxes) on the surface map.
 * Inline strings (the two Error messages).  struct acreobj: planet.h; struct species: creature.h.
 *
 * Original: O02.OVL, O2:0x3A94..0x41D0 (1852 bytes, one function).  The map is drawn with Tdraw(y, x, 2, icon) (tile set 2 = the
 * icon tiles) or, for mode VM_FAR, as boxes with fillrec.  The screen position of a cell (cy, cx) is
 *     y = (cy - y0 + 1) * dy + sy0        x = (cx - x0) * dx + sx0
 *
 *   O2:3A94  planet_draw_objects   ENTRY: planet_draw_objects(y0, x0, hy, wx, sy0, sx0, dy, dx, mode): draw the TV marker (icon
 *                                  0x19) and every object of the acre that lies in the window [y0, y0 + hy) x [x0, x0 + wx).
 *                                  Icon numbers: creature 0x13 dead / species icon / 0x11 / 0x12 (by mode), item 0x15 / 0x1b,
 *                                  ruin 0x17 / 0x18, 0x16 (type 2; type 7 is never made), specimen 0x14; +0x20 when mode is non-zero.
 *                                  (Ghidra: planet_draw_objects)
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
	register struct acreobj *p;
	register WORD cx, cy;
	WORD acre;
	WORD tvacre;
	WORD icon;
	struct acreobj *obj;
	struct species *sp;
	BYTE hidden;
	WORD tx;
	WORD ty;

	if (y0 < 0) {
		hy += y0;
		if (hy < 0)
			return;
		y0 = 0;
	} else if (y0 >= 1152)
		return;
	if (x0 < 0)
		x0 += 1152;
	else if (x0 >= 1152)
		x0 -= 1152;
	if (!(BYTE) creature_box_from_xy(y0, x0, &acre))
		return;
	x0 = x0 % 48;
	y0 = y0 % 96;
	mainview_clip();
	ship_get_map_pos(&ty, &tx);
	if (!(BYTE) creature_box_from_xy(ty, tx, &tvacre)) {
		Tnoclip();
		return;
	}
	if (tvacre == acre) {
		tx = tx % 48;
		ty = ty % 96;
		if (x0 <= tx && tx < x0 + wx && ty >= y0 && ty < y0 + hy)
			Tdraw(YPOS(ty), XPOS(tx), TG_MAP, OFS + IC_TV);
	}
	for (p = creature_box_first(acre); creature_box_more(p); p = creature_record_next(p)) {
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
				Error("BAD ICON: %d;BOX:%d,X:%d,Y:%d", p->ao_type, acre, p->ao_x, p->ao_y);
			}
		}
	}
	Tnoclip();
}
