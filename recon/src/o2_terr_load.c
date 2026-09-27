/*
 * o2_terr_load.c - the terrain window buffer: moving blocks of acres and loading new terrain when the window scrolls.
 *
 * Original: O02.OVL code, O2:0xDE84..0xE2B4 (1072 bytes, inline strings).  The window buffer winbuf (D:C37A) holds 2x2 blocks of
 * acres, each 0x30 columns of 0x18 bytes (block offsets 0, 0x18, 0x900, 0x918); block numbers are 0..3 (bit 1 = lower, bit 0 = right).
 * The loaders shift the blocks the scroll keeps and fill the new ones (game_10760 loads an acre, ov2_06162 populates it).
 *
 *   O2:0DE84  planet_copy_acre_block   copy one 0x30 x 0x18 block to another ("Invalid MoveAcre %d %d")       (Ghidra: planet_copy_acre_block)
 *   O2:0DF64  planet_copy_acre_block2  copy one 0x900-byte block ("Invalid Move2Acre %d %d")                 (planet_copy_acre_block2)
 *   O2:0DFFA  planet_scanning_msg      "Scanning new terrain ..." on the message strip                       (planet_scanning_msg)
 *   O2:0E04E  planet_load_diagonal     window moved diagonally by (dx, dy)                                    (planet_load_diagonal)
 *   O2:0E160  planet_load_horizontal   window moved horizontally                                              (planet_load_horizontal)
 *   O2:0E1FE  planet_load_vertical     window moved vertically                                                (planet_load_vertical)
 *   O2:0E2A6  planet_set_scan_msg_flag ENTRY: D:9147 = show "Scanning new terrain ..."                       (planet_set_scan_msg_flag)
 */
#include "sf.h"

extern BYTE *acrecache;			/* D:C37A */
extern BYTE scan_msg;			/* D:9147 */

extern VOID Error(), memmove_src2dest(), setshow(), tw_reset_line_count(), tw_printf(), tw_redraw_buffer();
extern LONG timrd();
extern BYTE scrback();
extern WORD planet_get_word6();
extern VOID acreblockw(), planet_populate_box();

VOID planet_copy_acre_block(a, b)
WORD a, b;
{
	WORD i;
	BYTE *src;
	BYTE *dst;

	if (a < 0 || a >= 4 || b < 0 || b >= 4)
		Error("Invalid MoveAcre %d %d", a, b);
	src = acrecache + ((a & 2 ? 0x900 : 0) + (a & 1 ? 0x18 : 0));
	dst = acrecache + ((b & 2 ? 0x900 : 0) + (b & 1 ? 0x18 : 0));
	for (i = 0x30; --i >= 0;) {
		memmove_src2dest(src, dst, 0x18);
		dst += 0x30;
		src += 0x30;
	}
}

VOID planet_copy_acre_block2(a, b)
WORD a, b;
{
	BYTE *src;
	BYTE *dst;

	if (a < 0 || a >= 4 || b < 0 || b >= 4)
		Error("Invalid Move2Acre %d %d", a, b);
	dst = acrecache + (b & 2 ? 0x900 : 0);
	src = acrecache + (a & 2 ? 0x900 : 0);
	memmove_src2dest(src, dst, 0x900);
}

VOID planet_scanning_msg()
{
	BYTE shown;

	shown = scrback();
	setshow(-1);
	tw_reset_line_count();
	tw_printf("Scanning new terrain ...\n");
	timrd();
	tw_redraw_buffer();
	setshow(shown);
}

VOID planet_load_diagonal(ax, ay, dx, dy)
WORD ax, ay;
WORD dx, dy;
{
	WORD x1;
	WORD y1;
	WORD k;
	WORD v;

	v = planet_get_word6();
	x1 = (dx > 0 ? 0x60 : -0x30) + ax;
	y1 = (dy > 0 ? 0x30 : -0x18) + ay;
	k = (dx * 2 + dy + 3) / 2;
	planet_copy_acre_block(k, 3 - k);
	acreblockw((dx > 0 ? 0x30 : 0) + ax, y1, (k + 2) % 4, v);
	acreblockw(x1, (dy > 0 ? 0x18 : 0) + ay, (5 - k) % 4, v);
	acreblockw(x1, y1, k, v);
	planet_populate_box((dx > 0 ? 0x30 : 0) + ax, y1);
	planet_populate_box(x1, (dy > 0 ? 0x18 : 0) + ay);
	planet_populate_box(x1, y1);
}

VOID planet_load_horizontal(ax, ay, dx)
WORD ax, ay;
WORD dx;
{
	WORD x1;
	WORD h;
	WORD v;

	v = planet_get_word6();
	x1 = (dx > 0 ? 0x60 : -0x30) + ax;
	h = dx + 1 >> 1;
	planet_copy_acre_block2(dx + 2, 2 - dx);
	acreblockw(x1, ay, h << 1, v);
	acreblockw(x1, ay + 0x18, (h << 1) + 1, v);
	planet_populate_box(x1, ay);
	planet_populate_box(x1, ay + 0x18);
}

VOID planet_load_vertical(ax, ay, dy)
WORD ax, ay;
WORD dy;
{
	WORD y1;
	WORD h;
	WORD v;

	v = planet_get_word6();
	y1 = (dy > 0 ? 0x30 : -0x18) + ay;
	h = dy + 1 >> 1;
	planet_copy_acre_block(h, 1 - h);
	planet_copy_acre_block(h + 2, 3 - h);
	acreblockw(ax, y1, h, v);
	acreblockw(ax + 0x30, y1, h + 2, v);
	planet_populate_box(ax, y1);
	planet_populate_box(ax + 0x30, y1);
}

VOID planet_set_scan_msg_flag(f)
BYTE f;
{
	scan_msg = f;
}
