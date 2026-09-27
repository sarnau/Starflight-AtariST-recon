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

extern WORD rand();
extern VOID cm_reset(), cm_start(), cm_mood_set(), cm_pick_phrase(), cm_speak(), scrcopy();
extern VOID comm_set_ended(), bridge_menu_item_pair(), bridge_set_menu(), comm_change_attitude(), comm_select_alien_side(), comm_fn_88de_o1(), comm_fn_891a_o1();
extern BYTE bridge_get_menu_id();

extern UBYTE comm_hp;	/* D:A1DB communications component hit points */
extern BYTE comm_off;	/* D:BC30 communications disabled */
extern BYTE menu_comm[];
extern VOID tw_clear();

VOID cm_say(topic)
WORD topic;
{
	alien_word = topic;
	comm_select_alien_side();
	cm_pick_phrase();
	cm_speak();
	scrcopy();
}

VOID cm_pct_calc(a, b)
UWORD a, b;
{
	comm_select_alien_side();
	cm_pct = comm_alien->cr_str * a / b;
}

VOID cm_greet()
{
	if (!comm_hp || comm_off)
		return;
	comm_set_ended(0);
	tw_clear();
	cm_say(1);
	comm_c364++;
	comm_fn_891a_o1();
	comm_fn_88de_o1();
	if (comm_phase != 1)
		comm_phase = 2;
	bridge_menu_item_pair(menu_comm, 0, 1, 0);
	if (bridge_get_menu_id() == 4)
		bridge_set_menu(4);
	if (comm_c364 >= 2 && comm_c364 <= 4)
		comm_change_attitude(comm_c364 * comm_c364);
}

VOID cm_regreet()
{
	comm_set_ended(0);
	cm_say(2);
	comm_c362++;
	comm_fn_88de_o1();
}

WORD cm_talkative()
{
	return (comm_c366 == 1 || comm_c366 == 2 || comm_c366 == 3 || comm_c366 == 6 ||
	    comm_c366 == 7 || comm_c366 == 8 || comm_c366 == 9 || comm_c366 == 20);
}

WORD cm_random_mood()
{
	WORD p;

	p = (comm_c366 == 3) ? 70 : 30;
	alien_word = (rand(100) < p) ? 14 : 13;
	comm_select_alien_side();
	cm_pick_phrase();
	return (cm_subject != 14);
}

WORD cm_flagged()
{
	return (cm_d3ac == 1 && comm_alien->cr_flag) ? 1 : 0;
}
