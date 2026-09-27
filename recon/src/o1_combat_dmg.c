/*
 * o1_combat_dmg.c - damage to the player's ship in an encounter: hull, engines, sensors, communications, missiles, lasers,
 * crew and shields, and the base damage of the weapon classes.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x5228..0x5942 (1818 bytes).  Every damage function takes a pointer to the damage still
 * to be distributed, takes some of it (at least 10 points, a random amount up to the damage) and reports "destroyed" / "disabled".
 *
 *   5228  combat_damage_hull      'SHIP DESTROYED!!!' ends the game (end code 5)
 *   52B2  combat_damage_engines   537C sensors, 5446 comm, 551E missile, 55EA laser, 5840 shield: same shape
 *   56B0  combat_damage_crew      wounds / kills crew members; 'CREW DECEASED!!' ends the game (end code 2)
 *   590A  combat_laser_damage     base damage of a laser class    (table D:5242)
 *   5926  combat_missile_damage   base damage of a missile class  (table D:524E)
 *   5942  combat_hit_alien        the player's weapon hits an alien slot
 */
#include "w15_enc.h"

/* data moved here from the data-only modules of the relink */
/* D:5236 2 bytes - cleared at the end of menu_options (unknown use) */
WORD end_code = 0;

/* D:5238 10 bytes - 3x3 direction to frame table (initialised data) */
BYTE dir_frame_tab[10] = { 6, 5, 4, 7, 0, 3, 0, 1, 2, 0 };

/* D:5242 12 bytes - base damage per laser class (initialised) */
WORD laser_dmg_tab[] = { 0, 30, 70, 120, 170, 220 };

/* D:524E 14 bytes - base damage per missile class (initialised) */
WORD missile_dmg_tab[] = { 0, 200, 400, 700, 1000, 1500, 4000 };

extern UBYTE gs_armor_cond, eng_hp, gs_shield_cond, gs_missile_cond, gs_laser_cond, comm_hp, gs_sensor_cond;
extern BYTE engine_off, shield_off, miss_off, laser_off, comm_off, sens_off;
extern UBYTE gsdata[];
extern WORD end_code;
extern WORD laser_dmg_tab[], missile_dmg_tab[];
extern WORD rnd(), max16(), game_026a8();
extern BYTE game_07d0c();
extern BYTE *game_06d08();
extern UBYTE laser_class;
extern BYTE flag_527A, in_nebula;
extern WORD alien_str;
extern WORD min16();
extern VOID enc_reduce_population(), comm_update_mood(), setshow();
extern VOID msg_printf(), game_0142e(), game_0994a(), game_02142();

