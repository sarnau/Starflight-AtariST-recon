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

BYTE planet_cell_is_high();
BYTE artifact_table_find_simple(), creature_box_is_marked();
VOID creature_box_mark();
VOID creature_spawn_for_acre();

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

VOID minerals_create_deposit(kind, x, y, acre)
WORD kind, x, y, acre;
{
	struct acreobj *o;

	o = creature_record_alloc(acre, 0);
	o->ao_type = OBJ_MINERAL;
	o->ao_kind = kind;
	o->ao_x = x;
	o->ao_y = y;
	o->ao_amount = rand2(90) + 10;
	ndeposits++;
}

VOID endurium_place_near(x0, y0, acre)
WORD x0, y0, acre;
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
	} while (y < 0 || x < 0 || y >= 96 || x >= 48);
	minerals_create_deposit(6, x, y, acre);
}

VOID minerals_populate_acre(acre)
WORD acre;
{
	WORD n, i, y, x, yoff, xoff;

	if (curplanet->pl_min) {
		n = rand2((curplanet->pl_min * 3 + 5) / 10);
		creature_box_to_xy(acre, &yoff, &xoff);
		for (i = 0; i < n; i++) {
			x = rand2(48);
			y = rand2(96);
			if (planet_cell_is_high(y + yoff, x + xoff) || sys_get_planet_num() == PLANET_CRYSTAL)
				minerals_create_deposit(minerals_pick_kind(), x, y, acre);
		}
	}
}

BYTE planet_acre_has_ruin_at(acre, y, x)
WORD acre;
UBYTE y, x;
{
	register struct acreobj *o;

	for (o = creature_box_first(acre); creature_box_more(o); o = creature_record_next(o)) {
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

VOID artifact_maybe_place(acre, x, y)
WORD acre;
BYTE x, y;
{
	struct acreobj *o;

	if (rand2(100) < 30) {
		o = creature_record_alloc(acre, 0);
		o->ao_type = OBJ_ARTIFACT;
		o->ao_kind = artifact_random_id();
		o->ao_x = x;
		o->ao_y = y;
	}
}

BYTE ruin_try_place(kind, px, py, acre)
WORD kind;
WORD *px, *py;
WORD acre;
{
	WORD xoff, yoff;
	struct acreobj *o;

	*px = rand2(48);
	*py = rand2(96);
	creature_box_to_xy(acre, &yoff, &xoff);
	if (planet_cell_is_land(*py + yoff, *px + xoff)) {
		artifact_maybe_place(acre, *px, *py);
		o = creature_record_alloc(acre, 0);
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
	for (i = 0; i <= nspecial && (ok = artifact_table_find_simple(curstar->st_y, curstar->st_x, curplanet->pl_orbit, OBJ_SPECIAL, &id)); i++)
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

BYTE planet_place_special_object(acre, x, y)
WORD acre;
BYTE x, y;
{
	WORD id;
	struct acreobj *o;

	if (planet_next_special_object(&id)) {
		o = creature_record_alloc(acre, 0);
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

VOID planet_place_ruins(acre)
WORD acre;
{
	WORD x, y, i;

	if (planet_roll_chance(curplanet->pl_ruins)) {
		for (i = 3; --i >= 0;) {
			if (ruin_try_place(RUIN_ANCIENT_ENDURIUM, &x, &y, acre))
				endurium_place_near(x, y, acre);
		}
	}
	if (planet_roll_chance(curplanet->pl_specchance)) {
		for (i = 3; --i >= 0;) {
			if (ruin_try_place(RUIN_RECENT_SPECIAL, &x, &y, acre))
				planet_place_special_object(acre, x, y);
		}
	}
}

VOID planet_create_recent_ruin(acre, y, x)
WORD acre;
BYTE y, x;
{
	struct acreobj *o;

	o = creature_record_alloc(acre, 0);
	o->ao_type = OBJ_RUIN;
	o->ao_kind = RUIN_RECENT_STORY;
	o->ao_x = x;
	o->ao_y = y;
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
	WORD type, y, x;
	BYTE *rec;
	struct acreobj *o;

	for (artifact_table_rewind(); artifact_table_find(curstar->st_y, curstar->st_x, curplanet->pl_orbit, acre, &type, &rec, &y, &x);) {
		if (type == OBJ_SPECIAL)
			continue;
		o = creature_record_alloc(acre, 0);
		o->ao_type = type;
		o->ao_kind = *rec;
		o->ao_x = x;
		o->ao_y = y;
		if ((type == OBJ_RUIN && *rec == RUIN_ANCIENT_ENDURIUM) || *rec == RUIN_ANCIENT_STORY) {
			endurium_place_near(o->ao_x, o->ao_y, acre);
			*rec = RUIN_ANCIENT_MINED;
		} else if (type == OBJ_MESSAGE || type == OBJ_ARTIFACT) {
			if (*rec <= AR_DROPPED) {
				if (!planet_acre_has_ruin_at(acre, y, x))
					planet_create_recent_ruin(acre, y, x);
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

VOID planet_populate_box(by, bx)
WORD by, bx;
{
	BYTE old;
	WORD acre;

	old = scrback();
	setshow(-1);
	if (by >= 0 && by < 1152) {
		if (bx < 0)
			bx += 1152;
		else if (bx >= 1152)
			bx -= 1152;
		if ((BYTE) creature_box_from_xy(by, bx, &acre)) {
			if (!creature_box_is_marked(acre)) {
				creature_box_mark(acre);
				planet_populate_acre(acre);
			}
		} else
			Error("illegal box %d %d", bx, by);
	}
	setshow(old);
}
