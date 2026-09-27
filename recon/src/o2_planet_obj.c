/*
 * o2_planet_obj.c - objects of the surface map: removing (exact / by type) and adding objects of an acre.
 *
 * Original: O02.OVL, O2:0x2AAC..0x2FEA (1342 bytes).  Inline strings "DelP : ..." and "AddP ...".  Cells are map coordinates:
 * the object records the position inside its acre (row = x % 48, column = y % 96).  Acre list walk (resident): creature_box_first(acre)
 * first, creature_box_more(p) valid, creature_record_next(p) next, creature_record_delete(acre, p) delete, creature_record_alloc(acre, 0) new object.
 * The object types are described in planet.h (struct acreobj).
 *
 *   O2:2AAC  planet_object_remove_exact  remove the mineral (type 1) with this kind and exact quantity   (Ghidra: planet_object_remove_exact)
 *   O2:2B6E  planet_object_remove        remove / decrement an object of a type (type 4 matches a message request)  (planet_object_remove)
 *   O2:2D2C  planet_del_object           ENTRY DelP: try the cell and its neighbours (three columns)     (planet_del_object)
 *   O2:2E92  planet_add_object           ENTRY AddP: add an object of (type, kind, a, b) at a cell        (planet_add_object)
 */
#include "sf.h"
#include "planet.h"

extern UBYTE gal_x;			/* D:A730 */
extern UBYTE gal_y;			/* D:A731 */
extern UBYTE planet_orbit;			/* D:AD25 */

VOID Error(), creature_record_delete(), artifact_table_rewind(), artifact_table_remove(), artifact_set_egg_prompt(), artifact_table_add(), artifact_black_egg_arm(), planet_redraw_cell_at();
BYTE creature_box_more();
WORD creature_box_from_xy();
struct acreobj *creature_box_first(), *creature_record_next(), *creature_record_alloc();
WORD min();
BYTE tv_crew_in_vehicle();

BYTE planet_object_remove_exact(y, x, kind, qty)
WORD y, x, kind, qty;
{
	register struct acreobj *p;
	WORD acre;
	WORD cx;
	WORD cy;

	if (!(BYTE) creature_box_from_xy(y, x, &acre))
		return 0;
	cx = x % 48;
	cy = y % 96;
	for (p = creature_box_first(acre); creature_box_more(p); p = creature_record_next(p)) {
		if (p->ao_x == cx && p->ao_y == cy && p->ao_type == 1 && p->ao_kind == kind && p->ao_w4 == qty) {
			creature_record_delete(acre, p);
			planet_redraw_cell_at(y, x);
			return -1;
		}
	}
	return 0;
}

BYTE planet_object_remove(y, x, type, kind, qty)
WORD y, x, type, kind, qty;
{
	register struct acreobj *p;
	WORD acre;
	WORD cx;
	WORD cy;

	if (!(BYTE) creature_box_from_xy(y, x, &acre))
		return 0;
	cx = x % 48;
	cy = y % 96;
	for (p = creature_box_first(acre); creature_box_more(p); p = creature_record_next(p)) {
		if (p->ao_x == cx && p->ao_y == cy && (p->ao_type == type || (p->ao_type == 4 && type == 3))) {
			if (type == 6) {
				if (p->ao_kind == kind) {
					creature_record_delete(acre, p);
					planet_redraw_cell_at(y, x);
					return -1;
				}
			} else if (p->ao_kind == kind) {
				if (type == 1 && qty < p->ao_w4) {
					p->ao_w4 -= qty;
					return -1;
				}
				if (type == 2 && (p->ao_kind <= 15 || p->ao_kind >= 0x33)) {
					artifact_table_rewind();
					artifact_table_remove(gal_x, gal_y, planet_orbit, type, p->ao_kind);
					if (kind == 3)
						artifact_set_egg_prompt(0);
				} else if (type == 3)
					artifact_table_remove(gal_x, gal_y, planet_orbit, type, p->ao_kind);
				creature_record_delete(acre, p);
				planet_redraw_cell_at(y, x);
				return -1;
			}
		}
	}
	return 0;
}

VOID planet_del_object(acre, y, x, type, kind, qty)
WORD acre, y, x, type, kind, qty;
{
	WORD d;

	if (type == 1) {
		for (d = -1; d < 2; d++) {
			if (planet_object_remove_exact(y + d, x - 1, kind, qty))
				return;
			if (planet_object_remove_exact(y + d, x, kind, qty))
				return;
			if (planet_object_remove_exact(y + d, x + 1, kind, qty))
				return;
		}
	}
	for (d = -1; d < 2; d++) {
		if (planet_object_remove(y + d, x - 1, type, kind, qty))
			return;
		if (planet_object_remove(y + d, x, type, kind, qty))
			return;
		if (planet_object_remove(y + d, x + 1, type, kind, qty))
			return;
	}
	Error("DelP : %d %d %d %d %d ", y, x, type, kind, qty);
}

VOID planet_add_object(acre, y, x, type, kind, a, b)
WORD acre, y, x, type, kind, a, b;
{
	struct acreobj *p;

	p = creature_record_alloc(acre, 0);
	if (type == 0)
		Error("AddP %d %d %d", kind, a, b);
	p->ao_type = type;
	p->ao_kind = kind;
	p->ao_x = x % 48;
	p->ao_y = y % 96;
	if (type == 9) {
		p->ao_w4 = a / 2;
		p->ao_w4 <<= 8;
		p->ao_w4 += min(255, b / 10);
	} else
		p->ao_w4 = a;
	if (type == 2) {
		if (kind <= 15 || kind == 0x33) {
			artifact_table_rewind();
			artifact_table_add(gal_x, gal_y, planet_orbit, acre, p->ao_y, p->ao_x, type, kind + 0x33);
			if (kind == 3 && tv_crew_in_vehicle())
				artifact_black_egg_arm(y, x);
		}
	}
}
