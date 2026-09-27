/*
 * o1_comm_poll.c - the communication state machine.  Compiled with +S (string constants in the data segment);
 * owns the data D:53B3 (3 bytes) and the strings after it.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7806..0x7AF6 (752 bytes).
 *
 *   7806  comm_poll   comm_poll(kclass, psub): kclass 4 hail / distress, 8 menu, 9 statement, 10 topic, 11 answer, sub-key
 *                     in *psub; returns a result code (8 talk, 9 hailed, 11 answer, 4 wait, -1 nothing)
 */
#include "w15_comm.h"

extern BYTE comm_state, comm_flag_9fae, comm_flag_9faf, comm_flag_d3fa;
extern WORD comm_c368;
extern BYTE comm_fn_70ea_o1(), comm_fn_70b8_o1(), comm_get_ended();
extern WORD comm_hail(), comm_distress_call(), comm_fn_763a_o1(), comm_fn_75ac_o1(), comm_end(), timer_fires();
extern VOID cm_update(), comm_fn_77e4_o1(), comm_script_poll(), tickbeep(), comm_select_player_side(), comm_player_topic(), comm_player_answer();
extern VOID comm_change_attitude(), Error();

BYTE sub_mood[] = { 2, 8, 1 };

WORD comm_poll(kclass, psub)
WORD kclass;
WORD *psub;
{
	WORD sub, r, oldc364;

	sub = *psub;
	r = -1;
	if (comm_fn_70ea_o1()) {
		*psub = -1;
		if (kclass && kclass != 4)
			return 0;
		return -1;
	}
	oldc364 = comm_c364;
	if (sub < 0 && !comm_flag_9faf && comm_state != 1) {
		cm_update();
		if (comm_get_ended()) {
			*psub = -1;
			if (comm_c362) {
				msg_printf("Communications have been terminated.\n");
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
			comm_flag_9fae = r == 9;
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
			comm_fn_77e4_o1();
		else if (!oldc364 && comm_c364) {
			if (comm_fn_70b8_o1())
				r = 8;
			else
				r = 4;
			kclass = -1;
		} else if (comm_fn_70b8_o1()) {
			comm_fn_77e4_o1();
			r = 8;
		}
		break;
	case 9:
		if (sub >= 0) {
			comm_flag_9faf = 0;
			player_mood = sub_mood[sub];
			if (comm_flag_9fae) {
				r = comm_fn_763a_o1();
				comm_flag_9fae = 0;
			} else
				r = comm_fn_70b8_o1() ? 8 : 4;
		}
		break;
	case 8:
		if (sub < 0 && !comm_state) {
			comm_script_poll(sub);
			comm_flag_d3fa = comm_state == 1;
		}
		r = comm_fn_75ac_o1(sub);
		break;
	case 10:
		if (comm_flag_d3fa) {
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
					comm_flag_d3fa = -1;
					r = 11;
					break;
				}
				r = 8;
			} else {
				comm_player_answer(sub);
				r = 8;
			}
			comm_c364 = 0;
			comm_flag_d3fa = 0;
			comm_flag_9faf = 0;
		} else if (comm_c368 < timer_fires(-1) && comm_c364 >= 3) {
			comm_change_attitude((BYTE) mood * 2);
			comm_flag_d3fa = 0;
			r = 8;
			comm_flag_9faf = 0;
		}
		break;
	default:
		if (comm_fn_70b8_o1())
			r = 8;
	}
	if (comm_fn_70ea_o1())
		r = comm_end();
	if (r == 9)
		comm_flag_9faf = -1;
	if (kclass == r)
		r = -1;
	*psub = -1;
	return r;
}
