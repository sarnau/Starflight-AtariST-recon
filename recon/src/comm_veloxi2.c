/*
 * comm_veloxi2.c - Veloxi script: the demand for tribute.
 * Game code.  Original: STARFLT.AGO hunk 0, C:0xCB38..0xCC10 (216 bytes).
 *
 *   C:0CB38  comm_veloxi_demand_tribute   posture 4 or 8 and >= 400 endurium: demand 3 (9) crystals  (Ghidra: comm_veloxi_demand_tribute)
 *   C:0CBA0  comm_veloxi_tribute_answer   yes: remove min(fuel, 30 or 90); done                       (comm_veloxi_tribute_answer)
 */
#include "sf.h"
#include "w11_comm.h"

extern BYTE *veloxi_msg_tribute;	/* D:26B8 */
extern WORD comm_veloxi_tribute_answer();

VOID comm_veloxi_demand_tribute()
{
	WORD have;
	BYTE buf[256];

	if (comm_posture == 4 || comm_posture == 8) {
		if (cargo_have_at_least(400, 6, &have)) {
			sprintf(buf, veloxi_msg_tribute, comm_posture == 8 ? 9 : 3);
			reply_no = 0;
			reply_yes = 100;
			comm_handler = comm_veloxi_tribute_answer;
			comm_script_ask(buf);
		}
	}
}

WORD comm_veloxi_tribute_answer(reply)
WORD reply;
{
	WORD have;

	have = game_033b4(1, 6);
	comm_state = 2;
	if (reply == 1) {
		game_03448(1, 6, -min16(have, comm_posture == 8 ? 90 : 30));
		bridge_draw_status_values(-1);
	} else
		comm_alien_say(0L);
	comm_handler = 0;
	comm_state = 3;
}
