/*
 * o1_comm.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o1_comm_state, o1_comm_mood, o1_comm_talk, o1_comm_poll,
 * o1_comm_load, o1_enc_vessels, o1_comm_init, o1_comm_finish.
 */
#include "comm.h"
#include "enc.h"
#include "gs.h"
#include "sys.h"
#include "gfx.h"
#include "planet.h"
#include "txt.h"
#include "cargo.h"
#include "dlgitem.h"
#include "race.h"
#include "items.h"
#include "bridge.h"			/* struct menu (menu_comm) */

#define DISTRESS_FEE_MIN 15000		/* the least a distress call's towing costs, MU */

/*
 * o1_comm_state: small state predicates of the communication screen and the speaker (side) switches.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7086..0x7172 (236 bytes).
 *
 *   7086  comm_ship_comm_ok        the ship's communications are not disabled
 *         testcomm                 the Amiga's "Test Comm?": every race's conversation loaded in turn (O1:7074 there)
 *   709C  comm_set_ended           conversation-ended flag
 *   70AA  comm_get_ended
 *   70B8  comm_link_active          a conversation is going on (state predicate), not ended
 *   70EA  comm_link_ended          same, but ended
 *   711C  comm_bridge_link_active          wrapper of 70B8 (bsr.b: same source file)
 *   7128  comm_select_alien_side   the alien is the speaker
 *   714E  comm_select_player_side  the player is the speaker
 */
BYTE comm_ship_comm_ok()
{
	return !gs.comm_off;
}

/* (o1_comm_talk's variables: defined before testcomm, whose strings follow them in the Amiga's data) */
/* D:5270 2 bytes */
WORD player_posture = MOOD_NONE;

/* D:5272 2 bytes */
WORD comm_postures_reacted = 0;

/* D:5274 2 bytes - the number of alien ships (for the conversation) */
WORD comm_alien_ships = 1;

/* D:5276 2 bytes - bit mask of the races in the crew (1 << CRACE_*); comm_msg.c reads its low byte */
WORD crew_races = 0;

/* D:5278 2 bytes - never referenced */
BYTE crew_races_spare[2] = { 0, 0 };

/* D:527A 1 byte */
BYTE comm_alien_shields_raised = 0;

/* D:527B 1 byte */
BYTE comm_alien_weapons_armed = 0;

/* D:527C 1 byte - set when the player fired */
BYTE comm_player_fired = 0;

/* D:527D 1 byte - set after a successful distress call */
BYTE comm_distress_rescued = 0;

/* D:527E 1 byte - alignment (without it comm_ended and vbuf sit one byte early, the ds 0 of mood_line_limits hiding the gap) */
BYTE comm_talk_pad = 0;

/* D:527F 1 byte - conversation is over */
BYTE comm_ended = 0;

/* D:5280 4 bytes - the vessel records read from vessels.dat (arena block 'iapwr') */
struct vessel *vbuf = 0;

/* D:5284 4 bytes - never referenced */
BYTE vbuf_spare[4] = { 0, 0, 0, 0 };

#ifdef AMIGA
extern VOID comm_mem_init();			/* below */
extern BYTE comm_load_alien();

/* the Amiga's debug command: after a confirmation, load the conversation of every race in turn (the ST dropped it) */
VOID testcomm()
{
	BYTE race;

	if (!confirm("Test Comm?", 0))
		return;
	for (race = 1; race <= 15; race++) {
		comm_mem_init();
		comm_race_id = enc_race_comm_id(race);
		comm_load_alien();
		comm_reset_state();
		arena_reset(comm_arena_mark, "testcomm");
		comm_set_mem_active(0);
	}
}
#endif

VOID comm_set_ended(v)
BYTE v;
{
	comm_ended = v;
}

BYTE comm_get_ended()
{
	return comm_ended;
}

BYTE comm_link_active()
{
	return (comm_alien_lines || comm_phase == PH_CONTACT) && (comm_player_spoke || comm_phase == PH_HAILED) && !comm_ended;
}

BYTE comm_link_ended()
{
	return (comm_alien_lines || comm_phase == PH_CONTACT) && (comm_player_spoke || comm_phase == PH_HAILED) && comm_ended;
}

BYTE comm_bridge_link_active()
{
	return comm_link_active();
}

