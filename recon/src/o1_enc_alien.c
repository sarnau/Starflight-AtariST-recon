/*
 * o1_enc_alien.c - accessors of the encounter's ship slots (struct alien, D:D0AA, 24 bytes each) and the vessel type table.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x46B0..0x4988 (728 bytes).  bsr.b from enc_any_alien_alive to enc_slot_alive.
 *
 *   46B0  enc_stagger_alien_actions          next-action time of every alien slot = now + slot * 0x24 + type delay * 0x24 + 0x90
 *   473C  enc_alien_size          size word of the slot's vessel type
 *   476E  scan_alien_cargo        the four cargo element ids of a ship slot (6 = fuel)
 *   4854  enc_alien_type_name     SCOUT / WARSHIP / TRANSPORT / UNKNOWN
 *   48DE  enc_alien_type          the slot's type byte
 *   4900  enc_slot_alive          hit points > 0
 *   4928  enc_alien_shield_class  (shield + 199) / 200
 *   4952  enc_any_alien_alive     any alien slot 1..nalien alive
 */
#include "enc.h"
#include "snd.h"

VOID enc_stagger_alien_actions()
{
	BYTE i;

	for (i = 1; i <= nalien; i++)
		aliens[i].al_time = timrd() + i * 0x24 + vtypes[aliens[i].al_type].vs_delay * 0x24 + 0x90;
}

WORD enc_alien_size(slot)
BYTE slot;
{
	return vtypes[aliens[slot].al_type].vs_size;
}

VOID scan_alien_cargo(out, slot)
BYTE *out;
BYTE slot;
{
	out[0] = aliens[slot].al_has[0] ? 6 : 0;
	out[1] = aliens[slot].al_has[1] ? aliens[slot].al_item[0] : 0;
	out[2] = aliens[slot].al_has[2] ? aliens[slot].al_item[1] : 0;
	out[3] = aliens[slot].al_has[3] ? aliens[slot].al_item[2] : 0;
}

BYTE *enc_alien_type_name(slot)
BYTE slot;
{
	BYTE *p;

	switch (aliens[slot].al_type) {
	case 1:
		p = "SCOUT";
		break;
	case 2:
		p = "WARSHIP";
		break;
	case 0:
		p = "TRANSPORT";
		break;
	case 3:
		p = "UNKNOWN";
		break;
	}
	return p;
}

WORD enc_alien_type(slot)
BYTE slot;
{
	return aliens[slot].al_type;
}

BYTE enc_slot_alive(slot)
BYTE slot;
{
	return aliens[slot].al_hp > 0;
}

WORD enc_alien_shield_class(slot)
BYTE slot;
{
	return (aliens[slot].al_shield + 199) / 200;
}

BYTE enc_any_alien_alive()
{
	BYTE i;

	for (i = 1; i <= nalien; i++)
		if (enc_slot_alive(i))
			return -1;
	return 0;
}
