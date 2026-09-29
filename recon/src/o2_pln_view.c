/*
 * o2_pln_view.c - the acres around the terrain vehicle, and the blinking markers of items and hidden deposits.
 *
 * Original: O02.OVL (hunk 5) code offsets 0xA2EC..0xA688 (924 bytes, 2 functions).  No strings.
 * The view window is 37 rows x 25 columns around the TV (tvr, tvc).  Its four corners lie in up to four acres.
 *
 *   O2:0A2EC  planet_calc_neighbour_acres  ENTRY: acre numbers of the corners D:A166 / A168 / A16A / A16C, their valid
 *                                          flags D:A16E / A170 / A172 (1 or -1) and the current acre D:A15C
 *   O2:0A3BC  tv_flash_item_markers     every 40 calls to the check_abort test: draw the markers of the type 2 (items) and
 *                                          type 1 kind 6 objects of those acres (two alternating icons)
 */
#include "sf.h"
#include "creature.h"
#include "gfx.h"
#include "tv.h"
#include "items.h"
#include "planet.h"

extern WORD nbacre0;

VOID tv_toggle_marker_color(), tv_draw_object_marker();
WORD tv_next_marker_icon();

VOID planet_calc_neighbour_acres()
{
	register WORD r0, c0, r1, c1;

	nbtodo3 = -1;
	nbtodo2 = -1;
	nbtodo1 = -1;
	tv_get_pos(&tvr, &tvc);
	r0 = tvr - 18;
	r1 = tvr + 18;
	c0 = tvc - 12;
	c1 = tvc + 12;
	if (r0 < 0 || r1 >= 1152)
		return;
	if (c0 < 0)
		c0 += 1152;
	else if (c1 >= 1152)
		c1 -= 1152;
	if ((BYTE) creature_box_from_xy(r0, c0, &nbacre0)) {
		if ((BYTE) creature_box_from_xy(r0, c1, &nbacre1))
			nbtodo1 = 1;
		if ((BYTE) creature_box_from_xy(r1, c0, &nbacre2))
			nbtodo2 = 1;
		if ((BYTE) creature_box_from_xy(r1, c1, &nbacre3))
			nbtodo3 = 1;
		curacre = nbacre0;
	}
}

VOID tv_flash_item_markers()
{
	register WORD r0, c0, r1, c1;
	register struct acreobj *o;
	WORD cy, cx, co, ro;
	WORD box_tl, box_tr, box_bl, box_br;	/* the object boxes at the view's four corners */
	WORD todo_tr, todo_bl, todo_br;		/* > 0: that corner's box is still to scan */
	WORD cur, phase;
	BYTE icon_item, icon_endurium, cnt;

	cnt = 0;
	tv_get_pos(&tvr, &tvc);
	r0 = tvr - 18;
	r1 = tvr + 18;
	c0 = tvc - 12;
	c1 = tvc + 12;
	if (r0 < 0 || r1 >= 1152)
		return;
	if (c0 < 0)
		c0 += 1152;
	else if (c1 >= 1152)
		c1 -= 1152;
	todo_br = -1;
	todo_bl = -1;
	todo_tr = -1;
	if ((BYTE) creature_box_from_xy(r0, c0, &box_tl)) {
		if ((BYTE) creature_box_from_xy(r0, c1, &box_tr))
			todo_tr = 1;
		if ((BYTE) creature_box_from_xy(r1, c0, &box_bl))
			todo_bl = 1;
		if ((BYTE) creature_box_from_xy(r1, c1, &box_br))
			todo_br = 1;
	} else
		return;
	scrcopy();
	setshow(0);
	icon_item = (BYTE) tv_next_marker_icon(-1);
	icon_endurium = (BYTE) tv_next_marker_icon(0);
	tv_toggle_marker_color();
	phase = tv_get_view_mode();
	cur = box_tl;
	while (todo_tr > 0 || todo_bl > 0 || todo_br > 0) {
		if (cur <= NBOXES && cur >= 0) {
			creature_box_to_xy(cur, &ro, &co);
			for (o = creature_box_first(cur); creature_box_more(o); o = creature_record_next(o)) {
				cnt++;
				if (cnt > 40) {
					cnt = 0;
					if ((BYTE) check_abort(3)) {
						scrflip();
						setshow(-1);
						return;
					}
				}
				if (o->ao_type == OBJ_ARTIFACT) {
					if (phase <= VM_MID) {
						cy = o->ao_y + ro;
						cx = o->ao_x + co;
						if (!planet_cell_out_of_view(cy, cx)) {
							if (tvr != cy || tvc != cx)
								tv_draw_object_marker(icon_item, cy, cx);
						}
					}
				} else if (o->ao_type == OBJ_MINERAL) {
					if (o->ao_kind == MIN_ENDURIUM) {
						cy = o->ao_y + ro;
						cx = o->ao_x + co;
						if (!planet_cell_out_of_view(cy, cx)) {
							if (tvr != cy || tvc != cx)
								tv_draw_object_marker(icon_endurium, cy, cx);
						}
					}
				}
			}
		}
		if (cur == box_tr)
			todo_tr--;
		if (cur == box_bl)
			todo_bl--;
		if (cur == box_br)
			todo_br--;
		if (todo_tr > 0)
			cur = box_tr;
		else if (todo_bl > 0)
			cur = box_bl;
		else if (todo_br > 0)
			cur = box_br;
	}
	scrflip();
	setshow(-1);
}
