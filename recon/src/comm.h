/*
 * comm.h - the alien conversation: the code of overlay O1 (the o1_comm_* modules, o1_enc_ai) and the resident dialogue
 * scripts of the special aliens (comm_*.c): the records and the state they share.
 * D: values are data hunk offsets; names come from the strings and the roles of the code that uses them.
 *
 * The two records are a race's conversation record (struct commrec) and its phrase lists (struct phrase), with
 * the signedness every access compiles with; comm_load_phrases (o1_comm_phrases.c) builds them from PHRSCTRL.DAT in a pool,
 * with explicit sizes: 0x56 per race record, 0x12 per list entry, 10 per alternative.
 */
#ifndef COMM_H
#define COMM_H
#include "sf.h"

struct phrase {			/* 0x12 bytes: one entry of a phrase list. An ALTERNATIVE of an entry (the text actually
				   said) is a 10-byte record of the same shape up to +09: +02 its text number, +06 the
				   next alternative; the alternatives of a question (SUBJ_QUESTION) carry the attitude
				   change of a "no" / "yes" at +00 / +01 */
	UBYTE ph_subj;		/* +00 subject (SUBJ_*); the lists are grouped by it */
	UBYTE ph_enc_mask;		/* +01 the encounters it is used in, against comm_phrase_mask (1 normal, 2 special) */
	UBYTE ph_mood_or_text_id;		/* +02 mood mask against cur_mood; of an alternative: its 1-based text
						   number, also its usage counter */
	UBYTE ph_count;		/* +03 number of alternatives */
	UBYTE ph_eff;		/* +04 effect after speaking, PE_* */
	BYTE ph_arg;		/* +05 attitude change */
	struct phrase *ph_alt;	/* +06 first alternative; of an alternative: the next one */
	struct phrase *ph_cur;	/* +0A the alternative to say: the first after loading, cm_pick_used the least used,
				   cm_speak the next */
	struct phrase *ph_next;	/* +0E next entry of the list */
};
#define PH_ALT_SIZE	10		/* an alternative: struct phrase up to ph_alt */

struct commrec {		/* 0x56 bytes: the communication record of one race */
	UBYTE cr_str;		/* +00 the alien's base chance in percent to speak on a tick (-> comm_talk_pct, scaled
				   by the phase) */
	UBYTE cr_hdr_unused[3];
	UBYTE cr_attitude;	/* +04 initial attitude (0 friendly .. 100 hostile), base of the race's saved attitude
				   (comm_finish); the scripts force 100 (the Elowan, Elan destroyed) or 0 (the police,
				   the code accepted) */
	BYTE cr_flag;		/* +05 non-zero: obsequious, it keeps talking and stands down (cm_flagged); 0: falls
				   silent, closes in */
	UBYTE cr_nsyl;		/* +06 syllables of a babbled word or name: rand2(cr_nsyl) + 1 (cm_babble) */
	UBYTE cr_mood[3];	/* +07 ascending attitude thresholds of MOOD_NEUTRAL / MOOD_HOSTILE / MOOD_ATTACK */
	BYTE cr_att[3];		/* +0A attitude change for the player's posture: [0] obsequious / none, [1] friendly,
				   [2] hostile */
	UBYTE cr_align_pad;		/* +0D (the file's header is +00..+0C) */
	BYTE *cr_text;		/* +0E the race's 32 syllables (NUL-separated); 0: none, no babbled names */
	struct phrase *cr_first;	/* +12 first entry of the phrase lists; 0: the race has none */
	struct phrase *cr_head[16];	/* +16 first entry of each subject; 0: none (the alien falls back to SUBJ_FALLBACK) */
};

struct cdesc {			/* encounter descriptor handed to the communication code (enc_desc, D:5468, 12 bytes) */
	BYTE cd_special_enc, cd_race_id;
	WORD cd_gx, cd_gy;
	BYTE cd_zero_before_ships, cd_ship_count, cd_zero_after_ships, cd_ship_count_copy;
	WORD cd_spare_tail;
};

