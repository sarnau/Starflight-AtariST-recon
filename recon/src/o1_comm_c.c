/*
 * o1_comm_c.c - alien contact: officer announcements, behaviour timers and the per-frame update (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x8D68..0x9248.
 *
 *   O1:8D68  cm_announce  officer announcements (shields, weapons, ships ...) from the table at D:55DA  (comm_announce_alien_event)
 *   O1:8FA0  cm_timers    alien behaviour timers; opens the talk; hostility flags                       (comm_fn_8fa0_o1)
 *   O1:91F8  cm_watch     announce and react while an alien is around                                  (comm_fn_91f8_o1)
 *   O1:9214  cm_update    per-frame update (bsr.b to cm_watch proves the same file)                     (comm_update)
 */
#include "sf.h"
#include "comm.h"

extern WORD timer_fires();
extern BYTE comm_link_active(), enc_spawn_ships();
extern WORD cm_flagged(), cm_talkative(), cm_random_mood();
extern VOID cm_choose(), cm_speak(), cm_say(), cm_greet(), cm_regreet(), cm_react(), comm_start_patience_timer(), comm_schedule_next_line();
extern VOID scrcopy(), strcpy(), strcat(), tw_redraw_buffer();

extern BYTE comm_flagged_mood1_latch, comm_aliens_shielded, comm_aliens_armed, comm_alien_distress, comm_scan_announced, comm_awaiting_answer;
extern BYTE comm_alien_shields_raised, comm_alien_weapons_armed;		/* D:527A, D:527B */
extern WORD comm_alien_ships;			/* D:5274 */
extern WORD comm_asked_topic, comm_alien_line_limit, comm_time, comm_reply_deadline;
extern BYTE *comm_question_alt;
extern struct phrase *comm_last_spoken_alt;
extern BYTE cm_att_shown;		/* D:56C4 */
extern BYTE cm_ann_pre[], cm_ann_pre2[], cm_ann_post[];	/* D:56AF, D:56B9, D:56C2 */
extern BYTE *cm_ann_txt[];		/* D:55DA */

VOID cm_announce()
{
	WORD flag;
	WORD ev;
	BYTE buf[60];

	ev = 0;
	if ((comm_link_active() && cm_flagged() && mood == 1) || comm_flagged_mood1_latch)
		flag = 1;
	else
		flag = 0;
	if (comm_aliens_shielded && !comm_alien_shields_raised && mood != 2 && !flag && comm_race_id != 6) {
		comm_alien_shields_raised = -1;
		ev = 1;
	} else if (comm_alien_shields_raised && (mood == 2 || flag)) {
		comm_alien_shields_raised = 0;
		ev = 2;
	} else if (comm_aliens_armed && !comm_alien_weapons_armed && mood != 2 && mood != 4 && mood != 1 && !flag) {
		comm_alien_weapons_armed = -1;
		ev = 3;
	} else if (comm_alien_weapons_armed && (flag || mood == 2 || mood == 4)) {
		comm_alien_weapons_armed = 0;
		ev = 4;
	} else if ((!rand(1500) || comm_phrase_mask == 2) && comm_alien_ships > 0 && !comm_alien_distress && cm_talkative()
	    && comm_alien_ships < 3 && (mood == 16 || mood == 8) && !flag) {
		comm_alien_distress = -1;
		ev = 5;
	} else if (comm_alien_distress && !rand(50 / (comm_alien_ships * 2 + 1))) {
		if (enc_spawn_ships())
			ev = 6;
		comm_alien_distress = 0;
	} else if (comm_time < timer_fires(-1)) {
		if (cm_talkative() && !rand(100) && comm_alien_ships > 0 && !comm_scan_announced) {
			comm_scan_announced = -1;
			ev = 7;
		}
	} else if (!comm_flagged_mood1_latch && flag) {
		comm_flagged_mood1_latch = -1;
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

VOID cm_timers()
{
	WORD a, ev, b, c, d, e, v;

	ev = 0;
	if (rand(100) < comm_talk_pct && !rand(4))
		a = 1;
	else
		a = 0;
	a &= comm_alien->cr_first ? 1 : 0;
	a |= (mood == 1) ? 1 : 0;
	a &= (comm_alien_ships > 0) ? 1 : 0;
	b = (comm_time <= (v = timer_fires(-1)));
	if (!a)
		comm_time = max(timer_fires(-1) + 1, comm_time);
	c = (comm_reply_deadline < v);
	d = (comm_alien_lines >= comm_alien_line_limit);
	e = (comm_unanswered_calls < 3);
	if (!comm_link_active()) {
		if (b && a && !comm_flagged_mood1_latch && (mood != 1 || cm_flagged())) {
			if (comm_phase == 0)
				ev = 1;
			else if (comm_phase == 1)
				ev = 2;
			else if (comm_phase == 2 && c && e)
				ev = 1;
		}
	} else {
		if (b && !comm_asked_topic && a && !comm_awaiting_answer && !d) {
			comm_alien_lines++;
			if (cm_random_mood()) {
				cm_speak();
				scrcopy();
				if (cm_cur) {
					comm_start_patience_timer();
					comm_schedule_next_line();
					comm_awaiting_answer = 0;
				}
			} else {
				cm_speak();
				scrcopy();
				if (cm_cur) {
					comm_question_alt = (BYTE *) comm_last_spoken_alt;
					comm_start_patience_timer();
					comm_schedule_next_line();
					comm_awaiting_answer = -1;
					comm_unanswered_calls = 1;
				}
			}
		} else if (b) {
			if (comm_awaiting_answer && c && e) {
				cm_say(6);
				comm_start_patience_timer();
				comm_schedule_next_line();
				comm_unanswered_calls++;
			} else if (comm_asked_topic && !d) {
				cm_say(comm_asked_topic);
				comm_alien_lines++;
				comm_schedule_next_line();
				comm_asked_topic = 0;
			} else if (d && !comm_awaiting_answer) {
				cm_say(15);
				comm_set_ended(-1);
			}
		}
		if (!d && !comm_talk_pct)
			comm_set_ended(-1);
	}
	if (ev == 1)
		cm_greet();
	else if (ev == 2)
		cm_regreet();
}

VOID cm_watch()
{
	if (comm_alien_distress || comm_alien_ships) {
		cm_announce();
		cm_react();
	}
}

VOID cm_update()
{
	if (comm_alien_distress || comm_alien_ships) {
		cm_watch();
		cm_choose();
		cm_timers();
	}
	if (cm_att_shown != attitude)
		cm_att_shown = attitude;
	comm_alien_speaking = 0;
}
