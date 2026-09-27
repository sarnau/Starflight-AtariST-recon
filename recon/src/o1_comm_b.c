/*
 * o1_comm_b.c - alien contact: attitude penalties and the choice of the reply topic (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x8B3E..0x8D68.
 *
 *   O1:8B3E  cm_react   penalties when the player raises shields / arms weapons (first time) and other provocations
 *                                                                               (comm_alien_reacts_to_player)
 *   O1:8C46  cm_choose  choose the topic index from the mood and set the percentage        (comm_fn_8c46_o1)
 */
#include "sf.h"
#include "comm.h"

extern BYTE comm_link_active(), comm_get_ended();
extern BYTE comm_posture_att_change();
extern WORD cm_flagged();
extern VOID comm_talk_pct_calc(), enc_stagger_alien_actions();

extern BYTE cm_shield_warned;	/* D:D418 */
extern BYTE cm_weapon_warned;	/* D:D419 */
extern BYTE shields_up;	/* D:AD21 */
extern BYTE weapons_armed;	/* D:AD20 */
extern WORD comm_postures_reacted;		/* D:5272 */
extern WORD comm_asked_topic;
extern WORD comm_alien_line_limit;
extern BYTE comm_question_react[], comm_statement_react, comm_flagged_mood1_latch;
extern BYTE comm_player_fired;
extern WORD comm_talk_pct_numer[], comm_talk_pct_denom[];	/* D:55BA, D:55CA */

VOID cm_react()
{
	if (!cm_shield_warned && shields_up) {
		comm_change_attitude(5);
		cm_shield_warned = -1;
	}
	if (!cm_weapon_warned && weapons_armed) {
		comm_change_attitude(10);
		cm_weapon_warned = -1;
	} else if (comm_phase == 1 && !(player_mood & comm_postures_reacted) && player_mood) {
		comm_change_attitude(comm_posture_att_change());
		comm_postures_reacted |= player_mood;
	} else if (player_word == 13) {
		comm_change_attitude(comm_posture_att_change() / (BYTE) comm_player_spoke);
		player_word = 0;
	} else if (comm_asked_topic && comm_question_react[0] == -1) {
		comm_change_attitude(comm_posture_att_change() / comm_player_spoke / 2);
		comm_question_react[0] = 0;
	} else if (comm_statement_react) {
		comm_change_attitude(comm_posture_att_change());
		comm_statement_react = 0;
	} else if (comm_player_fired && mood != 16 && attitude != 100) {
		enc_stagger_alien_actions();
		comm_change_attitude(100);
	}
}

VOID cm_choose()
{
	WORD t;

	t = -1;
	if (!comm_link_active()) {
		if (!comm_get_ended()) {
			switch (mood) {
			case 2:
				t = (comm_phase == 1) ? 0 : 1;
				break;
			case 4:
				t = (comm_phase == 1) ? 2 : 3;
				break;
			case 8:
				t = (comm_phase == 1) ? 4 : 5;
				break;
			case 16:
				comm_talk_pct = 0;
				break;
			case 1:
				t = (comm_phase == 1) ? 6 : 7;
				break;
			}
		} else {
			if (mood != 1 || !cm_flagged())
				comm_talk_pct = 0;
			else if (mood == 1 && cm_flagged() && !comm_flagged_mood1_latch) {
				comm_talk_pct = 100;
				comm_set_ended(0);
			}
		}
	} else {
		if (comm_alien_lines >= comm_alien_line_limit)
			comm_talk_pct = 0;
		else if (cm_flagged() || mood != 1)
			comm_talk_pct = 70;
	}
	if (t >= 0)
		comm_talk_pct_calc(comm_talk_pct_numer[t], comm_talk_pct_denom[t]);
}
