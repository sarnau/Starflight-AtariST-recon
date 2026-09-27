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
/* D:2776 20 bytes (the format string, the "a"/"an" article and the "unit"/"units" plural suffix are one array in the
 * original, not three separate ones -- what used to be called thrynn_article and thrynn_price_suffix is just the tail
 * of it, D:277A and D:2782); the string bytes themselves (215 bytes) are pooled separately, after the code (+S) */
struct {
	BYTE *fmt;
	BYTE *article[2];
	BYTE *price_suffix[2];
} thrynn_msg_artifact = {
	"Our scannerss inndicate that you havve aboard your sship a%s %s. Thiss artifact iss of interesst to uss. We will buy itt from you for %d.%d cubic Arth unit%s of energy crysstalsss. Agreed?",
	{ "", "n" },
	{ "", "s" }
};

/* D:284D 1 bytes - alignment */
BYTE data_284d = 0;

extern UBYTE orbit_tries;		/* D:9324  also the index of the artifact offered */

extern VOID cargo_select(), cargo_remove_cur();
extern BYTE cargo_cur_type(), cargo_has_more(), cargo_cur_item(), cargo_next();
extern BYTE *cargo_cur_name();
extern UWORD cargo_cur_value();
extern WORD cargo_cur_volume(), max();
extern BYTE txt_is_vowel();
extern WORD rand();
extern WORD comm_thrynn_artifact_answer(), comm_thrynn_offer_buy_artifact();

WORD comm_thrynn_offer_buy_artifact()
{
	BYTE *name;
	WORD price;
	BYTE buf[256];
	WORD count;

	if (orbit_tries == 0) {
		cargo_select(0);
		count = 0;
		do {
			if (cargo_cur_type() == 2)
				count++;
			cargo_next();
		} while (cargo_has_more());
		if (count <= rand(10))
			return;
	}
	count = 0;
	cargo_select(0);
	do {
		if (cargo_cur_type() == 2) {
			if (orbit_tries == count)
				break;
			count++;
		}
		if (!cargo_next() || !cargo_has_more())
			count = -1;
	} while (count >= 0);
	if (orbit_tries == count) {
		orbit_number = cargo_cur_item();
		name = cargo_cur_name();
		trade_pay = price = min(max(cargo_cur_value() / 33, 10), cargo_free_space() + cargo_cur_volume());
		sprintf(buf, thrynn_msg_artifact.fmt, thrynn_msg_artifact.article[txt_is_vowel(*name) ? 1 : 0], name, price / 10, price % 10,
		    thrynn_msg_artifact.price_suffix[price > 10 ? 1 : 0]);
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
		cargo_add(1, 6, trade_pay);
		if (cargo_hold_amount(2, orbit_number))
			cargo_remove_cur();
		bridge_draw_status_values(-1);
	} else
		orbit_tries++;
	comm_handler = comm_thrynn_offer_buy_artifact;
	comm_state = 2;
}
