/*
 * o1_comm_reply.c - alien contact: attitude penalties and the choice of the reply topic (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x8B3E..0x8D68.
 *
 *   O1:8B3E  cm_react   penalties when the player raises shields / arms weapons (first time) and other provocations
 *                                                                               (comm_alien_reacts_to_player)
 *   O1:8C46  cm_set_talk_pct  comm_talk_pct from the mood and whether the player hailed first         (comm_fn_8c46_o1)
 */
#include "sf.h"
#include "comm.h"

extern BYTE comm_posture_att_change();
extern VOID comm_talk_pct_calc(), enc_stagger_alien_actions();

extern BYTE shields_up;	/* D:AD21 */
extern BYTE weapons_armed;	/* D:AD20 */
extern WORD comm_talk_pct_numer[], comm_talk_pct_denom[];	/* D:55BA, D:55CA */

VOID cm_react()
{
	if (!cm_shields_noticed && shields_up) {
		comm_change_attitude(5);
		cm_shields_noticed = -1;
	}
	if (!cm_weapons_noticed && weapons_armed) {
		comm_change_attitude(10);
		cm_weapons_noticed = -1;
	} else if (comm_phase == PH_HAILED && !(player_posture & comm_postures_reacted) && player_posture) {
		comm_change_attitude(comm_posture_att_change());
		comm_postures_reacted |= player_posture;
	} else if (player_word == 13) {
		comm_change_attitude(comm_posture_att_change() / (BYTE) comm_player_spoke);
		player_word = 0;
	} else if (comm_asked_topic && comm_question_react[0] == -1) {
		comm_change_attitude(comm_posture_att_change() / comm_player_spoke / 2);
		comm_question_react[0] = 0;
	} else if (comm_response_react) {
		comm_change_attitude(comm_posture_att_change());
		comm_response_react = 0;
	} else if (comm_player_fired && mood != MOOD_ATTACK && attitude != 100) {
		enc_stagger_alien_actions();
		comm_change_attitude(100);
	}
}

VOID cm_set_talk_pct()
{
	WORD t;

	t = -1;
	if (!comm_link_active()) {
		if (!comm_get_ended()) {
			switch (mood) {
			case MOOD_FRIENDLY:
				t = (comm_phase == PH_HAILED) ? 0 : 1;
				break;
			case MOOD_NEUTRAL:
				t = (comm_phase == PH_HAILED) ? 2 : 3;
				break;
			case MOOD_HOSTILE:
				t = (comm_phase == PH_HAILED) ? 4 : 5;
				break;
			case MOOD_ATTACK:
				comm_talk_pct = 0;
				break;
			case MOOD_OBSEQUIOUS:
				t = (comm_phase == PH_HAILED) ? 6 : 7;
				break;
			}
		} else {
			if (mood != MOOD_OBSEQUIOUS || !cm_flagged())
				comm_talk_pct = 0;
			else if (mood == MOOD_OBSEQUIOUS && cm_flagged() && !comm_obsequious_stood_down) {
				comm_talk_pct = 100;
				comm_set_ended(0);
			}
		}
	} else {
		if (comm_alien_lines >= comm_alien_line_limit)
			comm_talk_pct = 0;
		else if (cm_flagged() || mood != MOOD_OBSEQUIOUS)
			comm_talk_pct = 70;
	}
	if (t >= 0)
		comm_talk_pct_calc(comm_talk_pct_numer[t], comm_talk_pct_denom[t]);
}
