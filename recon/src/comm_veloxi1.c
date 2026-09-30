/*
 * comm_veloxi1.c - Veloxi script: the demands for the focusing stone and the small egg.
 * Game code.  Original: STARFLT.AGO hunk 0, C:0xC7BA..0xC89C (226 bytes).  The two demands chain into each other through
 * comm_handler (the stone answer continues with the tribute demand of comm_veloxi2.c).
 *
 *   C:0C7BA  comm_veloxi_ask_focusing_stone   if the Ellipsoid (ART_ELLIPSOID) is aboard and the alien is not
 *                                             obsequious: demand it
 *   C:0C7FA  comm_veloxi_stone_answer         yes: take the item; then go on with the tribute
 *   C:0C82C  comm_veloxi_ask_egg              same for the Crystal Orb (ART_CRYSTAL_ORB, the Veloxi's "small egg")
 *   C:0C86A  comm_veloxi_egg_answer           yes: take it; then back to the stone demand
 */
#include "sf.h"
#include "comm.h"
#include "cargo.h"
#include "planet.h"
#include "items.h"

/* data moved here from the data-only modules of the relink */
/* D:222A 110 bytes */
BYTE *veloxi_msg_stone = "Our scanner are show you is have focusing stone of Veloxi. You is immediately giving to Veloxi. Agreeing?";

/* D:2298 151 bytes */
BYTE *veloxi_msg_egg = "Our scanner is show you are have most precious small egg of Veloxi Grand Lovely. You are return immediately, or Veloxi is declaring war. Agreeing?";

/* D:232F 1 bytes - ends the data of this file (alignment of the next pointer) */
BYTE comm_veloxi1_pad = 0;

VOID comm_veloxi_stone_answer(), comm_veloxi_egg_answer();

VOID comm_veloxi_ask_focusing_stone()
{
	if (cargo_hold_amount(OBJ_ARTIFACT, ART_ELLIPSOID) && mood != MOOD_OBSEQUIOUS) {
		comm_handler = comm_veloxi_stone_answer;
		comm_script_ask(veloxi_msg_stone);
		reply_yes = -40;
		reply_no = 50;
	}
}

VOID comm_veloxi_stone_answer(reply)
WORD reply;
{
	comm_state = CS_RUN;
	if (reply == REPLY_YES)
		comm_give_artifact(ART_ELLIPSOID);
	else
		comm_alien_break_off(NULL);
	comm_handler = comm_veloxi_demand_tribute;
}

VOID comm_veloxi_ask_egg()
{
	if (cargo_hold_amount(OBJ_ARTIFACT, ART_CRYSTAL_ORB) && mood != MOOD_OBSEQUIOUS) {
		comm_handler = comm_veloxi_egg_answer;
		comm_script_ask(veloxi_msg_egg);
		reply_yes = 0;
		reply_no = 100;
	}
}

VOID comm_veloxi_egg_answer(reply)
WORD reply;
{
	comm_state = CS_RUN;
	if (reply == REPLY_YES)
		comm_give_artifact(ART_CRYSTAL_ORB);
	else
		comm_alien_break_off(NULL);
	comm_handler = comm_veloxi_ask_focusing_stone;
}
