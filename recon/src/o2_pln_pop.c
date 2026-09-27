/*
 * o2_pln_pop.c - populating an acre of the planet surface: mineral deposits, items, ruins, special objects.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x59D4..0x6210 (2108 bytes, 19 functions, one inline string).
 *
 *   O2:059D4  minerals_random_kind        random mineral kind 1..22, 6 only if the planet's first material is 6
 *   O2:05A0C  minerals_pick_kind          50% first, 25% second, 15% third planet material, else random
 *   O2:05A62  minerals_create_deposit     new type 1 object with quantity 10..99
 *   O2:05ABE  minerals_place_near         random walk to a cell inside the acre, then a kind 6 deposit
 *   O2:05B3C  minerals_populate_acre      (richness*3+5)/10 deposits on low cells
 *   O2:05BF4  planet_acre_has_ruin_at     is there a type 5 object at the cell
 *   O2:05C44  artifact_random_id          item id 0x10..0x2e, rarely 0x2f..0x32
 *   O2:05C7C  artifact_maybe_place        30%: an item lies at the cell
 *   O2:05CCA  ruin_try_place              pick a land cell, maybe an item there, create a ruin of the given kind
 *   O2:05D7C  planet_reset_special_count  forget how many special objects were handed out
 *   O2:05D88  planet_next_special_object  next persistent special object of the planet (50% pick)
 *   O2:05E06  planet_place_special_object create type 4 object
 *   O2:05E58  planet_roll_chance          rand(256) <= percent-ish value
 *   O2:05E82  planet_place_ruins          three tries each for the two ruin chances
 *   O2:05F34  planet_create_ruin_kind3    create type 5 object of kind 3
 *   O2:05F72  tv_abandon_cargo_at_cell    drop the TV (item 0x33) and its artifact cargo at a cell
 *   O2:06000  planet_load_special_objects import the persistent planet objects as acre objects
 *   O2:0612C  planet_populate_acre        creatures, minerals, special objects, ruins
 *   O2:06162  planet_populate_box         ENTRY: populate a map box once ("illegal box %d %d")
 */
#include "sf.h"
#include "w19_creature.h"

extern struct oplan *curplanet;
extern struct ostar *curstar;
extern WORD nspecial;
extern BYTE gs_tv_lost;
extern UBYTE ndeposits;

BYTE planet_cell_is_low(), planet_cell_is_land();
struct aobj *acre_obj_new(), *acre_first(), *acre_next();
BYTE acre_more(), getshow();
WORD rand2(), game_07940();
BYTE game_07232(), game_07f6a(), game_08544(), game_03312(), game_03054(), game_030fe();
VOID setshow(), acre_origin(), Error(), game_070c2(), game_07f00(), game_02f9e(), game_0360c(), ov2_02e92();
WORD game_03158(), game_070d2();
VOID creature_spawn_for_acre();

WORD minerals_random_kind()
{
	WORD k;

	if (curplanet->op_comp0 != 6) {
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
		return curplanet->op_comp0;
	if (r < 75)
		return curplanet->op_comp1;
	if (r < 90)
		return curplanet->op_comp2;
	return minerals_random_kind();
}

VOID minerals_create_deposit(kind, y, x, acre)
WORD kind, y, x, acre;
{
	struct aobj *o;

	o = acre_obj_new(acre, 0);
	o->ao_type = 1;
	o->ao_kind = kind;
	o->ao_y = y;
	o->ao_x = x;
	o->ao_w4 = rand2(0x5a) + 10;
	ndeposits++;
}

VOID minerals_place_near(y0, x0, acre)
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

	if (curplanet->op_minerals) {
		n = rand2((curplanet->op_minerals * 3 + 5) / 10);
		acre_origin(acre, &xoff, &yoff);
		for (i = 0; i < n; i++) {
			y = rand2(0x30);
			x = rand2(0x60);
			if (planet_cell_is_low(x + xoff, y + yoff) || game_07940() == 0x17)
				minerals_create_deposit(minerals_pick_kind(), y, x, acre);
		}
	}
}

