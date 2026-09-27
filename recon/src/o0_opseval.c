/*
 * o0_opseval.c - Operations building, part 2: the planet evaluation report and the building's entry screen.
 *
 * Original: O00.OVL code hunk, O0:0x0BFE..0x119E (1440 bytes, four functions; strings are in the data hunk: +s).
 *
 *   O0:0BFE  ops_evaluations_header   title "Evaluations", the date, clear the message window          (Ghidra: ops_evaluations_header)
 *   O0:0C6C  ops_pop_message_window   msgclose, then an empty stub                                     (ops_pop_message_window)
 *   O0:0C7C  ops_evaluations_report   Interstel's answer to up to 10 pending planet recommendations
 *                                     (bonus / fines), the terrain vehicle fine, the towing fine and the sun-stable
 *                                     award; logs the balance change in the bank                       (ops_evaluations_report)
 *   O0:10A8  ops_screen               Interstel Orbital Division banner, report, then the Messages screen; 8 = leave
 *
 * The recommendation records are struct evalrec (w13_gs.h) at GS+0xB76.
 */
#include "sf.h"
#include "w13_gs.h"

VOID screen_title(), date_decode(), prntat(), palette_reset(), setshow(), tw_init(), msgclose(), tw_noop();
VOID tw_printf(), msgfront(), kbwait(), tw_clear(), start_song(), game_state_set_long(), game_state_bit_set();
VOID stamp_clear(), bank_log_transaction(), sndstop(), fillrec(), tiletext(), Tdraw(), TPallette();
LONG game_state_get_long(), stamp_get();
BYTE *game_state_ptr();
WORD ops_messages_screen();

VOID ops_evaluations_header()
{
	WORD y, m, d;

	screen_title("Evaluations");
	date_decode(-1, &y, &m, &d);
	prntat(0x1f41, 0x2ef8, 0x60, "%02d-%02d-%04d", d, m, y);
	palette_reset();
	setshow(-1);
	tw_init(0x1f4e, 0x1f44, 0x12, 0x26, 1, 0);
}

VOID ops_pop_message_window()
{
	msgclose();
	tw_noop();
}

