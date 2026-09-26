/*
 * plnsite.c - interactive landing-site selection on the planet overview map.
 * Starflight specific (worker w12).
 *
 * Original: STARFLT.AGO hunk 0, C:0x10B02..0x10DC2 (704 bytes, inline strings).
 *
 *   C:10B02  cursel     (Ghidra: planet_cursor_select)   the cursor loop: arrow keys (each press moves the cursor by one key step) or the
 *                                                        mouse; prints "%2d%c x %3d%c" (latitude / longitude) at the bottom of the
 *                                                        map, redraws the site box when the map cell changed and flashes the artifact
 *                                                        marker while the cursor rests; Return or a mouse button ends it.  The result
 *                                                        is the planet coordinate pair (py, px).
 *   C:10D1C  sitechoose (land_choose_site_ui)            prompt "Move mouse to choose site, then press any mouse button.", run cursel,
 *                                                        store the position in the two planet position registers
 * Globals: kbdx/kbdy key offsets (D:2A52/2A54), oldx/oldy the cursor cell drawn last (D:2A56/2A58), newx/newy the cell now
 * (D:2A5A/2A5C), scalea/scaleb the screen size (D:9334/9336).
 */
#include "sf.h"

extern WORD kbdx, kbdy;		/* D:2A52, D:2A54 */
extern WORD oldx, oldy;		/* D:2A56, D:2A58 */
extern WORD newx, newy;		/* D:2A5A, D:2A5C */
extern WORD scalea, scaleb;	/* D:9334, D:9336 */

VOID mouse_restore(), setshow(), curcross(), curbox(), curmouse(), pos_to_latlong(), txt_printf_at(), scrcopy(), scrflip(),
	mouschk(), mouse_show(), bonk(), planet_artifact_flash(), txt_window_clear(), msg_printf(), tv_set_pos2(), tv_set_pos();
BYTE mouflag(), kbd_stat(), curidle();
WORD keyget(), scrhigh(), scrwide();

VOID cursel(ppy, ppx)
WORD *ppy, *ppx;
{
	WORD b, a, t, ns, ew, lon, lat, pb, pa, key;

	pb = -1;
	pa = -1;
	b = 0;
	a = 0;
	kbdx = 0;
	kbdy = 0;
	key = 0;
	mouse_restore();
	scalea = scrhigh();
	scaleb = scrwide();
	setshow(-1);
	curcross(oldy, oldx);
	for (;;) {
		if (mouflag())
			break;
		if (kbd_stat()) {
			switch (key = keyget()) {
			case 0x102:
				kbdx++;
				break;
			case 0x106:
				kbdx--;
				break;
			case 0x108:
				kbdy--;
				break;
			case 0x104:
				kbdy++;
				break;
			case 13:
				break;
			default:
				bonk();
				break;
			}
		}
		if (key == 13)
			break;
		curmouse(&a, &b);
		if (a == pa && b == pb) {
			if (curidle())
				planet_artifact_flash();
		}
		lat = a;
		lon = b;
		pos_to_latlong(&lat, &lon, &ns, &ew);
		txt_printf_at(0x1f61, 0x2eec, -2, "%2d%c x %3d%c", lat, lat == 0 ? ' ' : (ns ? 'N' : 'S'),
		    lon, lon == 0 ? ' ' : (ew ? 'W' : 'E'));
		newy = (a + 0x17) / 0x30;
		newx = (b + 0xb) / 0x18;
		if (oldx != newx || oldy != newy) {
			setshow(0);
			scrcopy();
			curbox(oldy, oldx, newy, newx);
			scrflip();
			setshow(-1);
		}
		oldy = newy;
		oldx = newx;
		pa = a;
		pb = b;
	}
	curcross(oldy, oldx);
	mouschk(7, &t, &t);
	mouse_show();
	*ppy = a;
	*ppx = b;
}

VOID sitechoose(ppy, ppx)
WORD *ppy, *ppx;
{
	WORD b, a;

	b = 0x240;
	a = 0x240;
	txt_window_clear();
	msg_printf("Move mouse to choose site,\n");
	msg_printf("then press any mouse button.\n");
	scrcopy();
	cursel(&a, &b);
	setshow(-1);
	tv_set_pos2(a, b);
	tv_set_pos(a, b);
	*ppy = a;
	*ppx = b;
}
