/*
 * o2_pln_view.c - the acres around the terrain vehicle, and the blinking markers of items and hidden deposits.
 *
 * Original: O02.OVL (hunk 5) code offsets 0xA2EC..0xA688 (924 bytes, 2 functions).  No strings.
 * The view window is 37 rows x 25 columns around the TV (tvr, tvc).  Its four corners lie in up to four object-database boxes.
 *
 *   O2:0A2EC  planet_calc_neighbour_boxes  ENTRY: box numbers of the corners nbbox0..nbbox3, their valid
 *                                          flags nbleft1..nbleft3 (1 or -1) and the current box cur_box
 *   O2:0A3BC  tv_flash_item_markers     every 40 calls to the check_abort test: draw the markers of the type 2 (items) and
 *                                          type 1 kind 6 objects of those boxes (two alternating icons)
 */
#include "sf.h"
#include "creature.h"
#include "gfx.h"
#include "tv.h"
#include "items.h"
#include "planet.h"

#define VIEW_HALF_H	18		/* the view window around the vehicle: 2 * 18 + 1 = 37 rows, */
#define VIEW_HALF_W	12		/* 2 * 12 + 1 = 25 columns */


#ifdef AMIGA
/* the Amiga's older form: the corners straight into the calls, no stop at the poles, no wrap at the seam */
VOID planet_calc_neighbour_boxes()
{
	nbleft3 = -1;
	nbleft2 = -1;
	nbleft1 = -1;
	tv_get_pos(&tvr, &tvc);
	if (creature_box_from_xy(tvr - VIEW_HALF_H, tvc - VIEW_HALF_W, &nbbox0)) {
		if (creature_box_from_xy(tvr - VIEW_HALF_H, tvc + VIEW_HALF_W, &nbbox1))
			nbleft1 = 1;
		if (creature_box_from_xy(tvr + VIEW_HALF_H, tvc - VIEW_HALF_W, &nbbox2))
			nbleft2 = 1;
		if (creature_box_from_xy(tvr + VIEW_HALF_H, tvc + VIEW_HALF_W, &nbbox3))
			nbleft3 = 1;
		cur_box = nbbox0;
	}
}
#else
VOID planet_calc_neighbour_boxes()
{
	register WORD r0, c0, r1, c1;

	nbleft3 = -1;
	nbleft2 = -1;
	nbleft1 = -1;
	tv_get_pos(&tvr, &tvc);
	r0 = tvr - VIEW_HALF_H;
	r1 = tvr + VIEW_HALF_H;
	c0 = tvc - VIEW_HALF_W;
	c1 = tvc + VIEW_HALF_W;
	if (r0 < 0 || r1 >= SURF_H)
		return;
	if (c0 < 0)
		c0 += SURF_W;
	else if (c1 >= SURF_W)
		c1 -= SURF_W;
	if (creature_box_from_xy(r0, c0, &nbbox0)) {
		if (creature_box_from_xy(r0, c1, &nbbox1))
			nbleft1 = 1;
		if (creature_box_from_xy(r1, c0, &nbbox2))
			nbleft2 = 1;
		if (creature_box_from_xy(r1, c1, &nbbox3))
			nbleft3 = 1;
		cur_box = nbbox0;
	}
}
#endif

VOID tv_flash_item_markers()
{
#ifdef ATARI
	register WORD r0, c0, r1, c1;
#endif
	register struct boxobj *o;
	WORD cy, cx, co, ro;
	WORD box_tl, box_tr, box_bl, box_br;	/* the object boxes at the view's four corners */
	WORD todo_tr, todo_bl, todo_br;		/* > 0: that corner's box is still to scan */
	WORD cur, phase;
	BYTE icon_item, icon_endurium, cnt;

	cnt = 0;
	tv_get_pos(&tvr, &tvc);
#ifdef AMIGA				/* the older form, as planet_calc_neighbour_boxes */
	todo_br = -1;
	todo_bl = -1;
	todo_tr = -1;
	if (creature_box_from_xy(tvr - VIEW_HALF_H, tvc - VIEW_HALF_W, &box_tl)) {
		if (creature_box_from_xy(tvr - VIEW_HALF_H, tvc + VIEW_HALF_W, &box_tr))
			todo_tr = 1;
		if (creature_box_from_xy(tvr + VIEW_HALF_H, tvc - VIEW_HALF_W, &box_bl))
			todo_bl = 1;
		if (creature_box_from_xy(tvr + VIEW_HALF_H, tvc + VIEW_HALF_W, &box_br))
			todo_br = 1;
	} else
		return;
#else
	r0 = tvr - VIEW_HALF_H;
	r1 = tvr + VIEW_HALF_H;
	c0 = tvc - VIEW_HALF_W;
	c1 = tvc + VIEW_HALF_W;
	if (r0 < 0 || r1 >= SURF_H)
		return;
	if (c0 < 0)
		c0 += SURF_W;
	else if (c1 >= SURF_W)
		c1 -= SURF_W;
	todo_br = -1;
	todo_bl = -1;
	todo_tr = -1;
	if (creature_box_from_xy(r0, c0, &box_tl)) {
		if (creature_box_from_xy(r0, c1, &box_tr))
			todo_tr = 1;
		if (creature_box_from_xy(r1, c0, &box_bl))
			todo_bl = 1;
		if (creature_box_from_xy(r1, c1, &box_br))
			todo_br = 1;
	} else
		return;
#endif
	scrcopy();
	setshow(0);
	icon_item = tv_next_marker_icon(-1);
	icon_endurium = tv_next_marker_icon(0);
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
					if (check_abort(ABORT_TV)) {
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
