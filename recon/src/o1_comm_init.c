/*
 * o1_comm_init.c - start and reset of a communication session with an encounter's aliens.
 * Compiled with +S (string constants in the data segment); owns the data D:544F..5467 (race -> comm id table)
 * and the strings after it.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x812E..0x8408 (732 bytes).  bsr.b from comm_mem_init to comm_set_mem_active and from
 * comm_init_encounter to comm_reset_session prove one source file.
 *
 *   812E  comm_calc_player_strength     D:9FAA = the player's strength: sum of the weapon/shield component levels, doubled by rich crew
 *   81CE  comm_set_mem_active     set D:544F
 *   81DC  comm_get_mem_active     read D:544F
 *   81EA  comm_mem_init       allocate 0x2ee0 bytes 'commmem' for the phrase data
 *   8210  enc_race_comm_id    encounter race -> comm originator id (table D:5458)
 *   822A  comm_reset_state    clear the comm state, redraw
 *   8262  comm_reset_session     same, and ended = 0
 *   829A  comm_init_encounter set up both sides for a new encounter ('Player comm not inited' / 'Alien comm not Inited')
 *   837A  comm_can_leave      may the player break off the encounter
 */
#include "comm.h"
#include "bridge.h"			/* struct menu (menu_comm) */

extern WORD player_str, comm_alien_ships;
extern BYTE comm_aliens_armed, comm_aliens_shielded, comm_mechan_pacified, comm_orbit_granted;
extern BYTE *commmem, *commmem2;
extern BYTE comm_question_react[];
extern struct menu menu_comm;
extern BYTE enc_type_special_flag();
extern WORD enc_ship_count();
extern WORD comm_load_alien();
extern WORD comm_init_player();
extern VOID *arena_alloc();
extern VOID memset(), bridge_menu_item_pair(), enc_set_alien_present(), cm_update(), comm_start_patience_timer(), comm_schedule_next_line();
extern VOID comm_calc_translate_skill(), comm_set_mem_active(), comm_reset_session();

VOID comm_calc_player_strength()
{
	WORD i, s, t;

	s = 0;
	if (comm_phrase_mask == 1) {
		for (i = 6, s = 0; i <= 12; i += 2)
			if (gsdata[i + 1])
				s += gsdata[i] & 7;
		for (i = 0, t = 0; i < 5; i++)
			t += gsdata[i + capt_slot[0] + 0x31];
		s *= (t >= 1000 ? 2 : 1);
	}
	player_str = s;
}

BYTE comm_mem_active = 0;		/* D:544F, initialised (defined here in the original, before its setter) */

VOID comm_set_mem_active(v)
BYTE v;
{
	comm_mem_active = v;
}

WORD comm_get_mem_active()
{
	return comm_mem_active;
}

VOID comm_mem_init()
{
	commmem = arena_alloc(0x2ee0, "commmem");
	commmem2 = commmem;
	comm_set_mem_active(-1);
}

BYTE race_comm_tab[] = { 8, 6, 7, 1, 3, 2, 9, 5, 4, 0x12, 0x0b, 0x0a, 0x13, 0x13, 0x14 };

struct cdesc enc_desc = { 0, 8, 0x70, 0x86, 1 };	/* D:5468, initialised: 30 bytes together with the 18 that follow */
BYTE enc_desc_pad[18] = { 0 };

WORD enc_race_comm_id(race)
WORD race;
{
	return race_comm_tab[race - 1];
}

VOID comm_reset_state()
{
	player_word = 0;
	comm_talk_pct = 0;
	comm_alien_lines = 0;
	comm_player_spoke = 0;
	comm_phase = 0;
	bridge_menu_item_pair(&menu_comm, 0, 0, -1);
	dlgdraw();
	comm_state = 0;
}

VOID comm_reset_session()
{
	comm_set_ended(0);
	comm_talk_pct = 0;
	comm_alien_lines = 0;
	comm_player_spoke = 0;
	comm_phase = 0;
	bridge_menu_item_pair(&menu_comm, 0, 1, -1);
	comm_state = 0;
}

BYTE comm_init_encounter()
{
	BYTE ok;

	comm_reset_session();
	enc_desc.cd_special_enc = enc_type_special_flag();
	enc_desc.cd_race_id = enc_race_comm_id(enc_get_race());
	enc_desc.cd_ship_count = (BYTE) enc_ship_count();
	enc_desc.cd_gy = gal_y;
	enc_desc.cd_gx = gal_x;
	enc_desc.cd_zero_before_ships = 0;
	enc_desc.cd_zero_after_ships = 0;
	enc_desc.cd_ship_count_copy = enc_desc.cd_ship_count;
	memset(comm_question_react, 10, 0);
	comm_desc = &enc_desc;
	comm_mem_init();
	comm_phrase_mask = comm_desc->cd_special_enc ? 2 : 1;
	comm_race_id = comm_desc->cd_race_id;
	comm_aliens_shielded = 0;
	comm_aliens_armed = 0;
	enc_load_vessel_types();
	comm_calc_player_strength();
	if (ok = (BYTE) comm_load_alien()) {
		if (ok = (BYTE) comm_init_player()) {
			comm_calc_translate_skill();
			comm_start_patience_timer();
			comm_schedule_next_line();
			cm_update();
			enc_set_alien_present(-1);
		} else
			Error("Player comm not inited");
	} else
		Error("Alien comm not Inited");
	return ok;
}

BYTE comm_can_leave()
{
	BYTE r;

	r = mood <= 2;
	r |= enc_get_race() == 6 && attitude <= 1;
	r |= comm_alien_ships <= 0;
	r &= comm_orbit_granted || comm_race_id != 10;
	r &= comm_mechan_pacified || comm_race_id != 3;
	r &= comm_phrase_mask != 2;
	return r;
}
