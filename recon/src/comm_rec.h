/*
 * comm_rec.h - the two records of the alien conversation code (overlay O1), shared by w15_comm.h and w16_comm.h.
 *
 * Both workers reconstructed these independently: w15 (loader, state machine) as struct arec / plist / psub, w16 (phrase
 * picker, talk) as struct alien / ptab / phrase.  Lined up by offset they are the same two records; the fields below keep
 * whatever each side learned, and the signedness every access compiles with.  comm_load_phrases (o1_comm_phrases.c) builds
 * them from PHRSCTRL.DAT in a pool, with explicit sizes: 0x56 per race record, 0x12 per list entry, 10 per alternative.
 */
#ifndef COMM_REC_H
#define COMM_REC_H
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

struct commrec {		/* 0x56 bytes: the communication record of one race (D:C36C comm_alien, D:D400 player_rec, D:D404 cm_tab) */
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
#endif
