/* w15_comm.h - communication (conversation with aliens) state shared by the overlay O1 modules of worker w15.
 * Names invented from the strings and roles; D: values are data hunk offsets. */
#ifndef W15_COMM_H
#define W15_COMM_H
#include "sf.h"

struct plist;
struct psub;
struct arec {			/* alien communication record (PHRSCTRL.DAT, comm_load_phrases) */
	UBYTE ar_0;		/* +0  -> D:D3AE */
	UBYTE ar_1, ar_2, ar_3;
	UBYTE ar_4;		/* +4  initial attitude */
	UBYTE ar_5;
	UBYTE ar_6;
	UBYTE ar_7, ar_8, ar_9;	/* +7  mood thresholds of the attitude */
	BYTE ar_a, ar_b, ar_c;	/* +10 attitude change of the statement types (comm_fn_8934) */
	UBYTE ar_d;
	BYTE *ar_e;		/* +14 strings */
	struct plist *ar_12;	/* +18 first phrase list */
	struct plist *ar_lists[16];	/* +22 first list of each kind */
};

struct psub {			/* 10 bytes: one phrase / syllable of a list */
	BYTE ps_0, ps_1, ps_2, ps_3, ps_4, ps_5;
	struct psub *ps_next;	/* +6 */
};

struct plist {			/* 18 bytes: a phrase list; kind 14 has 4 bytes per entry, the others 1 */
	UBYTE pl_kind;
	BYTE pl_1, pl_2;
	UBYTE pl_count;		/* +3 number of entries */
	BYTE pl_4, pl_5;
	struct psub *pl_first;	/* +6 */
	struct psub *pl_last;	/* +10 */
	struct plist *pl_next;	/* +14 */
};
struct cdesc {			/* encounter descriptor handed to the communication code (D:5468, 12 bytes) */
	BYTE cd_0, cd_1;
	WORD cd_gy, cd_gx;
	BYTE cd_6, cd_7, cd_8, cd_9;
	WORD cd_a;
};
extern struct cdesc *comm_desc;	/* D:9FB0 */
extern struct cdesc enc_desc;	/* D:5468 */
extern BYTE comm_off;		/* D:BC30 ship communications disabled */
extern BYTE comm_ended;		/* D:527F conversation is over */
extern BYTE spk_side;		/* D:D3FC -1 alien is the speaker, 0 player */
extern WORD comm_c362;		/* D:C362 */
extern WORD comm_c364;		/* D:C364 */
extern UBYTE comm_c366;		/* D:C366 */
extern WORD mood;		/* D:C36A alien mood 1 / 2 / 4 / 8 / 0x10 */
struct plist;
extern struct arec *comm_alien;	/* D:C36C */
extern WORD attitude;		/* D:C370 0..100 */
extern WORD comm_phase;		/* D:D3AA 0 none, 1 hailed, 2 alien contact */
extern WORD comm_d3a6;		/* D:D3A6 */
extern WORD player_word, alien_word, cur_word;	/* D:D3A0, D:D3A2, D:D3B0 */
extern WORD player_mood;	/* D:5270 */
extern WORD cur_mood;		/* D:D3B2 */
extern struct arec *player_rec;	/* D:D400 */
extern struct arec *cur_speaker;	/* D:D404 */
extern struct plist *player_list, *alien_list, *cur_list;	/* D:D408, D:D40C, D:D410 */
extern WORD end_code;		/* D:5236 */
extern WORD rnd(), max16(), min16();
extern VOID msg_printf();
#endif
