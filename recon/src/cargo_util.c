/*
 * cargo_util.c - free cargo space, "is a vowel", a cargo quantity check and the refresh after a trade.
 * Game code.
 *
 * Original: STARFLT.AGO hunk 0, C:0xC3F0..0xC4EE (254 bytes).
 *
 *   C:0C3F0  cargo_free_space      capacity (pods * 500 + 500) minus the mass in cargo list 0    (Ghidra: cargo_free_space)
 *   C:0C416  txt_is_vowel          toupper(c) is one of A E I O U                                (txt_is_vowel)
 *   C:0C460  cargo_have_at_least   *out = quantity of item in category 1; quantity >= min        (cargo_have_at_least)
 *   C:0C490  comm_give_artifact      refresh the cargo lists and the status panel after a trade; for race 8 item 1 redraw   (comm_give_artifact)
 */
#include "sf.h"
#include "artifact.h"
#include "bridge.h"
#include "cargo.h"
#include "sys.h"
#include "race.h"
#include "items.h"

extern UBYTE comm_race_id;			/* D:C366  race code of the alien in contact */


WORD cargo_free_space()
{
	return (gs_pods * 500 + 500 - cargo_used_volume(INV_HOLD));
}

BYTE txt_is_vowel(c)
BYTE c;
{
	c = toupper(c);
	return (c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U');
}

BYTE cargo_have_at_least(min, item, out)
WORD min;
WORD item;
WORD *out;
{
	*out = cargo_hold_amount(OBJ_MINERAL, item);
	return (*out >= min);
}

VOID comm_give_artifact(item)
WORD item;
{
	cargo_hold_amount(OBJ_ARTIFACT, item);
	cargo_remove_cur();
	bridge_draw_status_values(-1);
	if (comm_race_id == COMM_VELOXI && item == ART_CRYSTAL_ORB) {
		artifact_table_rewind();
		artifact_table_add(0xa5, 0x84, 1, 0x3c, 0x5a, 0x2f, OBJ_ARTIFACT, ART_CRYSTAL_ORB);
	}
}