extern VOID (*comm_handler)();	/* D:1F7C answer handler of the pending question (dialogue scripts) */
extern WORD player_posture;	/* D:5270 */
extern BYTE comm_ended;		/* D:527F conversation is over */
extern struct cdesc enc_desc;	/* D:5468 */
extern BYTE reply_yes;			/* D:9322 comm_change_attitude argument for the "yes" reply */
extern BYTE reply_no;			/* D:9323 ... for the "no" reply */
extern WORD orbit_number;		/* D:9326 also a scratch quantity of the Thrynn plutonium offer */
extern WORD trade_pay;			/* D:9328 payment of the Thrynn plutonium offer */
extern struct cdesc *comm_desc;	/* D:9FB0 */
extern WORD comm_alien_lines;		/* D:C362 alien lines since the greeting (re-greets, remarks, answers); limit
					   comm_alien_line_limit */
extern WORD comm_unanswered_calls;	/* D:C364 greetings / questions the player has not answered yet */
extern UBYTE comm_race_id;		/* D:C366 alien race / comm id */
extern BYTE comm_state;			/* D:C367 the state of a race's dialogue script (CS_*) */
/* the escape characters of a phrase text, cm_esc[] = "*&%+/()": their index there (cm_expand, o1_comm_speak.c) */
#define ESC_CAPTAIN	0		/* '*' the captain's name */
#define ESC_SHIP	1		/* '&' the player's ship, with its prefix */
#define ESC_ALIEN	2		/* '%' the alien's name */
#define ESC_ALIEN_SHIP	3		/* '+' the alien ship's name */
#define ESC_TOPIC	4		/* '/' the topic asked about */
#define ESC_OPEN	5		/* '(' starts a part left out when topic 9 was asked */
#define ESC_CLOSE	6		/* ')' ends it */
#define NESC		7

/* ph_eff: what a phrase does after it is spoken (o1_comm_speak.c) */
#define PE_NONE		0
#define PE_END_TALK	1		/* the conversation ends */
#define PE_ATTITUDE	2		/* the alien's attitude changes by ph_arg */

#define CS_START	0		/* the script starts */
#define CS_WAIT		1		/* a question is out, waiting for the answer */
#define CS_RUN		2		/* running */
#define CS_DONE		3		/* finished */
#define REPLY_NONE	(-1)		/* an answer handler's reply (comm_script_poll_answer): none yet, */
#define REPLY_NO	0
#define REPLY_YES	1
#define REPLY_TIMEOUT	2		/* no answer in time */
extern WORD comm_reply_deadline;	/* D:C368 time by which the player should reply */
extern WORD mood;		/* D:C36A the alien's mood, one bit each (MOOD_*); the player's posture uses the same bits */
#define MOOD_NONE	0		/* the player has chosen no posture yet */
#define MOOD_OBSEQUIOUS	1		/* the player is far stronger */
#define MOOD_FRIENDLY	2
#define MOOD_NEUTRAL	4		/* wary: shields up */
#define MOOD_HOSTILE	8		/* weapons armed */
#define MOOD_ATTACK	0x10		/* ends the conversation and attacks */
extern struct commrec *comm_alien;	/* D:C36C the alien's race record */
extern WORD attitude;		/* D:C370 attitude 0..100 */
extern WORD player_word, alien_word;	/* D:D3A0, D:D3A2 current topic of the two sides */
extern WORD comm_player_spoke;		/* D:D3A6 the player has said something (not only hailed) */
extern WORD comm_phase;		/* D:D3AA the stage of the contact (PH_*) */
#define PH_NONE		0
#define PH_HAILED	1		/* the player hailed first */
#define PH_CONTACT	2		/* the alien has spoken */
extern WORD comm_phrase_mask;		/* D:D3AC 2 or 1 from encounter flag 0x800, ANDed with ph_enc_mask */
#define PM_NORMAL	1		/* comm_phrase_mask / ph_enc_mask: a normal encounter */
#define PM_SPECIAL	2		/* a special (homeworld fleet) encounter */

