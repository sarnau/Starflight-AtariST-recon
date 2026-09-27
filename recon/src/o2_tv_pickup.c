/*
 * o2_tv_pickup.c - the "Auto Mineral Pickup" switch of the Terrain Vehicle.
 *
 * Original: O02.OVL code, O2:0xCE1A..0xCEB8 (158 bytes, inline strings).
 *
 *   O2:0CE1A  tv_autopickup_clear       ENTRY: flag = 0                                     (Ghidra: tv_autopickup_clear)
 *   O2:0CE26  tv_autopickup_get         ENTRY                                               (tv_autopickup_get)
 *   O2:0CE34  tv_autopickup_active_get  ENTRY: the "pickup in progress" byte (D:D42C) the resident cargo-full messages read
 *                                                                                           (tv_autopickup_active_get)
 *   O2:0CE42  tv_autopickup_toggle      ENTRY: button; engaging picks up at once (minerals_autopickup_run)  (tv_autopickup_toggle)
 */
#include "sf.h"

extern BYTE autopickup;			/* D:9146 */
extern BYTE pickup_busy;		/* D:D42C */

extern VOID tw_reset_line_count(), tw_printf(), minerals_autopickup_run();

VOID tv_autopickup_clear()
{
	autopickup = 0;
}

BYTE tv_autopickup_get()
{
	return autopickup;
}

BYTE tv_autopickup_active_get()
{
	return pickup_busy;
}

VOID tv_autopickup_toggle()
{
	tw_reset_line_count();
	if (!autopickup) {
		tw_printf("Auto Mineral Pickup Engaged.\n");
		autopickup = -1;
		minerals_autopickup_run();
	} else {
		tw_printf("Auto Mineral Pickup Disengaged.\n");
		autopickup = 0;
	}
}
