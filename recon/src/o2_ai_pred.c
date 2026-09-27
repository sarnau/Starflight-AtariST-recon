/*
 * o2_ai_pred.c - creature AI state: TV shot flags, mode setters, kill, and the small predicates the AI is built from.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x8F8A..0x965C (1746 bytes, 51 functions, three inline strings).
 * The current creature is described by curobj (D:A15E, its acre object) and cursp (D:A162, its species record), its cell
 * by crr / crc (D:A158 / D:A15A), the terrain vehicle by tvr / tvc (D:A156 / D:A154), the last shot target by shotr / shotc
 * (D:A150 / D:A152); tvshot_ai (D:80E2) says a shot was fired this turn, tvlaser (D:80E3) that it was the laser (else stunner).
 * Species niche bytes are read unsigned here (moveq #0 / move.b), hence the casts.
 *
 *   O2:08F8A  creature_species_count_get   O2:08F96 tv_shot_fired_get   O2:08FA4 tv_shot_fired_clear
 *   O2:08FB0  tv_set_target_cell           O2:08FC4 tv_set_shot_flags
 *   O2:08FE4  creature_obj_set_busy / O2:08FFA creature_obj_clear_busy   (flag bit 4)
 *   O2:09018  creature_set_mode1 / 09038 mode2 / 09058 mode0   set the mode and redraw the cell (ov2_0f316)
 *   O2:09076  creature_kill                "You have killed the creature."
 *   O2:090D0..09630  the predicates (is_idle, within3_of_tv, tv_shot_is_laser/stunner, dumb/smart, mood levels, hit_by_*,
 *                    at_target, adjacent_to_tv, near_tv, notices_tv, niche bits, flag bits, has_hp/stamina, can_fly/float,
 *                    roll_move / roll_flee) and the mood changes (95F2, 9628)
 */
#include "sf.h"
#include "creature.h"

extern struct acreobj *curobj;
extern struct species *cursp;
extern WORD tvc, tvr, crr, crc, shotr, shotc;
extern WORD nspecies;
BYTE tvshot_ai = 0;			/* D:80E2 a shot was fired */
BYTE tvlaser = 0;			/* D:80E3 it was the laser (else the stunner) */

WORD rand(), abs(), max(), min(), stricmp();
VOID tw_printf(), planet_redraw_cell_at();

WORD creature_species_count_get()
{
	return nspecies;
}

BYTE tv_shot_fired_get()
{
	return tvshot_ai;
}

VOID tv_shot_fired_clear()
{
	tvshot_ai = 0;
}

VOID tv_set_target_cell(c, r)
WORD c, r;
{
	shotr = r;
	shotc = c;
}

VOID tv_set_shot_flags(w)
BYTE w;
{
	tvshot_ai = -1;
	if (w)
		tvlaser = 0;
	else
		tvlaser = -1;
}

VOID creature_obj_set_busy()
{
	curobj->ao_flags = curobj->ao_flags | 0x10;
}

VOID creature_obj_clear_busy()
{
	curobj->ao_flags = curobj->ao_flags & 0xef;
}

VOID creature_set_mode1()
{
	curobj->ao_mode = 1;
	planet_redraw_cell_at(crc, crr);
}

VOID creature_set_mode2()
{
	curobj->ao_mode = 2;
	planet_redraw_cell_at(crc, crr);
}

VOID creature_set_mode0()
{
	curobj->ao_mode = 0;
	planet_redraw_cell_at(crc, crr);
}

VOID creature_kill()
{
	creature_obj_clear_busy();
	curobj->ao_hp = 0;
	curobj->ao_stamina = 0;
	curobj->ao_mode = 0;
	tw_printf("You have killed the creature.\n");
	planet_redraw_cell_at(crc, crr);
}

BYTE creature_obj_is_idle()
{
	return (curobj->ao_mode == 0);
}

BYTE creature_within3_of_tv()
{
	return (abs(tvr - crr) < 3 && abs(tvc - crc) < 3);
}

BYTE tv_shot_is_laser()
{
	return (tvlaser && tvshot_ai);
}

BYTE tv_shot_is_stunner()
{
	return (!tvlaser && tvshot_ai);
}