/* the subjects of the phrase lists (ph_subj, cm_subject, cm_say(), the player's player_word) */
#define SUBJ_GREETING	1		/* the alien greets / the player hails */
#define SUBJ_HAIL_ANSWER 2		/* the answer to a hail */
#define SUBJ_FALLBACK	5		/* used when the race has no list for the subject, or it is closed */
#define SUBJ_REPEAT	6		/* an unanswered question asked again */
#define SUBJ_THEMSELVES	7		/* the five topics of the player's questions (comm_asked_topic) */
#define SUBJ_OTHER_RACES 8
#define SUBJ_GENERAL	9		/* General Info */
#define SUBJ_OLD_EMPIRE	10
#define SUBJ_ANCIENTS	11
#define SUBJ_REMARK	13		/* the alien's remark, the player's Statement */
#define SUBJ_QUESTION	14		/* a question; its alternatives carry the attitude change of the answers */
#define SUBJ_SIGN_OFF	15
extern WORD comm_talk_pct;		/* D:D3AE the alien's chance in percent to speak on a tick (strength * numer / denom) */
extern WORD cm_subject;		/* D:D3B0 subject chosen by the phrase picker */
extern WORD cur_mood;		/* D:D3B2 */
extern WORD comm_subjects_closed;	/* D:D3B4 bit per subject the alien no longer talks about (SUBJ_OLD_EMPIRE /
					   SUBJ_ANCIENTS close with 20%); cm_prep then uses SUBJ_FALLBACK */
extern struct commrec *player_rec;	/* D:D400 the player's race record */
extern struct commrec *cm_tab;	/* D:D404 phrase table of the current side's race */
extern struct phrase *player_list, *alien_list;	/* D:D408, D:D40C current phrase of the two sides */
extern struct phrase *cm_cur;	/* D:D410 current phrase */


/* used by the dialogue scripts */
extern VOID comm_select_alien_side(), comm_print_speaker_header(), cm_expand(), comm_change_attitude(), comm_set_ended();
extern WORD cargo_free_space();
extern BYTE cargo_have_at_least();
extern VOID comm_script_ask(), comm_alien_break_off(), comm_give_artifact();

/* functions (moved here from the declarations repeated in the C sources) */
/* cargo_util.c */
extern BYTE txt_is_vowel();
/* comm_elowan.c */
extern VOID comm_elowan_ask_fuel_need(), comm_elowan_msg_elan_destroyed();
/* comm_msg.c */
extern VOID comm_elowan_msg_thrynn_aboard(), comm_elowan_msg_thrynn_ally(), comm_thrynn_msg_elowan_aboard(),
	comm_thrynn_msg_elowan_ally();
extern VOID comm_msg_no_human_aboard();
/* comm_orbit.c */
extern WORD comm_script_poll_answer();
extern VOID comm_orbit_permission_ask();
/* comm_police.c */
extern VOID comm_police_security_check(), comm_police_seize_assets();
/* comm_script.c */
extern VOID comm_script_poll();
/* comm_thrynn1.c */
extern VOID comm_thrynn_offer_buy_plutonium(), comm_thrynn_offer_shield_device();
/* comm_thrynn2.c */
extern VOID comm_thrynn_offer_buy_artifact();
/* comm_veloxi1.c */
extern VOID comm_veloxi_ask_focusing_stone(), comm_veloxi_ask_egg();
/* comm_veloxi2.c */
extern VOID comm_veloxi_demand_tribute();
/* o1_comm.c */
extern VOID comm_set_mem_active(), comm_update_mood(), comm_select_player_side(), comm_end_if_comm_off(), comm_print_yes_no(),
	comm_finish();
extern BYTE comm_get_ended(), comm_link_active(), comm_init_encounter();
/* o1_comm_greet.c */
extern WORD cm_flagged(), cm_fleet_race(), cm_pick_remark_or_question();
extern VOID comm_talk_pct_calc(), cm_say(), cm_greet(), cm_answer_hail();
/* o1_comm_misc.c */
extern VOID comm_schedule_next_line(), comm_start_patience_timer(), comm_player_say();
extern BYTE comm_posture_att_change();
/* o1_comm_phrases.c */
extern struct commrec *comm_load_phrases();
extern VOID comm_free_text();
/* o1_comm_pick.c */
extern VOID cm_babble(), cm_pick_phrase();
/* o1_comm_reply.c */
extern VOID cm_react(), cm_set_talk_pct();
/* o1_comm_speak.c */
extern VOID cm_speak();
/* o1_comm_update.c */
extern VOID cm_update(), cm_announce();

