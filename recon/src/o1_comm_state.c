/*
 * o1_comm_state.c - small state predicates of the communication screen and the speaker (side) switches.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7086..0x7172 (236 bytes).
 *
 *   7086  comm_ship_comm_ok        the ship's communications are not disabled
 *   709C  comm_set_ended           conversation-ended flag
 *   70AA  comm_get_ended
 *   70B8  comm_fn_70b8_o1          a conversation is going on (state predicate), not ended
 *   70EA  comm_fn_70ea_o1          same, but ended
 *   711C  comm_fn_711c_o1          wrapper of 70B8 (bsr.b: same source file)
 *   7128  comm_select_alien_side   the alien is the speaker
 *   714E  comm_select_player_side  the player is the speaker
 */
#include "w15_comm.h"

BYTE comm_ship_comm_ok()
{
	return !comm_off;
}

VOID comm_set_ended(v)
BYTE v;
{
	comm_ended = v;
}

BYTE comm_get_ended()
{
	return comm_ended;
}

BYTE comm_fn_70b8_o1()
{
	return (comm_c362 || comm_phase == 2) && (comm_d3a6 || comm_phase == 1) && !comm_ended;
}

BYTE comm_fn_70ea_o1()
{
	return (comm_c362 || comm_phase == 2) && (comm_d3a6 || comm_phase == 1) && comm_ended;
}

WORD comm_fn_711c_o1()
{
	return comm_fn_70b8_o1();
}

VOID comm_select_alien_side()
{
	cur_speaker = comm_alien;
	cur_mood = mood;
	cur_word = alien_word;
	spk_side = -1;
	cur_list = alien_list;
}

VOID comm_select_player_side()
{
	cur_speaker = player_rec;
	cur_mood = player_mood;
	cur_word = player_word;
	spk_side = 0;
	cur_list = player_list;
}
