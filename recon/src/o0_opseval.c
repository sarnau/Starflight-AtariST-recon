/*
 * o0_opseval.c - Operations building, part 2: the planet evaluation report and the building's entry screen.
 *
 * Original: O00.OVL code hunk, O0:0x0BFE..0x119E (1440 bytes, four functions; strings are in the data hunk: +s).
 *
 *   O0:0BFE  ops_evaluations_header   title "Evaluations", the date, clear the message window          (Ghidra: ops_evaluations_header)
 *   O0:0C6C  ops_pop_message_window   msgclose, then an empty stub                                     (ops_pop_message_window)
 *   O0:0C7C  ops_evaluations_report   Interstel's answer to up to 10 pending planet recommendations
 *                                     (their bonus or fine was paid when the planet was logged), the terrain vehicle
 *                                     fine and the sun-stable award (the only credit changes here), the towing fee                      (ops_evaluations_report)
 *   O0:10A8  ops_screen               Interstel Orbital Division banner, report, then the Messages screen; 8 = leave
 *
 * The recommendation records are struct plog (planet.h) at GS+0xB76.
 */
#include "sf.h"
#include "gs.h"
#include "gfx.h"
#include "snd.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

VOID debt_clear(), tiletext();
WORD ops_messages_screen();

VOID ops_evaluations_header()
{
	WORD y, m, d;

	screen_title("Evaluations");
	date_decode(-1, &y, &m, &d);
	prntat(AT(1), AT_MID(24), INK(CLR_BLACK, CLR_BLUE), "%02d-%02d-%04d", d, m, y);
	palette_reset();
	setshow(-1);
	tw_init(AT(14), AT(4), 18, 38, 1, 0);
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
	BYTE warnednow;
	struct plog *rec;

	warnednow = 0;
	credits0 = game_state_get_long(GS_CREDITS);
	pages = 0;
	rec = (struct plog *) game_state_ptr(GS_EVAL);
	for (; pages < 10 && rec->pg_sx > 0; rec++) {
		if (pages == 0)
			ops_evaluations_header();
		else {
			msgfront("Click mouse to continue");
			kbwait();
			tw_clear();
		}
		pages++;
		date_decode(rec->pg_time, &y, &m, &d);
		tw_printf("RECOMMENDATION: %d\n", pages);
		tw_printf("DATE: %02d-%02d-%04d\n", d, m, y);
		tw_printf("SYSTEM: %d %d\n", rec->pg_sx, rec->pg_sy);
		tw_printf("ORBIT: %d\n", rec->pg_orbit);
		tw_printf("NAME: %s\n", rec->pg_name);
		tw_printf("EVALUATION: ");
		if (rec->pg_flags == 0) {
			if (rec->pg_score <= 8)
				tw_printf("This planet proved to be suitable for colonization.\n");
			else {
				tw_printf("Good Work!  You have located an optimal planet.\n");
				start_song(SONG_FANFARE);
			}
			amt = (LONG) rec->pg_score * 5000;
			tw_printf("You have earned a bonus of %l MU's for this recommendation.\n", amt);
		} else {
			tw_printf("Due to ");
			nreason = 0;
			if (rec->pg_flags & PGF_HEAT) {
				tw_printf("extreme heat ");
				nreason++;
			}
			if (rec->pg_flags & PGF_COLD) {
				if (nreason)
					tw_printf("and ");
				tw_printf("extreme cold ");
				nreason++;
			}
			if (rec->pg_flags & PGF_GRAVITY) {
				if (nreason)
					tw_printf("and ");
				tw_printf("crushing gravity ");
				nreason++;
			}
			if (rec->pg_flags & PGF_STORMS) {
				if (nreason)
					tw_printf("and ");
				tw_printf("violent storms ");
				nreason++;
			}
			if (rec->pg_flags & PGF_NO_OXYGEN) {
				if (nreason)
					tw_printf("and ");
				tw_printf("lack of oxygen ");
				nreason++;
			}
			if (rec->pg_flags & PGF_NO_WATER) {
				if (nreason)
					tw_printf("and ");
				tw_printf("lack of water ");
				nreason++;
			}
			tw_printf("this planet proved unsuitable for colonization.\n");
			if (!gs_warned) {
				warnednow = -1;
				tw_printf("You have been fined 100 MU's.  ");
				tw_printf("This is only a warning; your next fine will be heavy!\n");
			} else {
				amt = (LONG) nreason * 10000;
				tw_printf("You have been fined %l MU's.\n", amt);
			}
		}
		game_state_bit_set(GS_EVALDONE, rec->pg_index);
		rec->pg_sx = 0;
	}
	if (pages) {
		msgfront("Click mouse to continue");
		kbwait();
		tw_clear();
	} else if (gs_tv_lost)
		ops_evaluations_header();
	if (gs_tv_lost) {
		tw_printf("SUPPLEMENTAL EVALUATION\n");
		tw_printf("SUBJECT: Loss of Terrain Vehicle\n");
		tw_printf("Due to your negligence, you ship is no longer equipped with a terrain vehicle.  ");
		tw_printf("A new one is currently being installed, for which you are being fined 10,000 MU.\n");
		game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) - 10000);
		gs_tv_lost = 0;
		msgfront("Click mouse to continue");
		kbwait();
		tw_clear();
		pages++;
	}
	if (debt_get()) {
		if (pages == 0)
			ops_evaluations_header();
		tw_printf("SUPPLEMENTAL EVALUATION\n");
		tw_printf("SUBJECT: Towing Charges\n");
		tw_printf("I.S. Corp. Reg. 12A-7312 Emergency Distress Calls:\n");
		tw_printf("Captain and crew of any vessel invoking emergency distress call shall be liable ");
		tw_printf("for all costs incurred by Interstel Corp. as a result of rescue operation initiated on behalf of said crew.\n");
		tw_printf("You have been fined %l MU.\n", debt_get());
		debt_clear(0);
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
		game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) + 500000L);
		gs_sunstable = 0;
		msgfront("Click mouse to continue");
		kbwait();
		tw_clear();
	}
	if (pages)
		ops_pop_message_window();
	bank_log_transaction(TRT_OPERATIONS, game_state_get_long(GS_CREDITS) - credits0);
	if (warnednow)
		gs_warned = 1;
	sndstop();
}

WORD ops_screen()
{
	screen_title("Operations");
	fillrec(AT_MID(-34), AT_MID(-40), AT_MID(26), AT_MID(40), CLR_BLUE);
	fillrec(AT_MID(-35), AT_MID(-40), AT_MID(-34), AT_MID(40), CLR_BLACK);
	fillrec(AT_MID(26), AT_MID(-40), AT_MID(27), AT_MID(40), CLR_BLACK);
	fillrec(AT_MID(-35), AT_MID(-41), AT_MID(27), AT_MID(-40), CLR_BLACK);
	fillrec(AT_MID(-35), AT_MID(40), AT_MID(27), AT_MID(41), CLR_BLACK);
	tiletext(AT_MID(-24), AT_MID(-36), "Interstel");
	Tdraw(AT_MID(1), AT_MID(0), TG_SCREEN, PORT_LOGO);
	prntat(AT_MID(30), AT_MID(-32), TX_INVERSE, "Orbital Division");
	TPallette(TG_SCREEN, PORT_OPS_PALETTE, -1, -1);
	msgfront("Click mouse to continue");
	kbwait();
	msgclose();
	ops_evaluations_report();
	return ops_messages_screen() ? SP_CONCOURSE : 0;
}