VOID combat_damage_hull(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rnd(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs_armor_cond;
	if (dmg >= hp) {
		msg_printf("SHIP DESTROYED!!!\n");
		end_code = 5;
		game_0142e(end_code);
		game_0994a();
		*pdmg = 0;
		return;
	} else {
		gs_armor_cond = hp - dmg;
		*pdmg -= dmg;
	}
}

VOID combat_damage_engines(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rnd(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = eng_hp;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		msg_printf("Engines destroyed!\n");
	}
	eng_hp = hp - dmg;
	if (!engine_off) {
		if (rnd(100) >= hp - dmg) {
			engine_off = -1;
			if (hp - dmg > 0)
				msg_printf("Engines disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_sensors(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rnd(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs_sensor_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		msg_printf("Sensors destroyed!\n");
	}
	gs_sensor_cond = hp - dmg;
	if (!sens_off) {
		if (rnd(100) >= hp - dmg) {
			sens_off = -1;
			if (hp - dmg > 0)
				msg_printf("Sensors disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_comm(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rnd(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = comm_hp;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		msg_printf("Communications destroyed!\n");
	}
	comm_hp = hp - dmg;
	if (!comm_off) {
		if (rnd(100) >= hp - dmg) {
			comm_off = -1;
			if (hp - dmg > 0)
				msg_printf("Communications disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_missile(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rnd(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs_missile_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		msg_printf("Missiles destroyed!\n");
	}
	gs_missile_cond = hp - dmg;
	if (!miss_off) {
		if (rnd(100) >= hp - dmg) {
			miss_off = -1;
			if (hp - dmg > 0)
				msg_printf("Missiles disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_laser(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rnd(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs_laser_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		msg_printf("Lasers destroyed!\n");
	}
	gs_laser_cond = hp - dmg;
	if (!laser_off) {
		if (rnd(100) >= hp - dmg) {
			laser_off = -1;
			if (hp - dmg > 0)
				msg_printf("Laser disabled!\n");
		}
	}
	*pdmg -= dmg;
}

VOID combat_damage_crew(pdmg)
WORD *pdmg;
{
	WORD dmg, i, wound, n;

	dmg = rnd(*pdmg) + 1;
	dmg = max16(5, dmg);
	*pdmg -= dmg;
	for (i = 0; gsdata[i * 0x16 + 0x22]; i++) {
		if (rnd(100) < 0x45) {
			n = i * 0x16 + 0x36;
			wound = dmg / max16(1, game_026a8(i * 0x16, 7));
			wound = max16(5, wound);
			if (gsdata[n] <= wound) {
				msg_printf("%s is dead!\n", game_06d08(i * 0x16 + 0x22));
				gsdata[n] = 0;
				if (game_07d0c()) {
					msg_printf("\nCREW DECEASED!!\n");
					end_code = 2;
					game_0142e(end_code);
					*pdmg = 0;
					return;
				}
			} else {
				gsdata[n] = gsdata[n] - wound;
				game_02142();
				msg_printf("%s is wounded\n", game_06d08(i * 0x16 + 0x22));
			}
		}
	}
}

VOID combat_damage_shield(pdmg)
WORD *pdmg;
{
	WORD dmg, hp;

	dmg = rnd(*pdmg) + 1;
	if (dmg < 10)
		dmg = 10;
	hp = gs_shield_cond;
	if (!hp)
		return;
	if (hp <= dmg) {
		dmg = hp;
		msg_printf("Shields destroyed!\n");
	}
	gs_shield_cond = hp - dmg;
	if (!shield_off) {
		if (rnd(100) >= hp - dmg) {
			shield_off = -1;
			if (hp - dmg > 0)
				msg_printf("Shields disabled!\n");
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
		dmg = vtypes[aliens[slot].al_type].vt_11 ? combat_missile_damage(shots[cur_shot].sh_class) / div : 0;
		game_02142();
		if (shots[cur_shot].sh_class == 6)
			msg_printf("Alien hit by Plasma Bolt!\n");
		else
			msg_printf("Alien hit by class %d missile!\n", shots[cur_shot].sh_class);
	} else {
		dmg = (60 - combat_dist_to_player(slot)) * combat_laser_damage(laser_class) / 60 + combat_laser_damage(laser_class) / 2;
		dmg = max16(dmg, 0);
		game_02142();
		msg_printf("Alien hit by class %d laser!\n", laser_class);
	}
	game_02142();
	if (!dmg)
		msg_printf("Alien hit, but took no damage!!\n");
	if (dmg >= aliens[slot].al_shield || !flag_527A || in_nebula) {
		if (flag_527A && !in_nebula) {
			dmg -= aliens[slot].al_shield;
			aliens[slot].al_shield = 0;
		}
		aliens[slot].al_hp -= min16(dmg, aliens[slot].al_hp);
		if (!enc_slot_alive(slot)) {
			setshow(-1);
			game_02142();
			msg_printf("alien vessel destroyed\n");
			setshow(0);
			aliens[slot].al_frame = 8;
			enc_reduce_population(1);
			alien_str -= vtypes[aliens[slot].al_type].vt_8;
			comm_update_mood();
		}
	} else
		aliens[slot].al_shield -= dmg;
}
