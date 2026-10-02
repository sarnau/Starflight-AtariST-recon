/*
 * o1_combat.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o1_enc_alien, o1_combat_shot, o1_combat_dmg, o1_combat_hit,
 * o1_enc_move, o1_enc_ai, o1_combat_fire.
 */
#include "enc.h"
#include "snd.h"
#include "bridge.h"
#include "gs.h"
#include "sys.h"
#include "comm.h"
#include "gfx.h"
#include "txt.h"
#include "cargo.h"
#include "colours.h"
#include "race.h"
#include "items.h"

#define LASER_RANGE	60		/* a laser reaches this far; its damage falls to half at the edge */
#define MISSILE_RANGE	90		/* an alien fires missiles within this distance */
#define CLOSE_RANGE	30		/* an alien without a laser backs off inside this */
#define BLAST_CORE	9		/* a missile's explosion: full hit within this, */
#define BLAST_RADIUS	15		/* a glancing hit within this */

/*
 * o1_enc_alien: accessors of the encounter's ship slots (struct alien, aliens, D:D0AA, 24 bytes each) and the vessel type table.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x46B0..0x4988 (728 bytes).  bsr.b from enc_any_alien_alive to enc_slot_alive.
 *
 *   46B0  enc_stagger_alien_actions          next-action time of every alien slot = now + slot * 0x24 + type delay * 0x24 + 0x90
 *   473C  enc_alien_mass          size word of the slot's vessel type
 *   476E  scan_alien_cargo        the four cargo element ids of a ship slot (6 = fuel)
 *   4854  enc_alien_type_name     SCOUT / WARSHIP / TRANSPORT / UNKNOWN
 *   48DE  enc_alien_type          the slot's type byte
 *   4900  enc_slot_alive          hit points > 0
 *   4928  enc_alien_shield_class  (shield + 199) / 200
 *   4952  enc_any_alien_alive     any alien slot 1..nalien alive
 */
VOID enc_stagger_alien_actions()
{
	BYTE i;

	for (i = 1; i <= nalien; i++)
		aliens[i].al_time = timrd() + i * COMBAT_TICK + vtypes[aliens[i].al_type].vs_delay * COMBAT_TICK + 4 * COMBAT_TICK;
}

WORD enc_alien_mass(slot)
BYTE slot;
{
	return vtypes[aliens[slot].al_type].vs_mass;
}

VOID scan_alien_cargo(out, slot)
BYTE *out;
BYTE slot;
{
	out[0] = aliens[slot].al_qty[0] ? 6 : 0;
	out[1] = aliens[slot].al_qty[1] ? aliens[slot].al_item[0] : 0;
	out[2] = aliens[slot].al_qty[2] ? aliens[slot].al_item[1] : 0;
	out[3] = aliens[slot].al_qty[3] ? aliens[slot].al_item[2] : 0;
}

