/*
 * o0_pers_c.c - Personnel, part 3: clearing the panel and training a skill (Once / Fully) inside the training dialog.
 *
 * Original: O00.OVL code hunk, O0:0x25A4..0x29F6 (1106 bytes, six functions; the balance string is in the data hunk: +s).
 * Training costs 300 Mu per session and adds the race's learn rate to the selected skill, up to the racial cap.
 * skillok[0] (D:9DDC) is the selected skill (1..5), skillok[1..5] tell whether skill k can still be trained (0 = yes).
 *
 *   O0:25A4  pers_clear_panel        fill the record / status area                          (Ghidra: personnel_clear_panel)
 *   O0:25C8  pers_update_train_buttons  disable the skills that cannot be trained, select one that can, enable Once /
 *                                    Fully when the account allows 300 Mu                    (personnel_update_train_buttons)
 *   O0:26A4  pers_train_once         one session                                            (personnel_train_once)
 *   O0:27F8  pers_train_fully        as many sessions as needed and affordable              (personnel_train_fully)
 *   O0:295C  pers_next_train         Next record button of the training dialog             (personnel_next_record_train)
 *   O0:29AC  pers_prev_train         Previous record button of the training dialog          (personnel_prev_record_train)
 */
#include "sf.h"
#include "dlgitem.h"
#include "w13_gs.h"

extern WORD pers_cur;		/* D:9DD8 */
extern WORD skillok[];		/* D:9DDC */

WORD crew_race_stat(), pers_skill_cap(), min();
LONG game_state_get_long();
VOID fillrec(), DLItem(), dlgdraw(), game_state_byte_add(), game_state_set_long(), prntat(), pers_show_record();

VOID pers_clear_panel()
{
	fillrec(0x2704, 0x2e92, 0x270e, 0x2f2e, 1);
}

VOID pers_update_train_buttons()
{
	BYTE k, sel;

	sel = 0;
	for (k = 1; k <= 5; k++) {
		DLItem(k, skillok[k] ? DS_DISABLED : DC_DISABLED);
		if (!skillok[k]) {
			if (!sel && skillok[skillok[0]])
				skillok[0] = k;
			sel = -1;
		}
	}
	if (game_state_get_long(GS_CREDITS) < 300)
		sel = 0;
	DLItem(8, sel ? DC_DISABLED : DS_DISABLED);
	DLItem(9, sel ? DC_DISABLED : DS_DISABLED);
	DLItem(skillok[0], 4);
	dlgdraw();
}

VOID pers_train_once()
{
	WORD off, n, rate, cap, race;

	off = pers_cur * CR_SIZE;
	race = gsdata[off + 0x37];
	rate = crew_race_stat(race, 8);
	cap = pers_skill_cap(race, skillok[0] - 1);
	off += skillok[0] - 1;
	n = (cap - gsdata[off + 0x31] + rate - 1) / rate;
	if (n == 0)
		skillok[skillok[0]] = 1;
	if (game_state_get_long(GS_CREDITS) < 300)
		n = 0;
	n = n ? 1 : 0;
	game_state_byte_add(off + 0x31, n * rate);
	if (gsdata[off + 0x31] > cap)
		gsdata[off + 0x31] = cap;
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - (LONG) n * 300);
	pers_show_record(0);
	prntat(0x26fc, 0x2e9c, 0x90, "Balance: %8l Mu", game_state_get_long(GS_CREDITS));
	pers_update_train_buttons();
}

VOID pers_train_fully()
{
	WORD off, n, rate, cap, race;

	off = pers_cur * CR_SIZE;
	race = gsdata[off + 0x37];
	rate = crew_race_stat(race, 8);
	cap = pers_skill_cap(race, skillok[0] - 1);
	off += skillok[0] - 1;
	n = (cap - gsdata[off + 0x31] + rate - 1) / rate;
	if (n == 0)
		skillok[skillok[0]] = 1;
	if (game_state_get_long(GS_CREDITS) < 30000L)
		n = min((WORD) (game_state_get_long(GS_CREDITS) / 300), n);
	game_state_byte_add(off + 0x31, n * rate);
	if (gsdata[off + 0x31] > cap)
		gsdata[off + 0x31] = cap;
	game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - (LONG) n * 300);
	pers_show_record(0);
	prntat(0x26fc, 0x2e9c, 0x90, "Balance: %8l Mu", game_state_get_long(GS_CREDITS));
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
