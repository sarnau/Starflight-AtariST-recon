/*
 * comm_thrynn1.c - Thrynn script: buy plutonium, sell the "invulnerability" device (the Black Box: it has no effect in the code;
 * its ARTTEXT entry is a joke).
 * Game code.  Original: STARFLT.AGO hunk 0, C:0xC89C..0xCA52 (438 bytes).
 *
 *   C:0C89C  comm_thrynn_offer_buy_plutonium   if >= 30 plutonium (item 0xf): offer 84% of the load in energy crystals (item 6)  (Ghidra: comm_thrynn_offer_buy_plutonium)
 *   C:0C938  comm_thrynn_plutonium_answer      yes: remove the plutonium, add the crystals, refresh status     (comm_thrynn_plutonium_answer)
 *   C:0C98E  comm_thrynn_offer_shield_device   the alien friendly and no Black Box (artifact 15) yet: offer the device            (comm_thrynn_offer_shield_device)
 *   C:0C9CA  comm_thrynn_shield_device_answer  yes: charge 300 of item 6, give artifact 0xf; else the refusal texts (comm_thrynn_shield_device_answer)
 */
#include "sf.h"
#include "comm.h"
#include "bridge.h"
#include "cargo.h"
#include "sys.h"
#include "items.h"

/* data moved here from the data-only modules of the relink */
/* D:2330 140 bytes */
BYTE *thrynn_msg_plutonium = "We dettect you are carrrying ssome plllutonium. We willl payy welll for thisss. Let uss ssay %d.%d unitss of energy crystalsss. Agreed?";

/* D:23BC 193 bytes */
BYTE *thrynn_msg_shield = "To demonsstratte our good willl we willl sssell you a devicce that willl make your ssship invulllnerrable. The cosst iss only 30 of your energy crystalsss. Do you wish to purrchasse thiss?";

/* D:247E 62 bytes */
BYTE *thrynn_msg_too_poor = "You do nott have enoughhh. Do nnot tryy to deceivve usss.";

extern BYTE *thrynn_msg_plutonium;	/* D:2330  format with the quantity / 10 . quantity % 10 */
extern BYTE *thrynn_msg_shield;		/* D:23BC */
extern BYTE *thrynn_msg_too_poor;	/* D:247E */
extern WORD comm_thrynn_plutonium_answer(), comm_thrynn_shield_device_answer();

WORD comm_thrynn_offer_buy_plutonium()
{
	LONG l;
	WORD cnt;
	WORD have;
	BYTE buf[256];

	if (cargo_have_at_least(30, 0xf, &have)) {
		orbit_number = have;
		l = (LONG) have * 84;
		l /= 100;
		trade_pay = cnt = min((WORD) l, cargo_free_space() + have);
		sprintf(buf, thrynn_msg_plutonium, cnt / 10, cnt % 10);
		reply_yes = 0;
		reply_no = 5;
		comm_handler = comm_thrynn_plutonium_answer;
		comm_script_ask(buf);
	}
}

WORD comm_thrynn_plutonium_answer(reply)
WORD reply;
{
	comm_state = CS_RUN;
	if (reply == REPLY_YES) {
		cargo_add(OBJ_MINERAL, MIN_PLUTONIUM, -orbit_number);
		cargo_add(OBJ_MINERAL, MIN_ENDURIUM, trade_pay);
		bridge_draw_status_values(-1);
	} else
		comm_state = CS_DONE;
	comm_handler = comm_thrynn_offer_buy_artifact;
}

WORD comm_thrynn_offer_shield_device()
{
	if (mood == MOOD_FRIENDLY && !cargo_hold_amount(OBJ_ARTIFACT, ART_BLACK_BOX)) {
		reply_no = 0;
		reply_yes = 0;
		comm_handler = comm_thrynn_shield_device_answer;
		comm_script_ask(thrynn_msg_shield);
	}
}

WORD comm_thrynn_shield_device_answer(reply)
WORD reply;
{
	WORD have;

	if (reply == REPLY_YES) {
		if (cargo_have_at_least(300, 6, &have)) {
			cargo_add(OBJ_MINERAL, MIN_ENDURIUM, -300);
			cargo_add(OBJ_ARTIFACT, ART_BLACK_BOX);
			bridge_draw_status_values(-1);
		} else {
			comm_print_speaker_header(1);
			cm_expand(thrynn_msg_too_poor);
			comm_change_attitude(5);
		}
	} else {
		comm_print_speaker_header(1);
		cm_expand("Very wellll.");
	}
	comm_handler = 0;
	comm_state = CS_DONE;
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:24C9 1 bytes */
BYTE comm_thrynn1_pad = 0;
