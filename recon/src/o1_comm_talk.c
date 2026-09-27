/*
 * o1_comm_talk.c - conversation menu results, the emergency distress call and the speaker headers.
 * Compiled with +S: the string constants go to the data segment (pea d(a4)); the module owns the data
 * D:5298..52D4 (speaker names, YES/NO, topic table) and the strings after them up to D:53B3.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x73A0..0x7806 (1126 bytes).
 *
 *   73A0  comm_print_speaker_header   'TRANSMITTING:' / 'RECEIVING:'
 *   73DA  comm_print_yes_no           the player's answer
 *   7402  comm_distress_fee           charge for the rescue (distance to the home star / 5 x price factor, at least 15000)
 *   7498  comm_player_topic           topic menu -> conversation subject
 *   74C2  comm_player_answer          YES (0) / NO (1) change the attitude by the alien's answer bytes; other: leave
 *   751C  comm_fn_751c_o1             menu choice -> result code (8/9/10) and side switches
 *   75AC  comm_fn_75ac_o1             dispatch (D:D3FA set: back to the player's side)
 *   75E2  comm_hail                   start contact
 *   763A  comm_fn_763a_o1
 *   766C  comm_fn_766c_o1             -1 if the jamming check passes (a46a / aec0 < 300)
 *   768A  comm_at_home                at the starport
 *   76B0  comm_distress_call          Emergency Distress Call
 *   779E  comm_end
 *   77B6  comm_fn_77b6_o1
 *   77E4  comm_fn_77e4_o1
 */
#include "w15_comm.h"

/* data moved here from the data-only modules of the relink */
/* D:5270 2 bytes */
WORD player_mood = 0;

/* D:5272 2 bytes */
WORD cm_seen_b = 0;

/* D:5274 2 bytes - aliased: cm_ships (w16) */
WORD comm_d5274 = 1;

/* D:5276 1 bytes - bit mask of the races in the crew */
BYTE crew_races = 0;

/* D:5277 3 bytes */
BYTE crew_races_5277[3] = { 0, 0, 0 };

/* D:527A 1 bytes */
BYTE cm_ann_a = 0;

/* D:527B 1 bytes */
BYTE cm_ann_b = 0;

/* D:527C 1 bytes - set when the player fired */
BYTE flag = 0;

/* D:527D 1 bytes - set after a successful distress call */
BYTE comm_flag_527d = 0;

/* D:527E 1 bytes - alignment (without it comm_ended and vbuf sit one byte early, the ds 0 of mood_range hiding the gap) */
BYTE data_527e = 0;

/* D:527F 1 bytes - conversation is over */
BYTE comm_ended = 0;