BYTE creature_species_dumb()
{
	return (cursp->sp_intelligence <= 0x1f);
}

BYTE creature_species_smart()
{
	return (cursp->sp_intelligence >= 0x2e);
}

BYTE creature_mood_low()
{
	return (curobj->ao_mood <= 0x1e);
}

BYTE creature_species_aggressive()
{
	return (cursp->sp_aggression >= 0x2e);
}

BYTE creature_mood_medium()
{
	return (curobj->ao_mood >= 0x2e);
}

BYTE creature_mood_high()
{
	return (curobj->ao_mood >= 0x56);
}

BYTE creature_roll_10pct()
{
	BYTE r;

	if (rand(100) < 10)
		r = -1;
	else
		r = 0;
	return r;
}

BYTE creature_hit_by_laser()
{
	if (tv_shot_is_laser() && crr == shotr && crc == shotc && tvlaser) {
		curobj->ao_flags = curobj->ao_flags | 0x20;
		return -1;
	}
	return 0;
}

BYTE creature_roll_10pct_b()
{
	BYTE r;

	if (rand(100) < 10)
		r = -1;
	else
		r = 0;
	return r;
}

BYTE creature_hit_by_stunner()
{
	if (tv_shot_is_stunner() && crr == shotr && crc == shotc && !tvlaser) {
		curobj->ao_flags = curobj->ao_flags | 0x20;
		return -1;
	}
	return 0;
}

BYTE creature_species_speed()
{
	return cursp->sp_speed;
}

BYTE creature_at_target()
{
	return (abs(shotr - crr) < 2 && abs(shotc - crc) < 2);
}

BYTE creature_adjacent_to_tv()
{
	return (abs(tvr - crr) < 2 && abs(tvc - crc) < 2);
}

BYTE creature_near_tv()
{
	if (creature_obj_is_idle())
		return (abs(tvr - crr) <= 5 && abs(tvc - crc) <= 5);
	return (abs(tvr - crr) <= 8 && abs(tvc - crc) <= 8);
}

BYTE creature_notices_tv()
{
	if (!(curobj->ao_flags & 0x40)) {
		if ((tv_shot_is_laser() && creature_at_target() && !creature_species_dumb()) || rand(100) < 10 ||
		    (creature_species_smart() && creature_near_tv())) {
			curobj->ao_flags = curobj->ao_flags | 0x40;
			return -1;
		}
		return 0;
	}
	return -1;
}

BYTE creature_has_hp()
{
	return (curobj->ao_hp > 0);
}

BYTE creature_species_niche_bit3()
{
	return (UBYTE) cursp->sp_niche & 8;
}

BYTE creature_species_niche_bit2()
{
	return ((cursp->sp_niche & 4) && !creature_species_niche_bit3());
}

BYTE creature_species_niche_bit1()
{
	return ((cursp->sp_niche & 2) && !creature_species_niche_bit3() && !creature_species_niche_bit2());
}

BYTE creature_obj_flag_bit0()
{
	return curobj->ao_flags & 1;
}

BYTE creature_has_hp_b()
{
	return (curobj->ao_hp > 0);
}

BYTE creature_has_stamina()
{
	return (curobj->ao_stamina > 0);
}

BYTE creature_stamina_depleted()
{
	return (curobj->ao_stamina <= 0);
}

BYTE creature_obj_flag_bit4()
{
	return curobj->ao_flags & 0x10;
}

BYTE creature_species_can_fly()
{
	return stricmp(cursp->sp_flying, " flying");
}

BYTE creature_species_can_float()
{
	return stricmp(cursp->sp_flying, " floating");
}

BYTE creature_roll_move()
{
	return (rand(100) < 70 || creature_roll_10pct());
}

BYTE creature_roll_move_b()
{
	return creature_roll_move();
}

BYTE creature_roll_flee()
{
	return (rand(0) || creature_obj_flag_bit0());
}

BYTE creature_obj_flag_bit1()
{
	return curobj->ao_flags & 2;
}

VOID creature_mood_decrease()
{
	curobj->ao_mood = max(0, curobj->ao_mood - (rand(0x1f) + 1));
}

VOID creature_mood_increase()
{
	curobj->ao_mood = min(100, rand(0x15) + cursp->sp_aggression + 1);
}
