/*
 * o2_crew_heal.c - crew recovery: the injured list, healing per tick, the check for a dead crew.
 *
 * Original: O02.OVL code, O2:0xC6AC..0xC9CE (802 bytes, inline strings: compiled without +S).  crew slot i: the ship record
 * (D:A1CC "ship") holds at 0x248 + 2*i the offset of the crew member's record; +0x22 is the name, +0x36 the vitality (0..100),
 * +0x35 (of the slot-5 record, the medic) the medical skill.  The module's initialised data is injured (D:910A: six words -1, a seventh 0 that no code reads): the
 * record offsets of the crew members that still have to heal.  bsr.b: check_all_dead -> get_vitality.
 *
 *   O2:0C6AC  crew_random_slot_offset  offset (0x248 + 2 * rand(6)) of a random crew slot        ENTRY  (Ghidra: crew_random_slot_offset)
 *   O2:0C6C4  crew_clear_injured_list  all six entries = -1                                                (crew_clear_injured_list)
 *   O2:0C6F2  crew_add_injured         append a record offset unless already listed                         (crew_add_injured)
 *   O2:0C750  crew_build_injured_list  every crew member with a non-zero vitality (slots 0..5)              (crew_build_injured_list)
 *   O2:0C7A6  crew_all_full_health     -1 when every vitality is 100                                       (crew_all_full_health)
 *   O2:0C7E8  crew_print_healed        "%s is healed."                                                      (crew_print_healed)
 *   O2:0C820  crew_heal_tick           add heal_rate to every injured crew member (max 100)         ENTRY  (crew_heal_tick)
 *   O2:0C8E2  crew_get_vitality        vitality of crew slot i (0..5)                                       (crew_get_vitality)
 *   O2:0C914  crew_check_all_dead      ENTRY: redraw the vitality values; all dead -> "Crew Deceased!", game over 3 (crew_check_all_dead)
 *   O2:0C980  crew_calc_heal_rate      ENTRY: heal_rate from the medic's skill                              (crew_calc_heal_rate)
 */
#include "sf.h"
#include "gs.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"

extern WORD heal_rate;			/* D:A176 */

WORD injured[7] = { -1, -1, -1, -1, -1, -1 };	/* D:910A; the seventh word (D:9116) is 0 and never used */

extern WORD crew_draw_vitality_value();

WORD crew_random_slot_offset()
{
	return rand(NPOSTS) * 2 + GS_POSTS;
}

VOID crew_clear_injured_list()
{
	BYTE i;

	for (i = 0; i <= NPOSTS - 1; i++)
		injured[i] = -1;
}

VOID crew_add_injured(slot)
WORD slot;
{
	BYTE i;

	for (i = 0; i <= NPOSTS - 1; i++) {
		if (injured[i] == slot)
			break;
		if (injured[i] == -1) {
			injured[i] = slot;
			break;
		}
	}
}

VOID crew_build_injured_list()
{
	BYTE i;

	crew_clear_injured_list();
	for (i = 0; i <= 2 * POST_DOCTOR; i += 2) {
		if (gsdata[POST_CREW_AT(i) + CREW_VITALITY])
			crew_add_injured(POST_CREW_AT(i));
	}
}

BYTE crew_all_full_health()
{
	BYTE i;

	for (i = 0; i <= 2 * POST_DOCTOR; i += 2) {
		if (gsdata[POST_CREW_AT(i) + CREW_VITALITY] != 100)
			return 0;
	}
	return -1;
}

VOID crew_print_healed(slot)
WORD slot;
{
	tw_reset_line_count();
	tw_printf("%s is healed.\n", game_state_ptr(slot + CREW_NAME));
}

VOID crew_heal_tick()
{
	BYTE v;
	BYTE i;

	crew_build_injured_list();
	if (!crew_all_full_health()) {
		for (i = 0; i <= NPOSTS - 1; i++) {
			if (injured[i] != -1) {
				v = gsdata[injured[i] + CREW_VITALITY];
				if (v > 0 && v < 100) {
					v += heal_rate;
					if (v >= 100) {
						v = 100;
						crew_print_healed(injured[i]);
					}
					gsdata[injured[i] + CREW_VITALITY] = v;
				}
			} else
				break;
		}
	}
}

WORD crew_get_vitality(i)
WORD i;
{
	i *= 2;
	return gsdata[POST_CREW_AT(i) + CREW_VITALITY];
}

VOID crew_check_all_dead()
{
	WORD y;
	WORD i;
	BYTE dead;

	dead = -1;
	y = AT(48);
	i = 0;
	do {
		if (crew_draw_vitality_value(y, crew_get_vitality(i)))
			dead = 0;
		i++;
		y += 4;
	} while (i <= POST_DOCTOR);
	if (dead) {
		tw_printf("Crew Deceased!\n");
		over_set(OVER_CREW_PLANET);
	}
}

VOID crew_calc_heal_rate()
{
	heal_rate = gsdata[post_slot[POST_DOCTOR] + CREW_MEDICINE];
	heal_rate = max(1, (heal_rate + 25) * 2 / 50);
	heal_rate = (heal_rate + 1) / 2;
}