VOID comm_select_alien_side()
{
	cm_tab = comm_alien;
	cur_mood = mood;
	cm_subject = alien_word;
	comm_flags.alien_speaking = -1;
	cm_cur = alien_list;
}

VOID comm_select_player_side()
{
	cm_tab = player_rec;
	cur_mood = player_posture;
	cm_subject = player_word;
	comm_flags.alien_speaking = 0;
	cm_cur = player_list;
}

/*
 * o1_comm_mood: the alien's mood and attitude during a conversation.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7172..0x73A0 (558 bytes).
 *
 *   7172  comm_update_mood     derive the mood (1 / 2 / 4 / 8 / 0x10) from the attitude against the alien's three thresholds
 *                              and the balance of strengths; picks how many lines the alien says before it signs off
 *   7330  comm_change_attitude attitude += delta, clamped to 0..100, then the mood update
 */
#define LL_OBSEQUIOUS	0	/* mood_line_limits[]: the rows, each {min, max} */
#define LL_FRIENDLY	1
#define LL_NEUTRAL	2
#define LL_HOSTILE	3
#define NLINELIMITS	4
extern WORD mood_line_limits[][2];

VOID comm_update_mood()
{
	WORD base_level, outmatched, two_reached, mood_level;	/* thresholds reached; + 2 (obsequious) when the player
								   is far stronger */
	WORD *range;

	base_level = (attitude >= comm_alien->cr_mood[0]) + (attitude >= comm_alien->cr_mood[1]) + (attitude >= comm_alien->cr_mood[2]);
	if (player_str - alien_str > 5 && base_level == 3)
		outmatched = 1;
	else
		outmatched = 0;
	two_reached = base_level == 2;
	mood_level = ((player_str - alien_str > 15 && two_reached) || outmatched ? 2 : 0) + base_level;
	switch (mood_level) {
	case 0:
		mood = MOOD_FRIENDLY;
		range = mood_line_limits[LL_FRIENDLY];
		hidecoords(0);
		break;
	case 1:
		mood = MOOD_NEUTRAL;
		range = mood_line_limits[LL_NEUTRAL];
		break;
	case 2:
		if (rand(100) < 3) {
			mood = MOOD_ATTACK;
			comm_player_spoke = 0;
			comm_unanswered_calls = 0;
			comm_alien_lines = 0;
			range = 0;
		} else {
			mood = MOOD_HOSTILE;
			range = mood_line_limits[LL_HOSTILE];
		}
		break;
	case 3:
		mood = MOOD_ATTACK;
		comm_player_spoke = 0;
		comm_unanswered_calls = 0;
		comm_alien_lines = 0;
		range = 0;
		comm_set_ended(-1);
		break;
	default:
		mood = MOOD_OBSEQUIOUS;
		range = mood_line_limits[LL_OBSEQUIOUS];
		hidecoords(0);
	}
	comm_alien_line_limit = range ? rand(range[1] - range[0]) + range[0] : 0;
	if (mood == MOOD_ATTACK)
		for (cur_alien = 1; cur_alien <= 15; cur_alien++)	/* the first 15 slots only, although nalien may
									   reach NSHIPSLOTS - 1 */
			enc_delay_next_action();
}

VOID comm_change_attitude(delta)
WORD delta;
{
	attitude = min(max(attitude + delta, 0), ATT_MAX);
	comm_update_mood();
	if (comm_race_id == COMM_MECHAN) {
		if (mood == MOOD_FRIENDLY) {
			attitude = 1;
			GSB(enc_get_race() + GS_ATTITUDE) = -47;	/* the saved offset, a signed byte */
			comm_time = timer_fires(TIMER_A);
			gs.mechan_pacified = -1;
		} else
			gs.mechan_pacified = 0;
	}
}