/* D:5280 8 bytes - vessels.dat read buffer (game_01404 'iapwr') */
BYTE vbuf[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:5288 16 bytes - reply delay ranges of the moods (10 20 | 10 15 | 5 10 | 4 7) (initialised) */
WORD mood_range[8] = { 10, 20, 10, 15, 5, 10, 4, 7 };

extern BYTE cm_d3f6, cm_d3f7, cm_d3f8, comm_flag_d3fa, comm_flag_527d, in_nebula, gs_dock;
extern WORD cm_d3a4, comm_d5274, game_time, enddate;
extern UBYTE gal_x, gal_y, gsdata, gs_sub;
extern BYTE *cm_d414;
extern BYTE comm_ship_comm_ok(), comm_fn_70b8_o1(), enc_any_alien_alive();
extern WORD hyper_dist_from_origin(), mineral_price();
extern LONG game_state_get_long();
extern BYTE confirm();
extern VOID tw_reset_line_count(), setshow(), ticwait(), game_state_set_long(), bank_log_transaction(), tickbeep(), tw_clear(), tw_redraw_buffer(), enc_end();
extern VOID comm_set_ended(), comm_change_attitude(), comm_player_say(), comm_select_player_side(), comm_update_mood();
extern VOID comm_fn_77e4_o1();

char *speaker_name[] = { "TRANSMITTING", "RECEIVING" };

VOID comm_print_speaker_header(who)
BYTE who;
{
	tw_reset_line_count();
	setshow(-1);
	msg_printf("%s:\n", speaker_name[who]);
	ticwait(5);
}

char *yesno_text[] = { "YES", "NO" };

VOID comm_print_yes_no(v)
WORD v;
{
	comm_print_speaker_header(0);
	msg_printf("%s.\n", yesno_text[v]);
}

VOID comm_distress_fee()
{
	WORD dist;
	LONG fee;

	dist = hyper_dist_from_origin(gal_x, gal_y);
	fee = dist / 5;
	fee *= mineral_price(6, 0);
	if (fee < 15000)
		fee = 15000;
	game_state_set_long(0x1a56, fee);
	game_state_set_long(0x1e, game_state_get_long(0x1e) - fee);
	bank_log_transaction(6, -fee);
}

BYTE topic_result[] = { 7, 8, 10, 11, 9 };

VOID comm_player_topic(t)
WORD t;
{
	cm_d3f6 = -1;
	cm_d3a4 = topic_result[t];
	player_word = 14;
	comm_player_say();
}

VOID comm_player_answer(a)
WORD a;
{
	if (a == 0 || a == 1) {
		comm_change_attitude(a == 0 ? cm_d414[1] : cm_d414[0]);
		comm_print_yes_no(a);
	} else {
		comm_change_attitude((BYTE) mood * 2);
		comm_set_ended(-1);
	}
}

WORD comm_fn_751c_o1(choice)
WORD choice;
{
	WORD r;

	r = 8;
	switch (choice) {
	case 0:
		if (player_mood == 0)
			r = 9;
		else {
			player_word = 13;
			comm_player_say();
			r = 8;
		}
		break;
	case 1:
		if (cur_mood == 0)
			r = 9;
		else
			r = 10;
		break;
	case 2:
		r = 9;
		break;
	case 3:
		comm_set_ended(-1);
		comm_change_attitude((BYTE) mood * 2);
		r = 0;
		break;
	}
	return r;
}

WORD comm_fn_75ac_o1(choice)
WORD choice;
{
	WORD r;

	if (comm_flag_d3fa) {
		if (choice >= 0)
			tickbeep();
		comm_select_player_side();
		r = 11;
	} else
		r = comm_fn_751c_o1(choice);
	return r;
}

WORD comm_hail()
{
	WORD r;

	r = -1;
	if (comm_ship_comm_ok()) {
		if (comm_phase == 2 && enc_any_alien_alive())
			player_word = 2;
		else {
			tw_clear();
			comm_phase = 1;
			player_word = 1;
			comm_update_mood();
		}
		r = 9;
	} else
		comm_set_ended(-1);
	return r;
}

WORD comm_fn_763a_o1()
{
	WORD r;

	r = 4;
	comm_player_say();
	if (comm_phase == 2) {
		cm_d3f7 = -1;
		comm_c364 = 0;
		r = 8;
	}
	comm_fn_77e4_o1();
	return r;
}

BYTE comm_fn_766c_o1()
{
	if (game_time < 300 || enddate < 300)
		return -1;
	return 0;
}

BYTE comm_at_home()
{
	if (gsdata == 1 || gs_sub == 9 || gs_sub == 10)
		return -1;
	return 0;
}

WORD comm_distress_call()
{
	WORD r;

	r = -1;
	if (comm_at_home()) {
		tw_clear();
		msg_printf("We're already home!\n");
		msg_printf("Call Cancelled.\n");
	} else if (confirm("Confirm Transmission of Emergency Distress Call?")) {
		if (comm_fn_766c_o1()) {
			if ((gs_sub == 6 || gs_sub == 7) && comm_d5274 > 0 && !cm_d3f8)
				msg_printf("Transmission is being jammed!\n");
			else {
				msg_printf("Initiating Cryogenic Stasis\n");
				comm_distress_fee();
				ticwait(0x19);
				if (gs_sub == 6 || gs_sub == 7)
					enc_end();
				msg_printf("Retrieval complete, crew revived.\n");
				if (!gs_dock && game_time >= 1)
					gs_dock = -1;
				comm_set_ended(-1);
				comm_flag_527d = -1;
				in_nebula = 0;
				r = 0;
			}
		} else
			msg_printf("There is no response.\n");
	} else {
		tw_clear();
		msg_printf("Call Cancelled.\n");
	}
	return r;
}

WORD comm_end()
{
	comm_set_ended(-1);
	tw_redraw_buffer();
	return 0;
}

BYTE comm_fn_77b6_o1()
{
	BYTE r;

	if (!comm_d5274) {
		comm_c362 = 0;
		comm_phase = 0;
	}
	r = comm_phase != 2;
	return r;
}

VOID comm_fn_77e4_o1()
{
	if (comm_fn_70b8_o1() && !comm_ship_comm_ok())
		comm_set_ended(-1);
}
