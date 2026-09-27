/*
 * o1_comm_poll.c - the communication state machine.  Compiled with +S (string constants in the data segment);
 * owns the data D:53B3 (3 bytes) and the strings after it.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7806..0x7AF6 (752 bytes).
 *
 *   7806  comm_poll   comm_poll(kclass, psub): kclass 4 hail / distress, 8 menu, 9 statement, 10 topic, 11 answer, sub-key
 *                     in *psub; returns a result code (8 talk, 9 hailed, 11 answer, 4 wait, -1 nothing)
 */
#include "comm.h"

extern BYTE comm_just_hailed, comm_awaiting_statement, comm_awaiting_answer;
extern WORD comm_reply_deadline;
extern BYTE comm_link_ended(), comm_link_active(), comm_get_ended();
extern WORD comm_hail(), comm_distress_call(), comm_send_hail(), comm_talk_menu_select(), comm_end(), timer_fires();
extern VOID cm_update(), comm_end_if_comm_off(), comm_script_poll(), tickbeep(), comm_select_player_side(), comm_player_topic(), comm_player_answer();
extern VOID Error();

BYTE sub_mood[] = { 2, 8, 1 };

WORD comm_poll(kclass, psub)
WORD kclass;
WORD *psub;
{
	WORD sub, r, oldc364;

	sub = *psub;
	r = -1;
	if (comm_link_ended()) {
		*psub = -1;
		if (kclass && kclass != 4)
			return 0;
		return -1;
	}
	oldc364 = comm_unanswered_calls;
	if (sub < 0 && !comm_awaiting_statement && comm_state != 1) {
		cm_update();
		if (comm_get_ended()) {
			*psub = -1;
			if (comm_alien_lines) {
				tw_printf("Communications have been terminated.\n");
				return 0;
			}
			return -1;
		}
	}
	switch (kclass) {
	case 4:
		switch (sub) {
		case 0:
			r = comm_hail();
			comm_just_hailed = r == 9;
			break;
		case 1:
			r = comm_distress_call();
			break;
		case 2:
			r = 0;
			break;
		case -1:
			break;
		default:
			Error("bad commkey in poll communication");
		}
		if (sub >= 0)
			comm_end_if_comm_off();
		else if (!oldc364 && comm_unanswered_calls) {
			if (comm_link_active())
				r = 8;
			else
				r = 4;
			kclass = -1;
		} else if (comm_link_active()) {
			comm_end_if_comm_off();
			r = 8;
		}
		break;
	case 9:
		if (sub >= 0) {
			comm_awaiting_statement = 0;
			player_mood = sub_mood[sub];
			if (comm_just_hailed) {
				r = comm_send_hail();
				comm_just_hailed = 0;
			} else
				r = comm_link_active() ? 8 : 4;
		}
		break;
	case 8:
		if (sub < 0 && !comm_state) {
			comm_script_poll(sub);
			comm_awaiting_answer = comm_state == 1;
		}
		r = comm_talk_menu_select(sub);
		break;
	case 10:
		if (comm_awaiting_answer) {
			if (sub >= 0)
				tickbeep();
			comm_select_player_side();
			r = 11;
		} else if (sub >= 0) {
			comm_player_topic(sub);
			r = 8;
		}
		break;
	case 11:
		if (sub >= 0) {
			if (comm_state == 1) {
				comm_script_poll(sub);
				if (comm_state == 1) {
					comm_awaiting_answer = -1;
					r = 11;
					break;
				}
				r = 8;
			} else {
				comm_player_answer(sub);
				r = 8;
			}
			comm_unanswered_calls = 0;
			comm_awaiting_answer = 0;
			comm_awaiting_statement = 0;
		} else if (comm_reply_deadline < timer_fires(-1) && comm_unanswered_calls >= 3) {
			comm_change_attitude((BYTE) mood * 2);
			comm_awaiting_answer = 0;
			r = 8;
			comm_awaiting_statement = 0;
		}
		break;
	default:
		if (comm_link_active())
			r = 8;
	}
	if (comm_link_ended())
		r = comm_end();
	if (r == 9)
		comm_awaiting_statement = -1;
	if (kclass == r)
		r = -1;
	*psub = -1;
	return r;
}
