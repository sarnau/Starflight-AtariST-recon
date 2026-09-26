/*
 * o0_ship_b.c - Ship Configuration, part 2: buying / selling a part and the ship sheet.
 *
 * Original: O00.OVL code hunk, O0:0x3882..0x3C70 (1006 bytes, three functions; strings and the class name table in the data
 * hunk: +s).  ship_transaction ends with a `bsr.b' to ship_draw_stats, which starts with a `bsr.b' to ship_show_balance (one file).
 *
 *   O0:3882  ship_transaction   the action button of the chooser: buy or sell the selected part / class, update credits,
 *                               class, condition (100), armor points and shield energy; redraw   (Ghidra: shipcfg_do_transaction)
 *   O0:3A7C  ship_show_balance  "Your account balance is: %l Mu" on the message strip           (shipcfg_show_balance)
 *   O0:3A9A  ship_draw_stats    the ship sheet: name, pods, the five class names, mass, acceleration, Endurium, and the
 *                               picture of the ship with its parts                               (shipcfg_draw_ship_stats)
 *
 * classname[] (D:45D6): "None", "Class 1" .. "Class 5" (7 characters each).
 */
#include "sf.h"
#include "w13_gs.h"

extern WORD partprice[5][5];	/* D:458A (o0_ship_a) */
extern BYTE shipbuying;		/* D:9DE8 */

BYTE *classname[] = {
	"None   ", "Class 1", "Class 2", "Class 3", "Class 4", "Class 5"
};

WORD dlgget(), strlen(), shipmass(), shipaccel(), cargo_hold_amount();
LONG game_state_get_long();
BYTE *game_state_ptr();
VOID game_state_set_long(), game_state_byte_add(), game_state_set_word(), ship_show_prices(), scrcopy(), setshow();
VOID scrflip(), msg(), prntat(), fillrec(), Tdraw();
VOID ship_show_balance(), ship_draw_stats();

VOID ship_transaction(item)
WORD item;
{
	LONG price;
	WORD part, cls;

	part = dlgget(2, 0x24);
	cls = dlgget(9, 0x24);
	if (part <= 1)
		price = 500;
	else if (shipbuying)
		price = (LONG) partprice[part - 2][cls - 1] * 100;
	else {
		cls = gsdata[part + part];
		price = (LONG) partprice[part - 2][cls - 1] * gsdata[part + part + 1] / 105 * 100;
	}
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) + (shipbuying ? -price : price));
	if (part <= 1)
		game_state_byte_add(0xe, shipbuying ? 1 : -1);
	else {
		part += part - 4;
		if (shipbuying) {
			gsdata[part + 4] = cls;
			if (part == 4)
				game_state_set_word(GS_ARMORPTS, cls * 300);
			else if (part == 2)
				game_state_set_word(GS_SHIELDEN, gs_shield * gs_shield * 500);
			gsdata[part + 5] = 100;
		} else {
			gsdata[part + 4] = 0;
			if (part == 4)
				game_state_set_word(GS_ARMORPTS, 0);
			else {
				if (part == 2)
					game_state_set_word(GS_SHIELDEN, 0);
				gsdata[part + 5] = 0;
			}
		}
	}
	ship_show_prices();
	scrcopy();
	setshow(0);
	ship_draw_stats();
	scrflip();
	setshow(-1);
}

VOID ship_show_balance()
{
	msg("Your account balance is: %l Mu", game_state_get_long(GS_CREDITS));
}

VOID ship_draw_stats()
{
	WORD i;

	ship_show_balance();
	prntat(0x2ebe, 0x2ef8, -2, "%0s%( %)", game_state_ptr(GS_SHIPNAME), 13 - strlen(game_state_ptr(GS_SHIPNAME)));
	prntat(0x2ec4, 0x2f18, -2, "%d ", gs_pods);
	for (i = 0; i < 10; i += 2)
		prntat(i + i + 0x2eca, 0x2f10, -2, classname[gsdata[i + 4]]);
	prntat(0x2efa, 0x2f00, -2, "%3d", shipmass());
	prntat(0x2efe, 0x2f1c, -2, "%2d", shipaccel());
	prntat(0x2f04, 0x2f0c, -2, "%3d.%01d", cargo_hold_amount(1, 6) / 10, cargo_hold_amount(1, 6) % 10);
	fillrec(0x2ede, 0x2ee8, 0x2efa, 0x2f2c, 1);
	Tdraw(0x2ede, 0x2ee8, 1, 7);
	if (gs_shield)
		Tdraw(0x2ede, 0x2ee8, 1, 10);
	if (gs_missile)
		Tdraw(0x2ede, 0x2ee8, 1, 8);
	if (gs_laser)
		Tdraw(0x2ede, 0x2ee8, 1, 9);
	for (i = gs_pods; i > 0; i--)
		Tdraw(0x2ede, 0x2ee8, 1, i + 10);
}