/*
 * o1_comm_talk: conversation menu results, the emergency distress call and the speaker headers.
 * Compiled with +S: the string constants go to the data segment (pea d(a4)); the module owns the data
 * D:5298..52D4 (speaker names, YES/NO, topic table) and the strings after them up to D:53B3.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x73A0..0x7806 (1126 bytes).
 *
 *   73A0  comm_print_speaker_header   'TRANSMITTING:' / 'RECEIVING:'
 *   73DA  comm_print_yes_no           the player's answer
 *   7402  comm_distress_fee           charge for the rescue (distance to the home star / 5 x the current Endurium
 *                                     price, at least 15000)
 *   7498  comm_player_topic           topic menu -> conversation subject
 *   74C2  comm_player_answer          YES (0) / NO (1) change the attitude by the alien's answer bytes; other: leave
 *   751C  comm_talk_menu_action             menu choice -> result code (MENU_TALK / MENU_POSTURE / MENU_TOPICS) and side switches
 *   75AC  comm_talk_menu_select             dispatch (comm_flags.awaiting_answer set: back to the player's side)
 *   75E2  comm_hail                   start contact
 *   763A  comm_send_hail
 *   766C  comm_starport_reachable             -1 while game_time or enddate is below 300, Arth's flare day (800 - 4 * 125):
 *                                             01-01-4621, OPTEXT 18-04-4620: "until the end of this year"
 *   768A  comm_at_home                at the starport
 *   76B0  comm_distress_call          Emergency Distress Call
 *   779E  comm_end
 *   77B6  comm_no_alien_contact
 *   77E4  comm_end_if_comm_off
 */
/* D:5288 16 bytes - the alien's lines before it signs off, min / max per mood (10 20 | 10 15 | 5 10 | 4 7) (initialised) */
WORD mood_line_limits[NLINELIMITS][2] = { { 10, 20 }, { 10, 15 }, { 5, 10 }, { 4, 7 } };

BYTE *speaker_name[] = { "TRANSMITTING", "RECEIVING" };

VOID comm_print_speaker_header(who)
BYTE who;
{
	tw_reset_line_count();
	setshow(-1);
	tw_printf("%s:\n", speaker_name[who]);
	ticwait(5);
}

BYTE *yesno_text[] = { "YES", "NO" };

VOID comm_print_yes_no(v)
WORD v;
{
	comm_print_speaker_header(SPK_PLAYER);
	tw_printf("%s.\n", yesno_text[v]);
}

VOID comm_distress_fee()
{
	WORD dist;
	LONG fee;

	dist = hyper_dist_from_home(gs.gal_y, gs.gal_x);
	fee = dist / 5;
	fee *= mineral_price(MIN_ENDURIUM, 0);
	if (fee < DISTRESS_FEE_MIN)
		fee = DISTRESS_FEE_MIN;
	game_state_set_long(GS_DEBT, fee);
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - fee);
	bank_log_transaction(TRT_OPERATIONS, -fee);
}

BYTE topic_result[] = { SUBJ_THEMSELVES, SUBJ_OTHER_RACES, SUBJ_OLD_EMPIRE, SUBJ_ANCIENTS, SUBJ_GENERAL };

VOID comm_player_topic(t)
WORD t;
{
	comm_flags.question_react = -1;
	comm_asked_topic = topic_result[t];
	player_word = SUBJ_QUESTION;
	comm_player_say();
}

VOID comm_player_answer(a)
WORD a;
{
	if (a == CMD_YES || a == CMD_NO) {
		comm_change_attitude(a == CMD_YES ? comm_question_alt[QALT_YES] : comm_question_alt[QALT_NO]);
		comm_print_yes_no(a);
	} else {
		comm_change_attitude((BYTE) mood * 2);
		comm_set_ended(-1);
	}
}

WORD comm_talk_menu_action(choice)
WORD choice;
{
	WORD r;

	r = MENU_TALK;
	switch (choice) {
	case CMD_STATEMENT:
		if (player_posture == MOOD_NONE)
			r = MENU_POSTURE;
		else {
			player_word = SUBJ_REMARK;
			comm_player_say();
			r = MENU_TALK;
		}
		break;
	case CMD_QUESTION:
#if SF_FIX_QUESTION_POSTURE
		if (player_posture == MOOD_NONE)	/* sf.h: as Statement */
#else
		if (cur_mood == MOOD_NONE)
#endif
			r = MENU_POSTURE;
		else
			r = MENU_TOPICS;
		break;
	case CMD_POSTURE:
		r = MENU_POSTURE;
		break;
	case CMD_TERMINATE:
		comm_set_ended(-1);
		comm_change_attitude((BYTE) mood * 2);
		r = MENU_CREW;
		break;
	}
	return r;
}

WORD comm_talk_menu_select(choice)
WORD choice;
{
	WORD r;

	if (comm_flags.awaiting_answer) {
		if (choice >= 0)
			tickbeep();
		comm_select_player_side();
		r = MENU_YESNO;
	} else
		r = comm_talk_menu_action(choice);
	return r;
}

