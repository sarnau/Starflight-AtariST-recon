/*
 * comm.h - the alien conversation code of overlay O1: its records and its state (the o1_comm_* modules, o1_enc_ai).
 * D: values are data hunk offsets; names come from the strings and the roles of the code that uses them.
 *
 * Merged from the headers of the two workers who reconstructed this code independently, w15 (loader, state machine, talk:
 * w15_comm.h) and w16 (phrase picker: w16_comm.h).  Their structs, lined up by offset, turned out to be the same two records
 * (w15 struct arec / plist / psub, w16 struct alien / ptab / phrase): the fields below keep whatever either side learned, and
 * the signedness every access compiles with.  comm_load_phrases (o1_comm_phrases.c) builds them from PHRSCTRL.DAT in a pool,
 * with explicit sizes: 0x56 per race record, 0x12 per list entry, 10 per alternative.
 */
#ifndef COMM_H
#define COMM_H
#include "sf.h"

struct phrase {			/* 0x12 bytes: one entry of a phrase list.  An ALTERNATIVE of an entry (the text actually said) is a
				   10-byte record of the same shape up to +09: +02 its usage counter index, +06 the next alternative */
	UBYTE ph_subj;		/* +00 subject: the list's kind (w15 pl_kind) */
	UBYTE ph_m1;		/* +01 mask matched against cm_d3ac */
	UBYTE ph_m2;		/* +02 mask matched against cur_mood; of an alternative: usage counter index / text id (w15 ps_2) */
	UBYTE ph_count;		/* +03 number of alternatives (w15 pl_count) */
	UBYTE ph_eff;		/* +04 effect after speaking: 1 end the talk, 2 change attitude */
	BYTE ph_arg;		/* +05 attitude change */
	struct phrase *ph_alt;	/* +06 first alternative; of an alternative: the next one (w15 pl_first / ps_next) */
	struct phrase *ph_cur;	/* +0A chosen alternative; the last one after loading (w15 pl_last) */
	struct phrase *ph_next;	/* +0E next entry of the list (w15 pl_next) */
};

struct commrec {		/* 0x56 bytes: the communication record of one race */
	UBYTE cr_str;		/* +00 strength -> D:D3AE cm_pct (w15 ar_0, w16 al_str) */
	UBYTE cr_01[3];
	UBYTE cr_attitude;	/* +04 initial attitude (w15 ar_4) */
	BYTE cr_flag;		/* +05 (w15 ar_5, w16 al_flag) */
	UBYTE cr_nsyl;		/* +06 number of syllable classes (w16 al_06[0]) */
	UBYTE cr_mood[3];	/* +07 mood thresholds of the attitude (w15 ar_7..ar_9) */
	BYTE cr_att[3];		/* +0A attitude change of the statement types, comm_fn_8934 (w15 ar_a..ar_c) */
	UBYTE cr_0d;		/* +0D (the file's header is +00..+0C) */
	BYTE *cr_text;		/* +0E strings: the syllable table of the race, 32 entries (w15 ar_e, w16 al_syl) */
	struct phrase *cr_first;	/* +12 first entry of the phrase lists; 0: the race has none (w15 ar_12, w16 al_link / pt_x) */
	struct phrase *cr_head[16];	/* +16 first entry of each subject (w15 ar_lists, w16 pt_head) */
};

struct cdesc {			/* encounter descriptor handed to the communication code (D:5468, 12 bytes) */
	BYTE cd_0, cd_1;
	WORD cd_gy, cd_gx;
	BYTE cd_6, cd_7, cd_8, cd_9;
	WORD cd_a;
};

extern WORD end_code;		/* D:5236 */
extern WORD player_mood;	/* D:5270 */
extern BYTE comm_ended;		/* D:527F conversation is over */
extern struct cdesc enc_desc;	/* D:5468 */
extern struct cdesc *comm_desc;	/* D:9FB0 */
extern BYTE comm_off;		/* D:BC30 ship communications disabled */
extern WORD comm_c362;		/* D:C362 number of repeated greetings (topic 2) */
extern WORD comm_c364;		/* D:C364 number of times this alien has opened contact */
extern UBYTE comm_c366;		/* D:C366 alien race / comm id */
extern WORD mood;		/* D:C36A alien mood, one bit per mood: 1 / 2 / 4 / 8 / 0x10 */
extern struct commrec *comm_alien;	/* D:C36C the alien's race record */
extern WORD attitude;		/* D:C370 attitude 0..100 */
extern WORD player_word, alien_word;	/* D:D3A0, D:D3A2 current topic of the two sides */
extern WORD comm_d3a6;		/* D:D3A6 */
extern WORD comm_phase;		/* D:D3AA 0 none, 1 hailed (the player is being addressed), 2 alien contact */
extern WORD cm_d3ac;		/* D:D3AC */
extern WORD cm_pct;		/* D:D3AE percentage from cm_pct_calc */
extern WORD cm_subject;		/* D:D3B0 subject chosen by the phrase picker */
extern WORD cur_mood;		/* D:D3B2 */
extern WORD cm_bits;		/* D:D3B4 */
extern BYTE cm_d3fc;		/* D:D3FC -1 alien is the speaker, 0 player */
extern struct commrec *player_rec;	/* D:D400 the player's race record */
extern struct commrec *cm_tab;	/* D:D404 phrase table of the current side's race */
extern struct phrase *player_list, *alien_list;	/* D:D408, D:D40C current phrase of the two sides */
extern struct phrase *cm_cur;	/* D:D410 current phrase */

extern WORD rand(), max(), min();
extern VOID tw_printf();
#endif
