/*
 * o2_tv_cells.c - terrain vehicle: picking up and describing the objects of a map cell, and the targeting cursor.
 * struct acreobj: planet.h.  struct crec (the cargo record of a creature / specimen): cargo.h.  No strings.
 *
 * Original: O02.OVL, O2:0x3518..0x3A94 (1404 bytes).
 * Cargo engine calls (resident): cargo_select(n) select inventory n (3 = planet surface list), cargo_set_flag_1285(f) merge flag,
 * cargo_add(type, item, qty) add, cargo_get_cursor(&rec) get the record just added.
 *
 *   O2:3518  tv_pickup_objects_at_cell    pick up everything at a cell into the surface list (creatures as cargo
 *                                         records, other objects by type, specimens type 9)         (Ghidra: tv_pickup_objects_at_cell)
 *   O2:3752  minerals_pickup_at_cell      ENTRY: collect the minerals (type 1) of a cell; returns the last kind (minerals_pickup_at_cell)
 *   O2:3838  tv_describe_creature_dispatch  scan (flag 0) or look description of a creature                 (tv_describe_creature_dispatch)
 *   O2:386C  tv_look_scan_at_cell         Look (mode -1) / Scan (mode 0) at the clicked cell: describe the TV, the ship and
 *                                         every object of the acre cell                                     (tv_look_scan_at_cell)
 *   O2:3A0A  tv_cursor_reset              cursor: tv_update_cursor_box(-1, 0, 0, 0), previous cell = -1               (tv_cursor_reset)
 *   O2:3A28  tv_cursor_erase              tv_update_cursor_box(prev, -2, 0)                                           (tv_cursor_erase)
 *   O2:3A44  tv_cursor_track              read the mouse cell and move the cursor box                      (tv_cursor_track)
 *   O2:3A7C  tv_cursor_get_cell           ENTRY: the previous cursor cell                                  (tv_cursor_get_cell)
 */
#include "sf.h"
#include "planet.h"
#include "cargo.h"

extern UBYTE gal_x;			/* D:A730 */
extern UBYTE gal_y;			/* D:A731 */
extern UBYTE planet_orbit;			/* D:AD25 */
extern WORD game_time;			/* D:A46A  game day count: date of a picked up specimen, quantity of a picked up message */
WORD curx;				/* D:A144  cursor cell from the mouse */
WORD cury;				/* D:A146 */
WORD prevx;				/* D:A148  previous cursor cell (-1 none) */
WORD prevy;				/* D:A14A */

VOID cargo_select(), cargo_set_flag_1285(), cargo_get_cursor(), tw_reset_line_count(), setshow(), moupos();
BYTE cargo_add();
BYTE creature_box_more(), scrback();
WORD creature_box_from_xy();
struct acreobj *creature_box_first(), *creature_record_next();
VOID tv_get_pos(), tv_get_pos2(), tv_update_cursor_box();
BYTE planet_pixel_to_map_cell();
BYTE creature_obj_mode_zero();
WORD creature_obj_collectable();
WORD creature_specimen_mass(), creature_species_kind_index();
VOID tv_scan_describe(), tv_look_describe();

