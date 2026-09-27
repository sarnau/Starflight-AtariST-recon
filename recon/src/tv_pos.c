/*
 * tv_pos.c - the terrain vehicle's map position (two words) and the "mark" word of the bridge.
 *
 * Original: STARFLT.AGO hunk 0, C:0x72AE..0x7366 (184 bytes, six functions).  Starflight game code.
 *
 *   C:072AE  tv_get_pos      (&x, &y) = D:BEA2, D:BEA4                                             (Ghidra: tv_get_pos)
 *   C:072C6  tv_get_pos2     (&x, &y) = D:BEA6, D:BEA8: the second position                        (tv_get_pos2)
 *   C:072DE  tv_set_pos2     (x, y)                                                                (tv_set_pos2)
 *   C:072F2  tv_set_pos      (x, y) clamped to 0..0x47f (the map is 0x480 units); x is then moved by one
 *                            depending on whether pos2.x is 0x480                                  (tv_set_pos)
 *   C:0734C  sys_set_flare_date / C:0735A sys_get_flare_date   a word (bridge entry: 0x320 - 4 * galaxy y)
 */
#include "sf.h"

extern WORD tv_x;	/* D:BEA2 */
extern WORD tv_y;	/* D:BEA4 */
extern WORD shipmx;	/* D:BEA6 */
extern WORD shipmy;	/* D:BEA8 */
extern WORD flare_date;	/* D:92D0 */

VOID tv_get_pos(px, py)
WORD *px, *py;
{
	*px = tv_x;
	*py = tv_y;
}

VOID tv_get_pos2(px, py)
WORD *px, *py;
{
	*px = shipmx;
	*py = shipmy;
}

VOID tv_set_pos2(x, y)
WORD x, y;
{
	shipmx = x;
	shipmy = y;
}

VOID tv_set_pos(x, y)
WORD x, y;
{
	tv_y = y <= 0 ? 0 : (y >= 0x47f ? 0x47f : y);
	tv_x = x <= 0 ? 0 : (x >= 0x47f ? 0x47f : x);
	if (shipmx != 0x480)
		tv_x++;
	else
		tv_x--;
}

VOID sys_set_flare_date(v)
WORD v;
{
	flare_date = v;
}

WORD sys_get_flare_date()
{
	return flare_date;
}
