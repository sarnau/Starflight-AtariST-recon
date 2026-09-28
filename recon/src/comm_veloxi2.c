/*
 * comm_veloxi2.c - Veloxi script: the demand for tribute.
 * Game code.  Original: STARFLT.AGO hunk 0, C:0xCB38..0xCC10 (216 bytes).
 *
 *   C:0CB38  comm_veloxi_demand_tribute   the alien neutral or hostile and >= 400 Endurium: demand 3 (9) crystals  (Ghidra: comm_veloxi_demand_tribute)
 *   C:0CBA0  comm_veloxi_tribute_answer   yes: remove min(fuel, 30 or 90); done                       (comm_veloxi_tribute_answer)
 */
#include "sf.h"
#include "comm.h"
#include "bridge.h"
#include "cargo.h"
#include "sys.h"
#include "items.h"

/* data moved here from the data-only modules of the relink */
/* D:26B8 189 bytes */
BYTE *veloxi_msg_tribute = "The you aliens trespassing in ours the space. Most gracious grossness of august Queen perhaps forgiving if you are pay tribute of %d Arth energy crystals right away, by Jove. Agreeing?";

/* D:2775 1 bytes - alignment */
BYTE comm_veloxi2_pad = 0;

extern BYTE *veloxi_msg_tribute;	/* D:26B8 */
extern WORD comm_veloxi_tribute_answer();

WORD comm_veloxi_demand_tribute()
{
	WORD have;
	BYTE buf[256];

	if (mood == MOOD_NEUTRAL || mood == MOOD_HOSTILE) {
		if (cargo_have_at_least(400, 6, &have)) {
			sprintf(buf, veloxi_msg_tribute, mood == MOOD_HOSTILE ? 9 : 3);
			reply_yes = 0;
			reply_no = 100;
			comm_handler = comm_veloxi_tribute_answer;
			comm_script_ask(buf);
		}
	}
}

WORD comm_veloxi_tribute_answer(reply)
WORD reply;
{
	WORD have;

	have = cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM);
	comm_state = CS_RUN;
	if (reply == REPLY_YES) {
		cargo_add(OBJ_MINERAL, MIN_ENDURIUM, -min(have, mood == MOOD_HOSTILE ? 90 : 30));
		bridge_draw_status_values(-1);
	} else
		comm_alien_break_off(NULL);
	comm_handler = 0;
	comm_state = CS_DONE;
}
