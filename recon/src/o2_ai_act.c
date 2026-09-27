/*
 * o2_ai_act.c - creature behaviour: attacking the crew, reactions to shots, aggressive AI, mode selection, one AI update.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x9C96..0xA2EC (1622 bytes, 16 functions, six inline strings).
 * gsdata (D:A1CC) is the saved-game block; crew records are found through its word table (offset of a crew member's
 * record) and the vitality byte of a crew member is at record + 0x36.
 *
 *   O2:09C96  creature_attack_crew        rounds of attacks on a random crew member: hit -> vitality down, else "misses"
 *   O2:09E12  creature_react_stun_shot    mood change after a shot that hit
 *   O2:09E70  creature_react_mood         mood drift (aggressive species grow, calm ones shrink near the TV)
 *   O2:09EBC  creature_ai_aggressive      attack / flee / approach by mood; returns TRUE when it acted
 *   O2:09F50  creature_ai_wake            wander if awake and able to move
 *   O2:09F6C  creature_apply_weapon_effects  resolve a shot on the creature: laser hurts / kills, stunner stuns, else scares
 *   O2:0A0AA  creature_apply_weapon_effects_alt  unreferenced variant without the kill part (same messages)
 *   O2:0A188  creature_kill_if_hp_zero    O2:0A19C creature_regen_if_alive
 *   O2:0A1B8  creature_ai_set_mode        idle <-> flying / floating / chase by the flag bits
 *   O2:0A246  creature_ai_update          one AI update of the current creature
 *   O2:0A278  creature_at_map_edge / 0A298 creature_in_active_range   (within 12 rows x 18 columns of the TV)
 */
#include "sf.h"
#include "creature.h"

extern struct acreobj *curobj;
extern struct species *cursp;
extern WORD tvc, tvr, crr, crc;
extern UBYTE gsdata[];

BYTE creature_hit_by_laser(), creature_hit_by_stunner(), creature_has_hp(), creature_has_hp_b(), creature_has_stamina();
BYTE creature_mood_high(), creature_mood_low(), creature_mood_medium(), creature_species_smart(), creature_species_speed();
BYTE creature_stamina_depleted(), creature_obj_is_idle(), creature_species_can_fly(), creature_species_can_float();
BYTE creature_species_niche_bit1(), creature_roll_move(), creature_roll_move_b(), creature_roll_flee(), creature_roll_10pct();
BYTE creature_roll_10pct_b(), creature_notices_tv(), creature_within3_of_tv(), creature_adjacent_to_tv();
BYTE creature_species_aggressive(), tv_shot_is_laser(), creature_obj_flag_bit0(), creature_obj_flag_bit1(), creature_obj_flag_bit4();
BYTE creature_at_map_edge(), planet_cell_is_land();
WORD crew_race_stat();
WORD check_abort();
BYTE *game_state_ptr();
WORD creature_attack_rounds(), creature_attack_strength(), crew_random_slot_offset(), abs(), min(), max();
VOID creature_msg_attacking(), creature_msg_misses(), creature_kill(), creature_hp_decrease(), creature_stamina_decrease();
VOID creature_stamina_regen(), creature_mood_increase(), creature_mood_decrease(), creature_approach_step();
VOID creature_flee_step(), creature_wander_step(), creature_set_mode0(), creature_set_mode1(), creature_set_mode2();
VOID creature_obj_clear_busy(), tw_printf(), crew_check_all_dead();
BYTE crew_fill_vacant_posts();
VOID creature_react_mood(), creature_regen_if_alive(), creature_ai_wake(), creature_ai_set_mode();
BYTE creature_ai_aggressive(), creature_attack_hit_test();
VOID creature_kill_if_hp_zero();

VOID creature_attack_crew()
{
	WORD rounds;
	BYTE dmg, k;
	WORD crew;
	BYTE hurt, attacked, missed;

	attacked = 0;
	missed = 0;
	hurt = 0;
	curobj->ao_flags = curobj->ao_flags | 1;
	curobj->ao_flags = curobj->ao_flags | 0x40;
	if (planet_cell_is_land(crc, crr))
		creature_set_mode0();
	rounds = creature_attack_rounds();
	for (k = 1; k <= rounds && !(BYTE) check_abort(3); k++) {
		crew = crew_random_slot_offset();
		if (creature_attack_hit_test()) {
			if (!attacked) {
				creature_msg_attacking(cursp, game_state_ptr(*(WORD *) (gsdata + crew) + 0x22));
				attacked = -1;
			}
			dmg = (BYTE) crew_race_stat(crew, 7);
			dmg = gsdata[*(WORD *) (gsdata + crew) + 0x36] - creature_attack_strength() / dmg;
			gsdata[*(WORD *) (gsdata + crew) + 0x36] = max(0, min(dmg, 100));
			hurt = -1;
		} else if (!missed) {
			creature_msg_misses(cursp, game_state_ptr(*(WORD *) (gsdata + crew) + 0x22));
			missed = -1;
		}
	}
	creature_obj_clear_busy();
	if (hurt) {
		crew_fill_vacant_posts();
		crew_check_all_dead();
	}
}

