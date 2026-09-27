/*
 * comm_thrynn2.c - Thrynn script: buy an artifact.
 * Game code.  Original: STARFLT.AGO hunk 0, C:0xCC10..0xCDDE (462 bytes).
 *
 *   C:0CC10  comm_thrynn_offer_buy_artifact   walk the cargo list to the (orbit_tries)-th artifact and offer energy crystals for it;
 *                                             the first pass counts the artifacts and gives up at random   (Ghidra: comm_thrynn_offer_buy_artifact)
 *   C:0CD88  comm_thrynn_artifact_answer      yes: pay the crystals and remove the artifact; no: next artifact  (comm_thrynn_artifact_answer)
 *
 * The cargo list functions (game_02f9e ... game_03312) are cargo_select, cargo_cur_type, cargo_next, cargo_has_more, cargo_cur_item,
 * cargo_cur_value, cargo_cur_volume, cargo_cur_name.
 */
#include "sf.h"
#include "w11_comm.h"

/* data moved here from the data-only modules of the relink */
/* D:2776 215 bytes */
BYTE *thrynn_msg_artifact[] = {
	"Our scannerss inndicate that you havve aboard your sship a%s %s. Thiss artifact iss of interesst to uss. We will buy itt from you for %d.%d cubic Arth unit%s of energy crysstalsss. Agreed?",
	"",
	"n",
	"",
	"s"
};

/* D:284D 1 bytes - alignment */
BYTE data_284d = 0;

extern UBYTE orbit_tries;		/* D:9324  also the index of the artifact offered */
extern BYTE *thrynn_msg_artifact[];	/* D:2776  format: article, name, price */
extern BYTE *thrynn_article[];		/* D:277A  { "a", "an" } */
extern BYTE *thrynn_price_suffix[];	/* D:2782 */

extern VOID game_02f9e(), game_0360c();
extern BYTE game_03054(), game_03312(), game_030fe(), game_032c2();
extern BYTE *game_0370c();
extern UWORD game_031b2();
extern WORD game_03158(), max16();
extern BYTE txt_is_vowel();
extern WORD rnd();
extern WORD comm_thrynn_artifact_answer(), comm_thrynn_offer_buy_artifact();

WORD comm_thrynn_offer_buy_artifact()
{
	BYTE *name;
	WORD price;
	BYTE buf[256];
	WORD count;

	if (orbit_tries == 0) {
		game_02f9e(0);
		count = 0;
		do {
			if (game_03054() == 2)
				count++;
			game_032c2();
		} while (game_03312());
		if (count <= rnd(10))
			return;
	}
	count = 0;
	game_02f9e(0);
	do {
		if (game_03054() == 2) {
			if (orbit_tries == count)
				break;
			count++;
		}
		if (!game_032c2() || !game_03312())
			count = -1;
	} while (count >= 0);
	if (orbit_tries == count) {
		orbit_number = game_030fe();
		name = game_0370c();
		trade_pay = price = min16(max16(game_031b2() / 33, 10), cargo_free_space() + game_03158());
		sprintf(buf, thrynn_msg_artifact[0], thrynn_article[txt_is_vowel(*name) ? 1 : 0], name, price / 10, price % 10,
		    thrynn_price_suffix[price > 10 ? 1 : 0]);
		reply_no = 0;
		reply_yes = 5;
		comm_handler = comm_thrynn_artifact_answer;
		comm_script_ask(buf);
	} else {
		comm_handler = 0;
		comm_state = 3;
	}
}

WORD comm_thrynn_artifact_answer(reply)
WORD reply;
{
	if (reply == 1) {
		game_03448(1, 6, trade_pay);
		if (game_033b4(2, orbit_number))
			game_0360c();
		bridge_draw_status_values(-1);
	} else
		orbit_tries++;
	comm_handler = comm_thrynn_offer_buy_artifact;
	comm_state = 2;
}
