/*
 * comm_script.c - the special-alien scripted dialogue engine: script selection by race, and the per-tick poll.
 * Game code.  Original: STARFLT.AGO hunk 0, C:0xCEBC..0xCFE2 (294 bytes).
 *
 *   C:0CEBC  comm_script_dispatch  pick the script list of the race in contact (D:C366: 1, 7, 8, 20 lists; 3 no-human message;
 *                                  10 orbit permission), run the pending handler, then the list entries while the state is 2
 *                                                                                   (Ghidra: comm_script_dispatch)
 *   C:0CF76  comm_script_poll      state machine of the dialogue (0 start, 1 waiting for an answer, 2 run, 3 done); poll(answer)
 *                                                                                   (comm_script_poll)
 */
#include "sf.h"
#include "w11_comm.h"

/* data moved here from the data-only modules of the relink */
extern VOID comm_elowan_ask_fuel_need();
extern VOID comm_elowan_msg_elan_destroyed();
extern VOID comm_elowan_msg_thrynn_aboard();
extern VOID comm_elowan_msg_thrynn_ally();
extern VOID comm_thrynn_msg_elowan_aboard();
extern VOID comm_thrynn_msg_elowan_ally();
extern VOID comm_thrynn_offer_buy_artifact();
extern VOID comm_thrynn_offer_buy_plutonium();
extern VOID comm_thrynn_offer_shield_device();
extern VOID comm_veloxi_ask_egg();
extern VOID comm_veloxi_ask_focusing_stone();
extern VOID comm_veloxi_demand_tribute();
extern VOID comm_police_security_check();
extern VOID comm_police_seize_assets();

/* D:29C6 16 bytes */
WORD (*script_elowan[])() = { comm_elowan_msg_elan_destroyed, comm_elowan_msg_thrynn_aboard, comm_elowan_msg_thrynn_ally, comm_elowan_ask_fuel_need };

/* D:29D6 4 bytes */
BYTE data_29d6[4] = { 0, 0, 0, 0 };

/* D:29DA 20 bytes */
WORD (*script_thrynn[])() = { comm_thrynn_msg_elowan_aboard, comm_thrynn_msg_elowan_ally, comm_thrynn_offer_buy_plutonium, comm_thrynn_offer_buy_artifact, comm_thrynn_offer_shield_device };

/* D:29EE 4 bytes */
BYTE data_29ee[4] = { 0, 0, 0, 0 };

/* D:29F2 12 bytes */
WORD (*script_veloxi[])() = { comm_veloxi_ask_egg, comm_veloxi_ask_focusing_stone, comm_veloxi_demand_tribute };

/* D:29FE 4 bytes */
BYTE data_29fe[4] = { 0, 0, 0, 0 };

/* D:2A02 8 bytes */
WORD (*script_police[])() = { comm_police_security_check, comm_police_seize_assets };

/* D:2A0A 4 bytes */
BYTE data_2a0a[4] = { 0, 0, 0, 0 };

extern UBYTE comm_c366;			/* D:C366 */
extern UBYTE orbit_tries;		/* D:9324 */
extern WORD (*script_elowan[])();	/* D:29C6  race 1: Elowan */
extern WORD (*script_thrynn[])();	/* D:29DA  race 7: Thrynn */
extern WORD (*script_veloxi[])();	/* D:29F2  race 8: Veloxi */
extern WORD (*script_police[])();	/* D:2A02  race 20: police */

extern VOID cargo_select(), comm_msg_no_human_aboard(), comm_orbit_permission_ask();
extern WORD comm_script_poll_answer();
extern VOID comm_script_dispatch();

VOID comm_script_dispatch()
{
	WORD (**list)();
	WORD (**p)();

	list = 0;
	switch (comm_c366) {
	case 1:
		list = script_elowan;
		break;
	case 7:
		list = script_thrynn;
		break;
	case 8:
		list = script_veloxi;
		break;
	case 3:
		comm_msg_no_human_aboard();
		break;
	case 10:
		comm_orbit_permission_ask();
		break;
	case 20:
		list = script_police;
		break;
	default:
		comm_state = 3;
	}
	if (list) {
		if (comm_handler)
			(*comm_handler)();
		for (p = list; *p && comm_state == 2; p++)
			(**p)();
		if (!*p && comm_state != 1)
			comm_state = 3;
	}
}

VOID comm_script_poll(arg)
WORD arg;
{
	WORD r;

	if (comm_state == 0) {
		comm_handler = 0;
		comm_state = 2;
		orbit_tries = 0;
	}
	cargo_select(0);
	if (comm_state == 1) {
		if ((r = comm_script_poll_answer(arg)) >= 0 && comm_handler)
			(*comm_handler)(r);
		else
			return;
	}
	if (comm_state == 3)
		comm_handler = 0;
	else {
		comm_state = 2;
		comm_script_dispatch();
	}
}
