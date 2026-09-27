/*
 * o2_pln_view.c - the acres around the terrain vehicle, and the blinking markers of items and hidden deposits.
 *
 * Original: O02.OVL (hunk 5) code offsets 0xA2EC..0xA688 (924 bytes, 2 functions).  No strings.
 * The view window is 37 columns x 25 rows around the TV (tvc, tvr).  Its four corners lie in up to four acres.
 *
 *   O2:0A2EC  planet_calc_neighbour_acres  ENTRY: acre numbers of the corners D:A166 / A168 / A16A / A16C, their valid
 *                                          flags D:A16E / A170 / A172 (1 or -1) and the current acre D:A15C
 *   O2:0A3BC  tv_flash_special_objects     every 40 calls to game_010c6 test: draw the markers of the type 2 (items) and
 *                                          type 1 kind 6 objects of those acres (two alternating icons)
 */
#include "sf.h"
#include "creature.h"

extern WORD tvc, tvr, curacre;
extern WORD nbacre0, nbacre1, nbacre2, nbacre3, nbval1, nbval2, nbval3;

VOID tv_get_pos(), scrcopy(), scrflip(), setshow(), creature_box_to_xy(), tv_toggle_marker_color(), tv_draw_object_marker();
BYTE creature_box_more(), planet_cell_out_of_view();
WORD tv_next_marker_icon();
WORD creature_box_from_xy();
WORD check_abort();
struct acreobj *creature_box_first(), *creature_record_next();
WORD tv_get_view_mode();

VOID planet_calc_neighbour_acres()
{
	register WORD c0, r0, c1, r1;

	nbval3 = -1;
	nbval2 = -1;
	nbval1 = -1;
	tv_get_pos(&tvc, &tvr);
	c0 = tvc - 0x12;
	c1 = tvc + 0x12;
	r0 = tvr - 0xc;
	r1 = tvr + 0xc;
	if (c0 < 0 || c1 >= 0x480)
		return;
	if (r0 < 0)
		r0 += 0x480;
	else if (r1 >= 0x480)
		r1 -= 0x480;
	if ((BYTE) creature_box_from_xy(c0, r0, &nbacre0)) {
		if ((BYTE) creature_box_from_xy(c0, r1, &nbacre1))
			nbval1 = 1;
		if ((BYTE) creature_box_from_xy(c1, r0, &nbacre2))
			nbval2 = 1;
		if ((BYTE) creature_box_from_xy(c1, r1, &nbacre3))
			nbval3 = 1;
		curacre = nbacre0;
	}
}

VOID tv_flash_special_objects()
{
	register WORD c0, r0, c1, r1;
	register struct acreobj *o;
	WORD cx, cy, ro, co;
	WORD a0, a1, a2, a3;
	WORD f1, f2, f3;
	WORD cur, phase;
	BYTE ia, ib, cnt;

	cnt = 0;
	tv_get_pos(&tvc, &tvr);
	c0 = tvc - 0x12;
	c1 = tvc + 0x12;
	r0 = tvr - 0xc;
	r1 = tvr + 0xc;
	if (c0 < 0 || c1 >= 0x480)
		return;
	if (r0 < 0)
		r0 += 0x480;
	else if (r1 >= 0x480)
		r1 -= 0x480;
	f3 = -1;
	f2 = -1;
	f1 = -1;
	if ((BYTE) creature_box_from_xy(c0, r0, &a0)) {
		if ((BYTE) creature_box_from_xy(c0, r1, &a1))
			f1 = 1;
		if ((BYTE) creature_box_from_xy(c1, r0, &a2))
			f2 = 1;
		if ((BYTE) creature_box_from_xy(c1, r1, &a3))
			f3 = 1;
	} else
		return;
	scrcopy();
	setshow(0);
	ia = (BYTE) tv_next_marker_icon(-1);
	ib = (BYTE) tv_next_marker_icon(0);
	tv_toggle_marker_color();
	phase = tv_get_view_mode();
	cur = a0;
	while (f1 > 0 || f2 > 0 || f3 > 0) {
		if (cur <= 0x120 && cur >= 0) {
			creature_box_to_xy(cur, &co, &ro);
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
				if (o->ao_type == 2) {
					if (phase <= 1) {
						cx = o->ao_y + co;
						cy = o->ao_x + ro;
						if (!planet_cell_out_of_view(cx, cy)) {
							if (tvc != cx || tvr != cy)
								tv_draw_object_marker(ia, cx, cy);
						}
					}
				} else if (o->ao_type == 1) {
					if (o->ao_kind == 6) {
						cx = o->ao_y + co;
						cy = o->ao_x + ro;
						if (!planet_cell_out_of_view(cx, cy)) {
							if (tvc != cx || tvr != cy)
								tv_draw_object_marker(ib, cx, cy);
						}
					}
				}
			}
		}
		if (cur == a1)
			f1--;
		if (cur == a2)
			f2--;
		if (cur == a3)
			f3--;
		if (f1 > 0)
			cur = a1;
		else if (f2 > 0)
			cur = a2;
		else if (f3 > 0)
			cur = a3;
	}
	scrflip();
	setshow(-1);
}
