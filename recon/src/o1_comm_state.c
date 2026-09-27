/*
 * o1_comm_state.c - small state predicates of the communication screen and the speaker (side) switches.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7086..0x7172 (236 bytes).
 *
 *   7086  comm_ship_comm_ok        the ship's communications are not disabled
 *   709C  comm_set_ended           conversation-ended flag
 *   70AA  comm_get_ended
 *   70B8  comm_link_active          a conversation is going on (state predicate), not ended
 *   70EA  comm_link_ended          same, but ended
 *   711C  comm_bridge_link_active          wrapper of 70B8 (bsr.b: same source file)
 *   7128  comm_select_alien_side   the alien is the speaker
 *   714E  comm_select_player_side  the player is the speaker
 */
#include "comm.h"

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

BYTE comm_link_active()
{
	return (comm_alien_lines || comm_phase == 2) && (comm_player_spoke || comm_phase == 1) && !comm_ended;
}

BYTE comm_link_ended()
{
	return (comm_alien_lines || comm_phase == 2) && (comm_player_spoke || comm_phase == 1) && comm_ended;
}

WORD comm_bridge_link_active()
{
	return comm_link_active();
}

VOID comm_select_alien_side()
{
	cm_tab = comm_alien;
	cur_mood = mood;
	cm_subject = alien_word;
	comm_alien_speaking = -1;
	cm_cur = alien_list;
}

VOID comm_select_player_side()
{
	cm_tab = player_rec;
	cur_mood = player_mood;
	cm_subject = player_word;
	comm_alien_speaking = 0;
	cm_cur = player_list;
}
