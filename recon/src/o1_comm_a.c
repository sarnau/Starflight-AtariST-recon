/*
 * o1_comm_a.c - alien contact: greeting, mood roll and attitude penalties (Starflight overlay O1, code of hunk 4).
 *
 * Original: O01.OVL O1:0x8998..0x8B3E.  Names from the strings/roles (Ghidra names in brackets).
 *
 *   O1:8998  cm_say        select the topic, pick a phrase and speak it       (comm_alien_say_o1_8998)
 *   O1:89B6  cm_pct_calc   cm_pct = alien strength * a / b                     (comm_fn_89b6_o1)
 *   O1:89DC  cm_greet      alien opens the conversation                        (comm_alien_greets)
 *   O1:8A66  cm_regreet    repeat greeting (topic 2)                           (comm_fn_8a66_o1)
 *   O1:8A86  cm_talkative  race is one of 1,2,3,6,7,8,9,20                     (comm_fn_8a86_o1)
 *   O1:8AD4  cm_random_mood mood 13 or 14 (30% / 70%) and pick a phrase         (comm_fn_8ad4_o1)
 *   O1:8B1E  cm_flagged    phase 1 and the alien has record byte 5             (comm_fn_8b1e_o1)
 */
#include "sf.h"
#include "w16_comm.h"

extern WORD rnd();
extern VOID cm_reset(), cm_start(), cm_mood_set(), cm_pick_phrase(), cm_speak(), scrcopy();
extern VOID f0709c(), f0be5c(), f0be18(), f07330(), f07128(), cm_88de(), cm_891a();
extern BYTE game_08888();

extern UBYTE comm_hp;	/* D:A1DB communications component hit points */
extern BYTE comm_off;	/* D:BC30 communications disabled */
extern BYTE str_1d78[];
extern VOID f01cac();

VOID cm_say(topic)
WORD topic;
{
	cm_topic = topic;
	f07128();
	cm_pick_phrase();
	cm_speak();
	scrcopy();
}

VOID cm_pct_calc(a, b)
UWORD a, b;
{
	f07128();
	cm_pct = cm_alien->al_str * a / b;
}

VOID cm_greet()
{
	if (!comm_hp || comm_off)
		return;
	f0709c(0);
	f01cac();
	cm_say(1);
	cm_contacts++;
	cm_891a();
	cm_88de();
	if (cm_phase != 1)
		cm_phase = 2;
	f0be5c(str_1d78, 0, 1, 0);
	if (game_08888() == 4)
		f0be18(4);
	if (cm_contacts >= 2 && cm_contacts <= 4)
		f07330(cm_contacts * cm_contacts);
}

VOID cm_regreet()
{
	f0709c(0);
	cm_say(2);
	cm_greets++;
	cm_88de();
}

WORD cm_talkative()
{
	return (cm_race == 1 || cm_race == 2 || cm_race == 3 || cm_race == 6 ||
	    cm_race == 7 || cm_race == 8 || cm_race == 9 || cm_race == 20);
}

WORD cm_random_mood()
{
	WORD p;

	p = (cm_race == 3) ? 70 : 30;
	cm_topic = (rnd(100) < p) ? 14 : 13;
	f07128();
	cm_pick_phrase();
	return (cm_subject != 14);
}

WORD cm_flagged()
{
	return (cm_d3ac == 1 && cm_alien->al_flag) ? 1 : 0;
}
