/*
 * w16_comm.h - the communication (alien conversation) state of Starflight, shared by the O1 comm modules (worker w16).
 * Data offsets are data-hunk offsets (D:xxxx); names come from the roles of the code that uses them.
 */
extern WORD comm_c362;		/* D:C362 number of repeated greetings (topic 2) */
extern WORD comm_c364;	/* D:C364 number of times this alien has opened contact */
extern UBYTE comm_c366;		/* D:C366 alien race / comm id */
extern WORD mood;		/* D:C36A mood mask, one bit per mood */
struct alien {
	UBYTE al_str;		/* +00 strength */
	BYTE al_01[4];
	BYTE al_flag;		/* +05 */
	UBYTE al_06[8];		/* +06 number of syllable classes */
	BYTE *al_syl;		/* +0E syllable table of the race (strings, 32 entries) */
	LONG al_link;		/* +12 non-zero if the alien has a ship record */
};
extern struct alien *comm_alien;	/* D:C36C alien record */
extern WORD attitude;	/* D:C370 attitude 0..100 */
extern WORD comm_phase;		/* D:D3AA conversation phase (1 = player is being addressed) */
extern WORD alien_word;		/* D:D3A2 current topic */
extern WORD cm_pct;		/* D:D3AE percentage from cm_pct_calc */
extern WORD cm_subject;		/* D:D3B0 subject chosen by the phrase picker */

/* one entry of a phrase list (also used for its alternatives): +00 subject, +01/+02 masks (+02 = usage counter index of an alternative) */
struct phrase {
	UBYTE ph_subj;		/* +00 subject */
	UBYTE ph_m1;		/* +01 mask matched against cm_d3ac */
	UBYTE ph_m2;		/* +02 mask matched against cm_d3b2 (of an alternative: usage counter index) */
	BYTE ph_03;
	UBYTE ph_eff;		/* +04 effect after speaking: 1 end the talk, 2 change attitude */
	BYTE ph_arg;		/* +05 attitude change */
	struct phrase *ph_alt;	/* +06 first alternative (of an alternative: next one) */
	struct phrase *ph_cur;	/* +0A chosen alternative */
	struct phrase *ph_next;	/* +0E next entry of the list */
	BYTE ph_12[4];
};
/* phrase table of the current alien race: heads[] per subject */
struct ptab {
	BYTE pt_00[0x12];
	LONG pt_x;		/* +12 non-zero if the race has phrases */
	struct phrase *pt_head[1];	/* +16 first entry per subject */
};
extern struct ptab *cm_tab;	/* D:D404 */
extern struct phrase *cm_cur;	/* D:D410 current phrase */
extern WORD cm_d3ac;		/* D:D3AC */
extern WORD cur_mood;		/* D:D3B2 */
extern WORD cm_bits;		/* D:D3B4 */
extern struct phrase *alien_list, *player_list;	/* D:D40C, D:D408: current phrase of the two sides */
