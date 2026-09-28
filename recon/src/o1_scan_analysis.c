/*
 * o1_scan_analysis.c - sensor scan, part 3: analysis of an encounter target, the mass read-out and the SENSORS box.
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
#include "bridge.h"
#include "enc.h"
#include "gfx.h"
#include "gs.h"
#include "txt.h"
#include "comm.h"
#include "coords.h"
#include "colours.h"
#include "race.h"

/* data moved here from the data-only modules of the relink */
/* D:4B9D 1 bytes */
BYTE scan_target_alive = 0;

extern BYTE scan_target_alive;		/* D:4B9D */
extern WORD enc_alien_shield_class();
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
	if (enc_get_race() == RACE_MINSTREL)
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
		case RACE_GAZURTOI:
			tw_printf("SHIELD STATUS: unknown\n");
			break;
		case RACE_SPEMIN:
		case RACE_NOMAD:
		case RACE_MINSTREL:
		case RACE_STARPORT:
		case RACE_DERELICT:
			tw_printf("SHIELDS: none apparent\n");
			break;
		default:
			if (!crew_sci_skill_roll())
				tw_printf("SHIELD STATUS: unknown\n");
			else
				tw_printf("SHIELD CLASS: %d   STATUS: %s\n", enc_alien_shield_class(bridge_get_sensor_target()),
				    comm_alien_shields_raised ? "RAISED" : "LOWERED");
		}
		if (enc_get_race() == RACE_MINSTREL)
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

	prntat(AT(5), AT_MID(6), INK(CLR_LTGREEN, CLR_WHITE), "MASS:");
	if (crew_sci_skill_roll()) {
		if (exp >= 10)
			w = 2;
		else
			w = 0;
		prntat(AT(10), w + w + AT_MID(22), TX_INVERSE, "%2d", exp);
		prntat(AT(11), AT_MID(6), TX_INVERSE, " %1dx10", mant);
		prntat(AT(15), AT_MID(6), TX_INVERSE, " TONS");
	} else
		prntat(AT(12), AT_MID(14), TX_INVERSE, "???");
}

VOID scan_draw_sensor_box(mineral, mant, mexp, bio, val)
BYTE mineral;
WORD mant, mexp, bio, val;
{
	prntat(AT(5), AT_MID(42), TX_INVERSE, "SENSORS");
	scan_draw_mass(mant, mexp);
	prntat(AT(21), AT_MID(6), INK(CLR_LTGREEN, CLR_WHITE), "BIO:");
	prntat(AT(21), AT_MID(22), TX_INVERSE, "%d", bio);
	if (mineral) {
		prntat(AT(29), AT_MID(6), INK(CLR_LTGREEN, CLR_WHITE), "MIN:");
		prntat(AT(29), AT_MID(22), TX_INVERSE, "%d", val);
	} else {
		prntat(AT(27), AT_MID(6), INK(CLR_LTGREEN, CLR_WHITE), "ENERGY:");
		prntat(AT(31), AT_MID(22), TX_INVERSE, "%3d", val);
	}
}
