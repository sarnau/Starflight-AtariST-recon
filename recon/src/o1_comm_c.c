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

extern WORD rnd();
extern WORD max16();
extern WORD game_01186();
extern BYTE cm_at_war(), cm_8934(), enc_spawn_ships();
extern WORD cm_flagged(), cm_talkative(), cm_random_mood();
extern VOID cm_choose(), cm_speak(), cm_say(), cm_greet(), cm_regreet(), cm_react(), cm_891a(), cm_88de();
extern VOID f0709c(), scrcopy(), strcpy(), strcat(), msg_printf(), game_01b38();

extern BYTE cm_d3fb, cm_d3fc, comm_flag_d3fe, comm_flag_d3fd, cm_d3f8, cm_d3f9, comm_flag_d3fa;
extern BYTE cm_ann_a, cm_ann_b;		/* D:527A, D:527B */
extern WORD cm_ships;			/* D:5274 */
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
	if ((cm_at_war() && cm_flagged() && cm_mood == 1) || cm_d3fb)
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
	} else if ((!rnd(1500) || cm_d3ac == 2) && cm_ships > 0 && !cm_d3f8 && cm_talkative()
	    && cm_ships < 3 && (cm_mood == 16 || cm_mood == 8) && !flag) {
		cm_d3f8 = -1;
		ev = 5;
	} else if (cm_d3f8 && !rnd(50 / (cm_ships * 2 + 1))) {
		if (enc_spawn_ships())
			ev = 6;
		cm_d3f8 = 0;
	} else if (comm_time < game_01186(-1)) {
		if (cm_talkative() && !rnd(100) && cm_ships > 0 && !cm_d3f9) {
			cm_d3f9 = -1;
			ev = 7;
		}
	} else if (!cm_d3fb && flag) {
		cm_d3fb = -1;
		f0709c(0);
	}
	if (ev) {
		strcpy(buf, cm_ann_pre);
		if (ev <= 4)
			strcat(buf, cm_ann_pre2);
		ev--;
		strcat(buf, cm_ann_txt[ev]);
		strcat(buf, cm_ann_post);
		msg_printf(buf);
		game_01b38();
	}
}

VOID cm_timers()
{
	WORD a, ev, b, c, d, e, v;

	ev = 0;
	if (rnd(100) < cm_pct && !rnd(4))
		a = 1;
	else
		a = 0;
	a &= cm_alien->al_link ? 1 : 0;
	a |= (cm_mood == 1) ? 1 : 0;
	a &= (cm_ships > 0) ? 1 : 0;
	b = (comm_time <= (v = game_01186(-1)));
	if (!a)
		comm_time = max16(game_01186(-1) + 1, comm_time);
	c = (comm_c368 < v);
	d = (cm_greets >= cm_d3a8);
	e = (cm_contacts < 3);
	if (!cm_at_war()) {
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
					cm_891a();
					cm_88de();
					comm_flag_d3fa = 0;
				}
			} else {
				cm_speak();
				scrcopy();
				if (cm_cur) {
					cm_d414 = cm_9fb4;
					cm_891a();
					cm_88de();
					comm_flag_d3fa = -1;
					cm_contacts = 1;
				}
			}
		} else if (b) {
			if (comm_flag_d3fa && c && e) {
				cm_say(6);
				cm_891a();
				cm_88de();
				cm_contacts++;
			} else if (cm_d3a4 && !d) {
				cm_say(cm_d3a4);
				cm_greets++;
				cm_88de();
				cm_d3a4 = 0;
			} else if (d && !comm_flag_d3fa) {
				cm_say(15);
				f0709c(-1);
			}
		}
		if (!d && !cm_pct)
			f0709c(-1);
	}
	if (ev == 1)
		cm_greet();
	else if (ev == 2)
		cm_regreet();
}

VOID cm_watch()
{
	if (cm_d3f8 || cm_ships) {
		cm_announce();
		cm_react();
	}
}

VOID cm_update()
{
	if (cm_d3f8 || cm_ships) {
		cm_watch();
		cm_choose();
		cm_timers();
	}
	if (cm_att_shown != cm_attitude)
		cm_att_shown = cm_attitude;
	cm_d3fc = 0;
}
