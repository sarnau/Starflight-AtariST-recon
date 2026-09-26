/*
 * o1_land_e.c - integer sine / cosine (degrees) and a pseudo-angle (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0xC674..0xC79C.
 *
 *   O1:C674  sin_deg      sine of 0..359 degrees from a 91-entry quarter table at D:57DA (LONG values)   (lib_sin_deg)
 *   O1:C6EC  cos_deg      cosine as sin_deg(angle + 90)                                                 (lib_cos_deg)
 *   O1:C712  pseudo_angle monotonic angle-like number of the vector (x0,y0) -> (x1,y1): (dx << 9) / (|dx| + |dy|)
 *                         mirrored by quadrant (0x400 - r for dy < 0, + 0x800 for dx < 0)               (lib_pseudo_angle)
 */
#include "sf.h"

extern WORD max16(), abs16();
extern LONG sin_deg();
extern LONG sintab[];		/* D:57DA sine of 0..90 degrees */

LONG sin_deg(a)
WORD a;
{
	WORD i;
	BYTE pos;

	a = max16(0, a);
	pos = (a < 180) ? 1 : 0;
	i = 90 - abs16(90 - a % 180);
	return pos ? sintab[i] : -sintab[i];
}

LONG cos_deg(a)
WORD a;
{
	a += 90;
	if (a >= 360)
		a -= 360;
	return sin_deg(a);
}

LONG pseudo_angle(x0, y0, x1, y1)
WORD x0, y0, x1, y1;
{
	WORD dx, dy;
	LONG r;

	dx = x1 - x0;
	dy = y1 - y0;
	if (!dy && !dx)
		r = 0;
	else
		r = (dx << 9) / (abs16(dx) + abs16(dy));
	if (dy < 0)
		r = 0x400 - r;
	else if (dx < 0)
		r += 0x800;
	return r;
}