VOID tv_pickup_objects_at_cell(y, x)
WORD y, x;
{
	struct acreobj *p;
	struct crec *q;
	struct crec *q2;
	WORD acre;
	WORD t;

	if (!(BYTE) creature_box_from_xy(y, x, &acre))
		return;
	cargo_select(3);
	cargo_set_flag_1285(-1);
	x = x % 48;
	y = y % 96;
	for (p = creature_box_first(acre); creature_box_more(p); p = creature_record_next(p)) {
		if (p->ao_x == x && p->ao_y == y) {
			if (p->ao_type == 6) {
				if (creature_obj_mode_zero(p)) {
					cargo_add(6, p->ao_kind, 0);
					cargo_get_cursor(&q);
					q->f3 = gal_y;
					q->f2 = gal_x;
					q->f4 = planet_orbit;
					q->f8 = game_time;
					q->f5 = acre & 0xff;
					q->f7 = ((acre & 0x300) >> 2) | x;
					q->f6 = ((acre & 0x400) >> 3) | y;
					q->fa = creature_specimen_mass(p, (BYTE) p->ao_kind, 0, 0);
					q->fe = p->ao_w4;
					q->fpad = (BYTE) creature_obj_collectable(p);
					q->fc = creature_species_kind_index(p->ao_kind);
				}
			} else {
				t = p->ao_type;
				if (t != 5) {
					if (t == 4)
						t = 3;
					cargo_add(t, (BYTE) p->ao_kind, t == 3 ? game_time : p->ao_w4);
					if (p->ao_type == 9) {
						cargo_get_cursor(&q2);
						q2->fa = (p->ao_w4 & 0xff) * 10;
						q2->fe = (p->ao_w4 >> 8) << 1;
					}
				}
			}
		}
	}
	cargo_set_flag_1285(0);
}

WORD minerals_pickup_at_cell(y, x)
WORD y, x;
{
	struct acreobj *p;
	WORD acre;
	WORD kind;

	kind = 0;
	if (!(BYTE) creature_box_from_xy(y, x, &acre))
		return 0;
	cargo_select(3);
	cargo_set_flag_1285(-1);
	x = x % 48;
	y = y % 96;
	for (p = creature_box_first(acre); creature_box_more(p); p = creature_record_next(p)) {
		if (p->ao_x == x && p->ao_y == y && p->ao_type == 1) {
			cargo_add(1, (BYTE) p->ao_kind, p->ao_w4);
			kind = p->ao_kind;
		}
	}
	cargo_set_flag_1285(0);
	return kind;
}

VOID tv_describe_creature_dispatch(flag, p, acre)
BYTE flag;
struct acreobj *p;
WORD acre;
{
	if (!flag)
		tv_scan_describe(6, p, acre);
	else
		tv_look_describe(6, p, acre);
}

VOID tv_look_scan_at_cell(mode, y, x)
BYTE mode;
WORD y, x;
{
	WORD a;
	WORD b;
	struct acreobj *p;
	BYTE found;
	BYTE oldshow;
	WORD acre;

	planet_pixel_to_map_cell(&y, &x);
	if (!(BYTE) creature_box_from_xy(y, x, &acre)) {
		tv_look_describe(0, 0L, acre);
		return;
	}
	tw_reset_line_count();
	found = 0;
	oldshow = scrback();
	setshow(-1);
	tv_get_pos2(&a, &b);
	if (a == y && b == x) {
		tv_look_describe(0x63, 0L, acre);
		found = -1;
	}
	tv_get_pos(&a, &b);
	if (a == y && b == x) {
		tv_look_describe(0x62, 0L, acre);
		found = -1;
	}
	x = x % 48;
	y = y % 96;
	for (p = creature_box_first(acre); creature_box_more(p); p = creature_record_next(p)) {
		if (p->ao_x == x && p->ao_y == y) {
			if (p->ao_type == 6) {
				tv_describe_creature_dispatch(mode, p, acre);
				found = -1;
			} else {
				tv_look_describe(p->ao_type, p, acre);
				found = -1;
			}
		}
	}
	if (!found)
		tv_look_describe(0, 0L, acre);
	setshow(oldshow);
}

VOID tv_cursor_reset()
{
	tv_update_cursor_box(-1, 0, 0, 0);
	prevy = -1;
}

VOID tv_cursor_erase()
{
	tv_update_cursor_box(prevy, prevx, -2, 0);
}

VOID tv_cursor_track()
{
	moupos(&cury, &curx);
	tv_update_cursor_box(prevy, prevx, cury, curx);
	prevy = cury;
	prevx = curx;
}

VOID tv_cursor_get_cell(py, px)
WORD *py, *px;
{
	*py = prevy;
	*px = prevx;
}