/* variables (moved here from the declarations repeated in the C sources) */
/* o1_comm.c */
extern BYTE comm_alien_shields_raised;		/* D:527A */
extern BYTE comm_alien_weapons_armed;		/* D:527B */
extern BYTE comm_player_fired;
extern WORD comm_postures_reacted;		/* D:5272 */
/* o1_comm_phrases.c */
extern WORD comm_line_len;
extern BYTE cm_err_none[], cm_err_tab[];	/* D:56C5, D:56DF */
extern WORD comm_talk_pct_numer[], comm_talk_pct_denom[];	/* D:55BA, D:55CA */
extern BYTE cm_esc[];			/* D:56FE the seven escape characters */
extern BYTE cm_ship_prefix[];
extern BYTE *cm_topic_names[];		/* D:5706 */
extern BYTE cm_att_shown;		/* D:56C4 */
extern BYTE cm_ann_pre[], cm_ann_pre2[], cm_ann_post[];	/* D:56AF, D:56B9, D:56C2 */
extern BYTE *cm_ann_txt[];		/* D:55DA */
/* uninitialised (globals.c) */
extern BYTE cm_shields_noticed;		/* D:D418 */
extern BYTE cm_weapons_noticed;		/* D:D419 */
extern WORD comm_alien_line_limit;
#define COMM_NAME_LEN	15		/* the names of a conversation (comm_*_name): 14 characters and a NUL */
extern BYTE comm_alien_name[];
extern BYTE comm_alien_ship_name[];
extern WORD comm_alien_ships;		/* D:5274 */
extern WORD comm_asked_topic;
extern BYTE comm_awaiting_posture;
extern BYTE comm_captain_name[];
extern struct phrase *comm_last_spoken_alt;
extern BYTE *comm_question_alt;	/* the alternative asked: its [QALT_NO] / [QALT_YES] byte is the answer's attitude change */
#define QALT_NO		0
#define QALT_YES	1
/* the conversation flags (D:D3F6..D3FF), cleared with one memset at the start of a conversation */
struct commflags {
	BYTE question_react;	/* D:D3F6 the reaction to the question just asked: -1 pending */
	BYTE response_react;	/* D:D3F7 */
	BYTE alien_distress;	/* D:D3F8 */
	BYTE scan_announced;	/* D:D3F9 */
	BYTE awaiting_answer;	/* D:D3FA */
	BYTE obsequious_stood_down;	/* D:D3FB */
	BYTE alien_speaking;	/* D:D3FC -1 alien is the speaker, 0 player */
	BYTE aliens_armed;	/* D:D3FD */
	BYTE aliens_shielded;	/* D:D3FE */
	BYTE alien_has_syllables;	/* D:D3FF */
};
extern struct commflags comm_flags;	/* D:D3F6 */
/* comm_print_speaker_header's speaker: the index into speaker_name[] */
#define SPK_PLAYER	0
#define SPK_ALIEN	1
extern BYTE comm_ship_name[];
extern BYTE *comm_text;		/* D:54BC name of the resource the comm screen keeps loaded in group GRP_ALIEN_TEXT */
extern WORD comm_time;
extern WORD comm_translate_skill;
#define COMM_MEM_BYTES	12000		/* commmem: the phrase data of both sides (comm_mem_init) */
extern BYTE *commmem;
extern BYTE *comm_arena_mark;
extern UBYTE orbit_tries;		/* D:9324 */
extern WORD player_str;
extern BYTE comm_just_hailed;
extern WORD comm_officer_race;

extern WORD crew_races;			/* D:5276 bit mask of the races in the crew (1 << CRACE_*); comm_msg.c tests its low byte */

#endif