BYTE planet_acre_has_ruin_at(acre, x, y)
WORD acre;
UBYTE x, y;
{
	register struct aobj *o;

	for (o = acre_first(acre); acre_more(o); o = acre_next(o)) {
		if (o->ao_type == 5 && o->ao_y == y && o->ao_x == x)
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
	struct aobj *o;

	if (rand2(100) < 30) {
		o = acre_obj_new(acre, 0);
		o->ao_type = 2;
		o->ao_kind = artifact_random_id();
		o->ao_y = y;
		o->ao_x = x;
	}
}

BYTE ruin_try_place(kind, py, px, acre)
WORD kind;
WORD *py, *px;
WORD acre;
{
	WORD yoff, xoff;
	struct aobj *o;

	*py = rand2(0x30);
	*px = rand2(0x60);
	acre_origin(acre, &xoff, &yoff);
	if (planet_cell_is_land(*px + xoff, *py + yoff)) {
		artifact_maybe_place(acre, *py, *px);
		o = acre_obj_new(acre, 0);
		o->ao_type = 5;
		o->ao_kind = kind;
		o->ao_y = *py;
		o->ao_x = *px;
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

	game_070c2();
	for (i = 0; i <= nspecial && (ok = game_07232(curstar->os_x, curstar->os_y, curplanet->op_orbit, 4, &id)); i++)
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
	struct aobj *o;

	if (planet_next_special_object(&id)) {
		o = acre_obj_new(acre, 0);
		o->ao_type = 4;
		o->ao_kind = id;
		o->ao_y = y;
		o->ao_x = x;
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

	if (planet_roll_chance(curplanet->op_ruinchance)) {
		for (i = 3; --i >= 0;) {
			if (ruin_try_place(2, &y, &x, acre))
				minerals_place_near(y, x, acre);
		}
	}
	if (planet_roll_chance(curplanet->op_specchance)) {
		for (i = 3; --i >= 0;) {
			if (ruin_try_place(1, &y, &x, acre))
				planet_place_special_object(acre, y, x);
		}
	}
}

VOID planet_create_ruin_kind3(acre, x, y)
WORD acre;
BYTE x, y;
{
	struct aobj *o;

	o = acre_obj_new(acre, 0);
	o->ao_type = 5;
	o->ao_kind = 3;
	o->ao_y = y;
	o->ao_x = x;
}

VOID tv_abandon_cargo_at_cell(acre, y, x)
WORD acre, y, x;
{
	WORD what, id;

	ov2_02e92(acre, y, x, 2, 0x33, 2000, 0);
	gs_tv_lost = -1;
	game_02f9e(2);
	while (game_03312()) {
		what = game_03054();
		id = game_030fe();
		if (what == 2 && id <= 0xf)
			ov2_02e92(acre, y, x, 2, id, game_03158(), 0);
		game_0360c();
	}
}

VOID planet_load_special_objects(acre)
WORD acre;
{
	WORD type, x, y;
	BYTE *rec;
	struct aobj *o;

	for (game_070c2(); game_070d2(curstar->os_x, curstar->os_y, curplanet->op_orbit, acre, &type, &rec, &x, &y);) {
		if (type == 4)
			continue;
		o = acre_obj_new(acre, 0);
		o->ao_type = type;
		o->ao_kind = *rec;
		o->ao_y = y;
		o->ao_x = x;
		if ((type == 5 && *rec == 2) || *rec == 4) {
			minerals_place_near(o->ao_y, o->ao_x, acre);
			*rec = 6;
		} else if (type == 3 || type == 2) {
			if (*rec <= 0x33) {
				if (!planet_acre_has_ruin_at(acre, x, y))
					planet_create_ruin_kind3(acre, x, y);
			} else
				o->ao_kind -= 0x33;
		}
	}
}

VOID planet_populate_acre(acre)
WORD acre;
{
	if (curplanet->op_nspecies)
		creature_spawn_for_acre(acre);
	minerals_populate_acre(acre);
	planet_load_special_objects(acre);
	planet_place_ruins(acre);
}

VOID planet_populate_box(bx, by)
WORD bx, by;
{
	BYTE old;
	WORD acre;

	old = getshow();
	setshow(-1);
	if (bx >= 0 && bx < 0x480) {
		if (by < 0)
			by += 0x480;
		else if (by >= 0x480)
			by -= 0x480;
		if (game_08544(bx, by, &acre)) {
			if (!game_07f6a(acre)) {
				game_07f00(acre);
				planet_populate_acre(acre);
			}
		} else
			Error("illegal box %d %d", by, bx);
	}
	setshow(old);
}
