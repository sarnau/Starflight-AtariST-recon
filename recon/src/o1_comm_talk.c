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

extern BYTE comm_flag_d3f6, comm_flag_d3f7, comm_flag_d3f8, comm_flag_d3fa, comm_flag_527d, flag_AD36, flag_AD37;
extern WORD topic_word, comm_d5274, ship_a46a, ship_aec0;
extern UBYTE ship_gx, ship_gy, ship_loc, ship_mode;
extern BYTE *comm_rec2;
extern BYTE comm_ship_comm_ok(), comm_fn_70b8_o1(), enc_any_alien_alive();
extern WORD game_077c2(), game_02914();
extern LONG game_06d54();
extern BYTE game_0196a();
extern VOID game_02142(), setshow(), delay_ticks2(), game_06d6a(), game_06fc8(), game_00f5c(), game_01cac(), game_01b38(), ov1_01d2e();
extern VOID comm_set_ended(), comm_change_attitude(), comm_player_say(), comm_select_player_side(), comm_update_mood();
extern VOID comm_fn_77e4_o1();

char *speaker_name[] = { "TRANSMITTING", "RECEIVING" };

VOID comm_print_speaker_header(who)
BYTE who;
{
	game_02142();
	setshow(-1);
	msg_printf("%s:\n", speaker_name[who]);
	delay_ticks2(5);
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

	dist = game_077c2(ship_gx, ship_gy);
	fee = dist / 5;
	fee *= game_02914(6, 0);
	if (fee < 15000)
		fee = 15000;
	game_06d6a(0x1a56, fee);
	game_06d6a(0x1e, game_06d54(0x1e) - fee);
	game_06fc8(6, -fee);
}

BYTE topic_result[] = { 7, 8, 10, 11, 9 };

VOID comm_player_topic(t)
WORD t;
{
	comm_flag_d3f6 = -1;
	topic_word = topic_result[t];
	player_word = 14;
	comm_player_say();
}

VOID comm_player_answer(a)
WORD a;
{
	if (a == 0 || a == 1) {
		comm_change_attitude(a == 0 ? comm_rec2[1] : comm_rec2[0]);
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
			game_00f5c();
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
			game_01cac();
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
		comm_flag_d3f7 = -1;
		comm_c364 = 0;
		r = 8;
	}
	comm_fn_77e4_o1();
	return r;
}

BYTE comm_fn_766c_o1()
{
	if (ship_a46a < 300 || ship_aec0 < 300)
		return -1;
	return 0;
}

BYTE comm_at_home()
{
	if (ship_loc == 1 || ship_mode == 9 || ship_mode == 10)
		return -1;
	return 0;
}

WORD comm_distress_call()
{
	WORD r;

	r = -1;
	if (comm_at_home()) {
		game_01cac();
		msg_printf("We're already home!\n");
		msg_printf("Call Cancelled.\n");
	} else if (game_0196a("Confirm Transmission of Emergency Distress Call?")) {
		if (comm_fn_766c_o1()) {
			if ((ship_mode == 6 || ship_mode == 7) && comm_d5274 > 0 && !comm_flag_d3f8)
				msg_printf("Transmission is being jammed!\n");
			else {
				msg_printf("Initiating Cryogenic Stasis\n");
				comm_distress_fee();
				delay_ticks2(0x19);
				if (ship_mode == 6 || ship_mode == 7)
					ov1_01d2e();
				msg_printf("Retrieval complete, crew revived.\n");
				if (!flag_AD37 && ship_a46a >= 1)
					flag_AD37 = -1;
				comm_set_ended(-1);
				comm_flag_527d = -1;
				flag_AD36 = 0;
				r = 0;
			}
		} else
			msg_printf("There is no response.\n");
	} else {
		game_01cac();
		msg_printf("Call Cancelled.\n");
	}
	return r;
}

WORD comm_end()
{
	comm_set_ended(-1);
	game_01b38();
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
