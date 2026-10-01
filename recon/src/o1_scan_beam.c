/*
 * o1_scan_beam.c - sensor scan, part 4: the beam animation and the planet scan screen.
 *
 * Original: O01.OVL (unit O1), 0x0A80..0x0D36.  Strings in the data hunk (+Q).
 *
 *   O1:0A80  scan_draw_beam_anim   random beam dots inside a circle around (y,x) with a rising tone
 *                                  (radius r; n dots of one colour set, m of the other; 8/9 or 5/6 colours)
 *   O1:0C0E  scan_planet_screen    load the "scan" tile group, draw the SENSORS box for the current planet and run the beam
 */
#include "sf.h"
#include "planet.h"
#include "bridge.h"
#include "gfx.h"
#include "gs.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "sndfrq.h"

#define SCAN_PIC_SMALL	89		/* the scan shows the small planet picture up to this pl_mass, */
#define SCAN_PIC_MEDIUM	109		/* the medium one up to this, else the large one */

VOID scan_draw_beam_anim(y, x, r, bio_dots, min_dots)
WORD y, x, r, bio_dots, min_dots;
{
	LONG t;
	WORD rx, ry, diam, r2, colour;

	setshow(-1);
	scalexy(y, x, &y, &x);
	scalrel(y, x, HALVES(1), HALVES(1), &ry, &rx);
	r = (ry - y) * r;
	diam = r + r;
	r2 = r * r;
	t = timrd();
	while (bio_dots + min_dots > 0) {
		ry = rand(diam) - r;
		rx = rand(diam) - r;
		if (ry * ry + rx * rx > r2)
			continue;
		if (((bio_dots + min_dots) & 7) == 0) {
			sndfrq(SV_A, rand(PLAT(852, 1356)) + PLAT(284, 452), SND_FULL);
			while (timrd() <= t)
				;
			t++;
		}
		if (rand(bio_dots + min_dots) >= bio_dots) {
			min_dots--;
			colour = rand(2) ? CLR_DKGREY : CLR_GREY;
		} else {
			colour = rand(2) ? CLR_LTGREEN : CLR_BLUE;
			bio_dots--;
		}
		fillrec(y + ry, x + rx, y + ry + 1, x + rx + 1, colour);
	}
	sndfrq(SV_A, 0, SND_OFF);
}

VOID scan_planet_screen(mass)
WORD mass;
{
	LONG unused1;	/* unused1..3 are never used: they keep the stack frame the original allocates */
	WORD k;
	LONG unused2;
	WORD unused3;
	BYTE mant, ex;

	if (mass <= SCAN_PIC_SMALL)
		k = 0;
	else if (mass <= SCAN_PIC_MEDIUM)
		k = 1;
	else
		k = 2;
	TLoad(DISK_FLIGHT, "scan", TG_PICTURE);
	scrcopy();
	setshow(0);
	panelfill(CLR_WHITE);
	fillrec(AT(10), AT_MID(37), AT(37), AT_MID(76), CLR_BLACK);
	Tdraw(AT(9), AT_MID(36), TG_PICTURE, k);
	scan_planet_mass_sci(&mant, &ex);
	scan_draw_sensor_box(-1, mant, ex, curplanet->pl_bio * 100 / 255, curplanet->pl_min * 100 / 255);
	scrflip();
	scan_draw_beam_anim(AT(23), AT_MID(56), (k == 2 ? 1 : 0) + k * 2 + 7, curplanet->pl_bio << 2, curplanet->pl_min << 2);
	scrcopy();
	Tfree(TG_PICTURE);
}

/* D:4D85 1 byte */
BYTE scan_beam_pad = 0;
