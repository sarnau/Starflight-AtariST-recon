/*
 * o1_enc_tick.c - the per-tick encounter update.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x6F78..0x7086 (270 bytes).
 *
 *   6F78  enc_tick        shield regeneration every 0x2d0 ticks, laser flag reset, alien AI and shot movement every 0x24
 *                         ticks; returns 0 when the encounter is over, -1 to go on
 *   7050  game_fn_7050_o1 dead code: put the ship at the home star, sub mode 1 (no callers)
 */
#include "w15_enc.h"

/* data moved here from the data-only modules of the relink */
/* D:5260 4 bytes - enc_tick timer: laser flag reset */
LONG t_laser = 0;

/* D:5264 4 bytes - enc_tick timer: alien AI */
LONG t_ai = 0;

/* D:5268 4 bytes - enc_tick timer: shot movement */
LONG t_shots = 0;

/* D:526C 4 bytes - enc_tick timer: shield regeneration */
LONG t_regen = 0;

extern UBYTE shld_lvl;
extern WORD shield_energy;
extern BYTE pearl_warned;
extern LONG t_regen, t_laser, t_ai, t_shots;
extern BYTE ship_gy, ship_gx, ship_planet, ship_submode;
extern BYTE ov1_102a4();
extern VOID game_0142e(), game_06d80(), ov1_112f6(), game_01b22(), Tfree(), comm_fn_6d84_o1(), enc_alien_ai_all(), combat_step_projectiles();

WORD enc_tick()
{
	if (end_code) {
		game_0142e(end_code);
		return 0;
	}
	if (ov1_102a4())
		return 0;
	if (pearl_warned)
		return 0;
	comm_fn_6d84_o1();
	if (timrd() > t_regen) {
		if (shield_energy < shld_lvl * shld_lvl * 500)
			game_06d80(0x568, shield_energy + 20);
		t_regen = timrd() + 0x2d0;
	}
	if (timrd() > t_laser) {
		t_laser = timrd() + 0x24;
		laser_flag = 0;
	}
	if (timrd() > t_ai) {
		t_ai = timrd() + 0x24;
		enc_alien_ai_all();
	}
	if (timrd() > t_shots) {
		t_shots = timrd() + 0x24;
		combat_step_projectiles();
	}
	ov1_112f6();
	return -1;
}

VOID game_fn_7050_o1()
{
	game_01b22();
	Tfree(2);
	Tfree(1);
	ship_gy = 0x7d;
	ship_gx = 0x64;
	ship_planet = 3;
	ship_submode = 1;
}
