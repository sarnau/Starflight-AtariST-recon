/*
 * o2_pln_pop.c - populating an acre of the planet surface: mineral deposits, items, ruins, special objects.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x59D4..0x6210 (2108 bytes, 19 functions, one inline string).
 *
 *   O2:059D4  minerals_random_kind        random mineral kind 1..22, 6 only if the planet's first material is 6
 *   O2:05A0C  minerals_pick_kind          50% first, 25% second, 15% third planet material, else random
 *   O2:05A62  minerals_create_deposit     new type 1 object with quantity 10..99
 *   O2:05ABE  endurium_place_near         random walk to a cell inside the acre, then an Endurium deposit (beside an ancient ruin)
 *   O2:05B3C  minerals_populate_acre      up to rand((richness*3+5)/10) deposits on high cells (anywhere on the Crystal Planet)
 *   O2:05BF4  planet_acre_has_ruin_at     is there a type 5 object at the cell
 *   O2:05C44  artifact_random_id          item id 0x10..0x2e, rarely 0x2f..0x32
 *   O2:05C7C  artifact_maybe_place        30%: an item lies at the cell
 *   O2:05CCA  ruin_try_place              pick a land cell, maybe an item there, create a ruin of the given kind
 *   O2:05D7C  planet_reset_special_count  forget how many special objects were handed out
 *   O2:05D88  planet_next_special_object  next persistent special object of the planet (50% pick)
 *   O2:05E06  planet_place_special_object create type 4 object
 *   O2:05E58  planet_roll_chance          rand(256) <= percent-ish value
 *   O2:05E82  planet_place_ruins          three tries each for the two ruin chances
 *   O2:05F34  planet_create_recent_ruin    create type 5 object of kind 3
 *   O2:05F72  tv_abandon_cargo_at_cell    drop the TV (item 0x33) and its artifact cargo at a cell
 *   O2:06000  planet_load_table_objects import the persistent planet objects as acre objects
 *   O2:0612C  planet_populate_acre        creatures, minerals, special objects, ruins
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

extern WORD nspecial;
extern UBYTE ndeposits;

BYTE planet_cell_is_high();
BYTE artifact_table_find_simple(), creature_box_is_marked();
VOID creature_box_mark();
VOID creature_spawn_for_acre();

WORD minerals_random_kind()
{
	WORD k;

	if (curplanet->pl_comp0 != 6) {
		do
			k = rand2(0x16) + 1;
		while (k == 6);
	} else
		k = 6;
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

VOID minerals_create_deposit(kind, y, x, acre)
WORD kind, y, x, acre;
{
	struct acreobj *o;

	o = creature_record_alloc(acre, 0);
	o->ao_type = OBJ_MINERAL;
	o->ao_kind = kind;
	o->ao_x = y;
	o->ao_y = x;
	o->ao_amount = rand2(0x5a) + 10;
	ndeposits++;
}

VOID endurium_place_near(y0, x0, acre)
WORD y0, x0, acre;
{
	register WORD y, x;

	do {
		y = y0;
		x = x0;
		switch (rand2(4)) {
		case 0:
			y++;
			x++;
			break;
		case 1:
			y--;
			x--;
			break;
		case 2:
			y++;
			x--;
			break;
		case 3:
			y--;
			x++;
			break;
		}
	} while (x < 0 || y < 0 || x >= 0x60 || y >= 0x30);
	minerals_create_deposit(6, y, x, acre);
}

VOID minerals_populate_acre(acre)
WORD acre;
{
	WORD n, i, x, y, xoff, yoff;

	if (curplanet->pl_min) {
		n = rand2((curplanet->pl_min * 3 + 5) / 10);
		creature_box_to_xy(acre, &xoff, &yoff);
		for (i = 0; i < n; i++) {
			y = rand2(0x30);
			x = rand2(0x60);
			if (planet_cell_is_high(x + xoff, y + yoff) || sys_get_planet_num() == PLANET_CRYSTAL)
				minerals_create_deposit(minerals_pick_kind(), y, x, acre);
		}
	}
}

BYTE planet_acre_has_ruin_at(acre, x, y)
WORD acre;
UBYTE x, y;
{
	register struct acreobj *o;

	for (o = creature_box_first(acre); creature_box_more(o); o = creature_record_next(o)) {
		if (o->ao_type == OBJ_RUIN && o->ao_x == y && o->ao_y == x)
			return -1;
	}
	return 0;
}

WORD artifact_random_id()
{
	WORD id;

	id = rand2(0x20) + 0x10;
	if (id > 0x2e)
		id = rand2(4) + 0x2f;
	return id;
}

VOID artifact_maybe_place(acre, y, x)
WORD acre;
BYTE y, x;
{
	struct acreobj *o;

	if (rand2(100) < 30) {
		o = creature_record_alloc(acre, 0);
		o->ao_type = OBJ_ARTIFACT;
		o->ao_kind = artifact_random_id();
		o->ao_x = y;
		o->ao_y = x;
	}
}

BYTE ruin_try_place(kind, py, px, acre)
WORD kind;
WORD *py, *px;
WORD acre;
{
	WORD yoff, xoff;
	struct acreobj *o;

	*py = rand2(0x30);
	*px = rand2(0x60);
	creature_box_to_xy(acre, &xoff, &yoff);
	if (planet_cell_is_land(*px + xoff, *py + yoff)) {
		artifact_maybe_place(acre, *py, *px);
		o = creature_record_alloc(acre, 0);
		o->ao_type = OBJ_RUIN;
		o->ao_kind = kind;
		o->ao_x = *py;
		o->ao_y = *px;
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
	for (i = 0; i <= nspecial && (ok = artifact_table_find_simple(curstar->st_x, curstar->st_y, curplanet->pl_orbit, OBJ_SPECIAL, &id)); i++)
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

BYTE planet_place_special_object(acre, y, x)
WORD acre;
BYTE y, x;
{
	WORD id;
	struct acreobj *o;

	if (planet_next_special_object(&id)) {
		o = creature_record_alloc(acre, 0);
		o->ao_type = OBJ_SPECIAL;
		o->ao_kind = id;
		o->ao_x = y;
		o->ao_y = x;
		return -1;
	}
	return 0;
}

BYTE planet_roll_chance(p)
WORD p;
{
	if (p)
		return (rand2(0x100) <= p);
	return 0;
}

VOID planet_place_ruins(acre)
WORD acre;
{
	WORD y, x, i;

	if (planet_roll_chance(curplanet->pl_ruins)) {
		for (i = 3; --i >= 0;) {
			if (ruin_try_place(RUIN_ANCIENT_ENDURIUM, &y, &x, acre))
				endurium_place_near(y, x, acre);
		}
	}
	if (planet_roll_chance(curplanet->pl_specchance)) {
		for (i = 3; --i >= 0;) {
			if (ruin_try_place(RUIN_RECENT_SPECIAL, &y, &x, acre))
				planet_place_special_object(acre, y, x);
		}
	}
}

VOID planet_create_recent_ruin(acre, x, y)
WORD acre;
BYTE x, y;
{
	struct acreobj *o;

	o = creature_record_alloc(acre, 0);
	o->ao_type = OBJ_RUIN;
	o->ao_kind = RUIN_RECENT_STORY;
	o->ao_x = y;
	o->ao_y = x;
}

VOID tv_abandon_cargo_at_cell(acre, y, x)
WORD acre, y, x;
{
	WORD what, id;

	planet_add_object(acre, y, x, OBJ_ARTIFACT, ART_TV_DEBRIS, 2000, 0);
	gs_tv_lost = -1;
	cargo_select(INV_TV);
	while (cargo_has_more()) {
		what = cargo_cur_type();
		id = cargo_cur_item();
		if (what == OBJ_ARTIFACT && id <= ART_BLACK_BOX)
			planet_add_object(acre, y, x, OBJ_ARTIFACT, id, cargo_cur_volume(), 0);
		cargo_remove_cur();
	}
}

VOID planet_load_table_objects(acre)
WORD acre;
{
	WORD type, x, y;
	BYTE *rec;
	struct acreobj *o;

	for (artifact_table_rewind(); artifact_table_find(curstar->st_x, curstar->st_y, curplanet->pl_orbit, acre, &type, &rec, &x, &y);) {
		if (type == OBJ_SPECIAL)
			continue;
		o = creature_record_alloc(acre, 0);
		o->ao_type = type;
		o->ao_kind = *rec;
		o->ao_x = y;
		o->ao_y = x;
		if ((type == OBJ_RUIN && *rec == RUIN_ANCIENT_ENDURIUM) || *rec == RUIN_ANCIENT_STORY) {
			endurium_place_near(o->ao_x, o->ao_y, acre);
			*rec = RUIN_ANCIENT_MINED;
		} else if (type == OBJ_MESSAGE || type == OBJ_ARTIFACT) {
			if (*rec <= AR_DROPPED) {
				if (!planet_acre_has_ruin_at(acre, x, y))
					planet_create_recent_ruin(acre, x, y);
			} else
				o->ao_kind -= AR_DROPPED;
		}
	}
}

VOID planet_populate_acre(acre)
WORD acre;
{
	if (curplanet->pl_nspecies)
		creature_spawn_for_acre(acre);
	minerals_populate_acre(acre);
	planet_load_table_objects(acre);
	planet_place_ruins(acre);
}

VOID planet_populate_box(bx, by)
WORD bx, by;
{
	BYTE old;
	WORD acre;

	old = scrback();
	setshow(-1);
	if (bx >= 0 && bx < 0x480) {
		if (by < 0)
			by += 0x480;
		else if (by >= 0x480)
			by -= 0x480;
		if ((BYTE) creature_box_from_xy(bx, by, &acre)) {
			if (!creature_box_is_marked(acre)) {
				creature_box_mark(acre);
				planet_populate_acre(acre);
			}
		} else
			Error("illegal box %d %d", by, bx);
	}
	setshow(old);
}
