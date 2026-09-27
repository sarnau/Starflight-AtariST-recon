/*
 * cargo_inv.c - the cargo inventory buffers: creation, selection and the sizes.
 * Starflight game code (no toolkit source).
 *
 * Original: STARFLT.AGO hunk 0, C:0x2ECA..0x3054.
 *
 *   C:02ECA  creature_type_name   body-type name of a creature type (table D:0F8A)   (Ghidra: creature_type_name)
 *   C:02EE4  cargo_init_holds     allocate the ship-hold (0x5EC) and starport-depot (0x56C) buffers in the game state (cargo_init_holds)
 *   C:02F06  cargo_init_buffers   set up inventories 2 and 3 in caller buffers (ptr, size, ptr, size)                  (cargo_init_buffers)
 *   C:02F76  game_noop_hook       empty                                                                                (game_noop_hook_2f76)
 *   C:02F7E  cargo_rewind         cursor to the first record of the current inventory                                  (cargo_rewind)
 *   C:02F9E  cargo_select         make an (allocated) inventory the current one, cursor and end pointer                (cargo_select)
 *   C:02FE6  cargo_used_volume_cur  used volume of the current inventory                                               (cargo_used_volume_cur)
 *   C:03004  cargo_used_volume    used volume of inventory n                                                           (cargo_used_volume)
 *   C:03022  cargo_free_ship_hold free volume of the ship's hold: 500 per pod + 500                                    (cargo_free_ship_hold)
 *   C:03040  cargo_free_tv        free volume of the terrain vehicle: 500                                              (cargo_free_tv)
 *
 * Layout of the inventories: w8_cargo.h.  cargo_rewind is reached from cargo_select with `bsr.b`: same source file.
 */
#include "sf.h"
#include "w8_cargo.h"

extern BYTE *creaturename[];
extern UBYTE gs_pods;		/* D:A1DA number of cargo pods */
extern BYTE *game_state_ptr();		/* C:6D08 pointer into the game state block */
extern VOID memset();

BYTE *creature_type_name(n)
WORD n;
{
	return creaturename[n];
}

VOID cargo_init_holds()
{
	cargo_inv[0] = (WORD *) game_state_ptr(0x5ec);
	cargo_inv[1] = (WORD *) game_state_ptr(0x56c);
}

VOID cargo_init_buffers(bufa, sizea, bufb, sizeb)
WORD *bufa;
UWORD sizea;
WORD *bufb;
UWORD sizeb;
{
	cargo_inv[2] = bufa;
	memset(bufa, sizea, 0);
	bufa[0] = (sizea - 6) >> 1;
	bufa[1] = 0;
	bufa[2] = 0;
	cargo_inv[3] = bufb;
	memset(bufb, sizeb, 0);
	bufb[0] = (sizeb - 6) >> 1;
	bufb[1] = 0;
	bufb[2] = 0;
}

VOID game_noop_hook()
{
}

VOID cargo_rewind()
{
	cargo_cursor = cargo_inv[cargo_cur] + 3;
}

VOID cargo_select(n)
BYTE n;
{
	if (!cargo_inv[n])
		return;
	cargo_cur = n;
	cargo_rewind();
	cargo_end = cargo_cursor + cargo_inv[cargo_cur][1];
}

WORD cargo_used_volume_cur()
{
	return cargo_inv[cargo_cur][2];
}

WORD cargo_used_volume(n)
BYTE n;
{
	return cargo_inv[n][2];
}

WORD cargo_free_ship_hold()
{
	return gs_pods * 500 + 500 - cargo_inv[0][2];
}

WORD cargo_free_tv()
{
	return 500 - cargo_inv[2][2];
}
