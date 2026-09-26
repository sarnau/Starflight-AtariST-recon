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

extern BYTE cm_at_war(), cm_is_friend();
extern BYTE cm_8934();
extern WORD cm_flagged();
extern VOID cm_penalty(), cm_pct_calc(), cm_46b0(), f0709c();

extern BYTE cm_shield_warned;	/* D:D418 */
extern BYTE cm_weapon_warned;	/* D:D419 */
extern BYTE ship_shields_up;	/* D:AD21 */
extern BYTE ship_weapons_armed;	/* D:AD20 */
extern WORD cm_seen_a;		/* D:5270 */
extern WORD cm_seen_b;		/* D:5272 */
extern WORD cm_d3a0;
extern WORD cm_d3a4;
extern WORD cm_d3a6;
extern WORD cm_d3a8;
extern BYTE cm_d3f6, cm_d3f7, cm_d3fb;
extern BYTE cm_d527c;
extern WORD cm_tbl_a[], cm_tbl_b[];	/* D:55BA, D:55CA */

VOID cm_react()
{
	if (!cm_shield_warned && ship_shields_up) {
		cm_penalty(5);
		cm_shield_warned = -1;
	}
	if (!cm_weapon_warned && ship_weapons_armed) {
		cm_penalty(10);
		cm_weapon_warned = -1;
	} else if (cm_phase == 1 && !(cm_seen_a & cm_seen_b) && cm_seen_a) {
		cm_penalty(cm_8934());
		cm_seen_b |= cm_seen_a;
	} else if (cm_d3a0 == 13) {
		cm_penalty(cm_8934() / (BYTE) cm_d3a6);
		cm_d3a0 = 0;
	} else if (cm_d3a4 && cm_d3f6 == -1) {
		cm_penalty(cm_8934() / cm_d3a6 / 2);
		cm_d3f6 = 0;
	} else if (cm_d3f7) {
		cm_penalty(cm_8934());
		cm_d3f7 = 0;
	} else if (cm_d527c && cm_mood != 16 && cm_attitude != 100) {
		cm_46b0();
		cm_penalty(100);
	}
}

VOID cm_choose()
{
	WORD t;

	t = -1;
	if (!cm_at_war()) {
		if (!cm_is_friend()) {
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
				f0709c(0);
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
