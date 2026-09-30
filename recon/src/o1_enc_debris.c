/*
 * o1_enc_debris.c - salvage from the wrecks of an encounter, and the arena redraw.
 *
 * Original: O01.OVL hunk 3, O1:0x10EC4..0x11348 (1156 bytes, three functions, inline strings; end of the overlay code).
 * The cargo of every wreck (a ship with ar_hp == 0) within 15 units is moved into a temporary hold "neardebr" (200 bytes)
 * which the player can take from; what is left is written back into the wrecks' cargo slots ("restdeb").
 *
 *   O1:10EC4  debristo    load the hold "neardebr" and move the cargo of the near wrecks into it: Endurium and the three
 *                         cargo slots; true if any wreck had cargo
 *   O1:110E8  debrisfrom  write what is left in the hold back into the wrecks' slots, free the hold
 *   O1:112F6  encredraw   redraw the arena: background, ships, effects, beams
 */
#include "sf.h"
#include "enc.h"
#include "cargo.h"
#include "gfx.h"
#include "sys.h"
#include "gs.h"
#include "colours.h"
#include "items.h"

#define SALVAGE_RANGE	15		/* a wreck this close to the player can be salvaged */

#define DEBRIS_BYTES	200		/* the temporary inventory the wrecks' cargo is gathered into */

BYTE debristo()
{
	BYTE i, c, any;

	any = 0;
	debrisbuf = arena_alloc(DEBRIS_BYTES, "neardebr");
	cargo_init_buffers(debrisbuf, DEBRIS_BYTES, arena_alloc(0, "neardeb2"), 0);
	cargo_select(INV_TV);
	cargo_set_no_merge(-1);
	for (i = 1; i <= nalien; i++) {
		if (aliens[i].al_hp == 0 && combat_dist_to_player(i) < SALVAGE_RANGE) {
			if (aliens[i].al_qty[0])
				cargo_add(OBJ_MINERAL, MIN_ENDURIUM, aliens[i].al_qty[0]);
			if (c = aliens[i].al_item[0]) {
				any = -1;
				if (aliens[i].al_qty[1])
					cargo_add(OBJ_MINERAL, c, aliens[i].al_qty[1]);
			}
			if (c = aliens[i].al_item[1]) {
				any = -1;
				if (aliens[i].al_qty[2])
					cargo_add(OBJ_MINERAL, c, aliens[i].al_qty[2]);
			}
			if (c = aliens[i].al_item[2]) {
				any = -1;
				if (aliens[i].al_qty[3])
					cargo_add(OBJ_MINERAL, c, aliens[i].al_qty[3]);
			}
		}
	}
	cargo_set_no_merge(0);
	return any;
}

VOID debrisfrom()
{
	BYTE i;
	WORD n;

	cargo_select(INV_TV);
	for (i = 1; i <= nalien; i++) {
		if (aliens[i].al_hp == 0 && combat_dist_to_player(i) < SALVAGE_RANGE) {
			if (cargo_find(OBJ_MINERAL, MIN_ENDURIUM)) {
				aliens[i].al_qty[0] = n = cargo_cur_volume();
				if (n)
					cargo_remove_cur();
			} else
				aliens[i].al_qty[0] = 0;
			if (cargo_find(OBJ_MINERAL, aliens[i].al_item[0])) {
				aliens[i].al_qty[1] = n = cargo_cur_volume();
				if (n)
					cargo_remove_cur();
			} else
				aliens[i].al_qty[1] = 0;
			if (cargo_find(OBJ_MINERAL, aliens[i].al_item[1])) {
				aliens[i].al_qty[2] = n = cargo_cur_volume();
				if (n)
					cargo_remove_cur();
			} else
				aliens[i].al_qty[2] = 0;
			if (cargo_find(OBJ_MINERAL, aliens[i].al_item[2])) {
				aliens[i].al_qty[3] = n = cargo_cur_volume();
				if (n)
					cargo_remove_cur();
			} else
				aliens[i].al_qty[3] = 0;
		}
	}
	arena_reset(debrisbuf, "restdeb");
}

VOID encredraw()
{
	scrcopy();
	setshow(0);
	if (gs.in_nebula)
		mainview_fill(CLR_LTGREEN);
	else
		mainview_fill(CLR_BLACK);
	mainview_clip();
	drawships();
	combat_draw_projectiles();
	beams();
	scrfull();
	scrflip();
	setshow(-1);
}
