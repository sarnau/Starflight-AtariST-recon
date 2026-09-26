/*
 * o1_combat_hit.c - shots hitting the player, the hit dispatcher, the per-tick shot mover and the alien's facing.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x5C3E..0x6232 (1520 bytes).
 *
 *   5C3E  combat_hit_player      an alien shot / laser hits the player: shield energy, then armor, then random components
 *   5FB8  combat_apply_hit       hit on an alien slot or (slot 0) on the player
 *   5FEC  combat_step_projectiles  move every shot, collide, delete
 *   61AA  enc_alien_face_player  set the current slot's frame from the direction to (x,y)
 */
#include "w15_enc.h"

extern WORD end_code;
extern BYTE laser_deflect, pearl_warned;
extern BYTE shield_present, shields_up, shld_off, flag_AD36;
extern WORD shield_energy, armor, crew_nav;
extern UBYTE crewmem[];
extern WORD rnd(), game_033b4(), game_09970();
extern BYTE ov1_1023a();
extern VOID msg_printf(), game_02142(), game_06d80(), game_000f8();
extern VOID combat_damage_hull(), combat_damage_engines(), combat_damage_sensors(), combat_damage_comm();
extern VOID combat_damage_missile(), combat_damage_laser(), combat_damage_crew(), combat_damage_shield();
extern VOID combat_hit_alien();
extern BYTE combat_shot_collide();
extern BYTE ship_cloak;

VOID combat_hit_player(div)
BYTE div;
{
	WORD dmg;
	BYTE cls;

	if (end_code || pearl_warned)
		return;
	if (div) {
		cls = shots[cur_shot].sh_class;
		dmg = combat_missile_damage(cls) / div;
		game_02142();
		if (cls == 6)
			msg_printf("Plasma Bolt Hit!\n", dmg);
		else
			msg_printf("Class %d Missile Hit!\n", cls);
	} else {
		cls = vtypes[aliens[cur_alien].al_type].vt_13;
		dmg = (60 - combat_dist_to_player(cur_alien)) * combat_laser_damage(cls) / 60 + combat_laser_damage(cls) / 2;
		dmg = dmg / (laser_deflect ? 4 : 1);
		dmg = max16(dmg, 0);
		game_02142();
		msg_printf("Class %d laser hit!\n", cls);
		if (laser_deflect)
			msg_printf("Laser partially deflected.\n");
	}
	if (shield_present && shield_energy && shields_up && !shld_off && !flag_AD36) {
		if (dmg >= shield_energy)
			game_06d80(0x568, 0);
		else
			game_06d80(0x568, shield_energy - dmg);
	} else {
		if (dmg >= armor) {
			dmg -= armor;
			game_06d80(0x566, 0);
			while (dmg > 0 && !end_code) {
				game_02142();
				switch (rnd(8)) {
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
				if (game_033b4(2, 13) && game_09970() > 0x28 && !end_code && !pearl_warned) {
					msg_printf("Captain, I'm reading a massive energy surge from the Crystal Pearl!\n");
					pearl_warned = -1;
					game_000f8(crewmem[crew_nav + 0x32] / 2 <= rnd(100));
					return;
				}
			}
		} else
			game_06d80(0x566, armor - dmg);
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

	for (cur_shot = 0; cur_shot < 20; cur_shot++) {
		if (shots[cur_shot].sh_class == 6) {
			if (shots[cur_shot].sh_speed > 0x18)
				shots[cur_shot].sh_speed = 0x18;
			else
				shots[cur_shot].sh_speed += 2;
		}
		for (i = 0; i <= 3 && shots[cur_shot].sh_class && !shot_done[cur_shot]; i++) {
			if (shots[cur_shot].sh_class == 6) {
				shots[cur_shot].sh_tx = aliens[0].al_x;
				shots[cur_shot].sh_ty = aliens[0].al_y;
				if (ship_cloak) {
					shots[cur_shot].sh_tx += (rnd(7) - 3) * 15;
					shots[cur_shot].sh_ty += (rnd(7) - 3) * 15;
				}
			}
			if (!end_code && !combat_shot_collide() && !end_code) {
				if (!ov1_1023a(shots[cur_shot].sh_x, shots[cur_shot].sh_y)) {
					combat_delete_projectile();
					i = 6;
				}
				if (shots[cur_shot].sh_x == shots[cur_shot].sh_tx && shots[cur_shot].sh_y == shots[cur_shot].sh_ty)
					combat_fn_4f66_o1();
				combat_shot_advance();
			}
		}
	}
}

VOID enc_alien_face_player(x, y)
WORD x, y;
{
	WORD sx, sy;

	if (enc_slot_alive(cur_alien)) {
		sx = combat_cmp_sign(x, aliens[cur_alien].al_x);
		sy = combat_cmp_sign(y, aliens[cur_alien].al_y);
		aliens[cur_alien].al_frame = combat_dir_frame(sx, sy);
	}
}
