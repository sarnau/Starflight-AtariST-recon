/*
 * o2_ai_pred.c - creature AI state: TV shot flags, mode setters, kill, and the small predicates the AI is built from.
 *
 * Original: O02.OVL (hunk 5) code offsets 0x8F8A..0x965C (1746 bytes, 51 functions, three inline strings).
 * The current creature is described by curobj (D:A15E, its box object) and cursp (D:A162, its species record), its cell
 * by crc / crr (D:A158 / D:A15A), the terrain vehicle by tvc / tvr (D:A156 / D:A154), the last shot target by shotc / shotr
 * (D:A150 / D:A152); tvshot_ai (D:80E2) says a shot was fired this turn, tvlaser (D:80E3) that it was the laser (else stunner).
 * Species niche bytes are read unsigned here (moveq #0 / move.b), hence the casts.
 *
 *   O2:08F8A  creature_species_count_get   O2:08F96 tv_shot_fired_get   O2:08FA4 tv_shot_fired_clear
 *   O2:08FB0  tv_set_target_cell           O2:08FC4 tv_set_shot_flags
 *   O2:08FE4  creature_obj_set_moved / O2:08FFA creature_obj_clear_moved   (AOF_MOVED)
 *   O2:09018  creature_set_flying / 09038 _floating / 09058 creature_set_walking   set the movement, redraw the cell
 *                                 (planet_redraw_cell_at)
 *   O2:09076  creature_kill                "You have killed the creature."
 *   O2:090D0..09630  the predicates (walks, within3_of_tv, tv_shot_is_laser/stunner, dumb/smart, mood levels, hit_by_*,
 *                    at_target, adjacent_to_tv, near_tv, notices_tv, niche bits, flag bits, has_hp/stamina, can_fly/float,
 *                    roll_move / roll_flee) and the mood changes (95F2, 9628)
 *
 * Four predicates exist twice in the original, as separate functions with the same body, each copy called from other
 * places of o2_ai_act.c: creature_has_hp_b, creature_roll_10pct_b, creature_roll_take_off_b (which calls the first copy)
 * and creature_obj_attacking_b.  The last tests rand(0) || creature_obj_attacking(): rand(0) returns 0 at once without
 * advancing the seed (rand, sysinit.c), so the call does nothing.
 */
#include "sf.h"
#include "creature.h"
#include "sys.h"
#include "txt.h"

BYTE tvshot_ai = 0;			/* D:80E2 a shot was fired */
BYTE tvlaser = 0;			/* D:80E3 it was the laser (else the stunner) */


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

VOID tv_set_target_cell(r, c)
WORD r, c;
{
	shotc = c;
	shotr = r;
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

VOID creature_obj_set_moved()
{
	curobj->ao_flags = curobj->ao_flags | AOF_MOVED;
}

VOID creature_obj_clear_moved()
{
	curobj->ao_flags = curobj->ao_flags & (UBYTE) ~AOF_MOVED;
}

VOID creature_set_flying()
{
	curobj->ao_mode = MOVE_FLY;
	planet_redraw_cell_at(crr, crc);
}

VOID creature_set_floating()
{
	curobj->ao_mode = MOVE_FLOAT;
	planet_redraw_cell_at(crr, crc);
}

VOID creature_set_walking()
{
	curobj->ao_mode = MOVE_WALK;
	planet_redraw_cell_at(crr, crc);
}

VOID creature_kill()
{
	creature_obj_clear_moved();
	curobj->ao_hp = 0;
	curobj->ao_stamina = 0;
	curobj->ao_mode = MOVE_WALK;
	tw_printf("You have killed the creature.\n");
	planet_redraw_cell_at(crr, crc);
}

BYTE creature_obj_walks()
{
	return (curobj->ao_mode == MOVE_WALK);
}

BYTE creature_within3_of_tv()
{
	return (abs(tvc - crc) < 3 && abs(tvr - crr) < 3);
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
	return (cursp->sp_intelligence <= INT_DUMB);
}

BYTE creature_species_smart()
{
	return (cursp->sp_intelligence >= INT_SMART);
}

BYTE creature_is_fearful()
{
	return (curobj->ao_aggression <= AGGR_FEARFUL);
}

BYTE creature_species_aggressive()
{
	return (cursp->sp_aggression >= AGGR_HOSTILE);
}

BYTE creature_is_hostile()
{
	return (curobj->ao_aggression >= AGGR_HOSTILE);
}

BYTE creature_is_enraged()
{
	return (curobj->ao_aggression >= AGGR_ENRAGED);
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
	if (tv_shot_is_laser() && crc == shotc && crr == shotr && tvlaser) {
		curobj->ao_flags = curobj->ao_flags | AOF_HIT;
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
	if (tv_shot_is_stunner() && crc == shotc && crr == shotr && !tvlaser) {
		curobj->ao_flags = curobj->ao_flags | AOF_HIT;
		return -1;
	}
	return 0;
}

BYTE creature_species_speed()
{
	return cursp->sp_speed;
}

BYTE creature_near_shot()
{
	return (abs(shotc - crc) < 2 && abs(shotr - crr) < 2);
}

BYTE creature_adjacent_to_tv()
{
	return (abs(tvc - crc) < 2 && abs(tvr - crr) < 2);
}

BYTE creature_near_tv()
{
	if (creature_obj_walks())
		return (abs(tvc - crc) <= 5 && abs(tvr - crr) <= 5);
	return (abs(tvc - crc) <= 8 && abs(tvr - crr) <= 8);
}

BYTE creature_notices_tv()
{
	if (!(curobj->ao_flags & AOF_AWARE)) {
		if ((tv_shot_is_laser() && creature_near_shot() && !creature_species_dumb()) || rand(100) < 10 ||
		    (creature_species_smart() && creature_near_tv())) {
			curobj->ao_flags = curobj->ao_flags | AOF_AWARE;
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

BYTE creature_species_is_carnivore()
{
	return (UBYTE) cursp->sp_niche & NICHE_CARNIVORE;
}

BYTE creature_species_is_herbivore()
{
	return ((cursp->sp_niche & NICHE_HERBIVORE) && !creature_species_is_carnivore());
}

BYTE creature_species_is_plant()
{
	return ((cursp->sp_niche & NICHE_PRODUCER) && !creature_species_is_carnivore() && !creature_species_is_herbivore());
}

BYTE creature_obj_attacking()
{
	return curobj->ao_flags & AOF_ATTACKING;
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

BYTE creature_obj_moved()
{
	return curobj->ao_flags & AOF_MOVED;
}

BYTE creature_species_can_fly()
{
	return stricmp(cursp->sp_flying, " flying");
}

BYTE creature_species_can_float()
{
	return stricmp(cursp->sp_flying, " floating");
}

BYTE creature_roll_take_off()
{
	return (rand(100) < 70 || creature_roll_10pct());
}

BYTE creature_roll_take_off_b()
{
	return creature_roll_take_off();
}

BYTE creature_obj_attacking_b()
{
	return (rand(0) || creature_obj_attacking());	/* rand(0) is always 0 */
}

BYTE creature_obj_wandering()
{
	return curobj->ao_flags & AOF_WANDERING;
}

VOID creature_calm()
{
	curobj->ao_aggression = max(0, curobj->ao_aggression - (rand(31) + 1));
}

VOID creature_provoke()
{
	curobj->ao_aggression = min(100, rand(21) + cursp->sp_aggression + 1);
}