BYTE *enc_alien_type_name(slot)
BYTE slot;
{
	BYTE *p;

	switch (aliens[slot].al_type) {
	case VT_SCOUT:
		p = "SCOUT";
		break;
	case VT_WARSHIP:
		p = "WARSHIP";
		break;
	case VT_TRANSPORT:
		p = "TRANSPORT";
		break;
	case VT_OTHER:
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

/*
 * o1_combat_shot: the shots of the encounter (combat) screen: geometry, the shot table and explosions.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x4988..0x5228 (2208 bytes).
 *
 *   4988  combat_dist_to_player  Chebyshev distance of a slot to the player (slot 0)
 *   49F6  combat_cmp_sign        1 / 0 / -1
 *   4A1C  combat_dir_frame       frame from the sign of a direction (3x3 table), or the current slot's frame
 *   4A98  combat_draw_projectiles  draw / erase-and-delete every shot
 *   4B56  combat_shot_step_vector  per-tick step of the current shot
 *   4D20  combat_shot_advance
 *   4D6C  enc_delay_next_action         next action time of the current slot
 *   4DD0  combat_spawn_projectile
 *   4F66  combat_shot_extend_target      end point = start + delta
 *   4FCE  combat_delete_projectile
 *   502C  combat_dist
 *   505E  combat_shot_explode    hit everything within 9 (full) / 15 (partial)
 *   513E  combat_shot_collide
 */
extern BYTE dir_frame_tab[];

WORD combat_dist_to_player(slot)
BYTE slot;
{
	WORD px, py, x, y;

	px = aliens[0].al_x;
	py = aliens[0].al_y;
	x = aliens[slot].al_x;
	y = aliens[slot].al_y;
	return max(abs(x - px), abs(y - py));
}

WORD combat_cmp_sign(a, b)
WORD a, b;
{
	return b > a ? 1 : b == a ? 0 : -1;
}

BYTE combat_dir_frame(dx, dy)
WORD dx, dy;
{
	WORD r;

	r = 0;
	if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) {
		r = dir_frame_tab[(LONG) (dx + 1) * 3 + (dy + 1)];
		if (dx == 0 && dy == 0)
			r = aliens[cur_alien].al_frame;
	}
	return r;
}

VOID combat_draw_projectiles()
{
	for (cur_shot = 0; cur_shot < SHOT_SLOTS; cur_shot++) {
		if (!shots[cur_shot].sh_class)
			continue;
		if (shot_done[cur_shot]) {
			eraseshot(shots[cur_shot].sh_x, shots[cur_shot].sh_y);
			combat_delete_projectile();
		} else
			drawshot(shots[cur_shot].sh_x, shots[cur_shot].sh_y,
			    !shots[cur_shot].sh_owner ? CLR_RED : CLR_BLUE, shots[cur_shot].sh_class);
	}
}

VOID combat_shot_step_vector()
{
	WORD dx, dy, sx, sy;

	dx = shots[cur_shot].sh_tx - shots[cur_shot].sh_x;
	dy = shots[cur_shot].sh_ty - shots[cur_shot].sh_y;
	if (abs(dx) > abs(dy * 2)) {
		sx = dx / abs(dx);
		sy = 0;
	} else if (abs(dy) > abs(dx * 2)) {
		sx = 0;
		sy = dy / abs(dy);
	} else {
		sx = dx ? dx / abs(dx) : 0;
		sy = dy ? dy / abs(dy) : 0;
	}
	sx = shots[cur_shot].sh_speed * sx / 3;
	sy = shots[cur_shot].sh_speed * sy / 3;
	if (abs(dx) <= shots[cur_shot].sh_speed / 3)
		sx = dx;
	if (abs(dy) <= shots[cur_shot].sh_speed / 3)
		sy = dy;
	shots[cur_shot].sh_sx = sx;
	shots[cur_shot].sh_sy = sy;
}

VOID combat_shot_advance()
{
	combat_shot_step_vector();
	shots[cur_shot].sh_x += shots[cur_shot].sh_sx;
	shots[cur_shot].sh_y += shots[cur_shot].sh_sy;
}

VOID enc_delay_next_action()
{
	aliens[cur_alien].al_time = timrd() + vtypes[aliens[cur_alien].al_type].vs_delay * COMBAT_TICK;
}

VOID combat_spawn_projectile(x, y, tx, ty, owner, class)
WORD x, y, tx, ty;
BYTE owner, class;
{
	WORD i;

	i = 0;
	while (i <= nshot && shots[i].sh_class)
		i++;
	if (i < SHOT_SLOTS) {
		if (owner == SHOT_PLAYER) {
			player_fire_lock = -1;
			ship_burn_fuel(5);
		} else
			enc_delay_next_action();
		shots[i].sh_owner = owner;
		shots[i].sh_class = class;
		shots[i].sh_tx = tx;
		shots[i].sh_ty = ty;
		shots[i].sh_dx = tx - x;
		shots[i].sh_dy = ty - y;
		shots[i].sh_x = x;
		shots[i].sh_y = y;
		if (owner == SHOT_PLAYER)
			shots[i].sh_speed = shipaccel() + 6;
		else
			shots[i].sh_speed = class == MISSILE_PLASMA ? 0 : vtypes[aliens[cur_alien].al_type].vs_speed + 6;
		shot_count[shots[i].sh_owner]++;
		if (i >= nshot)
			nshot++;
	}
}

VOID combat_shot_extend_target()
{
	shots[cur_shot].sh_tx = shots[cur_shot].sh_x + shots[cur_shot].sh_dx;
	shots[cur_shot].sh_ty = shots[cur_shot].sh_y + shots[cur_shot].sh_dy;
}

VOID combat_delete_projectile()
{
	shot_count[shots[cur_shot].sh_owner]--;
	memset(&shots[cur_shot], sizeof(struct shot), 0);
	shot_done[cur_shot] = 0;
	if (nshot == cur_shot)
		nshot--;
}

WORD combat_dist(x1, y1, x2, y2)
WORD x1, y1, x2, y2;
{
	return max(abs(x2 - x1), abs(y2 - y1));
}

VOID combat_shot_explode()
{
	BYTE i;
	WORD d;

	for (i = 0; i <= nalien; i++)
		if (!i || (i && enc_slot_alive(i))) {
			d = combat_dist(shots[cur_shot].sh_x, shots[cur_shot].sh_y, aliens[i].al_x, aliens[i].al_y);
			if (d <= BLAST_CORE)
				combat_apply_hit(1, i);
			else if (d <= BLAST_RADIUS)
				combat_apply_hit(2, i);
		}
	shot_done[cur_shot] = -1;
}

BYTE combat_shot_collide()
{
	WORD i;
	BYTE hit;

	hit = 0;
	if (!shots[cur_shot].sh_owner) {
		if (combat_dist(shots[cur_shot].sh_x, shots[cur_shot].sh_y, aliens[0].al_x, aliens[0].al_y) <= BLAST_RADIUS) {
			combat_shot_explode();
			hit = -1;
		}
	} else
		for (i = 1; !hit && i <= nalien; i++)
			if (aliens[i].al_hp > 0)
				if (combat_dist(shots[cur_shot].sh_x, shots[cur_shot].sh_y, aliens[i].al_x,
				    aliens[i].al_y) <= 6) {
					combat_shot_explode();
					hit = -1;
				}
	return hit;
}

/*
 * o1_combat_dmg: damage to the player's ship in an encounter: hull, engines, sensors, communications, missiles, lasers,
 * crew and shields, and the base damage of the weapon classes.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x5228..0x5942 (1818 bytes).  Every damage function takes a pointer to the damage still
 * to be distributed, takes some of it (at least 10 points, a random amount up to the damage) and reports "destroyed" /
 * "disabled".
 *
 *   5228  combat_damage_hull      'SHIP DESTROYED!!!' ends the game (end code 5)
 *   52B2  combat_damage_engines   537C sensors, 5446 comm, 551E missile, 55EA laser, 5840 shield: same shape
 *   56B0  combat_damage_crew      wounds / kills crew members; 'CREW DECEASED!!' ends the game (end code 2)
 *   590A  combat_laser_damage     base damage of a laser class    (table laser_dmg_tab, D:5242)
 *   5926  combat_missile_damage   base damage of a missile class  (table missile_dmg_tab, D:524E)
 *   5942  combat_hit_alien        the player's weapon hits an alien slot
 */
/* D:5236 the GAME OVER cause of an encounter (OVER_SHIP_DESTROYED, OVER_CREW_COMBAT), 0 while it goes on: it stops
   the combat loops, enc_tick passes it to over_set, and menu_options clears it */
WORD end_code = 0;

/* D:5238 10 bytes - 3x3 direction to frame table (initialised data) */
BYTE dir_frame_tab[10] = { 6, 5, 4, 7, 0, 3, 0, 1, 2, 0 };

/* D:5242 12 bytes - base damage per laser class (initialised): one third of the PC's table; the ST formula peaks at 1.5x */
WORD laser_dmg_tab[] = { 0, 30, 70, 120, 170, 220 };

/* D:524E 14 bytes - base damage per missile class (initialised) */
WORD missile_dmg_tab[] = { 0, 200, 400, 700, 1000, 1500, 4000 };

VOID combat_damage_hull(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rand(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs.hull_cond;
	if (dmg >= hp) {
		tw_printf("SHIP DESTROYED!!!\n");
		end_code = OVER_SHIP_DESTROYED;
		over_set(end_code);
		bridge_request_options();
		*pdmg = 0;
		return;
	} else {
		gs.hull_cond = hp - dmg;
		*pdmg -= dmg;
	}
}

VOID combat_damage_engines(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rand(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs.engine_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		tw_printf("Engines destroyed!\n");
	}
	gs.engine_cond = hp - dmg;
	if (!gs.engine_off) {
		if (rand(100) >= hp - dmg) {
			gs.engine_off = -1;
			if (hp - dmg > 0)
				tw_printf("Engines disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_sensors(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rand(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs.sensor_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		tw_printf("Sensors destroyed!\n");
	}
	gs.sensor_cond = hp - dmg;
	if (!gs.sens_off) {
		if (rand(100) >= hp - dmg) {
			gs.sens_off = -1;
			if (hp - dmg > 0)
				tw_printf("Sensors disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_comm(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rand(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs.comm_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		tw_printf("Communications destroyed!\n");
	}
	gs.comm_cond = hp - dmg;
	if (!gs.comm_off) {
		if (rand(100) >= hp - dmg) {
			gs.comm_off = -1;
			if (hp - dmg > 0)
				tw_printf("Communications disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_missile(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rand(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs.missile_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		tw_printf(PLAT("Missiles destroyed!\n", "Missles destroyed!\n"));	/* the Amiga's spelling */
	}
	gs.missile_cond = hp - dmg;
	if (!gs.miss_off) {
		if (rand(100) >= hp - dmg) {
			gs.miss_off = -1;
			if (hp - dmg > 0)
				tw_printf("Missiles disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_laser(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rand(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs.laser_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		tw_printf("Lasers destroyed!\n");
	}
	gs.laser_cond = hp - dmg;
	if (!gs.laser_off) {
		if (rand(100) >= hp - dmg) {
			gs.laser_off = -1;
			if (hp - dmg > 0)
				tw_printf("Laser disabled!\n");
		}
	}
	*pdmg -= dmg;
}

#if SF_FIX_COMBAT_CREW
/* sf.h: the crew record rec holds a post (is on board) */
BYTE combat_crew_on_board(rec)
WORD rec;
{
	WORD p;

	for (p = 0; p < NPOSTS; p++)
		if (POST_CREW(p) == rec)
			return -1;
	return 0;
}
#endif

VOID combat_damage_crew(pdmg)
WORD *pdmg;
{
	WORD dmg, i, wound, n;

	dmg = rand(*pdmg) + 1;
	dmg = max(5, dmg);
	*pdmg -= dmg;
	for (i = 0; GSB(i * CR_SIZE + CREW_NAME); i++) {
#if SF_FIX_COMBAT_CREW
		if (!combat_crew_on_board(i * CR_SIZE))		/* sf.h: only the officers at the posts are on board */
			continue;
#endif
		if (rand(100) < 69) {
			n = i * CR_SIZE + CREW_VITALITY;
#if SF_FIX_COMBAT_CREW
			wound = dmg / max(1, crew_race_stat(GSB(i * CR_SIZE + CREW_RACE), RSTAT_DURABILITY));
#else
			wound = dmg / max(1, crew_race_stat(i * CR_SIZE, RSTAT_DURABILITY));
#endif
			wound = max(5, wound);
			if (GSB(n) <= wound) {
				tw_printf("%s is dead!\n", game_state_ptr(i * CR_SIZE + CREW_NAME));
				GSB(n) = 0;
				if (crew_fill_vacant_posts()) {
					tw_printf("\nCREW DECEASED!!\n");
					end_code = OVER_CREW_COMBAT;
					over_set(end_code);
					*pdmg = 0;
					return;
				}
			} else {
				GSB(n) = GSB(n) - wound;
				tw_reset_line_count();
				tw_printf("%s is wounded\n", game_state_ptr(i * CR_SIZE + CREW_NAME));
			}
		}
	}
}

VOID combat_damage_shield(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rand(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs.shield_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		tw_printf("Shields destroyed!\n");
	}
	gs.shield_cond = hp - dmg;
	if (!gs.shield_off) {
		if (rand(100) >= hp - dmg) {
			gs.shield_off = -1;
			if (hp - dmg > 0)
				tw_printf("Shields disabled!\n");
		}
	}
	*pdmg -= dmg;
}

WORD combat_laser_damage(class)
BYTE class;
{
	return laser_dmg_tab[class];
}

WORD combat_missile_damage(class)
BYTE class;
{
	return missile_dmg_tab[class];
}

VOID combat_hit_alien(div, slot)
BYTE div, slot;
{
	WORD dmg;

	if (div) {
		dmg = vtypes[aliens[slot].al_type].vs_missile_vuln ? combat_missile_damage(shots[cur_shot].sh_class) / div : 0;
		tw_reset_line_count();
		if (shots[cur_shot].sh_class == MISSILE_PLASMA)
			tw_printf("Alien hit by Plasma Bolt!\n");
		else
			tw_printf("Alien hit by class %d missile!\n", shots[cur_shot].sh_class);
	} else {
		dmg = (LASER_RANGE - combat_dist_to_player(slot)) * combat_laser_damage(gs.laser_class) / LASER_RANGE + combat_laser_damage(gs.laser_class) / 2;
		dmg = max(dmg, 0);
		tw_reset_line_count();
		tw_printf("Alien hit by class %d laser!\n", gs.laser_class);
	}
	tw_reset_line_count();
	if (!dmg)
		tw_printf("Alien hit, but took no damage!!\n");
	if (dmg >= aliens[slot].al_shield || !comm_alien_shields_raised || gs.in_nebula) {
		if (comm_alien_shields_raised && !gs.in_nebula) {
			dmg -= aliens[slot].al_shield;
			aliens[slot].al_shield = 0;
		}
		aliens[slot].al_hp -= min(dmg, aliens[slot].al_hp);
		if (!enc_slot_alive(slot)) {
			setshow(-1);
			tw_reset_line_count();
			tw_printf("alien vessel destroyed\n");
			setshow(0);
			aliens[slot].al_frame = AL_WRECK;
			enc_count_losses(1);
			alien_str -= vtypes[aliens[slot].al_type].vs_str;
			comm_update_mood();
		}
	} else
		aliens[slot].al_shield -= dmg;
}

/*
 * o1_combat_hit: shots hitting the player, the hit dispatcher, the per-tick shot mover and the alien's facing.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x5C3E..0x6232 (1520 bytes).
 *
 *   5C3E  combat_hit_player      an alien shot / laser hits the player: shield energy, then armor, then random components
 *   5FB8  combat_apply_hit       hit on an alien slot or (slot 0) on the player
 *   5FEC  combat_step_projectiles  move every shot, collide, delete
 *   61AA  enc_alien_face_motion  the current slot's frame along its step from (x, y), its old cell
 */

VOID combat_hit_player(div)
BYTE div;
{
	WORD dmg;
	BYTE cls;

	if (end_code || enc_hyper)
		return;
	if (div) {
		cls = shots[cur_shot].sh_class;
		dmg = combat_missile_damage(cls) / div;
		tw_reset_line_count();
		if (cls == MISSILE_PLASMA)
			tw_printf("Plasma Bolt Hit!\n", dmg);
		else
			tw_printf("Class %d Missile Hit!\n", cls);
	} else {
		cls = vtypes[aliens[cur_alien].al_type].vs_laser;
		dmg = (LASER_RANGE - combat_dist_to_player(cur_alien)) * combat_laser_damage(cls) / LASER_RANGE + combat_laser_damage(cls) / 2;
		dmg = dmg / (laser_deflect ? 4 : 1);
		dmg = max(dmg, 0);
		tw_reset_line_count();
		tw_printf("Class %d laser hit!\n", cls);
		if (laser_deflect)
			tw_printf("Laser partially deflected.\n");
	}
	if (gs.shield_class && gs.shield_energy && gs.shields_up && !gs.shield_off && !gs.in_nebula) {
		if (dmg >= gs.shield_energy)
			game_state_set_word(GS_SHIELDEN, 0);
		else
			game_state_set_word(GS_SHIELDEN, gs.shield_energy - dmg);
	} else {
		if (dmg >= gs.armor) {
			dmg -= gs.armor;
			game_state_set_word(GS_ARMORPTS, 0);
			while (dmg > 0 && !end_code) {
				tw_reset_line_count();
				switch (rand(8)) {
				case 0:
					combat_damage_hull(&dmg);
					break;
				case 1:
					combat_damage_engines(&dmg);
					break;
				case 2:
					combat_damage_sensors(&dmg);
					break;
				case 3:
					combat_damage_comm(&dmg);
					break;
				case 4:
					combat_damage_missile(&dmg);
					break;
				case 5:
					combat_damage_laser(&dmg);
					break;
				case 6:
					combat_damage_crew(&dmg);
					break;
				case 7:
					combat_damage_shield(&dmg);
					break;
				}
				if (cargo_hold_amount(OBJ_ARTIFACT, ART_CRYSTAL_PEARL) && ship_damage_percent() > 40
				    && !end_code && !enc_hyper) {
					tw_printf("Captain, I'm reading a massive energy surge from the Crystal Pearl!\n");
					enc_hyper = -1;
					hidecoords(POST_SKILL(POST_NAVIGATOR, CREW_NAVIGATION) / 2 <= rand(100));
					return;
				}
			}
		} else
			game_state_set_word(GS_ARMORPTS, gs.armor - dmg);
	}
}

VOID combat_apply_hit(mode, slot)
BYTE mode, slot;
{
	if (slot)
		combat_hit_alien(mode, slot);
	else
		combat_hit_player(mode);
}

VOID combat_step_projectiles()
{
	BYTE i;

	for (cur_shot = 0; cur_shot < SHOT_SLOTS; cur_shot++) {
		if (shots[cur_shot].sh_class == MISSILE_PLASMA) {
			if (shots[cur_shot].sh_speed > 24)
				shots[cur_shot].sh_speed = 24;
			else
				shots[cur_shot].sh_speed += 2;
		}
		for (i = 0; i <= 3 && shots[cur_shot].sh_class && !shot_done[cur_shot]; i++) {
			if (shots[cur_shot].sh_class == MISSILE_PLASMA) {
				shots[cur_shot].sh_tx = aliens[0].al_x;
				shots[cur_shot].sh_ty = aliens[0].al_y;
				if (ship_cloak) {
					shots[cur_shot].sh_tx += (rand(7) - 3) * 15;
					shots[cur_shot].sh_ty += (rand(7) - 3) * 15;
				}
			}
			if (!end_code && !combat_shot_collide() && !end_code) {
				if (!inview(shots[cur_shot].sh_x, shots[cur_shot].sh_y)) {
					combat_delete_projectile();
					i = 6;
				}
				if (shots[cur_shot].sh_x == shots[cur_shot].sh_tx
				    && shots[cur_shot].sh_y == shots[cur_shot].sh_ty)
					combat_shot_extend_target();
				combat_shot_advance();
			}
		}
	}
}

VOID enc_alien_face_motion(x, y)
WORD x, y;
{
	WORD sx, sy;

	if (enc_slot_alive(cur_alien)) {
		sx = combat_cmp_sign(x, aliens[cur_alien].al_x);
		sy = combat_cmp_sign(y, aliens[cur_alien].al_y);
		aliens[cur_alien].al_frame = combat_dir_frame(sx, sy);
	}
}

/*
 * o1_enc_move: what an alien ship does in one action: fire a missile or a laser, flee, close in, wander.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x6232..0x677C (1354 bytes).  cur_alien (D:D36D) is the slot being worked on,
 * slot 0 is the player.
 *
 *   6232  combat_alien_fire_missile  shot from the alien to the player with aim jitter (larger when the player is cloaked)
 *   6324  combat_alien_fire_laser    laser: instant hit on the player unless the cloak fools it
 *   639C  enc_alien_flee         one step away from the player (straight away; from its own cell +x / +y)
 *   6504  enc_alien_close_in     one step towards the player (the minor axis dropped when it is a third of the major)
 *   6656  enc_alien_wander           random heading change and a step
 */
VOID combat_alien_fire_missile()
{
	BYTE cls, jx, jy;

	jx = ship_cloak ? (rand(7) - 3) * 15 : (rand(3) - 1) * 15;
	jy = ship_cloak ? (rand(7) - 3) * 15 : (rand(3) - 1) * 15;
	cls = vtypes[aliens[cur_alien].al_type].vs_missile_class;
	combat_spawn_projectile(aliens[cur_alien].al_x, aliens[cur_alien].al_y,
	    jx + aliens[0].al_x, jy + aliens[0].al_y, 0, cls);
	shots_exchanged = -1;
	fire_time = timer_fires(TIMER_A);
}

VOID combat_alien_fire_laser()
{
	if (ship_cloak && rand(4))
		al_state[cur_alien] = ALS_MISSED;
	else
		al_state[cur_alien] = ALS_HIT;
	if (al_state[cur_alien] == ALS_HIT)
		combat_apply_hit(0, 0);
	enc_delay_next_action();
	shots_exchanged = -1;
	fire_time = timer_fires(TIMER_A);
}

VOID enc_alien_flee()
{
	WORD sx, sy, ox, oy;

	if (aliens[cur_alien].al_x == aliens[0].al_x && aliens[cur_alien].al_y == aliens[0].al_y) {
#if SF_FIX_FLEE_STEP
		sx = rand(3) - 1;		/* sf.h: -1, 0 or 1 */
		sy = rand(3) - 1;
#else
		sx = rand(3);
		sy = rand(3);
#endif
	} else {
		sx = combat_cmp_sign(aliens[0].al_x, aliens[cur_alien].al_x);
		sy = combat_cmp_sign(aliens[0].al_y, aliens[cur_alien].al_y);
	}
	ox = aliens[cur_alien].al_x;
	oy = aliens[cur_alien].al_y;
	aliens[cur_alien].al_x += vtypes[aliens[cur_alien].al_type].vs_speed * sx;
	aliens[cur_alien].al_y += vtypes[aliens[cur_alien].al_type].vs_speed * sy;
	enc_alien_face_motion(ox, oy);
}

VOID enc_alien_close_in()
{
	WORD ax, ay, sx, sy, adx, ady;

	ax = aliens[cur_alien].al_x;
	ay = aliens[cur_alien].al_y;
	adx = max(1, abs(aliens[0].al_x - ax));
	ady = max(1, abs(aliens[0].al_y - ay));
	sx = combat_cmp_sign(aliens[0].al_x, ax);
	sy = combat_cmp_sign(aliens[0].al_y, ay);
	if (adx * 3 <= ady)
		sx = 0;
	if (ady * 3 <= adx)
		sy = 0;
	aliens[cur_alien].al_x -= vtypes[aliens[cur_alien].al_type].vs_speed * sx;
	aliens[cur_alien].al_y -= vtypes[aliens[cur_alien].al_type].vs_speed * sy;
	enc_alien_face_motion(ax, ay);
}

VOID enc_alien_wander()
{
	BYTE h;

	if (!enc_slot_alive(cur_alien))
		return;
	aliens[cur_alien].al_frame += rand(3) - 1;
	aliens[cur_alien].al_frame = aliens[cur_alien].al_frame & 7;
	h = aliens[cur_alien].al_frame;
	if (h >= 0 && h <= 2)
		aliens[cur_alien].al_x++;
	if (h >= 4 && h <= 6)
		aliens[cur_alien].al_x--;
	if (h >= 2 && h <= 4)
		aliens[cur_alien].al_y++;
	if (h == 6 || h == 7 || h == 0)
		aliens[cur_alien].al_y--;
}

/*
 * o1_enc_ai: the alien AI: choose an action for every live alien; target acquisition of the player.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x677C..0x6AFA (894 bytes).
 *
 *   677C  enc_alien_ai_step      decide for cur_alien: 0 fire missile, 1 laser, 2 flee (enc_alien_flee), 3 close in
 *                                (enc_alien_close_in), else wander
 *   69E8  enc_alien_ai_all       run it for every live alien slot
 *   6A9A  combat_acquire_target  target_slot = nearest alien in the firing arc
 *   6AB0  combat_aim_error_fine      random signed aim error scaled by the navigator's skill
 */
/* nearest (o1_enc_target.c) returns a BYTE, but the original calls it as an int function here (no ext.w of the result),
   so it is declared here and not in enc.h */
extern WORD nearest();

/* what an alien does this step (enc_alien_ai_step) */
#define AI_WANDER	(-1)
#define AI_MISSILE	0
#define AI_LASER	1
#define AI_FLEE		2
#define AI_CLOSE_IN	3

VOID enc_alien_ai_step()
{
	BYTE has_missiles, has_laser, fire_when_hostile, missile_ready, laser_ready, in_laser_range, in_missile_range, too_close;
	WORD action;

	action = AI_WANDER;
	shots_exchanged = (comm_player_fired || shots_exchanged) && mood >= MOOD_HOSTILE;
	has_missiles = comm_alien_weapons_armed && vtypes[aliens[cur_alien].al_type].vs_missile_class;
	has_laser = comm_alien_weapons_armed && vtypes[aliens[cur_alien].al_type].vs_laser;
	fire_when_hostile = 0;		/* never set: the "|| (fire_when_hostile && hostile)" branch is dead */
	missile_ready = shot_count[SHOT_ALIEN] < SHOT_SLOTS / 2 && aliens[cur_alien].al_time <= timrd();
	laser_ready = aliens[cur_alien].al_time <= timrd();
	too_close = combat_dist_to_player(cur_alien) <= CLOSE_RANGE && !has_laser;
	in_laser_range = combat_dist_to_player(cur_alien) < LASER_RANGE;
	in_missile_range = combat_dist_to_player(cur_alien) < MISSILE_RANGE;
	if (shots_exchanged || mood == MOOD_ATTACK || (fire_when_hostile && mood == MOOD_HOSTILE)) {
		if (has_laser && laser_ready && in_laser_range)
			action = AI_LASER;
		else if (has_missiles && missile_ready && in_missile_range)
			action = AI_MISSILE;
	}
	if (mood >= MOOD_HOSTILE && ((has_missiles && !in_missile_range) || (has_laser && !in_laser_range)))
		action = AI_CLOSE_IN;
	if (too_close || (mood == MOOD_OBSEQUIOUS && !comm_alien->cr_flag) || (comm_get_ended() && mood == MOOD_FRIENDLY) ||
	    (timer_fires(TIMER_A) > fire_time + FLEE_FIRINGS && enc_get_race() != RACE_POLICE))
		action = AI_FLEE;
	switch (action) {
	case AI_MISSILE:
		combat_alien_fire_missile();
		break;
	case AI_LASER:
		combat_alien_fire_laser();
		break;
	case AI_FLEE:
		enc_alien_flee();
		break;
	case AI_CLOSE_IN:
		enc_alien_close_in();
		break;
	default:
		enc_alien_wander();
	}
}

VOID enc_alien_ai_all()
{
	for (cur_alien = 1; cur_alien <= nalien && !end_code; cur_alien++)
		if (enc_slot_alive(cur_alien)) {
			enc_alien_ai_step();
			if (aliens[cur_alien].al_shield < vtypes[aliens[cur_alien].al_type].vs_shield)
#if SF_FIX_ALIEN_SHIELDS
				aliens[cur_alien].al_shield += 5;	/* sf.h: the alien's shield recharges, as the player's */
#else
				vtypes[aliens[cur_alien].al_type].vs_shield += 5;
#endif
		}
	cur_alien = -1;
}

VOID combat_acquire_target()
{
	target_slot = nearest(-1);
}

WORD combat_aim_error_fine()
{
	return rand(SKILL_MAX - POST_SKILL(POST_NAVIGATOR, CREW_NAVIGATION)) / 50 * (rand(2) ? -1 : 1);
}

/*
 * o1_combat_fire: the player's fire command and the encounter set-up / per-move helpers.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x6AFA..0x6F78 (1150 bytes).
 *
 *   6AFA  combat_fire_laser        instant laser hit on the locked target
 *   6B2E  combat_aim_error         random signed aim error, better with a good navigator
 *   6B92  combat_player_fire       fire command: weapon available / target / armed / fuel; laser or missile
 *   6D84  comm_react_if_aliens_alive          alien comm reactions when aliens are alive
 *   6D9C  enc_clear_combat_state   clear the shot table and counters
 *   6DD6  enc_init_combat          set-up for a new encounter: laser deflection, cloak
 *   6E6E  enc_move_player          one drift step of the player's slot in direction 0..8, at most every 0x24 ticks
 */
/* D:525C 4 bytes - enc_move_player: next allowed step */
LONG next_move_time = 0;

VOID combat_fire_laser()
{
	combat_apply_hit(0, target_slot);
	player_fire_lock = -1;
	ship_burn_fuel(1);
	fire_time = timer_fires(TIMER_A);
	comm_player_fired = -1;
}

BYTE combat_aim_error()
{
	WORD e;

	e = POST_SKILL(POST_NAVIGATOR, CREW_NAVIGATION);
	e = (SKILL_MAX - e) / 25;
	e = rand(e + 1);
	e = rand(2) ? e : -e;
	return e;
}

/* combat_player_fire's reason for not firing */
#define FIRE_DONE	(-1)		/* fired, or nothing to report */
#define FIRE_NO_WEAPON	0		/* "Weapon not available." */
#define FIRE_NO_TARGET	1
#define FIRE_NOT_ARMED	2
#define FIRE_NO_FUEL	3		/* no Endurium in the hold */

VOID combat_player_fire()
{
	WORD r;
	BYTE mis, las;
	WORD tx, ty;

	r = FIRE_DONE;
	mis = gs.missile_class && !gs.miss_off;
	las = gs.laser_class && !gs.laser_off;
	cargo_select(INV_HOLD);
	if (cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM)) {
		if (gs.weapons_armed) {
			if (player_fire_lock)
				return;
			combat_acquire_target();
			if (target_slot) {
				comm_player_fired = -1;
				if (las && combat_dist_to_player(target_slot) < LASER_RANGE)
					combat_fire_laser();
				else if (mis && shot_count[SHOT_PLAYER] < SHOT_SLOTS / 2) {
					tx = aliens[target_slot].al_x + combat_aim_error();
					ty = aliens[target_slot].al_y + combat_aim_error();
					combat_spawn_projectile(aliens[0].al_x, aliens[0].al_y, tx, ty, SHOT_PLAYER,
					    gs.missile_class);
					target_slot = -1;
					fire_time = timer_fires(TIMER_A);
				} else if (las)
					combat_fire_laser();
				else
					r = FIRE_NO_WEAPON;
			} else
				r = FIRE_NO_TARGET;
		} else
			r = FIRE_NOT_ARMED;
	} else
		r = FIRE_NO_FUEL;
	switch (r) {
	case FIRE_NO_WEAPON:
		tw_printf("Weapon not available.\n");
		break;
	case FIRE_NO_TARGET:
		tw_printf("No target present.\n");
		break;
	case FIRE_NOT_ARMED:
		tw_printf("Weapons not armed.\n");
		break;
	case FIRE_NO_FUEL:
		tw_printf("Out of fuel!\n");
		break;
	default:
		break;
	}
}

VOID comm_react_if_aliens_alive()
{
	if (enc_any_alien_alive()) {
		cm_announce();
		cm_react();
	}
}

VOID enc_clear_combat_state()
{
	memset(shots, NSHOTS * sizeof(struct shot), 0);
	nshot = 0;
	shot_count[SHOT_PLAYER] = 0;
	shot_count[SHOT_ALIEN] = 0;
	fire_time = timer_fires(TIMER_A);
	combat_flag_unused = 0;
	target_slot = 0;
}

VOID enc_init_combat()
{
	memset(shots, NSHOTS * sizeof(struct shot), 0);
	nshot = 0;
	shot_count[SHOT_PLAYER] = 0;
	shot_count[SHOT_ALIEN] = 0;
	combat_flag_unused = 0;
	shots_exchanged = 0;
	fire_time = timer_fires(TIMER_A);
	laser_deflect = cargo_hold_amount(OBJ_ARTIFACT, ART_ROD_DEVICE);
	ship_cloak = cargo_hold_amount(OBJ_ARTIFACT, ART_SHIMMERING_BALL) && gs.weapons_armed;
	if (ship_cloak)
		tw_printf("Cloaking device now active.\n");
}

VOID enc_move_player(dir)
WORD dir;
{
	WORD step;

	if (timrd() < next_move_time)
		return;
	next_move_time = timrd() + COMBAT_TICK;
	step = shipaccel();
	switch (dir) {
	case HEAD_NE:
		aliens[0].al_x += step;
		aliens[0].al_y -= step;
		break;
	case HEAD_E:
		aliens[0].al_x += step;
		break;
	case HEAD_SE:
		aliens[0].al_x += step;
		aliens[0].al_y += step;
		break;
	case HEAD_S:
		aliens[0].al_y += step;
		break;
	case HEAD_SW:
		aliens[0].al_x -= step;
		aliens[0].al_y += step;
		break;
	case HEAD_W:
		aliens[0].al_x -= step;
		break;
	case HEAD_NW:
		aliens[0].al_x -= step;
		aliens[0].al_y -= step;
		break;
	case HEAD_N:
		aliens[0].al_y -= step;
		break;
	default:
		Error("bad dir in enctrmove");
	}
	gs.heading = (dir & 7) ? dir & 7 : 8;
}
