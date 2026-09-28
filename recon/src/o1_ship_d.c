/*
 * o1_ship_d.c - the HEAL panel: crew health bars, starting a treatment, the healing tick.
 *
 * Original: O01.OVL (unit O1), 0x3A30..0x3FE4.  Strings inline in the code (no +Q).
 * gs = D:A1CC (the ship's game-state record): the word at gs[0x248 + 2*n] is the offset of crew member n's record (name at
 * +0x22, health byte at +0x36); heal_target (D:5216) = crew member being treated + 1 (0 none), so the crew word of the
 * target is gs[0x246 + 2*heal_target].  The doctor's skill byte is gs[doctor_off + 0x35].
 *
 *   O1:3A30  ship_heal_screen   the HEAL panel: six health bars, redrawn at most every 0x48 ticks
 *   O1:3C4C  ship_heal_begin    start treating the selected crew member
 *   O1:3DBE  ship_heal_tick     heal the target (and, more slowly, the other crew that share a record) using the doctor's skill
 */
#include "sf.h"
#include "bridge.h"
#include "gfx.h"
#include "gs.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"

/* data moved here from the data-only modules of the relink */
/* D:5230 4 bytes */
LONG heal_next = 0;

extern LONG heal_next;			/* D:5230 */
extern WORD doctor_off;			/* D:A41E offset of the doctor's crew record in gs */

VOID ship_heal_screen()
{
	WORD i, col, k, eff;
	BYTE *name;
	BYTE buf[10];

	if (timrd() < heal_next)
		return;
	heal_next = timrd() + 0x48;
	scrcopy();
	setshow(0);
	Tdraw(0x1f42, 0x2ee0, 1, 3);
	txtfgbg(7, 1);
	txtpos(0x1f46, 0x2ef8);
	txtprnt("HEAL");
	txtfgbg(0, 1);
	for (i = 0; i <= 5; i++) {
		if (gsdata[*(WORD *) &gsdata[i * 2 + GS_POSTS] + CREW_VITALITY]) {
			if (ui_get_list_sel() - 1 == i)
				col = -1;
			else
				col = -2;
			name = game_state_ptr(*(WORD *) &gsdata[i * 2 + GS_POSTS] + CREW_NAME);
			if (strlen(name) <= 9)
				prntat(i * 4 + 0x1f4c, 0x2f08 - strlen(name) * 4, col, "%s:", name);
			else {
				for (k = 0; k < 9; k++)
					buf[k] = name[k];
				buf[9] = 0;
				prntat(i * 4 + 0x1f4c, 0x2ee4, col, "%s:", buf);
			}
			eff = gsdata[*(WORD *) &gsdata[i * 2 + GS_POSTS] + CREW_VITALITY];
			if (eff == 100)
				col = 5;
			else if (eff >= 50)
				col = 4;
			else
				col = 2;
			fillrec(i * 4 + 0x1f4d, 0x2f0d, i * 4 + 0x1f4f, eff * 2 / 7 + 0x2f0d, col);
		}
	}
	txtfgbg(0, 6);
	scrflip();
	setshow(-1);
}

VOID ship_heal_begin()
{
	WORD who, health;
	BYTE *name;

	if (!ship_any_crew_injured()) {
		tw_clear();
		tw_printf("No crew members injured\n");
		return;
	}
	tw_clear();
	who = ui_get_list_sel() - 1;
	health = gsdata[*(WORD *) &gsdata[who * 2 + GS_POSTS] + CREW_VITALITY];
	name = game_state_ptr(*(WORD *) &gsdata[who * 2 + GS_POSTS] + CREW_NAME);
	if (health >= 100) {
		tw_printf("%s is not injured\n", name);
		return;
	}
	if (health <= 0) {
		tw_printf("%s is dead\n", name);
		return;
	}
	if (*(WORD *) &gsdata[heal_target * 2 + (GS_POSTS - 2)] == *(WORD *) &gsdata[who * 2 + GS_POSTS])
		tw_printf("Already treating %s. \n", name);
	else if (health < 100) {
		tw_printf("Beginning treatment of %s\n", name);
		heal_target = who + 1;
	}
	txtfgbg(0, 6);
}

VOID ship_heal_tick()
{
	WORD off, amt, i, j;
	BYTE *name;

	amt = gsdata[doctor_off + CREW_MEDICINE];
	amt = (amt + 0x19) * 2 / 50;
	if (heal_target) {
		off = *(WORD *) &gsdata[heal_target * 2 + (GS_POSTS - 2)] + CREW_VITALITY;
		name = game_state_ptr(*(WORD *) &gsdata[heal_target * 2 + (GS_POSTS - 2)] + CREW_NAME);
		if (gsdata[off]) {
			gsdata[off] = gsdata[off] + amt;
			tw_printf("Healing %s\n", name);
			if (gsdata[off] >= 100) {
				gsdata[off] = 100;
				tw_printf("%s is healed\n", name);
				heal_target = 0;
			}
		}
	}
	amt = (amt + 1) / 2;
	for (i = 0; i <= 5; i++) {
		if (heal_target - 1 == i)
			continue;
		for (j = 0; j < i && *(WORD *) &gsdata[i + i + GS_POSTS] != *(WORD *) &gsdata[j + j + GS_POSTS]; j++)
			;
		if (j < i)
			continue;
		off = *(WORD *) &gsdata[i * 2 + GS_POSTS] + CREW_VITALITY;
		if (gsdata[off] > 0 && gsdata[off] < 100) {
			gsdata[off] = gsdata[off] + amt;
			if (gsdata[off] >= 100) {
				gsdata[off] = 100;
				name = game_state_ptr(*(WORD *) &gsdata[i * 2 + GS_POSTS] + CREW_NAME);
				tw_printf("%s is healed\n", name);
			}
		}
	}
}
