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
extern BYTE comm_alien_shields_raised;		/* D:527A */
extern BYTE comm_alien_weapons_armed;		/* D:527B */
extern VOID tw_reset_line_count(), setshow(), tw_printf(), scrcopy(), prntat();
extern BYTE crew_sci_skill_roll(), bridge_get_sensor_target(), enc_slot_alive();
extern WORD enc_get_race(), enc_alien_size(), shipmass(), enc_alien_shield_class();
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

	tw_reset_line_count();
	setshow(-1);
	tw_printf("ANALYSIS OF LAST SENSOR READING:\n");
	if (enc_get_race() == 11)
		tw_printf("OBJECT: LIFE-FORM\n");
	else if (scan_get_target_alive())
		tw_printf("OBJECT: SHIP \t\tTYPE: %s\n", crew_sci_skill_roll() ? enc_alien_type_name(bridge_get_sensor_target()) : "unknown");
	else {
		tw_printf("OBJECT: DEBRIS\n");
		return;
	}
	if (crew_sci_skill_roll()) {
		size = enc_alien_size(bridge_get_sensor_target());
		mine = shipmass();
		if (mine > size) {
			ratio = mine / size;
			if (ratio > 100) {
				k = 1000;
				tw_printf("RELATIVE SIZE: x.00%d\n", k / ratio);
			} else if (ratio > 10) {
				k = 1000;
				ratio *= 10;
				tw_printf("RELATIVE SIZE: x.0%d\n", k / ratio);
			} else {
				k = 100;
				ratio *= 10;
				tw_printf("RELATIVE SIZE: x.%d\n", k / ratio);
			}
		} else
			tw_printf("RELATIVE SIZE: x%d\n", size / mine);
	} else
		tw_printf("RELATIVE SIZE: unknown\n");
	if (enc_slot_alive(bridge_get_sensor_target())) {
		switch (enc_get_race()) {
		case 6:
			tw_printf("SHIELD STATUS: unknown\n");
			break;
		case 2:
		case 8:
		case 11:
		case 13:
		case 14:
			tw_printf("SHIELDS: none apparent\n");
			break;
		default:
			if (!crew_sci_skill_roll())
				tw_printf("SHIELD STATUS: unknown\n");
			else
				tw_printf("SHIELD CLASS: %d   STATUS: %s\n", enc_alien_shield_class(bridge_get_sensor_target()),
				    comm_alien_shields_raised ? "RAISED" : "LOWERED");
		}
		if (enc_get_race() == 11)
			tw_printf("WEAPON STATUS: none apparent\n");
		else if (crew_sci_skill_roll())
			tw_printf("WEAPON STATUS: %s\n", comm_alien_weapons_armed ? "ARMED" : "DISARMED");
		else
			tw_printf("WEAPON STATUS: unknown\n");
	}
	scrcopy();
}

VOID scan_draw_mass(mant, exp)
WORD mant, exp;
{
	WORD w;

	prntat(0x1f45, 0x2ee6, 0x15, "MASS:");
	if (crew_sci_skill_roll()) {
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
