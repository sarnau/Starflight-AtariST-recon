/*
 * kbwait.c - the keyboard/mouse/joystick wait layer of the ST toolkit.
 *
 * Original: STARFLT.AGO hunk 0, C:0x115E6..0x116E0 (250 bytes, five functions).  The same module exists in Omega
 * (kbwait.c there); the ST toolkit is MicroMagic's, shared by both games.
 *
 *   C:115E6  kbchk     is a key, a click or the joystick waiting        (Ghidra: ui_input_pending)
 *   C:1160E  abtwait   throw away every pending key and click           (ui_flush_input)
 *   C:11642  kbwait    clear, wait for a stroke while idling, clear     (ui_wait_key)
 *   C:1165A  kbtime    wait n*7 ticks or for a stroke                   (ui_wait_ticks_or_key)
 *   C:116A8  ticwait   wait n*7 ticks, then clear                       (ui_wait_ticks)
 */
#include "sf.h"

BYTE kbstat(), mouchk(), joychk(), sndbusy();
WORD getmous();
VOID kbget();
VOID idle_tick();
LONG timrd();

BYTE kbchk()
{
	return (kbstat() || mouchk() || joychk());
}

VOID abtwait()
{
	WORD y, x;

	while (kbstat())
		kbget();
	while (getmous(7, &y, &x))
		;
	joychk();
}

VOID kbwait()
{
	abtwait();
	while (!kbchk())
		idle_tick();
	abtwait();
}

VOID kbtime(n)
WORD n;
{
	LONG t;

	n *= 7;
	t = timrd();
	while (!kbchk() && (!n || t + n > timrd())) {
		if (sndbusy())
			idle_tick();
	}
}

VOID ticwait(n)
WORD n;
{
	LONG t;

	t = timrd() + n * 7;
	while (timrd() < t) {
		if (sndbusy())
			idle_tick();
	}
	abtwait();
}
