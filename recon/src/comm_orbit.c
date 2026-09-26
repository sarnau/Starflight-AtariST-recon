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

extern BYTE comm_state;			/* D:C367  0 start 1 waiting 2 run 3 done */
extern WORD comm_timeout;		/* D:C368  time at which the pending question expires */
extern WORD (*comm_handler)();		/* D:1F7C  answer handler of the pending question */
extern UBYTE comm_race;			/* D:C366 */
extern BYTE reply_no;			/* D:9322 */
extern BYTE reply_yes;			/* D:9323 */
extern UBYTE orbit_tries;		/* D:9324 */
extern WORD orbit_number;		/* D:9326 */
extern BYTE orbit_denied;		/* D:BC2B */

extern VOID ov1_07128(), ov1_073a0(), ov1_097be(), ov1_07330(), ov1_0709c(), ov1_073da(), sprintf();
extern WORD game_01186(), rnd();
extern WORD comm_orbit_permission_step();
extern WORD comm_orbit_permission_ask();
extern VOID comm_script_ask();

VOID comm_script_ask(text)
BYTE *text;
{
	ov1_07128();
	ov1_073a0(1);
	ov1_097be(text);
	comm_timeout = game_01186(-1) + (comm_handler == comm_orbit_permission_step ? 15 : 10) * 72;
	comm_state = 1;
}

WORD comm_script_poll_answer(ans)
WORD ans;
{
	WORD r;

	if (ans < 0)
		r = game_01186(-1) > comm_timeout ? 2 : -1;
	else {
		r = ans == 0 ? 1 : 0;
		if (ans >= 2) {
			ov1_0709c(-1);
			comm_state = 3;
		} else {
			ov1_07330(ans == 0 ? reply_no : reply_yes);
			ov1_073da(ans);
		}
	}
	return (r);
}

WORD comm_orbit_permission_ask()
{
	BYTE buf[8];

	if (orbit_tries < 6) {
		sprintf(buf, "%d?", orbit_number = rnd(100) + 1);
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
		if (comm_state == 3 || reply == 2)
			deny = -1;
		else
			deny = reply == 1 ? !lucky : lucky;
	}
	if (deny || orbit_tries >= 5) {
		comm_state = 3;
		sprintf(buf, "Permission to orbit %s", deny ? "denied." : "granted.");
		ov1_073a0(1);
		ov1_097be(buf);
		ov1_0709c(-1);
		if (!deny) {
			orbit_denied = -1;
			ov1_0709c(-1);
		} else {
			orbit_denied = 0;
			ov1_07330(100);
		}
	} else {
		orbit_tries++;
		comm_handler = comm_orbit_permission_ask;
		comm_state = 2;
	}
}
