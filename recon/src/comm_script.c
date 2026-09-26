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

extern UBYTE comm_race;			/* D:C366 */
extern UBYTE orbit_tries;		/* D:9324 */
extern WORD (*script_elowan[])();	/* D:29C6  race 1: Elowan */
extern WORD (*script_thrynn[])();	/* D:29DA  race 7: Thrynn */
extern WORD (*script_veloxi[])();	/* D:29F2  race 8: Veloxi */
extern WORD (*script_police[])();	/* D:2A02  race 20: police */

extern VOID game_02f9e(), comm_msg_no_human_aboard(), comm_orbit_permission_ask();
extern WORD comm_script_poll_answer();
extern VOID comm_script_dispatch();

VOID comm_script_dispatch()
{
	WORD (**list)();
	WORD (**p)();

	list = 0;
	switch (comm_race) {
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
	game_02f9e(0);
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