VOID ops_evaluations_report()
{
	LONG credits0;
	WORD y, m, d, nreason, pages;
	LONG amt;
	BYTE fined;
	struct evalrec *rec;

	fined = 0;
	credits0 = game_state_get_long(0x1e);
	pages = 0;
	rec = (struct evalrec *) game_state_ptr(GS_EVAL);
	for (; pages < 10 && rec->er_x > 0; rec++) {
		if (pages == 0)
			ops_evaluations_header();
		else {
			msgfront("Click mouse to continue");
			kbwait();
			tw_clear();
		}
		pages++;
		date_decode(rec->er_date, &y, &m, &d);
		tw_printf("RECOMMENDATION: %d\n", pages);
		tw_printf("DATE: %02d-%02d-%04d\n", d, m, y);
		tw_printf("SYSTEM: %d %d\n", rec->er_x, rec->er_y);
		tw_printf("ORBIT: %d\n", rec->er_orbit);
		tw_printf("NAME: %s\n", rec->er_name);
		tw_printf("EVALUATION: ");
		if (rec->er_hazard == 0) {
			if (rec->er_rating <= 8)
				tw_printf("This planet proved to be suitable for colonization.\n");
			else {
				tw_printf("Good Work!  You have located an optimal planet.\n");
				start_song(5);
			}
			amt = (LONG) rec->er_rating * 5000;
			tw_printf("You have earned a bonus of %l MU's for this recommendation.\n", amt);
		} else {
			tw_printf("Due to ");
			nreason = 0;
			if (rec->er_hazard & 1) {
				tw_printf("extreme heat ");
				nreason++;
			}
			if (rec->er_hazard & 2) {
				if (nreason)
					tw_printf("and ");
				tw_printf("extreme cold ");
				nreason++;
			}
			if (rec->er_hazard & 4) {
				if (nreason)
					tw_printf("and ");
				tw_printf("crushing gravity ");
				nreason++;
			}
			if (rec->er_hazard & 8) {
				if (nreason)
					tw_printf("and ");
				tw_printf("violent storms ");
				nreason++;
			}
			if (rec->er_hazard & 0x10) {
				if (nreason)
					tw_printf("and ");
				tw_printf("lack of oxygen ");
				nreason++;
			}
			if (rec->er_hazard & 0x20) {
				if (nreason)
					tw_printf("and ");
				tw_printf("lack of water ");
				nreason++;
			}
			tw_printf("this planet proved unsuitable for colonization.\n");
			if (!gs_warned) {
				fined = -1;
				tw_printf("You have been fined 100 MU's.  ");
				tw_printf("This is only a warning; your next fine will be heavy!\n");
			} else {
				amt = (LONG) nreason * 10000;
				tw_printf("You have been fined %l MU's.\n", amt);
			}
		}
		game_state_bit_set(GS_EVALDONE, rec->er_index);
		rec->er_x = 0;
	}
	if (pages) {
		msgfront("Click mouse to continue");
		kbwait();
		tw_clear();
	} else if (gs_tvlost)
		ops_evaluations_header();
	if (gs_tvlost) {
		tw_printf("SUPPLEMENTAL EVALUATION\n");
		tw_printf("SUBJECT: Loss of Terrain Vehicle\n");
		tw_printf("Due to your negligence, you ship is no longer equipped with a terrain vehicle.  ");
		tw_printf("A new one is currently being installed, for which you are being fined 10,000 MU.\n");
		game_state_set_long(0x1e, game_state_get_long(0x1e) - 10000);
		gs_tvlost = 0;
		msgfront("Click mouse to continue");
		kbwait();
		tw_clear();
		pages++;
	}
	if (stamp_get()) {
		if (pages == 0)
			ops_evaluations_header();
		tw_printf("SUPPLEMENTAL EVALUATION\n");
		tw_printf("SUBJECT: Towing Charges\n");
		tw_printf("I.S. Corp. Reg. 12A-7312 Emergency Distress Calls:\n");
		tw_printf("Captain and crew of any vessel invoking emergency distress call shall be liable ");
		tw_printf("for all costs incurred by Interstel Corp. as a result of rescue operation initiated on behalf of said crew.\n");
		tw_printf("You have been fined %l MU.\n", stamp_get());
		stamp_clear(0);
		kbwait();
		msgfront("Click mouse to continue");
		tw_clear();
		pages++;
	}
	if (gs_sunstable) {
		if (pages == 0)
			ops_evaluations_header();
		tw_printf("Congratulations!  As a result of your efforts, our sun is once again stable.  ");
		tw_printf("All of Arth, and indeed the entire galaxy owes you a debt which can never be fully repaid.  ");
		tw_printf("Your heroic exploits will surely become inter-galactic legend.\n");
		tw_printf("Our token bonus of 500,000 MU will allow you to live in luxury here on Arth for many years ");
		tw_printf("to come, although we\tsuspect that you may use it to further your explorations.\n");
		tw_printf("Once again, thank you!\n");
		game_state_set_long(0x1e, game_state_get_long(0x1e) + 500000L);
		gs_sunstable = 0;
		msgfront("Click mouse to continue");
		kbwait();
		tw_clear();
	}
	if (pages)
		ops_pop_message_window();
	bank_log_transaction(6, game_state_get_long(0x1e) - credits0);
	if (fined)
		gs_warned = 1;
	sndstop();
}

WORD ops_screen()
{
	screen_title("Operations");
	fillrec(0x2ebe, 0x2eb8, 0x2efa, 0x2f08, 6);
	fillrec(0x2ebd, 0x2eb8, 0x2ebe, 0x2f08, 0);
	fillrec(0x2efa, 0x2eb8, 0x2efb, 0x2f08, 0);
	fillrec(0x2ebd, 0x2eb7, 0x2efb, 0x2eb8, 0);
	fillrec(0x2ebd, 0x2f08, 0x2efb, 0x2f09, 0);
	tiletext(0x2ec8, 0x2ebc, "Interstel");
	Tdraw(0x2ee1, 0x2ee0, 1, 0x1c);
	prntat(0x2efe, 0x2ec0, -2, "Orbital Division");
	TPallette(1, 0x1b, -1, -1);
	msgfront("Click mouse to continue");
	kbwait();
	msgclose();
	ops_evaluations_report();
	return ops_messages_screen() ? 8 : 0;
}
