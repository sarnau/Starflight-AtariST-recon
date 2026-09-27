/*
 * o1_comm_init.c - start and reset of a communication session with an encounter's aliens.
 * Compiled with +S (string constants in the data segment); owns the data D:544F..5467 (race -> comm id table)
 * and the strings after it.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x812E..0x8408 (732 bytes).  bsr.b from comm_mem_init to comm_fn_81ce_o1 and from
 * comm_init_encounter to comm_fn_8262_o1 prove one source file.
 *
 *   812E  comm_fn_812e_o1     D:9FAA = the player's strength: sum of the weapon/shield component levels, doubled by rich crew
 *   81CE  comm_fn_81ce_o1     set D:544F
 *   81DC  comm_fn_81dc_o1     read D:544F
 *   81EA  comm_mem_init       allocate 0x2ee0 bytes 'commmem' for the phrase data
 *   8210  enc_race_comm_id    encounter race -> comm originator id (table D:5458)
 *   822A  comm_reset_state    clear the comm state, redraw
 *   8262  comm_fn_8262_o1     same, and ended = 0
 *   829A  comm_init_encounter set up both sides for a new encounter ('Player comm not inited' / 'Alien comm not Inited')
 *   837A  comm_can_leave      may the player break off the encounter
 */
#include "w15_comm.h"

extern UBYTE gsdata[];
extern WORD capt_slot, player_str, cm_d3ac, comm_d5274, cm_pct, comm_d3a6;
extern BYTE comm_state, comm_flag_d3fd, comm_flag_d3fe, comm_flag_bc2a, comm_flag_bc2b;
extern UBYTE gal_x, gal_y;
extern BYTE *commmem, *commmem2;
extern BYTE cm_d3f6[], menu_comm[];
extern BYTE enc_row_flag_800(), enc_ship_count(), comm_load_alien(), comm_init_player();
extern WORD enc_get_race();
extern BYTE *arena_alloc();
extern VOID memset(), Error(), bridge_menu_item_pair(), dlgdraw(), enc_set_alien_present(), cm_update(), comm_fn_891a_o1(), comm_fn_88de_o1();
extern VOID comm_set_ended(), comm_fn_7d5e_o1(), comm_fn_81ce_o1(), comm_fn_8262_o1();

VOID comm_fn_812e_o1()
{
	WORD i, s, t;

	s = 0;
	if (cm_d3ac == 1) {
		for (i = 6, s = 0; i <= 12; i += 2)
			if (gsdata[i + 1])
				s += gsdata[i] & 7;
		for (i = 0, t = 0; i < 5; i++)
			t += gsdata[i + capt_slot + 0x31];
		s *= (t >= 1000 ? 2 : 1);
	}
	player_str = s;
}

BYTE comm_f544f = 0;		/* D:544F, initialised (defined here in the original, before its setter) */

VOID comm_fn_81ce_o1(v)
BYTE v;
{
	comm_f544f = v;
}

WORD comm_fn_81dc_o1()
{
	return comm_f544f;
}

VOID comm_mem_init()
{
	commmem = arena_alloc(0x2ee0, "commmem");
	commmem2 = commmem;
	comm_fn_81ce_o1(-1);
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
	cm_pct = 0;
	comm_c362 = 0;
	comm_d3a6 = 0;
	comm_phase = 0;
	bridge_menu_item_pair(menu_comm, 0, 0, -1);
	dlgdraw();
	comm_state = 0;
}

VOID comm_fn_8262_o1()
{
	comm_set_ended(0);
	cm_pct = 0;
	comm_c362 = 0;
	comm_d3a6 = 0;
	comm_phase = 0;
	bridge_menu_item_pair(menu_comm, 0, 1, -1);
	comm_state = 0;
}

BYTE comm_init_encounter()
{
	BYTE ok;

	comm_fn_8262_o1();
	enc_desc.cd_0 = enc_row_flag_800();
	enc_desc.cd_1 = enc_race_comm_id(enc_get_race());
	enc_desc.cd_7 = enc_ship_count();
	enc_desc.cd_gy = gal_y;
	enc_desc.cd_gx = gal_x;
	enc_desc.cd_6 = 0;
	enc_desc.cd_8 = 0;
	enc_desc.cd_9 = enc_desc.cd_7;
	memset(cm_d3f6, 10, 0);
	comm_desc = &enc_desc;
	comm_mem_init();
	cm_d3ac = comm_desc->cd_0 ? 2 : 1;
	comm_c366 = comm_desc->cd_1;
	comm_flag_d3fe = 0;
	comm_flag_d3fd = 0;
	enc_load_vessel_types();
	comm_fn_812e_o1();
	if (ok = comm_load_alien()) {
		if (ok = comm_init_player()) {
			comm_fn_7d5e_o1();
			comm_fn_891a_o1();
			comm_fn_88de_o1();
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
	r |= comm_d5274 <= 0;
	r &= comm_flag_bc2b || comm_c366 != 10;
	r &= comm_flag_bc2a || comm_c366 != 3;
	r &= cm_d3ac != 2;
	return r;
}