VOID creature_react_stun_shot()
{
	if (creature_hit_by_laser() && creature_mood_high())
		creature_mood_increase();
	else if (creature_hit_by_stunner() && creature_mood_high())
		creature_mood_increase();
	else if (tv_shot_is_laser() && !creature_mood_high()) {
		if (creature_species_smart() || creature_mood_low())
			creature_mood_decrease();
		else
			creature_mood_increase();
	}
}

VOID creature_react_mood()
{
	if (!creature_species_aggressive() && creature_notices_tv() && creature_within3_of_tv())
		creature_mood_decrease();
	if (creature_species_aggressive() && creature_roll_10pct_b())
		creature_mood_increase();
	if (!creature_mood_high() && creature_roll_10pct())
		creature_mood_decrease();
}

BYTE creature_ai_aggressive()
{
	BYTE r;

	r = 0;
	if (creature_species_speed() && !creature_stamina_depleted() && creature_notices_tv()) {
		if (creature_mood_medium()) {
			if (creature_adjacent_to_tv())
				creature_attack_crew();
			else
				creature_flee_step();
			r = -1;
		} else if (creature_mood_low() || (!creature_mood_medium() && creature_roll_10pct())) {
			if (creature_species_can_fly())
				creature_set_mode1();
			else if (creature_species_can_float())
				creature_set_mode2();
			if (creature_species_speed()) {
				creature_approach_step(0);
				r = -1;
			}
		}
	}
	return r;
}

VOID creature_ai_wake()
{
	if (!creature_stamina_depleted() && creature_species_speed())
		creature_wander_step();
}

VOID creature_apply_weapon_effects()
{
	if (creature_hit_by_laser()) {
		if (creature_has_hp_b())
			creature_hp_decrease();
		if (creature_mood_high())
			creature_mood_increase();
		creature_kill_if_hp_zero();
		if (!creature_has_hp() && !creature_obj_is_idle())
			creature_set_mode0();
		return;
	}
	if (creature_hit_by_stunner()) {
		if (creature_has_stamina()) {
			creature_stamina_decrease();
			if (creature_stamina_depleted()) {
				tw_printf("You have stunned the creature.\n");
				if (!creature_obj_is_idle())
					creature_set_mode0();
			} else
				tw_printf("You have not stunned the creature.\n");
		}
		if (creature_mood_high())
			creature_mood_increase();
		return;
	}
	if (!creature_mood_high()) {
		if (creature_species_smart() || creature_mood_low())
			creature_mood_decrease();
		else
			creature_mood_increase();
	}
	if (creature_mood_low() && creature_species_speed() && !creature_stamina_depleted()) {
		creature_approach_step(-1);
		tw_printf("You have scared a creature.\n");
	}
}

VOID creature_apply_weapon_effects_alt()
{
	if (creature_hit_by_laser() && creature_has_hp_b())
		creature_hp_decrease();
	else if (creature_hit_by_stunner() && creature_has_stamina()) {
		creature_stamina_decrease();
		if (creature_stamina_depleted())
			tw_printf("You have stunned the creature.\n");
		else
			tw_printf("You have not stunned the creature.\n");
	} else if (creature_mood_low() && creature_species_speed() && !creature_stamina_depleted()) {
		creature_approach_step(-1);
		tw_printf("You have scared a creature.\n");
	}
}

VOID creature_kill_if_hp_zero()
{
	if (!creature_has_hp())
		creature_kill();
}

VOID creature_regen_if_alive()
{
	if (creature_has_hp() && creature_stamina_depleted())
		creature_stamina_regen();
}

VOID creature_ai_set_mode()
{
	if (creature_obj_is_idle()) {
		if (creature_obj_flag_bit4() && !creature_stamina_depleted() && creature_has_hp()) {
			if (creature_species_can_fly() && creature_roll_move())
				creature_set_mode1();
			else if (creature_species_can_float() && (creature_species_niche_bit1() || creature_roll_move_b()))
				creature_set_mode2();
		}
	} else if (creature_obj_flag_bit1() && creature_roll_flee() && planet_cell_is_land())
		creature_set_mode0();
	else if (creature_obj_flag_bit0() && planet_cell_is_land())
		creature_set_mode0();
}

VOID creature_ai_update()
{
	if (curobj->ao_hp)
		creature_react_mood();
	creature_regen_if_alive();
	if (!creature_ai_aggressive() && creature_has_hp())
		creature_ai_wake();
	creature_ai_set_mode();
}

BYTE creature_at_map_edge()
{
	return (crc <= 2 || crc >= 0x47e);
}

BYTE creature_in_active_range()
{
	if (creature_at_map_edge()) {
		curobj->ao_flags = curobj->ao_flags | 4;
		return 0;
	}
	return (abs(tvr - crr) <= 12 && abs(tvc - crc) <= 18);
}
