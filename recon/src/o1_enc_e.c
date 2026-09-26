/*
 * o1_enc_e.c - ship count from the size class, filling a ship slot, and beginning an encounter.
 *
 * Original: O01.OVL (unit O1), 0x28C0..0x2CE4.  No strings.  enc_begin reaches enc_save_mode with a bsr.b, so the mode
 * accessors and enc_begin are in this file.
 *
 *   O1:28C0  enc_size_class_range  minimum / maximum number of ships from the size class (0x700) of the current type row
 *   O1:29A4  enc_create_ship       fill ship slot n from vessel type record vt; near the player (flag) or at random
 *   O1:2C38  enc_save_mode         remember the bridge sub-mode (D:9DEE)
 *   O1:2C46  enc_get_saved_mode
 *   O1:2C52  enc_begin             start an encounter: beeps, redraw, save the mode, set sub-mode 6, pick the number of ships,
 *                                  initialise communication and combat
 */
#include "sf.h"
#include "w14_enc.h"

extern struct enctype enctypes[];	/* D:BDCC */
extern struct eslot eslots[];		/* D:D0AA */
extern WORD enc_cur_type;		/* D:BE9C */
extern WORD enc_nalien;			/* D:D35A */
extern WORD enc_to_spawn;		/* D:5274 */
extern WORD saved_mode;			/* D:9DEE */
extern UBYTE ship_mode;			/* D:A1CD */
extern BYTE flag_ad36;			/* D:AD36 */
extern VOID bonk(), kbtime(), scrcopy(), setshow(), scrflip(), game_01468(), game_004e4();
extern VOID comm_init_encounter(), enc_init_combat();
extern WORD enc_ship_count(), rand();
extern LONG timrd();

VOID enc_size_class_range(pmin, pmax)
WORD *pmin, *pmax;
{
	switch (enctypes[enc_cur_type].et_flags & 0x700) {
	case 0x100:
		*pmin = 1;
		*pmax = 1;
		break;
	case 0x200:
		*pmin = 3;
		*pmax = 3;
		break;
	case 0x300:
		*pmin = 6;
		*pmax = 3;
		break;
	case 0x400:
		*pmin = 8;
		*pmax = 6;
		break;
	case 0x500:
		*pmin = 8;
		*pmax = 8;
		break;
	case 0x600:
		*pmin = 0x7fff;
		*pmax = 8;
		break;
	case 0x700:
		*pmin = 0x7fff;
		*pmax = 10;
		break;
	}
}

VOID enc_create_ship(slot, vt, near)
BYTE slot;
struct vessel *vt;
BYTE near;
{
	eslots[slot].es_type = vt->vs_7;
	eslots[slot].es_01 = vt->vs_6;
	if (near) {
		eslots[slot].es_x = eslots[0].es_x + (rand(0x4b) + 0x4b) * (rand(2) ? 1 : -1);
		eslots[slot].es_y = eslots[0].es_y + (rand(0x4b) + 0x4b) * (rand(2) ? 1 : -1);
	} else {
		eslots[slot].es_x = rand(0x96) + eslots[0].es_x - 0x4b;
		eslots[slot].es_y = rand(0x96) + eslots[0].es_y - 0x4b;
	}
	eslots[slot].es_flag13 = rand(8);
	eslots[slot].es_hp = vt->vs_hp;
	eslots[slot].es_shield = vt->vs_shield;
	eslots[slot].es_item[0] = vt->vs_item[0];
	eslots[slot].es_item[1] = vt->vs_item[1];
	eslots[slot].es_item[2] = vt->vs_item[2];
	eslots[slot].es_has[0] = vt->vs_f;
	eslots[slot].es_has[1] = vt->vs_has[0];
	eslots[slot].es_has[2] = vt->vs_has[1];
	eslots[slot].es_has[3] = vt->vs_has[2];
	eslots[slot].es_time = timrd() + slot * 24 + 0x48;
}

VOID enc_save_mode(m)
WORD m;
{
	saved_mode = m;
}

WORD enc_get_saved_mode()
{
	return saved_mode;
}

VOID enc_begin()
{
	WORD min, max;

	bonk();
	kbtime(3);
	bonk();
	kbtime(3);
	bonk();
	scrcopy();
	setshow(0);
	game_01468(flag_ad36 ? 5 : 0);
	scrflip();
	setshow(-1);
	game_004e4();
	enc_save_mode(ship_mode);
	ship_mode = 6;
	enc_size_class_range(&min, &max);
	enc_nalien = enc_ship_count();
	enc_to_spawn = enc_nalien;
	eslots[0].es_x = 0;
	eslots[0].es_y = 0;
	comm_init_encounter();
	enc_init_combat();
	scrcopy();
}