WORD comm_hail()
{
	WORD r;

	r = -1;
	if (comm_ship_comm_ok()) {
		if (comm_phase == PH_CONTACT && enc_any_alien_alive())
			player_word = SUBJ_HAIL_ANSWER;
		else {
			tw_clear();
			comm_phase = PH_HAILED;
			player_word = SUBJ_GREETING;
			comm_update_mood();
		}
		r = MENU_POSTURE;
	} else
		comm_set_ended(-1);
	return r;
}

WORD comm_send_hail()
{
	WORD r;

	r = MENU_COMM;
	comm_player_say();
	if (comm_phase == PH_CONTACT) {
		comm_flags.response_react = -1;
		comm_unanswered_calls = 0;
		r = MENU_TALK;
	}
	comm_end_if_comm_off();
	return r;
}

BYTE comm_starport_reachable()
{
	if (gs.game_time < ARTH_FLARE_DAY || gs.enddate < ARTH_FLARE_DAY)
		return -1;
	return 0;
}

BYTE comm_at_home()
{
	if (gs.mode == GM_STARPORT || gs.sub == BM_HOME_ORBIT || gs.sub == BM_DOCKED)
		return -1;
	return 0;
}

WORD comm_distress_call()
{
	WORD r;

	r = -1;
	if (comm_at_home()) {
		tw_clear();
		tw_printf("We're already home!\n");
		tw_printf("Call Cancelled.\n");
	} else if (confirm("Confirm Transmission of Emergency Distress Call?")) {
		if (comm_starport_reachable()) {
			if ((gs.sub == BM_ENCOUNTER || gs.sub == BM_COMM) && comm_alien_ships > 0 && !comm_flags.alien_distress)
				tw_printf("Transmission is being jammed!\n");
			else {
				tw_printf("Initiating Cryogenic Stasis\n");
				comm_distress_fee();
				ticwait(25);
				if (gs.sub == BM_ENCOUNTER || gs.sub == BM_COMM)
					enc_end();
				tw_printf("Retrieval complete, crew revived.\n");
				if (!gs.dock && gs.game_time >= 1)
					gs.dock = -1;
				comm_set_ended(-1);
				comm_distress_rescued = -1;
				gs.in_nebula = 0;
				r = MENU_CREW;
			}
		} else
			tw_printf("There is no response.\n");
	} else {
		tw_clear();
		tw_printf("Call Cancelled.\n");
	}
	return r;
}

WORD comm_end()
{
	comm_set_ended(-1);
	tw_redraw_buffer();
	return MENU_CREW;
}

BYTE comm_no_alien_contact()
{
	BYTE r;

	if (!comm_alien_ships) {
		comm_alien_lines = 0;
		comm_phase = PH_NONE;
	}
	r = comm_phase != PH_CONTACT;
	return r;
}

VOID comm_end_if_comm_off()
{
	if (comm_link_active() && !comm_ship_comm_ok())
		comm_set_ended(-1);
}

/*
 * o1_comm_poll: the communication state machine.  Compiled with +S (string constants in the data segment);
 * owns the data sub_mood (D:53B3, 3 bytes) and the strings after it.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7806..0x7AF6 (752 bytes).
 *
 *   7806  comm_poll   comm_poll(kclass, psub): kclass MENU_COMM hail / distress, MENU_TALK, MENU_POSTURE, MENU_TOPICS,
 *                     MENU_YESNO, sub-key
 *                     in *psub; returns a result code (8 talk, 9 hailed, 11 answer, 4 wait, -1 nothing)
 */

BYTE sub_mood[] = { MOOD_FRIENDLY, MOOD_HOSTILE, MOOD_OBSEQUIOUS };

