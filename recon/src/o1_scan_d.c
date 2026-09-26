/*
 * o1_scan_d.c - sensor scan, part 4: the beam animation and the planet scan screen.
 *
 * Original: O01.OVL (unit O1), 0x0A80..0x0D36.  Strings in the data hunk (+Q).
 *
 *   O1:0A80  scan_draw_beam_anim   random beam dots inside a circle around (y,x) with a rising tone
 *                                  (radius r; n dots of one colour set, m of the other; 8/9 or 5/6 colours)
 *   O1:0C0E  scan_planet_screen    load the "scan" tile group, draw the SENSORS box for the current planet and run the beam
 */
#include "sf.h"
#include "w14_planet.h"

extern struct plrec *curplanet;		/* D:A1AC */
extern VOID setshow(), scalexy(), scalewh(), sndfrq(), fillrec(), scrcopy(), scrflip(), TLoad(), Tfree(), Tdim();
extern VOID game_000d4(), scan_planet_mass_sci(), scan_draw_sensor_box();
extern LONG timrd();
extern WORD rand();

VOID scan_draw_beam_anim(y, x, r, n, m)
WORD y, x, r, n, m;
{
	LONG t;
	WORD rx, ry, d, r2, c;

	setshow(-1);
	scalexy(y, x, &y, &x);
	scalewh(y, x, 0xfa1, 0xfa1, &ry, &rx);
	r = (ry - y) * r;
	d = r + r;
	r2 = r * r;
	t = timrd();
	while (n + m > 0) {
		ry = rand(d) - r;
		rx = rand(d) - r;
		if (ry * ry + rx * rx > r2)
			continue;
		if (((n + m) & 7) == 0) {
			sndfrq(0, rand(0x354) + 0x11c, 0x7f);
			while (timrd() <= t)
				;
			t++;
		}
		if (rand(n + m) >= n) {
			m--;
			c = rand(2) ? 8 : 9;
		} else {
			c = rand(2) ? 5 : 6;
			n--;
		}
		fillrec(y + ry, x + rx, y + ry + 1, x + rx + 1, c);
	}
	sndfrq(0, 0, 0);
}

VOID scan_planet_screen(sel)
WORD sel;
{
	LONG unused1;
	WORD k;
	LONG unused2;
	WORD unused3;
	BYTE mant, ex;

	if (sel <= 0x59)
		k = 0;
	else if (sel <= 0x6d)
		k = 1;
	else
		k = 2;
	TLoad(0x42, "scan", 4);
	scrcopy();
	setshow(0);
	game_000d4(1);
	fillrec(0x1f4a, 0x2f05, 0x1f65, 0x2f2c, 0);
	Tdim(0x1f49, 0x2f04, 4, k);
	scan_planet_mass_sci(&mant, &ex);
	scan_draw_sensor_box(-1, mant, ex, curplanet->pr_bio * 100 / 255, curplanet->pr_min * 100 / 255);
	scrflip();
	scan_draw_beam_anim(0x1f57, 0x2f18, (k == 2 ? 1 : 0) + k * 2 + 7, curplanet->pr_bio << 2, curplanet->pr_min << 2);
	scrcopy();
	Tfree(4);
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:4D85 1 bytes */
BYTE data_4d85 = 0;
