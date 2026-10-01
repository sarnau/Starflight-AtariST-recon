/*
 * o2_pln_pop.c - populating a box of the planet surface: mineral deposits, items, ruins, special objects.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x59D4..0x6210 (2108 bytes, 19 functions, one inline string).
 *
 *   O2:059D4  minerals_random_kind        random mineral kind 1..22, 6 only if the planet's first material is 6
 *   O2:05A0C  minerals_pick_kind          50% first, 25% second, 15% third planet material, else random
 *   O2:05A62  minerals_create_deposit     new type 1 object with quantity 10..99
 *   O2:05ABE  endurium_place_near         random walk to a cell inside the box, then an Endurium deposit (beside an ancient ruin)
 *   O2:05B3C  minerals_populate_box      up to rand((richness*3+5)/10) deposits on high cells (anywhere on the Crystal Planet)
 *   O2:05BF4  planet_box_has_ruin_at     is there a type 5 object at the cell
 *   O2:05C44  artifact_random_id          item id 16..46 (ART_ORDINARY..ART_WEE_GREEN_BLOBBIE), rarely 47..50
 *   O2:05C7C  artifact_maybe_place        30%: an item lies at the cell
 *   O2:05CCA  ruin_try_place              pick a land cell, maybe an item there, create a ruin of the given kind
 *   O2:05D7C  planet_reset_special_count  forget how many special objects were handed out
 *   O2:05D88  planet_next_special_object  next persistent special object of the planet (50% pick)
 *   O2:05E06  planet_place_special_object create type 4 object
 *   O2:05E58  planet_roll_chance          rand(256) <= percent-ish value
 *   O2:05E82  planet_place_ruins          three tries each for the two ruin chances
 *   O2:05F34  planet_create_recent_ruin    create type 5 object of kind 3
 *   O2:05F72  tv_abandon_cargo_at_cell    drop the TV (ART_TV_DEBRIS) and its artifact cargo at a cell
 *   O2:06000  planet_load_table_objects import the persistent planet objects as box objects
 *   O2:0612C  planet_fill_box        creatures, minerals, special objects, ruins
 *   O2:06162  planet_populate_box         ENTRY: populate a map box once ("illegal box %d %d")
 */
#include "sf.h"
#include "creature.h"
#include "artifact.h"
#include "cargo.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "bridge.h"
#include "items.h"
#include "tv.h"


WORD minerals_random_kind()
{
	WORD k;

	if (curplanet->pl_comp0 != MIN_ENDURIUM) {
		do
			k = rand2(MIN_ZINC) + 1;	/* any mineral but Endurium */
		while (k == MIN_ENDURIUM);
	} else
		k = MIN_ENDURIUM;
	return k;
}

WORD minerals_pick_kind()
{
	WORD r;

	r = rand2(100);
	if (r < 50)
		return curplanet->pl_comp0;
	if (r < 75)
		return curplanet->pl_comp1;
	if (r < 90)
		return curplanet->pl_comp2;
	return minerals_random_kind();
}

VOID minerals_create_deposit(kind, x, y, box)
WORD kind, x, y, box;
{
	struct boxobj *o;

	o = creature_record_alloc(box, 0);
	o->ao_type = OBJ_MINERAL;
	o->ao_kind = kind;
	o->ao_x = x;
	o->ao_y = y;
	o->ao_amount = rand2(90) + 10;
	ndeposits++;
}

VOID endurium_place_near(x0, y0, box)
WORD x0, y0, box;
{
	register WORD x, y;

	do {
		x = x0;
		y = y0;
		switch (rand2(4)) {
		case 0:
			x++;
			y++;
			break;
		case 1:
			x--;
			y--;
			break;
		case 2:
			x++;
			y--;
			break;
		case 3:
			x--;
			y++;
			break;
		}
	} while (y < 0 || x < 0 || y >= BOX_H || x >= BOX_W);
	minerals_create_deposit(6, x, y, box);
}

VOID minerals_populate_box(box)
WORD box;
{
	WORD n, i, y, x, yoff, xoff;

	if (curplanet->pl_min) {
		n = rand2((curplanet->pl_min * 3 + 5) / 10);
		creature_box_to_xy(box, &yoff, &xoff);
		for (i = 0; i < n; i++) {
			x = rand2(BOX_W);
			y = rand2(BOX_H);
			if (planet_cell_is_high(y + yoff, x + xoff) || sys_get_planet_num() == PLANET_CRYSTAL)
				minerals_create_deposit(minerals_pick_kind(), x, y, box);
		}
	}
}

BYTE planet_box_has_ruin_at(box, y, x)
WORD box;
UBYTE y, x;
{
	register struct boxobj *o;

	for (o = creature_box_first(box); creature_box_more(o); o = creature_record_next(o)) {
		if (o->ao_type == OBJ_RUIN && o->ao_x == x && o->ao_y == y)
			return -1;
	}
	return 0;
}

WORD artifact_random_id()
{
	WORD id;

	id = rand2(32) + ART_ORDINARY;
	if (id > ART_WEE_GREEN_BLOBBIE)
		id = rand2(4) + ART_ADRYNNAS_GOLD;
	return id;
}

VOID artifact_maybe_place(box, x, y)
WORD box;
BYTE x, y;
{
	struct boxobj *o;

	if (rand2(100) < 30) {
		o = creature_record_alloc(box, 0);
		o->ao_type = OBJ_ARTIFACT;
		o->ao_kind = artifact_random_id();
		o->ao_x = x;
		o->ao_y = y;
	}
}