WORD comm_poll(kclass, psub)
WORD kclass;
WORD *psub;
{
	WORD sub, r, unanswered0;

	sub = *psub;
	r = -1;
	if (comm_link_ended()) {
		*psub = -1;
		if (kclass && kclass != MENU_COMM)
			return MENU_CREW;
		return -1;
	}
	unanswered0 = comm_unanswered_calls;
	if (sub < 0 && !comm_awaiting_posture && comm_state != CS_WAIT) {
		cm_update();
		if (comm_get_ended()) {
			*psub = -1;
			if (comm_alien_lines) {
				tw_printf("Communications have been terminated.\n");
				return 0;
			}
			return -1;
		}
	}
	switch (kclass) {
	case MENU_COMM:
		switch (sub) {
		case CMD_HAIL:
			r = comm_hail();
			comm_just_hailed = r == MENU_POSTURE;
			break;
		case CMD_DISTRESS:
			r = comm_distress_call();
			break;
		case CMD_COMM_BRIDGE:
			r = MENU_CREW;
			break;
		case -1:
			break;
		default:
			Error("bad commkey in poll communication");
		}
		if (sub >= 0)
			comm_end_if_comm_off();
		else if (!unanswered0 && comm_unanswered_calls) {
			if (comm_link_active())
				r = MENU_TALK;
			else
				r = MENU_COMM;
			kclass = -1;
		} else if (comm_link_active()) {
			comm_end_if_comm_off();
			r = MENU_TALK;
		}
		break;
	case MENU_POSTURE:
		if (sub >= 0) {
			comm_awaiting_posture = 0;
			player_posture = sub_mood[sub];
			if (comm_just_hailed) {
				r = comm_send_hail();
				comm_just_hailed = 0;
			} else
				r = comm_link_active() ? MENU_TALK : MENU_COMM;
		}
		break;
	case MENU_TALK:
		if (sub < 0 && !comm_state) {
			comm_script_poll(sub);
			comm_flags.awaiting_answer = comm_state == CS_WAIT;
		}
		r = comm_talk_menu_select(sub);
		break;
	case MENU_TOPICS:
		if (comm_flags.awaiting_answer) {
			if (sub >= 0)
				tickbeep();
			comm_select_player_side();
			r = MENU_YESNO;
		} else if (sub >= 0) {
			comm_player_topic(sub);
			r = MENU_TALK;
		}
		break;
	case MENU_YESNO:
		if (sub >= 0) {
			if (comm_state == CS_WAIT) {
				comm_script_poll(sub);
				if (comm_state == CS_WAIT) {
					comm_flags.awaiting_answer = -1;
					r = MENU_YESNO;
					break;
				}
				r = MENU_TALK;
			} else {
				comm_player_answer(sub);
				r = MENU_TALK;
			}
			comm_unanswered_calls = 0;
			comm_flags.awaiting_answer = 0;
			comm_awaiting_posture = 0;
		} else if (comm_reply_deadline < timer_fires(TIMER_A) && comm_unanswered_calls >= 3) {
			comm_change_attitude((BYTE) mood * 2);
			comm_flags.awaiting_answer = 0;
			r = MENU_TALK;
			comm_awaiting_posture = 0;
		}
		break;
	default:
		if (comm_link_active())
			r = MENU_TALK;
	}
	if (comm_link_ended())
		r = comm_end();
	if (r == MENU_POSTURE)
		comm_awaiting_posture = -1;
	if (kclass == r)
		r = -1;
	*psub = -1;
	return r;
}

/*
 * o1_comm_load: set-up of the two sides of a conversation and the communications officer's skill.
 * Compiled with +S (string constants in the data segment).
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7AF6..0x7E4A (852 bytes).
 *
 *   7AF6  comm_load_alien     load the alien's phrase record (comm_load_phrases), initial mood and attitude; 0 on failure
 *   7C8C  comm_init_player    the player's side: names, the crew's races, the player's phrase record (originator 0x10)
 *   7D5E  comm_calc_translate_skill     the player's translation skill @D3B6 (garbles alien words) from the
 *                                       communications officer
 */

BYTE comm_load_alien()
{
	WORD x, seed, tmp;

	if (!(comm_alien = comm_load_phrases(comm_race_id, &commmem))) {
		Error("can't load alien stuff");
		return 0;
	}
	alien_list = comm_alien->cr_first;
	alien_word = 14;
	comm_time = timer_fires(TIMER_A);
	comm_set_ended(0);
	comm_unanswered_calls = 0;
	comm_alien_lines = 0;
	comm_talk_pct = comm_alien->cr_str;
	attitude = comm_alien->cr_attitude;
	tmp = GSB(enc_get_race() + GS_ATTITUDE);
	if (tmp & ATT_SIGN)		/* the saved offset is a signed byte */
		tmp -= 0x100;
	comm_change_attitude(tmp);
	if (cm_shields_noticed = gs.shields_up)
		comm_change_attitude(5);
	if (cm_weapons_noticed = gs.weapons_armed)
		comm_change_attitude(10);
	comm_update_mood();
	comm_select_alien_side();
	if (comm_alien->cr_first || comm_alien->cr_text) {
		comm_flags.alien_has_syllables = comm_alien->cr_text ? 1 : 0;
		if (comm_flags.alien_has_syllables) {
			seed = (WORD) (LONG) comm_desc;
			cm_babble(seed, comm_alien_ship_name, 2, COMM_NAME_LEN - 1);
			cm_babble(seed + 1, comm_alien_name, 2, COMM_NAME_LEN - 1);
		}
	} else
		comm_set_ended(-1);
	comm_alien_weapons_armed = (x = mood == MOOD_HOSTILE || mood == MOOD_ATTACK) && comm_flags.aliens_armed;
	comm_alien_shields_raised = (x || mood == MOOD_NEUTRAL) && comm_race_id != COMM_SPEMIN && comm_flags.aliens_shielded;
	return -1;
}

