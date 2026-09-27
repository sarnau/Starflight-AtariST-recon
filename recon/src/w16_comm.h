/*
 * w16_comm.h - the communication (alien conversation) state of Starflight, shared by the O1 comm modules (worker w16).
 * Data offsets are data-hunk offsets (D:xxxx); names come from the roles of the code that uses them.
 */
#include "comm_rec.h"			/* struct commrec (the race record), struct phrase (list entries and alternatives) */

extern WORD comm_c362;		/* D:C362 number of repeated greetings (topic 2) */
extern WORD comm_c364;	/* D:C364 number of times this alien has opened contact */
extern UBYTE comm_c366;		/* D:C366 alien race / comm id */
extern WORD mood;		/* D:C36A mood mask, one bit per mood */
extern struct commrec *comm_alien;	/* D:C36C alien record */
extern WORD attitude;	/* D:C370 attitude 0..100 */
extern WORD comm_phase;		/* D:D3AA conversation phase (1 = player is being addressed) */
extern WORD alien_word;		/* D:D3A2 current topic */
extern WORD cm_pct;		/* D:D3AE percentage from cm_pct_calc */
extern WORD cm_subject;		/* D:D3B0 subject chosen by the phrase picker */

extern struct commrec *cm_tab;	/* D:D404 phrase table of the current side's race */
extern struct phrase *cm_cur;	/* D:D410 current phrase */
extern WORD cm_d3ac;		/* D:D3AC */
extern WORD cur_mood;		/* D:D3B2 */
extern WORD cm_bits;		/* D:D3B4 */
extern struct phrase *alien_list, *player_list;	/* D:D40C, D:D408: current phrase of the two sides */
