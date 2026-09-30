/*
 * o0_ship_buy.c - Ship Configuration, part 2: buying / selling a part and the ship sheet.
 *
 * Original: O00.OVL code hunk, O0:0x3882..0x3C70 (1006 bytes, three functions; strings and the class name table in the data
 * hunk: +s).  ship_transaction ends with a `bsr.b' to ship_draw_stats, which starts with a `bsr.b' to ship_show_balance
 * (one file).
 *
 *   O0:3882  ship_transaction   the action button of the chooser: buy or sell the selected part / class, update credits,
 *                               class, condition (100), armor points and shield energy; redraw
 *   O0:3A7C  ship_show_balance  "Your account balance is: %l Mu" on the message strip
 *   O0:3A9A  ship_draw_stats    the ship sheet: name, pods, the five class names, mass, acceleration, Endurium, and the
 *                               picture of the ship with its parts
 *
 * classname[] (D:45D6): "None", "Class 1" .. "Class 5" (7 characters each).
 */
#include "sf.h"
#include "gs.h"
#include "cargo.h"
#include "dlgitem.h"
#include "gfx.h"
#include "port.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "items.h"

BYTE *classname[] = {
	"None   ", "Class 1", "Class 2", "Class 3", "Class 4", "Class 5"
};


VOID ship_transaction(item)
WORD item;
{
	LONG price;
	WORD part, cls;

	part = DLGet(SPI_PARTS, DA_W);
	cls = DLGet(SPI_CLASSES, DA_W);
	if (part <= 1)
		price = POD_PRICE;
	else if (shipbuying)
		price = (LONG) partprice[part - 2][cls - 1] * 100;
	else {
		cls = GSB(part + part);	/* the dialog's part n: 2 * n is its class byte */
		price = (LONG) partprice[part - 2][cls - 1] * GSB(part + part + 1) / SHIP_MARGIN_PCT * 100;
	}
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) + (shipbuying ? -price : price));
	if (part <= 1)
		game_state_byte_add(GS_PODS, shipbuying ? 1 : -1);
	else {
		part += part - 4;		/* the dialog's parts 2..6 are PART_ENGINE..PART_LASER: now the offset
						   from GS_ENGINE */
		if (shipbuying) {
			GSB(part + GS_ENGINE) = cls;
			if (part == 2 * PART_ARMOR)
				game_state_set_word(GS_ARMORPTS, cls * ARMOR_PER_CLASS);
			else if (part == 2 * PART_SHIELD)
				game_state_set_word(GS_SHIELDEN, SHIELD_ENERGY(gs.shield_class));
			GSB(part + GS_ENGINE_COND) = COND_FULL;
		} else {
			GSB(part + GS_ENGINE) = 0;
			if (part == 2 * PART_ARMOR)
				game_state_set_word(GS_ARMORPTS, 0);
			else {
				if (part == 2 * PART_SHIELD)
					game_state_set_word(GS_SHIELDEN, 0);
				GSB(part + GS_ENGINE_COND) = 0;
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
	prntat(AT_MID(-34), AT_MID(24), TX_INVERSE, "%0s%( %)", game_state_ptr(GS_SHIPNAME),
	    SHIPNAME_LEN - strlen(game_state_ptr(GS_SHIPNAME)));
	prntat(AT_MID(-28), AT_MID(56), TX_INVERSE, "%d ", gs.pods);
	for (i = 0; i < 2 * NPARTS; i += 2)
		prntat(i + i + AT_MID(-22), AT_MID(48), TX_INVERSE, classname[GSB(i + GS_ENGINE)]);
	prntat(AT_MID(26), AT_MID(32), TX_INVERSE, "%3d", shipmass());
	prntat(AT_MID(30), AT_MID(60), TX_INVERSE, "%2d", shipaccel());
	prntat(AT_MID(36), AT_MID(44), TX_INVERSE, "%3d.%01d", cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM) / 10,
	    cargo_hold_amount(OBJ_MINERAL, MIN_ENDURIUM) % 10);
	fillrec(AT_MID(-2), AT_MID(8), AT_MID(26), AT_MID(76), CLR_WHITE);
	Tdraw(AT_MID(-2), AT_MID(8), TG_SCREEN, PORT_SHIP);
	if (gs.shield_class)
		Tdraw(AT_MID(-2), AT_MID(8), TG_SCREEN, PORT_SHIP_SHIELD);
	if (gs.missile_class)
		Tdraw(AT_MID(-2), AT_MID(8), TG_SCREEN, PORT_SHIP_MISSILES);
	if (gs.laser_class)
		Tdraw(AT_MID(-2), AT_MID(8), TG_SCREEN, PORT_SHIP_LASER);
	for (i = gs.pods; i > 0; i--)
		Tdraw(AT_MID(-2), AT_MID(8), TG_SCREEN, i + (PORT_SHIP_POD1 - 1));
}
