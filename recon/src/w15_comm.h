/* w15_comm.h - communication (conversation with aliens) state shared by the overlay O1 modules of worker w15.
 * Names invented from the strings and roles; D: values are data hunk offsets. */
#ifndef W15_COMM_H
#define W15_COMM_H
#include "sf.h"
#include "comm_rec.h"			/* struct commrec (the race record), struct phrase (list entries and alternatives) */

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
extern BYTE cm_d3fc;		/* D:D3FC -1 alien is the speaker, 0 player */
extern WORD comm_c362;		/* D:C362 */
extern WORD comm_c364;		/* D:C364 */
extern UBYTE comm_c366;		/* D:C366 */
extern WORD mood;		/* D:C36A alien mood 1 / 2 / 4 / 8 / 0x10 */
extern struct commrec *comm_alien;	/* D:C36C */
extern WORD attitude;		/* D:C370 0..100 */
extern WORD comm_phase;		/* D:D3AA 0 none, 1 hailed, 2 alien contact */
extern WORD comm_d3a6;		/* D:D3A6 */
extern WORD player_word, alien_word, cm_subject;	/* D:D3A0, D:D3A2, D:D3B0 */
extern WORD player_mood;	/* D:5270 */
extern WORD cur_mood;		/* D:D3B2 */
extern struct commrec *player_rec;	/* D:D400 */
extern struct commrec *cm_tab;	/* D:D404 */
extern struct phrase *player_list, *alien_list, *cm_cur;	/* D:D408, D:D40C, D:D410 */
extern WORD end_code;		/* D:5236 */
extern WORD rand(), max(), min();
extern VOID tw_printf();
#endif
