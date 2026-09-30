/*
 * o1_comm_misc.c - reply timing, attitude change of a statement and the player's spoken line.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x88DE..0x8998 (186 bytes).
 *
 *   88DE  comm_schedule_next_line   comm_time (D:D3B8) = now + the line length comm_line_len (D:55B8) x 3 (speaker =
 *                                   alien) or / 3 (player): when the next line is due
 *   891A  comm_start_patience_timer   comm_reply_deadline (D:C368) = now + 0x5a0
 *   8934  comm_posture_att_change   attitude change of the alien for the player's posture (cr_att[])                        
 *   8970  comm_player_say   the player speaks: select side, pick the phrase for the subject, speak it
 */
#include "comm.h"
#include "gs.h"

VOID comm_schedule_next_line()
{
	WORD len;

	len = comm_line_len;
	comm_time = timer_fires(TIMER_A) + (comm_flags.alien_speaking ? len * 3 : len / 3);
}

VOID comm_start_patience_timer()
{
	comm_reply_deadline = timer_fires(TIMER_A) + 1440;
}

BYTE comm_posture_att_change()
{
	return player_posture == MOOD_FRIENDLY ? comm_alien->cr_att[1] : player_posture == MOOD_HOSTILE
	    ? comm_alien->cr_att[2] : comm_alien->cr_att[0];
}

VOID comm_player_say()
{
	comm_select_player_side();
	cm_pick_phrase();
	cm_speak();
	comm_player_spoke = player_word != SUBJ_GREETING;
	comm_schedule_next_line();
}
