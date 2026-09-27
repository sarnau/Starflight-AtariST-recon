/*
 * o1_scan_c.c - sensor scan, part 3: analysis of an encounter target, the mass read-out and the SENSORS box.
 *
 * Original: O01.OVL (unit O1), 0x0698..0x0A80.  Strings in the data hunk (+Q).
 * scan_encounter_analysis calls scan_get_target_alive with a bsr.b, so the three little accessors and the analysis are one file.
 *
 *   O1:0698  scan_set_target_alive     the last scanned encounter object is a live ship (D:4B9D)
 *   O1:06A6  scan_clear_target_alive
 *   O1:06B2  scan_get_target_alive
 *   O1:06C0  scan_encounter_analysis   ANALYSIS OF LAST SENSOR READING for an encounter (life-form / ship / debris,
 *                                      relative size, shields, weapons)
 *   O1:0918  scan_draw_mass            MASS: m x10^e TONS in the sensor box (exponent two digits, mantissa one)
 *   O1:09C0  scan_draw_sensor_box      SENSORS box: mass, BIO:, MIN: or ENERGY:
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:4B9D 1 bytes */
BYTE scan_target_alive = 0;

extern BYTE scan_target_alive;		/* D:4B9D */
extern BYTE enc_shield_up;		/* D:527A */
extern BYTE enc_weapons_armed;		/* D:527B */
extern VOID game_02142(), setshow(), msg_printf(), scrcopy(), prntat();
extern BYTE game_08f86(), game_08f44(), enc_slot_alive();
extern WORD ov1_027b8(), enc_alien_size(), game_00180(), enc_alien_shield_class();
extern BYTE *enc_alien_type_name();

VOID scan_set_target_alive(v)
BYTE v;
{
	scan_target_alive = v;
}

VOID scan_clear_target_alive()
{
	scan_target_alive = 0;
}

BYTE scan_get_target_alive()
{
	return scan_target_alive;
}

VOID scan_encounter_analysis()
{
	UWORD size, mine;
	WORD ratio, k;

	game_02142();
	setshow(-1);
	msg_printf("ANALYSIS OF LAST SENSOR READING:\n");
	if (ov1_027b8() == 11)
		msg_printf("OBJECT: LIFE-FORM\n");
	else if (scan_get_target_alive())
		msg_printf("OBJECT: SHIP \t\tTYPE: %s\n", game_08f86() ? enc_alien_type_name(game_08f44()) : "unknown");
	else {
		msg_printf("OBJECT: DEBRIS\n");
		return;
	}
	if (game_08f86()) {
		size = enc_alien_size(game_08f44());
		mine = game_00180();
		if (mine > size) {
			ratio = mine / size;
			if (ratio > 100) {
				k = 1000;
				msg_printf("RELATIVE SIZE: x.00%d\n", k / ratio);
			} else if (ratio > 10) {
				k = 1000;
				ratio *= 10;
				msg_printf("RELATIVE SIZE: x.0%d\n", k / ratio);
			} else {
				k = 100;
				ratio *= 10;
				msg_printf("RELATIVE SIZE: x.%d\n", k / ratio);
			}
		} else
			msg_printf("RELATIVE SIZE: x%d\n", size / mine);
	} else
		msg_printf("RELATIVE SIZE: unknown\n");
	if (enc_slot_alive(game_08f44())) {
		switch (ov1_027b8()) {
		case 6:
			msg_printf("SHIELD STATUS: unknown\n");
			break;
		case 2:
		case 8:
		case 11:
		case 13:
		case 14:
			msg_printf("SHIELDS: none apparent\n");
			break;
		default:
			if (!game_08f86())
				msg_printf("SHIELD STATUS: unknown\n");
			else
				msg_printf("SHIELD CLASS: %d   STATUS: %s\n", enc_alien_shield_class(game_08f44()),
				    enc_shield_up ? "RAISED" : "LOWERED");
		}
		if (ov1_027b8() == 11)
			msg_printf("WEAPON STATUS: none apparent\n");
		else if (game_08f86())
			msg_printf("WEAPON STATUS: %s\n", enc_weapons_armed ? "ARMED" : "DISARMED");
		else
			msg_printf("WEAPON STATUS: unknown\n");
	}
	scrcopy();
}

VOID scan_draw_mass(mant, exp)
WORD mant, exp;
{
	WORD w;

	prntat(0x1f45, 0x2ee6, 0x15, "MASS:");
	if (game_08f86()) {
		if (exp >= 10)
			w = 2;
		else
			w = 0;
		prntat(0x1f4a, w + w + 0x2ef6, -2, "%2d", exp);
		prntat(0x1f4b, 0x2ee6, -2, " %1dx10", mant);
		prntat(0x1f4f, 0x2ee6, -2, " TONS");
	} else
		prntat(0x1f4c, 0x2eee, -2, "???");
}

VOID scan_draw_sensor_box(mineral, mant, mexp, bio, val)
BYTE mineral;
WORD mant, mexp, bio, val;
{
	prntat(0x1f45, 0x2f0a, -2, "SENSORS");
	scan_draw_mass(mant, mexp);
	prntat(0x1f55, 0x2ee6, 0x15, "BIO:");
	prntat(0x1f55, 0x2ef6, -2, "%d", bio);
	if (mineral) {
		prntat(0x1f5d, 0x2ee6, 0x15, "MIN:");
		prntat(0x1f5d, 0x2ef6, -2, "%d", val);
	} else {
		prntat(0x1f5b, 0x2ee6, 0x15, "ENERGY:");
		prntat(0x1f5f, 0x2ef6, -2, "%3d", val);
	}
}
