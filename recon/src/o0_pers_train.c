/*
 * o0_pers_train.c - Personnel, part 3: clearing the panel and training a skill (Once / Fully) inside the training dialog.
 *
 * Original: O00.OVL code hunk, O0:0x25A4..0x29F6 (1106 bytes, six functions; the balance string is in the data hunk: +s).
 * Training costs 300 Mu per session and adds the race's learn rate to the selected skill, up to the racial cap.
 * skilldone[0] (D:9DDC) is the selected skill (its item PTR_SKILL1..PTR_SKILL5, the var of the radio group PTR_SKILLS),
 * skilldone[PTR_SKILL1..PTR_SKILL5] tell whether that skill can still be trained (0 = yes).
 *
 *   O0:25A4  pers_clear_buttons        fill the record / status area                          (Ghidra: personnel_clear_panel)
 *   O0:25C8  pers_update_train_buttons  disable the skills that cannot be trained, select one that can, enable Once /
 *                                    Fully when the account allows 300 Mu                    (personnel_update_train_buttons)
 *   O0:26A4  pers_train_once         one session                                            (personnel_train_once)
 *   O0:27F8  pers_train_fully        as many sessions as needed and affordable              (personnel_train_fully)
 *   O0:295C  pers_next_train         Next record button of the training dialog             (personnel_next_record_train)
 *   O0:29AC  pers_prev_train         Previous record button of the training dialog          (personnel_prev_record_train)
 */
#include "sf.h"
#include "dlgitem.h"
#include "gs.h"
#include "gfx.h"
#include "port.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"

VOID pers_clear_buttons()
{
	fillrec(AT_FAR(-12), AT_MID(-78), AT_FAR(-2), AT_MID(78), CLR_WHITE);
}

VOID pers_update_train_buttons()
{
	BYTE k, sel;

	sel = 0;
	for (k = PTR_SKILL1; k <= PTR_SKILL5; k++) {
		DLItem(k, skilldone[k] ? DS_DISABLED : DC_DISABLED);
		if (!skilldone[k]) {
			if (!sel && skilldone[skilldone[0]])
				skilldone[0] = k;
			sel = -1;
		}
	}
	if (game_state_get_long(GS_CREDITS) < 300)
		sel = 0;
	DLItem(PTR_ONCE, sel ? DC_DISABLED : DS_DISABLED);
	DLItem(PTR_FULLY, sel ? DC_DISABLED : DS_DISABLED);
	DLItem(skilldone[0], DM_RUN);
	dlgdraw();
}

VOID pers_train_once()
{
	WORD off, n, rate, cap, race;

	off = pers_cur * CR_SIZE;
	race = gsdata[off + CREW_RACE];
	rate = crew_race_stat(race, RSTAT_LEARN);
	cap = pers_skill_cap(race, skilldone[0] - PTR_SKILL1);
	off += skilldone[0] - PTR_SKILL1;
	n = (cap - gsdata[off + CREW_SCIENCE] + rate - 1) / rate;
	if (n == 0)
		skilldone[skilldone[0]] = 1;
	if (game_state_get_long(GS_CREDITS) < 300)
		n = 0;
	n = n ? 1 : 0;
	game_state_byte_add(off + CREW_SCIENCE, n * rate);
	if (gsdata[off + CREW_SCIENCE] > cap)
		gsdata[off + CREW_SCIENCE] = cap;
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - (LONG) n * 300);
	pers_show_record(0);
	prntat(AT_FAR(-20), AT_MID(-68), INK(CLR_BLACK, CLR_GREY), "Balance: %8l Mu", game_state_get_long(GS_CREDITS));
	pers_update_train_buttons();
}

VOID pers_train_fully()
{
	WORD off, n, rate, cap, race;

	off = pers_cur * CR_SIZE;
	race = gsdata[off + CREW_RACE];
	rate = crew_race_stat(race, RSTAT_LEARN);
	cap = pers_skill_cap(race, skilldone[0] - PTR_SKILL1);
	off += skilldone[0] - PTR_SKILL1;
	n = (cap - gsdata[off + CREW_SCIENCE] + rate - 1) / rate;
	if (n == 0)
		skilldone[skilldone[0]] = 1;
	if (game_state_get_long(GS_CREDITS) < 30000L)
		n = min((WORD) (game_state_get_long(GS_CREDITS) / 300), n);
	game_state_byte_add(off + CREW_SCIENCE, n * rate);
	if (gsdata[off + CREW_SCIENCE] > cap)
		gsdata[off + CREW_SCIENCE] = cap;
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - (LONG) n * 300);
	pers_show_record(0);
	prntat(AT_FAR(-20), AT_MID(-68), INK(CLR_BLACK, CLR_GREY), "Balance: %8l Mu", game_state_get_long(GS_CREDITS));
	pers_update_train_buttons();
}

VOID pers_next_train(arg)
WORD arg;
{
	if (pers_cur >= 0) {
		if (pers_cur < 25 && gsdata[(pers_cur + 1) * CR_SIZE + GS_CREW])
			pers_cur++;
		else
			pers_cur = 0;
		pers_show_record(arg >= 0 ? 1 : 0);
	}
	pers_update_train_buttons();
}

VOID pers_prev_train(arg)
WORD arg;
{
	if (pers_cur >= 0) {
		if (pers_cur > 0)
			pers_cur--;
		else
			for (pers_cur = 24; !gsdata[pers_cur * CR_SIZE + GS_CREW]; pers_cur--)
				;
		pers_show_record(-1);
	}
	pers_update_train_buttons();
}
