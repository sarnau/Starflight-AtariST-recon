/*
 * o1_dock_gfx.c - the star streak effect ("warp") of the launch, and the pulsing rectangles.
 *
 * Original: O01.OVL hunk 3, O1:0xE072..0xE4E4 (1138 bytes, five functions, no strings).  Worker w17.
 * The streaks are in a table of 4-word records st[i..i+3] (i = 0, 4 .. 0x58: 23 streaks): st[i] the depth (it counts down
 * by the speed each step and the streak restarts at 0), st[i+1] / st[i+2] the y / x velocity, st[i+3] the colour.  A streak
 * is drawn as a 2x2 pixel dot at (centre + velocity / depth) and restarts when it leaves the view rectangle (wleft..wright,
 * wtop..wbot) or when its depth runs out.
 *
 *   O1:0E072  streakinit   restart streak i, variant A (fast, at depth 2..18)              (Ghidra: gfx_fn_e072_o1)
 *   O1:0E144  streakinitb  restart streak i, variant B (slow, depth 40 or 60..84)          (gfx_fn_e144_o1)
 *   O1:0E236  streakstep   move and draw one streak; restart it when it left the view      (gfx_warp_streak_step)
 *   O1:0E346  pulses       five pulses of concentric rectangles with a click each           (gfx_fn_e346_o1)
 *   O1:0E42A  warpfx       the warp effect for four seconds: falling tone, streaks         (gfx_warp_effect)
 */
#include "sf.h"

extern WORD st[];		/* D:9FF4 the streak table */
extern WORD warpspread;		/* D:A0B4 */
extern WORD warplimit;		/* D:A0B6 */
extern WORD warprange;		/* D:A0B8 */
extern WORD wleft, wright;	/* D:A0BA, D:A0BC  view rectangle in pixels */
extern WORD wtop, wbot;		/* D:A0BE, D:A0C0 */
extern WORD wcx, wcy;		/* D:A0C2, D:A0C4  its centre */
extern BYTE in_nebula;		/* D:AD36 */

extern WORD rand();
extern LONG timrd();
extern VOID scrcopy(), setshow(), scrflip(), scrfull(), fillrec(), mainview_fill(), sndfrq(), snd_mute_all(), Tdraw(), Tmouse(), ticwait();
extern VOID mainview_clip();

VOID streakinit(i)
WORD i;
{
	register WORD k;

	st[i] = rand(0x11) + 2;
	if (rand(11) == 1)
		st[i + 3] = rand(16);
	else
		st[i + 3] = 1;
	if (warpspread > warplimit)
		warpspread -= 7;
	k = warpspread << 1;
	st[i + 1] = rand(k) - warpspread;
	st[i + 2] = rand(k) - warpspread;
}

VOID streakinitb(i)
WORD i;
{
	WORD k;

	if (rand(22) >> 1 == 1)
		st[i] = 0x28;
	else
		st[i] = rand(25) + 0x3c;
	k = warprange << 1;
	st[i + 1] = rand(k) - warprange;
	st[i + 2] = rand(k) - warprange;
	if (rand(22) >> 1 == 1)
		st[i + 3] = rand(16);
	else
		st[i + 3] = 1;
}

VOID streakstep(i, cx, cy, speed)
WORD i, cx, cy, speed;
{
	register WORD *p;
	WORD u, v, v1, u1;
	BYTE clip;

	p = &st[i];
	clip = 0;
	u = st[i + 2] / *p + cx;
	if (u < wleft) {
		u = wleft;
		clip = -1;
	} else if (u > wright) {
		u = wright;
		clip = -1;
	}
	v = st[i + 1] / *p + cy;
	if (v < wtop) {
		v = wtop;
		clip = -1;
	} else if (v > wbot) {
		v = wbot;
		clip = -1;
	}
	v1 = v;
	v1++;
	u1 = u;
	u1++;
	fillrec(v, u, v1, u1, st[i + 3]);
	*p -= speed;
	if (*p == 0 || clip)
		streakinit(i);
}

VOID pulses(a, b)
WORD a, b;
{
	WORD i;

	scrcopy();
	setshow(0);
	for (i = 4; i >= 0; i--) {
		Tdraw(a, b, 3, i + 3);
		scrflip();
		sndfrq(0, 0x218, 0x7f);
		ticwait(4);
		snd_mute_all();
		Tdraw(a, b, 3, i + 8);
		scrflip();
		ticwait(3);
		Tdraw(a, b, 3, 0xd);
		scrflip();
		ticwait(2);
		fillrec(a - 2, b - 2, a + 4, b + 2, 0);
		scrflip();
		ticwait(5);
	}
	setshow(-1);
	snd_mute_all();
}

VOID warpfx()
{
	register WORD i;
	register LONG f;
	LONG end;
	WORD col;

	col = in_nebula ? 5 : 0;
	Tmouse(0, 3);
	setshow(0);
	mainview_clip();
	f = rand(0x218) + 0x430;
	end = timrd() + 0x168;
	while (timrd() <= end) {
		sndfrq(0, (WORD) f, 0x7f);
		f = f * 63 >> 6;
		mainview_fill(col);
		for (i = 0; i <= 0x58; i += 4)
			streakstep(i, wcx, wcy, 1);
		scrflip();
	}
	snd_mute_all();
	scrfull();
	scrcopy();
	setshow(-1);
}
