/*
 * o1_comm_misc.c - reply timing, attitude change of a statement and the player's spoken line.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x88DE..0x8998 (186 bytes).
 *
 *   88DE  comm_fn_88de_o1   D:D3B8 = now + the line length D:55B8 x 3 (speaker = alien) or / 3 (player): when the next line is due
 *   891A  comm_fn_891a_o1   D:C368 = now + 0x5a0
 *   8934  comm_fn_8934_o1   attitude delta of the alien for the player's statement type (alien record byte 0xa / 0xb / 0xc)
 *   8970  comm_player_say   the player speaks: select side, pick the phrase for the subject, speak it
 */
#include "w15_comm.h"

extern WORD cm_d55b8, comm_time, comm_c368, timer_fires();
extern VOID comm_select_player_side(), cm_pick_phrase(), cm_speak(), comm_fn_88de_o1();

VOID comm_fn_88de_o1()
{
	WORD len;

	len = cm_d55b8;
	comm_time = timer_fires(-1) + (cm_d3fc ? len * 3 : len / 3);
}

VOID comm_fn_891a_o1()
{
	comm_c368 = timer_fires(-1) + 0x5a0;
}

BYTE comm_fn_8934_o1()
{
	return player_mood == 2 ? comm_alien->cr_att[1] : player_mood == 8 ? comm_alien->cr_att[2] : comm_alien->cr_att[0];
}

VOID comm_player_say()
{
	comm_select_player_side();
	cm_pick_phrase();
	cm_speak();
	comm_d3a6 = player_word != 1;
	comm_fn_88de_o1();
}
