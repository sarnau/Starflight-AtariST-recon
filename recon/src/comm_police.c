/*
 * comm_police.c - the police script: seizure of the assets, arrest and the security-code check.
 * Game code.  Original: STARFLT.AGO hunk 0, C:0xCDDE..0xCEBC (222 bytes).
 *
 *   C:0CDDE  comm_police_seize_assets    disable the engines, announce "All your assets ..." and ask   (Ghidra: comm_police_seize_assets)
 *   C:0CE0C  comm_police_arrest_answer   yes: "CREW ARRESTED. GAME OVER." and request the Options menu  (comm_police_arrest_answer)
 *   C:0CE48  comm_police_security_check  "Okay buddy. Let's see your security code."; ov1_0dfaa runs the code entry (comm_police_security_check)
 */
#include "sf.h"
#include "w11_comm.h"

struct police_msg {
	BYTE *challenge;
	BYTE *ok;
};

/* data moved here from the data-only modules of the relink */
/* D:284E 208 bytes */
BYTE *police_msg_assets = "All your assets at starport have been seized. Your ship will be impounded. We have remotely disabled your engines. Any attempt at resistance will be met with force. Do you agree to come along peacefully?";

extern BYTE eng_hp;		/* D:A1D1  0x21d3(a4): engines */
extern BYTE engine_off;		/* D:BC2C */
extern WORD attitude;			/* D:C370 */
extern BYTE enc_visible;			/* D:AD22 */
extern BYTE *police_msg_assets;		/* D:284E */
extern struct police_msg police_msg_code;	/* D:2938  the "may go" reply used to be a separate name (police_msg_ok) for the tail of this same array, D:293C */

extern VOID tw_clear(), bridge_request_options(), ticwait();
extern BYTE seccheck();
extern WORD comm_police_arrest_answer();

VOID comm_police_seize_assets()
{
	reply_no = 0;
	reply_yes = 100;
	eng_hp = 0;
	engine_off = -1;
	comm_handler = comm_police_arrest_answer;
	comm_script_ask(police_msg_assets);
}

WORD comm_police_arrest_answer(reply)
WORD reply;
{
	if (reply == 1) {
		tw_clear();
		cm_expand("CREW ARRESTED.");
		cm_expand("GAME OVER.");
		bridge_request_options();
	}
	comm_alien_say(0L);
	comm_handler = 0;
	comm_state = 3;
}

VOID comm_police_security_check()
{
	comm_select_alien_side();
	comm_print_speaker_header(1);
	cm_expand(police_msg_code.challenge);
	ticwait(25);
	comm_state = 2;
	if (seccheck()) {
		comm_print_speaker_header(1);
		cm_expand(police_msg_code.ok);
		ticwait(25);
		comm_state = 3;
		comm_set_ended(-1);
		attitude = 0;
		comm_vessel[4] = 0;
		comm_posture = 2;
		enc_visible = 0;
	}
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:2938 8 bytes (+ 141 bytes of string data after the code, pooled separately, +S) */
struct police_msg police_msg_code = {
	"Okay, buddy. Let's see your security code.",
	"Our apologies captain, there's been some kind of mistake. You may go. Have a safe voyage."
};

/* D:29C5 1 bytes */
BYTE data_29c5 = 0;
