/*
 * comm_msg.c - the alien reply helper and the four race-specific "aboard"/"ally" greeting messages.
 * Game code (special-alien scripted dialogue).
 *
 * Original: STARFLT.AGO hunk 0, C:0xC4EE..0xC5B0 (194 bytes).  The `bsr.b' calls of the greetings to comm_alien_say prove one file.
 * The message strings are global `char *' variables initialised in the data hunk (pointer followed by its text).
 *
 *   C:0C4EE  comm_alien_say                state 3 (done), clear timers, show msg on the comm panel   (Ghidra: comm_alien_say)
 *   C:0C52A  comm_elowan_msg_thrynn_aboard Elowan: Thrynn aboard (crew race bit 2)                    (comm_elowan_msg_thrynn_aboard)
 *   C:0C542  comm_elowan_msg_thrynn_ally   Elowan: player allied with Thrynn (bit 7 of D:B3C0)         (comm_elowan_msg_thrynn_ally)
 *   C:0C55E  comm_msg_no_human_aboard      no human aboard (crew race bit 0 clear)                     (comm_msg_no_human_aboard)
 *   C:0C578  comm_thrynn_msg_elowan_aboard Thrynn: Elowan aboard (bit 3)                               (comm_thrynn_msg_elowan_aboard)
 *   C:0C592  comm_thrynn_msg_elowan_ally   Thrynn: player allied with Elowan (bit 7 of D:B3C1)         (comm_thrynn_msg_elowan_ally)
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:1F80 133 bytes */
BYTE *elowan_msg_thrynn_aboard = "We dost detect the presence of accursed Thrynn aboard thy vessel. We wouldst have no dealings with thee, friends of our enemies.";

/* D:2006 114 bytes */
BYTE *elowan_msg_thrynn_ally = "Our investigations reveal that thou art friends of the evil Thrynn. Therefore art thou enemies of the Elowan.";

/* D:2078 122 bytes */
BYTE *msg_no_human_aboard = "We do not detect the presence of any human lifeforms aboard your vessel. We therefore conclude you cannot be group 9.";

/* D:20F2 123 bytes */
BYTE *thrynn_msg_elowan_aboard = "Ssso you arrre friendss withh the Elllowann. Ourr scannersss sshow they arre aboarrd yourr sship. Mossst rregrretable.";

/* D:216E 144 bytes */
BYTE *thrynn_msg_elowan_ally = "Our inntelligenccce inndicatess that you havve allied with the Ellowannn. Unlesss you change your minnd we mussst conssider you our ennemy.";

extern BYTE comm_state;			/* D:C367  0 start 1 waiting 2 run 3 done */
extern BYTE crew_races_5277;			/* D:5277  race bits of the crew aboard: 0 human, 2 Thrynn, 3 Elowan */
extern UBYTE ally_flags1;		/* D:B3C0  bit 7 Thrynn ally */
extern UBYTE ally_flags2;		/* D:B3C1  bit 7 Elowan ally */
extern BYTE *elowan_msg_thrynn_aboard;	/* D:1F80 */
extern BYTE *elowan_msg_thrynn_ally;	/* D:2006 */
extern BYTE *msg_no_human_aboard;	/* D:2078 */
extern BYTE *thrynn_msg_elowan_aboard;	/* D:20F2 */
extern BYTE *thrynn_msg_elowan_ally;	/* D:216E */

extern VOID comm_set_ended(), comm_change_attitude(), comm_select_alien_side(), comm_print_speaker_header(), cm_expand();
extern VOID comm_alien_say();

VOID comm_alien_say(msg)
BYTE *msg;
{
	comm_state = 3;
	comm_set_ended(-1);
	comm_change_attitude(100);
	if (msg) {
		comm_select_alien_side();
		comm_print_speaker_header(1);
		cm_expand(msg);
	}
}

VOID comm_elowan_msg_thrynn_aboard()
{
	if (crew_races_5277 & 4)
		comm_alien_say(elowan_msg_thrynn_aboard);
}

VOID comm_elowan_msg_thrynn_ally()
{
	if (ally_flags1 & 0x80)
		comm_alien_say(elowan_msg_thrynn_ally);
}

VOID comm_msg_no_human_aboard()
{
	if (!(crew_races_5277 & 1))
		comm_alien_say(msg_no_human_aboard);
}

VOID comm_thrynn_msg_elowan_aboard()
{
	if (crew_races_5277 & 8)
		comm_alien_say(thrynn_msg_elowan_aboard);
}

VOID comm_thrynn_msg_elowan_ally()
{
	if (ally_flags2 & 0x80)
		comm_alien_say(thrynn_msg_elowan_ally);
}
