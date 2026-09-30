/*
 * o1_comm_greet.c - alien contact: greeting, mood roll and attitude penalties (Starflight overlay O1, code of hunk 4).
 *
 * Original: O01.OVL O1:0x8998..0x8B3E.  Names from the strings/roles.
 *
 *   O1:8998  cm_say        select the topic, pick a phrase and speak it
 *   O1:89B6  comm_talk_pct_calc   comm_talk_pct = the base chance (cr_str) * a / b
 *   O1:89DC  cm_greet      alien opens the conversation
 *   O1:8A66  cm_answer_hail    the alien answers the player's hail (subject 2)
 *   O1:8A86  cm_fleet_race  race is one of 1,2,3,6,7,8,9,20
 *   O1:8AD4  cm_pick_remark_or_question a question (subject 14: 70% Mechan, else 30%) or a remark (13); 1: a remark
 *   O1:8B1E  cm_flagged    a normal encounter (comm_phrase_mask 1) and the race's cr_flag
 */
#include "sf.h"
#include "comm.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "race.h"
#include "bridge.h"			/* struct menu (menu_comm) */

VOID cm_say(topic)
WORD topic;
{
	alien_word = topic;
	comm_select_alien_side();
	cm_pick_phrase();
	cm_speak();
	scrcopy();
}

VOID comm_talk_pct_calc(numer, denom)
UWORD numer, denom;
{
	comm_select_alien_side();
	comm_talk_pct = comm_alien->cr_str * numer / denom;
}

VOID cm_greet()
{
	if (!gs.comm_cond || gs.comm_off)
		return;
	comm_set_ended(0);
	tw_clear();
	cm_say(SUBJ_GREETING);
	comm_unanswered_calls++;
	comm_start_patience_timer();
	comm_schedule_next_line();
	if (comm_phase != PH_HAILED)
		comm_phase = PH_CONTACT;
	bridge_menu_item_pair(&menu_comm, 0, 1, 0);
	if (bridge_get_menu_id() == MENU_COMM)
		bridge_set_menu(MENU_COMM);
	if (comm_unanswered_calls >= 2 && comm_unanswered_calls <= 4)
		comm_change_attitude(comm_unanswered_calls * comm_unanswered_calls);
}

VOID cm_answer_hail()
{
	comm_set_ended(0);
	cm_say(SUBJ_HAIL_ANSWER);
	comm_alien_lines++;
	comm_schedule_next_line();
}

WORD cm_fleet_race()
{
	return (comm_race_id == COMM_ELOWAN || comm_race_id == COMM_GAZURTOI || comm_race_id == COMM_MECHAN
	    || comm_race_id == COMM_SPEMIN ||
	    comm_race_id == COMM_THRYNN || comm_race_id == COMM_VELOXI || comm_race_id == COMM_UHLEK
	    || comm_race_id == COMM_POLICE);
}

WORD cm_pick_remark_or_question()
{
	WORD p;

	p = (comm_race_id == COMM_MECHAN) ? 70 : 30;
	alien_word = (rand(100) < p) ? 14 : 13;
	comm_select_alien_side();
	cm_pick_phrase();
	return (cm_subject != SUBJ_QUESTION);
}

WORD cm_flagged()
{
	return (comm_phrase_mask == PM_NORMAL && comm_alien->cr_flag) ? 1 : 0;
}