BYTE ruin_try_place(kind, px, py, box)
WORD kind;
WORD *px, *py;
WORD box;
{
	WORD xoff, yoff;
	struct boxobj *o;

	*px = rand2(BOX_W);
	*py = rand2(BOX_H);
	creature_box_to_xy(box, &yoff, &xoff);
	if (planet_cell_is_land(*py + yoff, *px + xoff)) {
		artifact_maybe_place(box, *px, *py);
		o = creature_record_alloc(box, 0);
		o->ao_type = OBJ_RUIN;
		o->ao_kind = kind;
		o->ao_x = *px;
		o->ao_y = *py;
		return -1;
	}
	return 0;
}

VOID planet_reset_special_count()
{
	nspecial = 0;
}

BYTE planet_next_special_object(out)
WORD *out;
{
	WORD i, id;
	BYTE ok;

	artifact_table_rewind();
	for (i = 0; i <= nspecial && (ok = artifact_table_find_simple(curstar->st_y, curstar->st_x, curplanet->pl_orbit,
	    OBJ_SPECIAL, &id)); i++)
		;
	if (ok) {
		if (rand2(2)) {
			nspecial++;
			*out = id;
			return -1;
		}
	}
	return 0;
}

BYTE planet_place_special_object(box, x, y)
WORD box;
BYTE x, y;
{
	WORD id;
	struct boxobj *o;

	if (planet_next_special_object(&id)) {
		o = creature_record_alloc(box, 0);
		o->ao_type = OBJ_SPECIAL;
		o->ao_kind = id;
		o->ao_x = x;
		o->ao_y = y;
		return -1;
	}
	return 0;
}

BYTE planet_roll_chance(p)
WORD p;
{
	if (p)
		return (rand2(256) <= p);
	return 0;
}

VOID planet_place_ruins(box)
WORD box;
{
	WORD x, y, i;

	if (planet_roll_chance(curplanet->pl_ruins)) {
		for (i = 3; --i >= 0;) {
			if (ruin_try_place(RUIN_ANCIENT_ENDURIUM, &x, &y, box))
				endurium_place_near(x, y, box);
		}
	}
	if (planet_roll_chance(curplanet->pl_specchance)) {
		for (i = 3; --i >= 0;) {
			if (ruin_try_place(RUIN_RECENT_SPECIAL, &x, &y, box))
				planet_place_special_object(box, x, y);
		}
	}
}

VOID planet_create_recent_ruin(box, y, x)
WORD box;
BYTE y, x;
{
	struct boxobj *o;

	o = creature_record_alloc(box, 0);
	o->ao_type = OBJ_RUIN;
	o->ao_kind = RUIN_RECENT_STORY;
	o->ao_x = x;
	o->ao_y = y;
}

VOID tv_abandon_cargo_at_cell(box, y, x)
WORD box, y, x;
{
	WORD what, id;

	planet_add_object(box, y, x, OBJ_ARTIFACT, ART_TV_DEBRIS, 2000, 0);
	gs.tv_lost = -1;
	cargo_select(INV_TV);
	while (cargo_has_more()) {
		what = cargo_cur_type();
		id = cargo_cur_item();
		if (what == OBJ_ARTIFACT && id <= ART_BLACK_BOX)
			planet_add_object(box, y, x, OBJ_ARTIFACT, id, cargo_cur_volume(), 0);
		cargo_remove_cur();
	}
}

VOID planet_load_table_objects(box)
WORD box;
{
	WORD type, y, x;
	BYTE *rec;
	struct boxobj *o;

	for (artifact_table_rewind(); artifact_table_find(curstar->st_y, curstar->st_x, curplanet->pl_orbit, box, &type,
	    &rec, &y, &x);) {
		if (type == OBJ_SPECIAL)
			continue;
		o = creature_record_alloc(box, 0);
		o->ao_type = type;
		o->ao_kind = *rec;
		o->ao_x = x;
		o->ao_y = y;
		if ((type == OBJ_RUIN && *rec == RUIN_ANCIENT_ENDURIUM) || *rec == RUIN_ANCIENT_STORY) {
			endurium_place_near(o->ao_x, o->ao_y, box);
			*rec = RUIN_ANCIENT_MINED;
		} else if (type == OBJ_MESSAGE || type == OBJ_ARTIFACT) {
			if (*rec <= AR_DROPPED) {
				if (!planet_box_has_ruin_at(box, y, x))
					planet_create_recent_ruin(box, y, x);
			} else
				o->ao_kind -= AR_DROPPED;
		}
	}
}

VOID planet_fill_box(box)
WORD box;
{
	if (curplanet->pl_nspecies)
		creature_spawn_for_box(box);
	minerals_populate_box(box);
	planet_load_table_objects(box);
	planet_place_ruins(box);
}

VOID planet_populate_box(by, bx)
WORD by, bx;
{
	BYTE old;
	WORD box;

	old = scrback();
	setshow(-1);
#ifdef AMIGA				/* older: no wrap past the east edge, no error for a box off the map */
	if (by >= 0 && by <= SURF_H) {
		if (bx < 0)
			bx += SURF_W;
		if (creature_box_from_xy(by, bx, &box)) {
			if (!creature_box_is_marked(box)) {
				creature_box_mark(box);
				planet_fill_box(box);
			}
		}
	}
#else
	if (by >= 0 && by < SURF_H) {
		if (bx < 0)
			bx += SURF_W;
		else if (bx >= SURF_W)
			bx -= SURF_W;
		if (creature_box_from_xy(by, bx, &box)) {
			if (!creature_box_is_marked(box)) {
				creature_box_mark(box);
				planet_fill_box(box);
			}
		} else
			Error("illegal box %d %d", bx, by);
	}
#endif
	setshow(old);
}
