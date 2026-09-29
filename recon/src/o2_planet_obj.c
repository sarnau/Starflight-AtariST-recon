/*
 * o2_planet_obj.c - objects of the surface map: removing (exact / by type) and adding objects of a box.
 *
 * Original: O02.OVL, O2:0x2AAC..0x2FEA (1342 bytes).  Inline strings "DelP : ..." and "AddP ...".  Cells are map coordinates:
 * the object records the position inside its box (column x % 48, row y % 96).  Box list walk (resident): creature_box_first(box)
 * first, creature_box_more(p) valid, creature_record_next(p) next, creature_record_delete(box, p) delete, creature_record_alloc(box, 0) new object.
 * The object types are described in planet.h (struct boxobj).
 *
 *   O2:2AAC  planet_object_remove_exact  remove the mineral (OBJ_MINERAL) with this kind and exact quantity
 *   O2:2B6E  planet_object_remove        remove / decrement an object of a type (OBJ_SPECIAL matches an OBJ_MESSAGE request)
 *   O2:2D2C  planet_del_object           ENTRY DelP: try the cell and its neighbours (3 x 3)
 *   O2:2E92  planet_add_object           ENTRY AddP: add an object of (type, kind, a, b) at a cell
 */
#include "sf.h"
#include "planet.h"
#include "artifact.h"
#include "creature.h"
#include "sys.h"
#include "tv.h"
#include "txt.h"
#include "gs.h"
#include "items.h"
#include "bridge.h"
#include "cargo.h"


BYTE planet_object_remove_exact(y, x, kind, qty)
WORD y, x, kind, qty;
{
	register struct boxobj *p;
	WORD box;
	WORD cx;
	WORD cy;

	if (!(BYTE) creature_box_from_xy(y, x, &box))
		return 0;
	cx = x % BOX_W;
	cy = y % BOX_H;
	for (p = creature_box_first(box); creature_box_more(p); p = creature_record_next(p)) {
		if (p->ao_x == cx && p->ao_y == cy && p->ao_type == OBJ_MINERAL && p->ao_kind == kind && p->ao_amount == qty) {
			creature_record_delete(box, p);
			planet_redraw_cell_at(y, x);
			return -1;
		}
	}
	return 0;
}

BYTE planet_object_remove(y, x, type, kind, qty)
WORD y, x, type, kind, qty;
{
	register struct boxobj *p;
	WORD box;
	WORD cx;
	WORD cy;

	if (!(BYTE) creature_box_from_xy(y, x, &box))
		return 0;
	cx = x % BOX_W;
	cy = y % BOX_H;
	for (p = creature_box_first(box); creature_box_more(p); p = creature_record_next(p)) {
		if (p->ao_x == cx && p->ao_y == cy && (p->ao_type == type || (p->ao_type == OBJ_SPECIAL && type == OBJ_MESSAGE))) {
			if (type == OBJ_CREATURE) {
				if (p->ao_kind == kind) {
					creature_record_delete(box, p);
					planet_redraw_cell_at(y, x);
					return -1;
				}
			} else if (p->ao_kind == kind) {
				if (type == OBJ_MINERAL && qty < p->ao_amount) {
					p->ao_amount -= qty;
					return -1;
				}
				if (type == OBJ_ARTIFACT && (p->ao_kind <= ART_BLACK_BOX || p->ao_kind >= ART_TV_DEBRIS)) {
					artifact_table_rewind();
					artifact_table_remove(gs.gal_y, gs.gal_x, gs.planet_orbit, type, p->ao_kind);
					if (kind == ART_BLACK_EGG)
						artifact_set_egg_prompt(0);
				} else if (type == OBJ_MESSAGE)
					artifact_table_remove(gs.gal_y, gs.gal_x, gs.planet_orbit, type, p->ao_kind);
				creature_record_delete(box, p);
				planet_redraw_cell_at(y, x);
				return -1;
			}
		}
	}
	return 0;
}

VOID planet_del_object(box, y, x, type, kind, qty)
WORD box, y, x, type, kind, qty;
{
	WORD d;

	if (type == OBJ_MINERAL) {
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

VOID planet_add_object(box, y, x, type, kind, vol, value)
WORD box, y, x, type, kind, vol, value;
{
	struct boxobj *p;

	p = creature_record_alloc(box, 0);
	if (type == OBJ_NONE)
		Error("AddP %d %d %d", kind, vol, value);
	p->ao_type = type;
	p->ao_kind = kind;
	p->ao_x = x % BOX_W;
	p->ao_y = y % BOX_H;
	if (type == OBJ_SPECIMEN) {
		p->ao_amount = vol / 2;
		p->ao_amount <<= 8;
		p->ao_amount += min(255, value / 10);
	} else
		p->ao_amount = vol;
	if (type == OBJ_ARTIFACT) {
		if (kind <= ART_BLACK_BOX || kind == ART_TV_DEBRIS) {
			artifact_table_rewind();
			artifact_table_add(gs.gal_y, gs.gal_x, gs.planet_orbit, box, p->ao_y, p->ao_x, type, kind + AR_DROPPED);
			if (kind == ART_BLACK_EGG && tv_crew_in_vehicle())
				artifact_black_egg_arm(y, x);
		}
	}
}
