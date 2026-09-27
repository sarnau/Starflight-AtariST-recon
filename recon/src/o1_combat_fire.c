/*
 * o1_combat_fire.c - the player's fire command and the encounter set-up / per-move helpers.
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
#include "enc.h"

/* data moved here from the data-only modules of the relink */
/* D:525C 4 bytes - enc_move_player: next allowed step */
LONG next_move_time = 0;

extern BYTE comm_player_fired, weapons_armed, laser_deflect, combat_flag_unused;
extern UBYTE gs_missile;
extern BYTE miss_off, laser_off;
extern UBYTE laser_class;
extern LONG next_move_time;
extern UBYTE gsdata[];
extern WORD crew_nav;
extern WORD rand(), cargo_hold_amount(), shipaccel();
extern VOID cargo_select(), ship_burn_fuel(), tw_printf(), memset(), Error(), combat_apply_hit();
extern VOID cm_announce(), cm_react();

VOID combat_fire_laser()
{
	combat_apply_hit(0, target_slot);
	laser_flag = -1;
	ship_burn_fuel(1);
	fire_time = timer_fires(-1);
	comm_player_fired = -1;
}

BYTE combat_aim_error()
{
	WORD e;

	e = gsdata[crew_nav + 0x32];
	e = (250 - e) / 25;
	e = rand(e + 1);
	e = rand(2) ? e : -e;
	return e;
}

VOID combat_player_fire()
{
	WORD r;
	BYTE mis, las;
	WORD tx, ty;

	r = -1;
	mis = gs_missile && !miss_off;
	las = laser_class && !laser_off;
	cargo_select(0);
	if (cargo_hold_amount(1, 6)) {
		if (weapons_armed) {
			if (laser_flag)
				return;
			combat_acquire_target();
			if (target_slot) {
				comm_player_fired = -1;
				if (las && combat_dist_to_player(target_slot) < 60)
					combat_fire_laser();
				else if (mis && shot_count[1] < 10) {
					tx = aliens[target_slot].al_x + combat_aim_error();
					ty = aliens[target_slot].al_y + combat_aim_error();
					combat_spawn_projectile(aliens[0].al_x, aliens[0].al_y, tx, ty, 1, gs_missile);
					target_slot = -1;
					fire_time = timer_fires(-1);
				} else if (las)
					combat_fire_laser();
				else
					r = 0;
			} else
				r = 1;
		} else
			r = 2;
	} else
		r = 3;
	switch (r) {
	case 0:
		tw_printf("Weapon not available.\n");
		break;
	case 1:
		tw_printf("No target present.\n");
		break;
	case 2:
		tw_printf("Weapons not armed.\n");
		break;
	case 3:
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
	memset(shots, 0x1a4, 0);
	nshot = 0;
	shot_count[1] = 0;
	shot_count[0] = 0;
	fire_time = timer_fires(-1);
	combat_flag_unused = 0;
	target_slot = 0;
}

VOID enc_init_combat()
{
	memset(shots, 0x1a4, 0);
	nshot = 0;
	shot_count[1] = 0;
	shot_count[0] = 0;
	combat_flag_unused = 0;
	fire_flag = 0;
	fire_time = timer_fires(-1);
	laser_deflect = cargo_hold_amount(2, 6);
	ship_cloak = cargo_hold_amount(2, 10) && weapons_armed;
	if (ship_cloak)
		tw_printf("Cloaking device now active.\n");
}

VOID enc_move_player(dir)
WORD dir;
{
	WORD step;

	if (timrd() < next_move_time)
		return;
	next_move_time = timrd() + 0x24;
	step = shipaccel();
	switch (dir) {
	case 1:
		aliens[0].al_x += step;
		aliens[0].al_y -= step;
		break;
	case 2:
		aliens[0].al_x += step;
		break;
	case 3:
		aliens[0].al_x += step;
		aliens[0].al_y += step;
		break;
	case 4:
		aliens[0].al_y += step;
		break;
	case 5:
		aliens[0].al_x -= step;
		aliens[0].al_y += step;
		break;
	case 6:
		aliens[0].al_x -= step;
		break;
	case 7:
		aliens[0].al_x -= step;
		aliens[0].al_y -= step;
		break;
	case 8:
		aliens[0].al_y -= step;
		break;
	default:
		Error("bad dir in enctrmove");
	}
	heading = (dir & 7) ? dir & 7 : 8;
}
