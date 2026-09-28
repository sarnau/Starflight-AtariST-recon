/*
 * o1_enc_tick.c - the per-tick encounter update.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x6F78..0x7086 (270 bytes).
 *
 *   6F78  enc_tick        shield regeneration every 0x2d0 ticks, laser flag reset, alien AI and shot movement every 0x24
 *                         ticks; returns 0 when the encounter is over, -1 to go on
 *   7050  game_return_to_starport dead code: put the ship at the home star, sub mode 1 (no callers)
 */
#include "enc.h"
#include "gfx.h"
#include "gs.h"
#include "sys.h"
#include "txt.h"
#include "snd.h"
#include "bridge.h"

/* data moved here from the data-only modules of the relink */
/* D:5260 4 bytes - enc_tick timer: laser flag reset */
LONG t_laser = 0;

/* D:5264 4 bytes - enc_tick timer: alien AI */
LONG t_ai = 0;

/* D:5268 4 bytes - enc_tick timer: shot movement */
LONG t_shots = 0;

/* D:526C 4 bytes - enc_tick timer: shield regeneration */
LONG t_regen = 0;

extern LONG t_regen, t_laser, t_ai, t_shots;
extern BYTE calczoom();
extern VOID encredraw(), comm_react_if_aliens_alive(), enc_alien_ai_all(), combat_step_projectiles();

WORD enc_tick()
{
	if (end_code) {
		over_set(end_code);
		return 0;
	}
	if (calczoom())
		return 0;
	if (enc_hyper)
		return 0;
	comm_react_if_aliens_alive();
	if (timrd() > t_regen) {
		if (shield_energy < gs_shield * gs_shield * 500)
			game_state_set_word(GS_SHIELDEN, shield_energy + 20);
		t_regen = timrd() + 20 * COMBAT_TICK;
	}
	if (timrd() > t_laser) {
		t_laser = timrd() + COMBAT_TICK;
		player_fire_lock = 0;
	}
	if (timrd() > t_ai) {
		t_ai = timrd() + COMBAT_TICK;
		enc_alien_ai_all();
	}
	if (timrd() > t_shots) {
		t_shots = timrd() + COMBAT_TICK;
		combat_step_projectiles();
	}
	encredraw();
	return -1;
}

VOID game_return_to_starport()
{
	tw_noop();
	Tfree(TG_MAP);
	Tfree(TG_SCREEN);
	gal_x = 125;
	gal_y = 100;
	planet_orbit = 3;
	gs_sub = BM_STARPORT;
}
