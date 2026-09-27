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

/* data moved here from the data-only modules of the relink */
/* D:284E 208 bytes */
BYTE *police_msg_assets = "All your assets at starport have been seized. Your ship will be impounded. We have remotely disabled your engines. Any attempt at resistance will be met with force. Do you agree to come along peacefully?";

extern BYTE ship_engines;		/* D:A1D1  0x21d3(a4): engines */
extern BYTE police_flag;		/* D:BC2C */
extern WORD comm_c370;			/* D:C370 */
extern BYTE flag_ad22;			/* D:AD22 */
extern BYTE *police_msg_assets;		/* D:284E */
extern BYTE *police_msg_code[];		/* D:2938 */
extern BYTE *police_msg_ok;		/* D:293C */

extern VOID game_01cac(), game_0994a(), delay_ticks2();
extern BYTE ov1_0dfaa();
extern WORD comm_police_arrest_answer();

VOID comm_police_seize_assets()
{
	reply_no = 0;
	reply_yes = 100;
	ship_engines = 0;
	police_flag = -1;
	comm_handler = comm_police_arrest_answer;
	comm_script_ask(police_msg_assets);
}

WORD comm_police_arrest_answer(reply)
WORD reply;
{
	if (reply == 1) {
		game_01cac();
		ov1_097be("CREW ARRESTED.");
		ov1_097be("GAME OVER.");
		game_0994a();
	}
	comm_alien_say(0L);
	comm_handler = 0;
	comm_state = 3;
}

VOID comm_police_security_check()
{
	ov1_07128();
	ov1_073a0(1);
	ov1_097be(police_msg_code[0]);
	delay_ticks2(25);
	comm_state = 2;
	if (ov1_0dfaa()) {
		ov1_073a0(1);
		ov1_097be(police_msg_ok);
		delay_ticks2(25);
		comm_state = 3;
		ov1_0709c(-1);
		comm_c370 = 0;
		comm_vessel[4] = 0;
		comm_posture = 2;
		flag_ad22 = 0;
	}
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:2938 141 bytes */
BYTE *police_msg_code[] = {
	"Okay, buddy. Let's see your security code.",
	"Our apologies captain, there's been some kind of mistake. You may go. Have a safe voyage."
};

/* D:29C5 1 bytes */
BYTE data_29c5 = 0;
