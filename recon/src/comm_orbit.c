/*
 * comm_orbit.c - the scripted-question mechanism of the special-alien dialogue and the "Permission to orbit" script.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xC5B0..0xC7BA (522 bytes).
 *
 *   C:0C5B0  comm_script_ask              show a question, arm the answer timeout, comm state 1            (Ghidra: comm_script_ask)
 *   C:0C5FC  comm_script_poll_answer      poll: -1 no answer yet / 2 timeout / 1 yes / 0 no                (comm_script_poll_answer)
 *   C:0C678  comm_orbit_permission_ask    ask "%d?" (random number) up to 6 times                          (comm_orbit_permission_ask)
 *   C:0C6C8  comm_orbit_permission_step   answer handler: prints "Permission to orbit ... denied./granted." (comm_orbit_permission_step)
 *
 * comm_handler (D:1F7C) is the function called with the answer of the pending question.  The random number is denied when it is
 * divisible by 6 and the player says yes (or not divisible and the player says no).
 */
#include "sf.h"
#include "comm.h"
#include "gs.h"
#include "sys.h"
#include "bridge.h"

extern UBYTE comm_race;			/* D:C366 */

extern VOID comm_print_yes_no();
extern WORD comm_orbit_permission_step();

VOID comm_script_ask(text)
BYTE *text;
{
	comm_select_alien_side();
	comm_print_speaker_header(1);
	cm_expand(text);
	comm_reply_deadline = timer_fires(-1) + (comm_handler == comm_orbit_permission_step ? 15 : 10) * 72;
	comm_state = CS_WAIT;
}

WORD comm_script_poll_answer(ans)
WORD ans;
{
	WORD r;

	if (ans < 0)
		r = timer_fires(-1) > comm_reply_deadline ? REPLY_TIMEOUT : REPLY_NONE;
	else {
		r = ans == CMD_YES ? REPLY_YES : REPLY_NO;
		if (ans >= CMD_ANSWER_TERMINATE) {
			comm_set_ended(-1);
			comm_state = CS_DONE;
		} else {
			comm_change_attitude(ans == CMD_YES ? reply_no : reply_yes);
			comm_print_yes_no(ans);
		}
	}
	return (r);
}

WORD comm_orbit_permission_ask()
{
	BYTE buf[8];

	if (orbit_tries < 6) {
		sprintf(buf, "%d?", orbit_number = rand(100) + 1);
		reply_yes = 0;
		reply_no = 0;
		comm_handler = comm_orbit_permission_step;
		comm_script_ask(buf);
	} else
		comm_handler = 0;
}

WORD comm_orbit_permission_step(reply)
WORD reply;
{
	BYTE buf[30];
	BYTE deny;
	BYTE lucky;

	deny = 0;
	if (orbit_tries < 6) {
		lucky = orbit_number % 6 == 0;
		if (comm_state == CS_DONE || reply == REPLY_TIMEOUT)
			deny = -1;
		else
			deny = reply == REPLY_YES ? !lucky : lucky;
	}
	if (deny || orbit_tries >= 5) {
		comm_state = CS_DONE;
		sprintf(buf, "Permission to orbit %s", deny ? "denied." : "granted.");
		comm_print_speaker_header(1);
		cm_expand(buf);
		comm_set_ended(-1);
		if (!deny) {
			comm_orbit_granted = -1;
			comm_set_ended(-1);
		} else {
			comm_orbit_granted = 0;
			comm_change_attitude(100);
		}
	} else {
		orbit_tries++;
		comm_handler = comm_orbit_permission_ask;
		comm_state = CS_RUN;
	}
}