BYTE comm_init_player()
{
	WORD i;

	comm_officer_race = CRACE_HUMAN;
	crew_races = 0;
	comm_player_spoke = 0;
	comm_subjects_closed = comm_postures_reacted = comm_player_fired = 0;
	comm_asked_topic = 0;
	player_word = 0;
	comm_phase = PH_NONE;
	player_posture = MOOD_NONE;
	strcpy(comm_captain_name, game_state_ptr(gs.post_slot[POST_CAPTAIN] + CREW_NAME));
	for (i = 0; i < NPOSTS; i++)
		crew_races |= 1 << GSB(POST_CREW_AT(i + i) + CREW_RACE);
	strcpy(comm_ship_name, game_state_ptr(GS_SHIPNAME));
	if (!(player_rec = comm_load_phrases(COMM_OFFICER, &commmem))) {
		Error("initpcomm returning FALSE");
		return 0;
	}
	player_list = player_rec->cr_first;
	comm_awaiting_posture = 0;
	return -1;
}

VOID comm_calc_translate_skill()
{
	WORD r, b;

	comm_translate_skill = POST_SKILL(POST_COMM, CREW_COMMUNICATION);
	comm_officer_race = POST_SKILL(POST_COMM, CREW_RACE);
	switch (comm_race_id) {
	case COMM_VELOXI:
		r = CRACE_VELOX;
		break;
	case COMM_THRYNN:
		r = CRACE_THRYNN;
		break;
	case COMM_ELOWAN:
		r = CRACE_ELOWAN;
		break;
	default:
		r = -1;
	}
	/* +50 if any crew member is of the race, +50 more if the officer is (the manual says 25 / 50) */
	b = ((((1 << r) & crew_races) > 0) + (comm_officer_race == r)) * 50;
	b += (comm_race_id == COMM_SPEMIN && cargo_hold_amount(OBJ_ARTIFACT, ART_WHINING_ORB)) * SKILL_MAX;
	comm_translate_skill = min(SKILL_MAX, lib_isqrt_word(b + comm_translate_skill) * 167 / 10);
}

/*
 * o1_enc_vessels: load the alien ship types of the encounter race from vessels.dat.
 * Compiled with +S (string constants in the data segment).
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7E4A..0x812E (740 bytes).
 *
 *   7E4A  enc_read_vessel_records_cb  disk callback: read 22-byte records until the race matches, then the next two
 *   7EB4  enc_load_vessel_types       vessels.dat -> up to 4 ship types (vtypes[]) for the encounter race, creates the ships
 *                                     of the alien slots, sets comm_flags.aliens_shielded / aliens_armed and the alien
 *                                     strength alien_str (D:D382)
 */

WORD enc_read_vessel_records_cb(fh)
WORD fh;
{
	WORD i;

	i = 0;
	do {
		if (Fread(fh, vbuf, sizeof(struct vessel)) != sizeof(struct vessel))
			return 0;
	} while (enc_get_race() != vbuf->vs_race);
	i++;
	while (i <= RACE_VESSELS - 1) {
		Fread(fh, vbuf + i, sizeof(struct vessel));
		i++;
	}
	return -1;
}

