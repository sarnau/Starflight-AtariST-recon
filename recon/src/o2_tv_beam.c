/*
 * o2_tv_beam.c - object icon drawing helper, blinking marker icons and the weapon beam animation.
 * No strings.  Data: marker1 D:666A = 0x16, marker2 D:666B = 0x1b (initialised bytes).
 *
 * Original: O02.OVL, O2:0x41D0..0x438C (444 bytes).
 *
 *   O2:41D0  gfx_draw_object_icon   ENTRY: Tdraw(y + dy, x, 2, icon + 0x20 if mode)            (Ghidra: gfx_draw_object_icon)
 *   O2:420A  tv_next_marker_icon    next blinking marker icon: which != 0: 0x16..0x1c step 6, else 0x1b..0x1d step 2  (tv_next_marker_icon)
 *   O2:424A  tv_fire_weapon_beam    (stun, y, x): draw the beam from the TV to the target cell (laser: colours 3 / 2, stunner:
 *                                   4 / 5), with a sound; Bell when the cell is not on the screen   (tv_fire_weapon_beam)
 */
#include "sf.h"
#include "gfx.h"
#include "gs.h"
#include "planet.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "colours.h"
#include "tiles.h"

BYTE marker1 = 0x16;
BYTE marker2 = 0x1b;

VOID tv_get_view_origin_px(), tv_fuel_consume_weapon(), planet_view_cell_to_pixel();
VOID tv_set_target_cell(), tv_set_shot_flags();

VOID gfx_draw_object_icon(y, x, dy_, unused, mode, icon)
WORD y, x, dy_, unused, mode;
UBYTE icon;
{
	Tdraw(y + dy_, x, TG_MAP, icon + (mode ? IC_SMALL : 0));
}

WORD tv_next_marker_icon(which)
BYTE which;
{
	if (which) {
		marker1 += 6;
		if (marker1 > 0x1c)
			marker1 = 0x16;
		return marker1;
	}
	marker2 += 2;
	if (marker2 > 0x1d)
		marker2 = 0x1b;
	return marker2;
}

VOID tv_fire_weapon_beam(stun, y, x)
BYTE stun;
WORD y, x;
{
	WORD cx;
	WORD cy;
	BYTE oldshow;
	WORD by;
	WORD bx;

	tw_reset_line_count();
	oldshow = scrback();
	setshow(-1);
	tv_get_view_origin_px(&by, &bx);
	cx = x;
	cy = y;
	if (!planet_pixel_to_map_cell(&cy, &cx))
		Bell();
	else {
		tv_set_target_cell(cy, cx);
		tv_set_shot_flags(stun);
		timer_event(-1);
		tv_fuel_consume_weapon(stun ? 1 : 2);
		planet_view_cell_to_pixel(&y, &x);
		scrcopy();
		sndfrq(0, 0xc90, 0x7f);
		if (!stun) {
			drwline(by, bx, y, x, CLR_ORANGE);
			kbtime(1);
			drwline(by, bx, y, x, CLR_RED);
		} else {
			drwline(by, bx, y, x, CLR_YELLOW);
			kbtime(1);
			drwline(by, bx, y, x, CLR_LTGREEN);
		}
		kbtime(1);
		snd_mute_all();
		scrflip();
		setshow(oldshow);
	}
}
