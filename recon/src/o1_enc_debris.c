/*
 * o1_enc_debris.c - salvage from the wrecks of an encounter, and the arena redraw.
 *
 * Original: O01.OVL hunk 3, O1:0x10EC4..0x11348 (1156 bytes, three functions, inline strings; end of the overlay code).
 * Worker w17.
 * The cargo of every wreck (a ship with ar_hp == 0) within 15 units is moved into a temporary hold "neardebr" (200 bytes)
 * which the player can take from; what is left is written back into the wrecks' cargo slots ("restdeb").
 *
 *   O1:10EC4  debristo    load the hold "neardebr" and move the cargo of the near wrecks into it: cash (kind 6) and the three
 *                         cargo slots; true if any wreck had cargo                            (Ghidra: enc_debris_to_cargo)
 *   O1:110E8  debrisfrom  write what is left in the hold back into the wrecks' slots, free the hold  (enc_debris_from_cargo)
 *   O1:112F6  encredraw   redraw the arena: background, ships, effects, beams                          (enc_redraw)
 */
#include "sf.h"
#include "o1_enc.h"

extern LONG debrisbuf;		/* D:A132 */
extern BYTE in_nebula;		/* D:AD36 */

extern LONG arena_alloc();
extern VOID arena_reset(), cargo_init_buffers(), cargo_select(), cargo_set_flag_1285(), cargo_add(), scrcopy(), setshow(), mainview_fill(), mainview_clip(), scrfull(), scrflip();
extern VOID drawships(), combat_draw_projectiles(), beams(), cargo_remove_cur();
extern WORD combat_dist_to_player(), cargo_cur_volume();
extern BYTE cargo_find();

BYTE debristo()
{
	BYTE i, c, any;

	any = 0;
	debrisbuf = arena_alloc(0xc8, "neardebr");
	cargo_init_buffers(debrisbuf, 0xc8, arena_alloc(0, "neardeb2"), 0);
	cargo_select(2);
	cargo_set_flag_1285(-1);
	for (i = 1; i <= nalien; i++) {
		if (arena[i].ar_hp == 0 && combat_dist_to_player(i) < 15) {
			if (arena[i].ar_cash)
				cargo_add(1, 6, arena[i].ar_cash);
			if (c = arena[i].ar_kind[0]) {
				any = -1;
				if (arena[i].ar_qty[0])
					cargo_add(1, c, arena[i].ar_qty[0]);
			}
			if (c = arena[i].ar_kind[1]) {
				any = -1;
				if (arena[i].ar_qty[1])
					cargo_add(1, c, arena[i].ar_qty[1]);
			}
			if (c = arena[i].ar_kind[2]) {
				any = -1;
				if (arena[i].ar_qty[2])
					cargo_add(1, c, arena[i].ar_qty[2]);
			}
		}
	}
	cargo_set_flag_1285(0);
	return any;
}

VOID debrisfrom()
{
	BYTE i;
	WORD n;

	cargo_select(2);
	for (i = 1; i <= nalien; i++) {
		if (arena[i].ar_hp == 0 && combat_dist_to_player(i) < 15) {
			if (cargo_find(1, 6)) {
				arena[i].ar_cash = n = cargo_cur_volume();
				if (n)
					cargo_remove_cur();
			} else
				arena[i].ar_cash = 0;
			if (cargo_find(1, arena[i].ar_kind[0])) {
				arena[i].ar_qty[0] = n = cargo_cur_volume();
				if (n)
					cargo_remove_cur();
			} else
				arena[i].ar_qty[0] = 0;
			if (cargo_find(1, arena[i].ar_kind[1])) {
				arena[i].ar_qty[1] = n = cargo_cur_volume();
				if (n)
					cargo_remove_cur();
			} else
				arena[i].ar_qty[1] = 0;
			if (cargo_find(1, arena[i].ar_kind[2])) {
				arena[i].ar_qty[2] = n = cargo_cur_volume();
				if (n)
					cargo_remove_cur();
			} else
				arena[i].ar_qty[2] = 0;
		}
	}
	arena_reset(debrisbuf, "restdeb");
}

VOID encredraw()
{
	scrcopy();
	setshow(0);
	if (in_nebula)
		mainview_fill(5);
	else
		mainview_fill(0);
	mainview_clip();
	drawships();
	combat_draw_projectiles();
	beams();
	scrfull();
	scrflip();
	setshow(-1);
}