VOID enc_load_vessel_types()
{
	WORD total;
	struct vessel *recs[RACE_VESSELS];
	WORD vsum, j;
	BYTE pick, i, count, flags[NVTYPES];

	count = 0;
	vbuf = arena_alloc(RACE_VESSELS * sizeof(struct vessel), "iapwr");
	fileproc(DISK_FLIGHT, "vessels.dat", FA_READ, enc_read_vessel_records_cb);
	for (i = 0; i < RACE_VESSELS; i++)
		recs[i] = 0;
	for (i = 0; i <= RACE_VESSELS - 1; i++)
		if (enc_get_race() == vbuf[i].vs_race)
			recs[vbuf[i].vs_type % RACE_VESSELS] = &vbuf[i];
	enc_get_flags(&flags[VT_SCOUT], &flags[VT_WARSHIP], &flags[VT_TRANSPORT], &flags[VT_OTHER]);
	for (i = 0; i <= VT_OTHER; i++)
		if (flags[i])
			count++;
	if (!count)
		Error("no ship types");
	for (i = 0; i <= VT_OTHER; i++)
		if (recs[i % RACE_VESSELS])
			vtypes[i] = *recs[i % RACE_VESSELS];
	for (j = 0, total = 0; j < nalien; j++) {
		pick = -1;
		do {
			pick = rand(NVTYPES);
		} while (!flags[pick]);
		pick = pick % RACE_VESSELS;
		enc_create_ship(j + 1, recs[pick], 0);
		comm_flags.aliens_shielded |= (BYTE) recs[pick]->vs_shield;
		vsum = recs[pick]->vs_laser + recs[pick]->vs_missile_class;
		comm_flags.aliens_armed |= vsum;
		total += recs[pick]->vs_str;
	}
	alien_str = total;
}

/*
 * o1_comm_init: start and reset of a communication session with an encounter's aliens.
 * Compiled with +S (string constants in the data segment); owns the data D:544F..5467 (race -> comm id table)
 * and the strings after it.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x812E..0x8408 (732 bytes).  bsr.b from comm_mem_init to comm_set_mem_active and from
 * comm_init_encounter to comm_reset_session prove one source file.
 *
 *   812E  comm_calc_player_strength     player_str (D:9FAA) = the player's strength: sum of the weapon/shield component
 *                                       levels, doubled in a normal encounter when the captain's five skills sum to >=
 *                                       1000
 *   81CE  comm_set_mem_active     set comm_mem_active (D:544F)
 *   81DC  comm_get_mem_active     read comm_mem_active (D:544F)
 *   81EA  comm_mem_init       allocate COMM_MEM_BYTES 'commmem' for the phrase data
 *   8210  enc_race_comm_id    encounter race -> comm originator id (table race_comm_tab, D:5458)
 *   822A  comm_reset_state    clear the comm state, redraw
 *   8262  comm_reset_session     same, and ended = 0
 *   829A  comm_init_encounter set up both sides for a new encounter ('Player comm not inited' / 'Alien comm not Inited')
 *   837A  comm_can_leave      may the player break off the encounter
 */

VOID comm_calc_player_strength()
{
	WORD i, s, t;

	s = 0;
	if (comm_phrase_mask == PM_NORMAL) {
		for (i = GS_ENGINE + 2 * PART_SHIELD, s = 0; i <= GS_ENGINE + 2 * PART_LASER; i += 2)
			if (GSB(i + 1))
				s += GSB(i) & 7;
		for (i = 0, t = 0; i < NSKILLS; i++)
			t += GSB(i + gs.post_slot[POST_CAPTAIN] + CREW_SCIENCE);
		s *= (t >= 1000 ? 2 : 1);
	}
	player_str = s;
}

BYTE comm_mem_active = 0;		/* D:544F, initialised (defined here in the original, before its setter) */

VOID comm_set_mem_active(v)
BYTE v;
{
	comm_mem_active = v;
}

WORD comm_get_mem_active()
{
	return comm_mem_active;
}

VOID comm_mem_init()
{
	commmem = arena_alloc(COMM_MEM_BYTES, "commmem");
	comm_arena_mark = commmem;
	comm_set_mem_active(-1);
}

BYTE race_comm_tab[] = {		/* by RACE_* - 1 */
	COMM_VELOXI, COMM_SPEMIN, COMM_THRYNN, COMM_ELOWAN, COMM_MECHAN, COMM_GAZURTOI, COMM_UHLEK, COMM_NOMAD, COMM_MYSTERIO,
	COMM_ENTERPRIZE, COMM_MINSTREL, COMM_VPROBE, COMM_STARPORT, COMM_STARPORT, COMM_POLICE
};

