/*
 * gametime.c - the two software timer channels, the game date and the game clock.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1106..0x13F0.  Ghidra names in brackets.
 *
 * Two channels: A (argument true) and B.  Each has a fire count, an event counter, a period (200 Hz ticks), a deadline
 * (tick) and an event limit; poll reports -1 (and counts a fire) when the event counter reached its limit or the deadline
 * passed (then the deadline moves on by the period).  Channel A is the game clock (one game hour per period); menu_options
 * saves and restores its remaining time.  The date is the day count GS+0x29E: year 4620 + d/300, month (d%300)/30 + 1,
 * day d%30 + 1.
 *
 *   C:01106  timers_clear     clear both channels and the "last hour / last date" memory      (lib_timers_clear)
 *   C:01146  timers_init      same, with the period/limit of both channels                   (lib_timers_init)
 *   C:01186  timer_fires      fire count of a channel                                        (lib_timer_fire_count)
 *   C:0119E  timer_remaining  deadline minus now (0 if none)                                 (lib_timer_remaining)
 *   C:011E2  timer_set_deadline                                                              (lib_timer_set_deadline)
 *   C:011FE  timer_event      count one event                                                (lib_timer_inc_counter)
 *   C:01216  timer_poll                                                                      (lib_timer_poll)
 *   C:012A2  date_decode      day count (-1 current, -2 the other date) -> year, month, day  (game_date_decode)
 *   C:01310  date_advance     add days to the current date                                   (game_advance_date)
 *   C:0132C  clock_tick       hour tick: fuel, next day; returns -1 unless an end date lies ahead  (game_clock_tick)
 *   C:0139E  hour_changed     hour or date moved on since the last call                      (game_clock_hour_changed)
 *   C:013D2  day_changed      date moved on since the last call                              (game_clock_day_changed)
 *
 * clock_tick -> date_advance is a bsr.b (same file).
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:0C92 4 bytes - timer stamp of tv_tick_delay_elapsed (w7 tmr0c92 */
LONG tmr0c92 = 0;

/* D:0C96 2 bytes - last hour reported by hour_changed (init -1) */
BYTE lasthour = -1;

/* D:0C97 1 bytes */
BYTE gametime_pad = 0;

/* D:0C98 2 bytes - last date reported by hour_changed/day_changed (init -1) */
WORD lastdate = -1;

/* D:0C9A 4 bytes - timer channel A deadline (200 Hz tick); channel A = game clock */
LONG deadA = 0;

/* D:0C9E 4 bytes - timer channel B deadline */
LONG deadB = 0;

/* D:0CA2 2 bytes - timer channel A event counter */
WORD cntA = 0;

/* D:0CA4 2 bytes - timer channel B event counter */
WORD cntB = 0;

/* D:0CA6 1 bytes - Bridge state must be flushed before save/load (set by O1) */
BYTE bridgedirty = 0;

/* D:0CA7 1 bytes - abort-by-input check enabled (abort_enable / check_abort) */
BYTE abortflag = 255;

extern LONG tmr0c92;		/* D:0C92 cleared with the timers */
extern BYTE lasthour;		/* D:0C96 */
extern WORD lastdate;		/* D:0C98 */
extern WORD fireA, fireB;	/* D:914E, D:9150 */
extern WORD cntA, cntB;		/* D:0CA2, D:0CA4 event counters */
extern WORD periodA, periodB;	/* D:9152, D:9154 */
extern WORD limitA, limitB;	/* D:9156, D:9158 */
extern LONG deadA, deadB;	/* D:0C9A, D:0C9E */
extern WORD game_time;		/* D:A46A GS+0x29E game date */
extern WORD enddate;		/* D:AEC0 */
extern WORD bank_date;		/* D:A72E */
extern UBYTE clock_hour;		/* D:AD23 */

LONG timrd();
VOID game_state_set_word(), ship_fuel_tick(), date_advance();
WORD sys_get_flare_date(), enc_get_saved_mode();
BYTE timer_poll();

VOID timers_clear()
{
	tmr0c92 = 0L;
	lasthour = (BYTE) -1;
	lastdate = -1;
	fireA = 0;
	cntA = 0;
	periodA = 0;
	deadA = 0L;
	limitA = 0;
	fireB = 0;
	cntB = 0;
	periodB = 0;
	deadB = 0L;
	limitB = 0;
}

VOID timers_init(pa, la, pb, lb)
WORD pa, la, pb, lb;
{
	tmr0c92 = 0L;
	lasthour = (BYTE) -1;
	lastdate = -1;
	fireA = 0;
	cntA = 0;
	periodA = pa;
	limitA = la;
	fireB = 0;
	cntB = 0;
	periodB = pb;
	limitB = lb;
}

WORD timer_fires(ch)
BYTE ch;
{
	if (ch)
		return fireA;
	return fireB;
}

LONG timer_remaining(ch)
BYTE ch;
{
	if (ch)
		return deadA ? deadA - timrd() : 0L;
	return deadB ? deadB - timrd() : 0L;
}

VOID timer_set_deadline(ch, t)
BYTE ch;
LONG t;
{
	if (ch)
		deadA = t;
	else
		deadB = t;
}

VOID timer_event(ch)
BYTE ch;
{
	if (ch)
		cntA++;
	else
		cntB++;
}

BYTE timer_poll(ch)
BYTE ch;
{
	if (ch) {
		if (cntA >= limitA) {
			fireA++;
			cntA = 0;
			return -1;
		}
		if (timrd() >= deadA) {
			fireA++;
			cntA = 0;
			deadA = timrd() + periodA;
			return -1;
		}
		return 0;
	}
	if (cntB >= limitB) {
		fireB++;
		cntB = 0;
		return -1;
	}
	if (timrd() >= deadB) {
		fireB++;
		cntB = 0;
		deadB = timrd() + periodB;
		return -1;
	}
	return 0;
}

VOID date_decode(d, py, pm, pd)
WORD d;
WORD *py, *pm, *pd;
{
	if (d < 0) {
		if (d == -2)
			d = bank_date;
		else
			d = game_time;
	}
	*py = d / 300 + 4620;
	d = d % 300;
	*pm = d / 30 + 1;
	*pd = d % 30 + 1;
}

VOID date_advance(n)
WORD n;
{
	game_state_set_word(0x29e, game_time + n);
}

WORD clock_tick(m)
WORD m;
{
	if (timer_poll(0)) {
		clock_hour++;
		ship_fuel_tick(m);
		if (clock_hour >= 24) {
			clock_hour = 0;
			date_advance(1);
		}
	}
	if (!(sys_get_flare_date() - game_time) && m != 3 && ((m != 6 && m != 7) || enc_get_saved_mode() != 3) && enddate > game_time)
		return 0;
	return -1;
}

WORD hour_changed()
{
	if (clock_hour > lasthour || game_time > lastdate) {
		lasthour = clock_hour;
		lastdate = game_time;
		return -1;
	}
	return 0;
}

WORD day_changed()
{
	if (game_time > lastdate) {
		lastdate = game_time;
		return -1;
	}
	return 0;
}
