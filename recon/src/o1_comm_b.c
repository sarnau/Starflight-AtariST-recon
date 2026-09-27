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
#include "w16_comm.h"

extern BYTE comm_fn_70b8_o1(), comm_get_ended();
extern BYTE comm_fn_8934_o1();
extern WORD cm_flagged();
extern VOID comm_change_attitude(), cm_pct_calc(), enc_fn_46b0_o1(), comm_set_ended();

extern BYTE cm_shield_warned;	/* D:D418 */
extern BYTE cm_weapon_warned;	/* D:D419 */
extern BYTE shields_up;	/* D:AD21 */
extern BYTE weapons_armed;	/* D:AD20 */
extern WORD player_mood;		/* D:5270 */
extern WORD cm_seen_b;		/* D:5272 */
extern WORD player_word;
extern WORD cm_d3a4;
extern WORD comm_d3a6;
extern WORD cm_d3a8;
extern BYTE cm_d3f6, cm_d3f7, cm_d3fb;
extern BYTE flag;
extern WORD cm_tbl_a[], cm_tbl_b[];	/* D:55BA, D:55CA */

VOID cm_react()
{
	if (!cm_shield_warned && shields_up) {
		comm_change_attitude(5);
		cm_shield_warned = -1;
	}
	if (!cm_weapon_warned && weapons_armed) {
		comm_change_attitude(10);
		cm_weapon_warned = -1;
	} else if (cm_phase == 1 && !(player_mood & cm_seen_b) && player_mood) {
		comm_change_attitude(comm_fn_8934_o1());
		cm_seen_b |= player_mood;
	} else if (player_word == 13) {
		comm_change_attitude(comm_fn_8934_o1() / (BYTE) comm_d3a6);
		player_word = 0;
	} else if (cm_d3a4 && cm_d3f6 == -1) {
		comm_change_attitude(comm_fn_8934_o1() / comm_d3a6 / 2);
		cm_d3f6 = 0;
	} else if (cm_d3f7) {
		comm_change_attitude(comm_fn_8934_o1());
		cm_d3f7 = 0;
	} else if (flag && cm_mood != 16 && cm_attitude != 100) {
		enc_fn_46b0_o1();
		comm_change_attitude(100);
	}
}

VOID cm_choose()
{
	WORD t;

	t = -1;
	if (!comm_fn_70b8_o1()) {
		if (!comm_get_ended()) {
			switch (cm_mood) {
			case 2:
				t = (cm_phase == 1) ? 0 : 1;
				break;
			case 4:
				t = (cm_phase == 1) ? 2 : 3;
				break;
			case 8:
				t = (cm_phase == 1) ? 4 : 5;
				break;
			case 16:
				cm_pct = 0;
				break;
			case 1:
				t = (cm_phase == 1) ? 6 : 7;
				break;
			}
		} else {
			if (cm_mood != 1 || !cm_flagged())
				cm_pct = 0;
			else if (cm_mood == 1 && cm_flagged() && !cm_d3fb) {
				cm_pct = 100;
				comm_set_ended(0);
			}
		}
	} else {
		if (cm_greets >= cm_d3a8)
			cm_pct = 0;
		else if (cm_flagged() || cm_mood != 1)
			cm_pct = 70;
	}
	if (t >= 0)
		cm_pct_calc(cm_tbl_a[t], cm_tbl_b[t]);
}
