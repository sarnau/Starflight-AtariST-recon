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
#include "enc.h"

extern struct enctype enctypes[];	/* D:BDCC */
extern struct alien aliens[];		/* D:D0AA */
extern WORD enc_cur_type;		/* D:BE9C */
extern WORD nalien;			/* D:D35A */
extern WORD comm_d5274;		/* D:5274 */
extern WORD saved_mode;			/* D:9DEE */
extern UBYTE gs_sub;			/* D:A1CD */
extern BYTE in_nebula;			/* D:AD36 */
extern VOID bonk(), kbtime(), scrcopy(), setshow(), scrflip(), mainview_fill(), bridgedirty_set();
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
	aliens[slot].al_type = vt->vs_type;
	aliens[slot].al_race = vt->vs_race;
	if (near) {
		aliens[slot].al_x = aliens[0].al_x + (rand(0x4b) + 0x4b) * (rand(2) ? 1 : -1);
		aliens[slot].al_y = aliens[0].al_y + (rand(0x4b) + 0x4b) * (rand(2) ? 1 : -1);
	} else {
		aliens[slot].al_x = rand(0x96) + aliens[0].al_x - 0x4b;
		aliens[slot].al_y = rand(0x96) + aliens[0].al_y - 0x4b;
	}
	aliens[slot].al_frame = rand(8);
	aliens[slot].al_hp = vt->vs_hp;
	aliens[slot].al_shield = vt->vs_shield;
	aliens[slot].al_item[0] = vt->vs_item[0];
	aliens[slot].al_item[1] = vt->vs_item[1];
	aliens[slot].al_item[2] = vt->vs_item[2];
	aliens[slot].al_has[0] = vt->vs_fuel;
	aliens[slot].al_has[1] = vt->vs_has[0];
	aliens[slot].al_has[2] = vt->vs_has[1];
	aliens[slot].al_has[3] = vt->vs_has[2];
	aliens[slot].al_time = timrd() + slot * 24 + 0x48;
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
	mainview_fill(in_nebula ? 5 : 0);
	scrflip();
	setshow(-1);
	bridgedirty_set();
	enc_save_mode(gs_sub);
	gs_sub = 6;
	enc_size_class_range(&min, &max);
	nalien = enc_ship_count();
	comm_d5274 = nalien;
	aliens[0].al_x = 0;
	aliens[0].al_y = 0;
	comm_init_encounter();
	enc_init_combat();
	scrcopy();
}