struct cdesc enc_desc = { 0, COMM_VELOXI, 112, 134, 1 };	/* D:5468, initialised (comm_init_encounter fills it for each
								   conversation): 30 bytes together with the 18 that follow */
BYTE enc_desc_pad[18] = { 0 };

WORD enc_race_comm_id(race)
WORD race;
{
	return race_comm_tab[race - 1];
}

VOID comm_reset_state()
{
	player_word = 0;
	comm_talk_pct = 0;
	comm_alien_lines = 0;
	comm_player_spoke = 0;
	comm_phase = PH_NONE;
	bridge_menu_item_pair(&menu_comm, 0, 0, -1);
	dlgdraw();
	comm_state = CS_START;
}

VOID comm_reset_session()
{
	comm_set_ended(0);
	comm_talk_pct = 0;
	comm_alien_lines = 0;
	comm_player_spoke = 0;
	comm_phase = PH_NONE;
	bridge_menu_item_pair(&menu_comm, 0, 1, -1);
	comm_state = CS_START;
}

BYTE comm_init_encounter()
{
	BYTE ok;

	comm_reset_session();
	enc_desc.cd_special_enc = enc_type_special_flag();
	enc_desc.cd_race_id = enc_race_comm_id(enc_get_race());
	enc_desc.cd_ship_count = (BYTE) enc_ship_count();
	enc_desc.cd_gx = gs.gal_x;
	enc_desc.cd_gy = gs.gal_y;
	enc_desc.cd_zero_before_ships = 0;
	enc_desc.cd_zero_after_ships = 0;
	enc_desc.cd_ship_count_copy = enc_desc.cd_ship_count;
	memset(&comm_flags, sizeof(comm_flags), 0);
	comm_desc = &enc_desc;
	comm_mem_init();
	comm_phrase_mask = comm_desc->cd_special_enc ? PM_SPECIAL : PM_NORMAL;
	comm_race_id = comm_desc->cd_race_id;
	comm_flags.aliens_shielded = 0;
	comm_flags.aliens_armed = 0;
	enc_load_vessel_types();
	comm_calc_player_strength();
	if (ok = comm_load_alien()) {
		if (ok = comm_init_player()) {
			comm_calc_translate_skill();
			comm_start_patience_timer();
			comm_schedule_next_line();
			cm_update();
			enc_set_alien_present(-1);
		} else
			Error("Player comm not inited");
	} else
		Error("Alien comm not Inited");
	return ok;
}

BYTE comm_can_leave()
{
	BYTE r;

	r = mood <= MOOD_FRIENDLY;
	r |= enc_get_race() == RACE_GAZURTOI && attitude <= 1;
	r |= comm_alien_ships <= 0;
	r &= gs.orbit_granted || comm_race_id != COMM_VPROBE;
	r &= gs.mechan_pacified || comm_race_id != COMM_MECHAN;
	r &= comm_phrase_mask != PM_SPECIAL;
	return r;
}

/*
 * o1_comm_finish: leave a communication session: store the new attitude and release the memory.
 * Compiled with +S (string constants in the data segment).
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x8408..0x851C (276 bytes).
 *
 *   8408  comm_finish   'finicomm': the alien race's attitude in the game state = half the change of this session, ... ;
 *                       free the phrase texts, the comm memory, reset the state
 */

VOID comm_finish()
{
	WORD t;
	BYTE u;

	t = GSB(enc_get_race() + GS_ATTITUDE);
	if (t & ATT_SIGN)		/* the saved offset is a signed byte */
		t -= 0x100;
	u = max(0, comm_alien->cr_attitude + t);
	u = min(ATT_MAX, u);
	u = attitude - u;
	u = u / 2;
	u += t;
	GSB(enc_get_race() + GS_ATTITUDE) = u;
	if (enc_get_race() == RACE_POLICE && gs.police_alert)
		GSB(enc_get_race() + GS_ATTITUDE) = u + 6;
	if (enc_get_race() == RACE_GAZURTOI && mood == MOOD_ATTACK)
		GSB(enc_get_race() + GS_ATTITUDE) = ATT_MAX;
	comm_free_text(comm_race_id);
	comm_free_text(COMM_OFFICER);
	enc_set_alien_present(0);
	comm_reset_state();
	arena_reset(comm_arena_mark, "finicomm");
	comm_set_mem_active(0);
}
