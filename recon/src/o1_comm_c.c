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
#include "w16_comm.h"

extern WORD rand();
extern WORD max();
extern WORD timer_fires();
extern BYTE comm_fn_70b8_o1(), cm_8934(), enc_spawn_ships();
extern WORD cm_flagged(), cm_talkative(), cm_random_mood();
extern VOID cm_choose(), cm_speak(), cm_say(), cm_greet(), cm_regreet(), cm_react(), comm_fn_891a_o1(), comm_fn_88de_o1();
extern VOID comm_set_ended(), scrcopy(), strcpy(), strcat(), tw_printf(), tw_redraw_buffer();

extern BYTE cm_d3fb, cm_d3fc, comm_flag_d3fe, comm_flag_d3fd, cm_d3f8, cm_d3f9, comm_flag_d3fa;
extern BYTE cm_ann_a, cm_ann_b;		/* D:527A, D:527B */
extern WORD comm_d5274;			/* D:5274 */
extern WORD cm_d3ac, cm_d3a4, cm_d3a8, comm_time, comm_c368;
extern LONG cm_d414, cm_9fb4;
extern BYTE cm_att_shown;		/* D:56C4 */
extern BYTE cm_ann_pre[], cm_ann_pre2[], cm_ann_post[];	/* D:56AF, D:56B9, D:56C2 */
extern BYTE *cm_ann_txt[];		/* D:55DA */

VOID cm_announce()
{
	WORD flag;
	WORD ev;
	BYTE buf[60];

	ev = 0;
	if ((comm_fn_70b8_o1() && cm_flagged() && cm_mood == 1) || cm_d3fb)
		flag = 1;
	else
		flag = 0;
	if (comm_flag_d3fe && !cm_ann_a && cm_mood != 2 && !flag && cm_race != 6) {
		cm_ann_a = -1;
		ev = 1;
	} else if (cm_ann_a && (cm_mood == 2 || flag)) {
		cm_ann_a = 0;
		ev = 2;
	} else if (comm_flag_d3fd && !cm_ann_b && cm_mood != 2 && cm_mood != 4 && cm_mood != 1 && !flag) {
		cm_ann_b = -1;
		ev = 3;
	} else if (cm_ann_b && (flag || cm_mood == 2 || cm_mood == 4)) {
		cm_ann_b = 0;
		ev = 4;
	} else if ((!rand(1500) || cm_d3ac == 2) && comm_d5274 > 0 && !cm_d3f8 && cm_talkative()
	    && comm_d5274 < 3 && (cm_mood == 16 || cm_mood == 8) && !flag) {
		cm_d3f8 = -1;
		ev = 5;
	} else if (cm_d3f8 && !rand(50 / (comm_d5274 * 2 + 1))) {
		if (enc_spawn_ships())
			ev = 6;
		cm_d3f8 = 0;
	} else if (comm_time < timer_fires(-1)) {
		if (cm_talkative() && !rand(100) && comm_d5274 > 0 && !cm_d3f9) {
			cm_d3f9 = -1;
			ev = 7;
		}
	} else if (!cm_d3fb && flag) {
		cm_d3fb = -1;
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
	if (rand(100) < cm_pct && !rand(4))
		a = 1;
	else
		a = 0;
	a &= cm_alien->al_link ? 1 : 0;
	a |= (cm_mood == 1) ? 1 : 0;
	a &= (comm_d5274 > 0) ? 1 : 0;
	b = (comm_time <= (v = timer_fires(-1)));
	if (!a)
		comm_time = max(timer_fires(-1) + 1, comm_time);
	c = (comm_c368 < v);
	d = (cm_greets >= cm_d3a8);
	e = (cm_contacts < 3);
	if (!comm_fn_70b8_o1()) {
		if (b && a && !cm_d3fb && (cm_mood != 1 || cm_flagged())) {
			if (cm_phase == 0)
				ev = 1;
			else if (cm_phase == 1)
				ev = 2;
			else if (cm_phase == 2 && c && e)
				ev = 1;
		}
	} else {
		if (b && !cm_d3a4 && a && !comm_flag_d3fa && !d) {
			cm_greets++;
			if (cm_random_mood()) {
				cm_speak();
				scrcopy();
				if (cm_cur) {
					comm_fn_891a_o1();
					comm_fn_88de_o1();
					comm_flag_d3fa = 0;
				}
			} else {
				cm_speak();
				scrcopy();
				if (cm_cur) {
					cm_d414 = cm_9fb4;
					comm_fn_891a_o1();
					comm_fn_88de_o1();
					comm_flag_d3fa = -1;
					cm_contacts = 1;
				}
			}
		} else if (b) {
			if (comm_flag_d3fa && c && e) {
				cm_say(6);
				comm_fn_891a_o1();
				comm_fn_88de_o1();
				cm_contacts++;
			} else if (cm_d3a4 && !d) {
				cm_say(cm_d3a4);
				cm_greets++;
				comm_fn_88de_o1();
				cm_d3a4 = 0;
			} else if (d && !comm_flag_d3fa) {
				cm_say(15);
				comm_set_ended(-1);
			}
		}
		if (!d && !cm_pct)
			comm_set_ended(-1);
	}
	if (ev == 1)
		cm_greet();
	else if (ev == 2)
		cm_regreet();
}

VOID cm_watch()
{
	if (cm_d3f8 || comm_d5274) {
		cm_announce();
		cm_react();
	}
}

VOID cm_update()
{
	if (cm_d3f8 || comm_d5274) {
		cm_watch();
		cm_choose();
		cm_timers();
	}
	if (cm_att_shown != cm_attitude)
		cm_att_shown = cm_attitude;
	cm_d3fc = 0;
}
