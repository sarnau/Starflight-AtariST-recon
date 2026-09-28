/*
 * comm_elowan.c - Elowan script: Elan destroyed, "Is thine need for energy dire?".
 * Game code.  Original: STARFLT.AGO hunk 0, C:0xCA52..0xCB38 (230 bytes).
 *
 *   C:0CA52  comm_elowan_msg_elan_destroyed   if Elan was destroyed: say so, the race's attitude to 100 (cr_attitude)  (Ghidra: comm_elowan_msg_elan_destroyed)
 *   C:0CA74  comm_elowan_ask_fuel_need        the alien friendly: ask whether the need for energy is dire            (comm_elowan_ask_fuel_need)
 *   C:0CA9E  comm_elowan_fuel_answer          yes and >= 20 m^3 (200) of Endurium: refuse; else give up to 15 m^3 free of charge (comm_elowan_fuel_answer)
 */
#include "sf.h"
#include "comm.h"
#include "bridge.h"
#include "cargo.h"
#include "sys.h"
#include "items.h"

/* data moved here from the data-only modules of the relink */
/* D:24CA 244 bytes */
BYTE *elowan_msg_elan = "Thou hast done a deed most unthinkably foul. Thou hast destroyed Elan, the sacred planet of our young and thereby hast thou all but destroyed the Elowan. Truly art thou more vile even than the Thrynn. We are now and forever mortal enemies.";

extern BYTE *elowan_msg_elan;		/* D:24CA */
extern BYTE *elowan_fuel_msgs[];	/* D:25DE  {refusal, gift} */
extern WORD comm_elowan_fuel_answer();

WORD comm_elowan_msg_elan_destroyed()
{
	if (egg_fired) {
		comm_alien_break_off(elowan_msg_elan);
		comm_alien->cr_attitude = 100;
	}
}

WORD comm_elowan_ask_fuel_need()
{
	if (mood == MOOD_FRIENDLY) {
		reply_no = 0;
		reply_yes = 0;
		comm_handler = comm_elowan_fuel_answer;
		comm_script_ask("Is thine need for energy dire?");
	}
}

/* data moved here from the data-only modules of the relink */
/* D:25DD 1 bytes */
BYTE comm_elowan_pad = 0;

/* D:25DE 217 bytes */
BYTE *elowan_fuel_msgs[] = {
	"Scanners of ours show that thou hast 20 Arth units at least. Thy need does not seem dire. Thou would'st speak falsely and take advantage on us.",
	"We give unto thee, friends of the Elowan, 15 Arth units of fuel."
};

/* D:26B7 1 bytes - alignment */
BYTE comm_elowan_msgs_pad = 0;

WORD comm_elowan_fuel_answer(reply)
WORD reply;
{
	WORD idx;
	WORD have;

	comm_state = CS_RUN;
	if (reply == REPLY_YES) {
		if (cargo_have_at_least(200, 6, &have)) {
			comm_change_attitude(8);
			idx = 0;
		} else {
			comm_state = CS_DONE;
			idx = 1;
			cargo_add(OBJ_MINERAL, MIN_ENDURIUM, min(150, cargo_free_space()));
			bridge_draw_status_values(-1);
		}
		comm_print_speaker_header(1);
		cm_expand(elowan_fuel_msgs[idx]);
	} else
		comm_state = CS_DONE;
	comm_handler = 0;
}
