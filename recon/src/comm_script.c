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
#include "comm.h"
#include "cargo.h"
#include "race.h"

/* data moved here from the data-only modules of the relink */
extern WORD comm_elowan_ask_fuel_need();
extern WORD comm_elowan_msg_elan_destroyed();
extern WORD comm_elowan_msg_thrynn_aboard();
extern WORD comm_elowan_msg_thrynn_ally();
extern WORD comm_thrynn_msg_elowan_aboard();
extern WORD comm_thrynn_msg_elowan_ally();
extern WORD comm_thrynn_offer_buy_plutonium();
extern WORD comm_thrynn_offer_shield_device();
extern WORD comm_veloxi_ask_egg();
extern WORD comm_police_security_check();
extern WORD comm_police_seize_assets();

/* D:29C6 16 bytes */
WORD (*script_elowan[])() = { comm_elowan_msg_elan_destroyed, comm_elowan_msg_thrynn_aboard, comm_elowan_msg_thrynn_ally, comm_elowan_ask_fuel_need };

/* D:29D6 4 bytes */
BYTE comm_script_elowan_end[4] = { 0, 0, 0, 0 };

/* D:29DA 20 bytes */
WORD (*script_thrynn[])() = { comm_thrynn_msg_elowan_aboard, comm_thrynn_msg_elowan_ally, comm_thrynn_offer_buy_plutonium, comm_thrynn_offer_buy_artifact, comm_thrynn_offer_shield_device };

/* D:29EE 4 bytes */
BYTE comm_script_thrynn_end[4] = { 0, 0, 0, 0 };

/* D:29F2 12 bytes */
WORD (*script_veloxi[])() = { comm_veloxi_ask_egg, comm_veloxi_ask_focusing_stone, comm_veloxi_demand_tribute };

/* D:29FE 4 bytes */
BYTE comm_script_veloxi_end[4] = { 0, 0, 0, 0 };

/* D:2A02 8 bytes */
WORD (*script_police[])() = { comm_police_security_check, comm_police_seize_assets };

/* D:2A0A 4 bytes */
BYTE comm_script_police_end[4] = { 0, 0, 0, 0 };

extern WORD (*script_elowan[])();	/* D:29C6  race 1: Elowan */
extern WORD (*script_thrynn[])();	/* D:29DA  race 7: Thrynn */
extern WORD (*script_veloxi[])();	/* D:29F2  race 8: Veloxi */
extern WORD (*script_police[])();	/* D:2A02  race 20: police */

extern VOID comm_msg_no_human_aboard();
extern WORD comm_script_poll_answer();
extern VOID comm_script_dispatch();

VOID comm_script_dispatch()
{
	WORD (**list)();
	WORD (**p)();

	list = 0;
	switch (comm_race_id) {
	case COMM_ELOWAN:
		list = script_elowan;
		break;
	case COMM_THRYNN:
		list = script_thrynn;
		break;
	case COMM_VELOXI:
		list = script_veloxi;
		break;
	case COMM_MECHAN:
		comm_msg_no_human_aboard();
		break;
	case COMM_VPROBE:
		comm_orbit_permission_ask();
		break;
	case COMM_POLICE:
		list = script_police;
		break;
	default:
		comm_state = CS_DONE;
	}
	if (list) {
		if (comm_handler)
			(*comm_handler)();
		for (p = list; *p && comm_state == CS_RUN; p++)
			(**p)();
		if (!*p && comm_state != CS_WAIT)
			comm_state = CS_DONE;
	}
}

VOID comm_script_poll(arg)
WORD arg;
{
	WORD r;

	if (comm_state == CS_START) {
		comm_handler = 0;
		comm_state = CS_RUN;
		orbit_tries = 0;
	}
	cargo_select(INV_HOLD);
	if (comm_state == CS_WAIT) {
		if ((r = comm_script_poll_answer(arg)) >= 0 && comm_handler)
			(*comm_handler)(r);
		else
			return;
	}
	if (comm_state == CS_DONE)
		comm_handler = 0;
	else {
		comm_state = CS_RUN;
		comm_script_dispatch();
	}
}
