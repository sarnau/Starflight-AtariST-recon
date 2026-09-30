/*
 * o1_comm_update.c - alien contact: officer announcements, the alien's turn to speak and the per-frame update
 * (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x8D68..0x9248.
 *
 *   O1:8D68  cm_announce  officer announcements (shields, weapons, ships ...) from the table at cm_ann_txt (D:55DA)
 *   O1:8FA0  cm_alien_turn    the alien's turn: greet, answer the hail, remark / question, re-ask, answer, sign off
 *   O1:91F8  cm_watch     announce and react while an alien is around
 *   O1:9214  cm_update    per-frame update (bsr.b to cm_watch proves the same file)
 */
#include "sf.h"
#include "comm.h"
#include "gfx.h"
#include "gs.h"
#include "sys.h"
#include "txt.h"
#include "race.h"
#include "enc.h"

VOID cm_announce()
{
	WORD flag;
	WORD ev;
	BYTE buf[60];

	ev = 0;
	if ((comm_link_active() && cm_flagged() && mood == MOOD_OBSEQUIOUS) || comm_flags.obsequious_stood_down)
		flag = 1;
	else
		flag = 0;
	if (comm_flags.aliens_shielded && !comm_alien_shields_raised && mood != MOOD_FRIENDLY && !flag
	    && comm_race_id != COMM_SPEMIN) {
		comm_alien_shields_raised = -1;
		ev = 1;
	} else if (comm_alien_shields_raised && (mood == MOOD_FRIENDLY || flag)) {
		comm_alien_shields_raised = 0;
		ev = 2;
	} else if (comm_flags.aliens_armed && !comm_alien_weapons_armed && mood != MOOD_FRIENDLY && mood != MOOD_NEUTRAL
	    && mood != MOOD_OBSEQUIOUS && !flag) {
		comm_alien_weapons_armed = -1;
		ev = 3;
	} else if (comm_alien_weapons_armed && (flag || mood == MOOD_FRIENDLY || mood == MOOD_NEUTRAL)) {
		comm_alien_weapons_armed = 0;
		ev = 4;
	} else if ((!rand(1500) || comm_phrase_mask == PM_SPECIAL) && comm_alien_ships > 0 && !comm_flags.alien_distress
	    && cm_fleet_race()
	    && comm_alien_ships < 3 && (mood == MOOD_ATTACK || mood == MOOD_HOSTILE) && !flag) {
		comm_flags.alien_distress = -1;
		ev = 5;
	} else if (comm_flags.alien_distress && !rand(50 / (comm_alien_ships * 2 + 1))) {
		if (enc_spawn_reinforcements())
			ev = 6;
		comm_flags.alien_distress = 0;
	} else if (comm_time < timer_fires(TIMER_A)) {
		if (cm_fleet_race() && !rand(100) && comm_alien_ships > 0 && !comm_flags.scan_announced) {
			comm_flags.scan_announced = -1;
			ev = 7;
		}
	} else if (!comm_flags.obsequious_stood_down && flag) {
		comm_flags.obsequious_stood_down = -1;
		comm_set_ended(0);
	}
	if (ev) {
		strcpy(buf, cm_ann_pre);
		if (ev <= 4)
			strcat(buf, cm_ann_pre2);
		ev--;
		strcat(buf, cm_ann_txt[ev]);
		strcat(buf, cm_ann_post);
		tw_printf(buf);
		tw_redraw_buffer();
	}
}

/* what cm_alien_turn does at its end */
#define TURN_NONE		0
#define TURN_GREET		1	/* cm_greet */
#define TURN_ANSWER_HAIL	2	/* cm_answer_hail */

VOID cm_alien_turn()
{
	WORD wants_to_talk, turn, line_due, reply_overdue, said_enough, may_call_again, now;

	turn = TURN_NONE;
	if (rand(100) < comm_talk_pct && !rand(4))
		wants_to_talk = 1;
	else
		wants_to_talk = 0;
	wants_to_talk &= comm_alien->cr_first ? 1 : 0;
	wants_to_talk |= (mood == MOOD_OBSEQUIOUS) ? 1 : 0;
	wants_to_talk &= (comm_alien_ships > 0) ? 1 : 0;
	line_due = (comm_time <= (now = timer_fires(TIMER_A)));
	if (!wants_to_talk)
		comm_time = max(timer_fires(TIMER_A) + 1, comm_time);
	reply_overdue = (comm_reply_deadline < now);
	said_enough = (comm_alien_lines >= comm_alien_line_limit);
	may_call_again = (comm_unanswered_calls < 3);
	if (!comm_link_active()) {
		if (line_due && wants_to_talk && !comm_flags.obsequious_stood_down && (mood != MOOD_OBSEQUIOUS || cm_flagged())) {
			if (comm_phase == PH_NONE)
				turn = TURN_GREET;
			else if (comm_phase == PH_HAILED)
				turn = TURN_ANSWER_HAIL;
			else if (comm_phase == PH_CONTACT && reply_overdue && may_call_again)
				turn = TURN_GREET;
		}
	} else {
		if (line_due && !comm_asked_topic && wants_to_talk && !comm_flags.awaiting_answer && !said_enough) {
			comm_alien_lines++;
			if (cm_pick_remark_or_question()) {
				cm_speak();
				scrcopy();
				if (cm_cur) {
					comm_start_patience_timer();
					comm_schedule_next_line();
					comm_flags.awaiting_answer = 0;
				}
			} else {
				cm_speak();
				scrcopy();
				if (cm_cur) {
					comm_question_alt = (BYTE *) comm_last_spoken_alt;
					comm_start_patience_timer();
					comm_schedule_next_line();
					comm_flags.awaiting_answer = -1;
					comm_unanswered_calls = 1;
				}
			}
		} else if (line_due) {
			if (comm_flags.awaiting_answer && reply_overdue && may_call_again) {
				cm_say(SUBJ_REPEAT);
				comm_start_patience_timer();
				comm_schedule_next_line();
				comm_unanswered_calls++;
			} else if (comm_asked_topic && !said_enough) {
				cm_say(comm_asked_topic);
				comm_alien_lines++;
				comm_schedule_next_line();
				comm_asked_topic = 0;
			} else if (said_enough && !comm_flags.awaiting_answer) {
				cm_say(SUBJ_SIGN_OFF);
				comm_set_ended(-1);
			}
		}
		if (!said_enough && !comm_talk_pct)
			comm_set_ended(-1);
	}
	if (turn == TURN_GREET)
		cm_greet();
	else if (turn == TURN_ANSWER_HAIL)
		cm_answer_hail();
}

VOID cm_watch()
{
	if (comm_flags.alien_distress || comm_alien_ships) {
		cm_announce();
		cm_react();
	}
}

VOID cm_update()
{
	if (comm_flags.alien_distress || comm_alien_ships) {
		cm_watch();
		cm_set_talk_pct();
		cm_alien_turn();
	}
	if (cm_att_shown != attitude)
		cm_att_shown = attitude;
	comm_flags.alien_speaking = 0;
}
