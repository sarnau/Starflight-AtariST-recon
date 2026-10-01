/*
 * o0_opsmsg.c - Operations building, part 1: the message bulletin board ("Messages" screen).
 *
 * Original: O00.OVL code hunk, O0:0x075A..0x0BFE (1188 bytes, seven functions; strings are in the data hunk: this module
 * is compiled with +s).  The messages are the records of the BTX group GRP_TEXT ("optext"); a record that starts with a digit is
 * a date header "DD-MM-YYYY", the text records that follow belong to it.
 *
 *   O0:075A  ops_set_item_disabled       disable / enable one dialog item
 *   O0:077A  ops_find_prev_header        step back to the previous date header
 *   O0:07B6  ops_print_message           print records from n up to the next header (ESC cancels)
 *   O0:08A6  ops_next_cb                 Next button
 *   O0:08DA  ops_prev_cb                 Prev. button
 *   O0:090A  ops_repeat_cb               Repeat button
 *   O0:091E  ops_update_buttons          enable Prev./Repeat/Next from the message position and the game date
 *   O0:0A62  ops_messages_screen         the Messages dialog: returns the chosen item
 */
#include "sf.h"
#include "dlgitem.h"
#include "gs.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"
#include "port.h"

#define OPS_MSG_BYTES	300		/* the buffer of one Operations message (btx_text) */

/* the items of the Messages dialog */
#define OMI_OPTIONS	0	/* the image button (leave) */
#define OMI_PREV	1	/* Prev. button (first of the four buttons) */
#define OMI_REPEAT	2	/* Repeat button */
#define OMI_NEXT	3	/* Next button */
#define OMI_EXIT	4	/* Exit button (last of the four buttons) */


WORD ops_find_prev_header();
WORD ops_print_message();
VOID ops_next_cb(), ops_prev_cb(), ops_repeat_cb(), ops_update_buttons();

VOID ops_set_item_disabled(item, flag)
WORD item;
BYTE flag;
{
	DLItem(item, flag ? DS_DISABLED : DC_DISABLED);
}

WORD ops_find_prev_header(n)
WORD n;
{
	BYTE buf[OPS_MSG_BYTES];

	while (n > 0) {
		n--;
		btx_text(GRP_TEXT, n, buf);
		if (isdigit(buf[0]))
			break;
	}
	return n;
}

WORD ops_print_message(n)
WORD n;
{
	WORD nonew;
	BYTE buf[OPS_MSG_BYTES];
	BYTE key;
	BYTE more;

	nonew = DLGet(OMI_NEXT, DS_DISABLED);
	dlgeach(OMI_PREV, OMI_EXIT, DS_DISABLED);
	Tmouse(TG_ALWAYS, AL_BUSY);
	if (ops_curmsg < 0 || nonew)
		tw_rule();
	ops_curmsg = n;
	more = -1;
	while (n < btx_size(GRP_TEXT)) {
		btx_text(GRP_TEXT, n, buf);
		if (n != ops_curmsg && isdigit(buf[0]))
			break;
		if (more) {
			tw_puts(buf);
			kbtime(5);
		}
		if (kbchk()) {
			tw_reset_line_count();
#ifdef AMIGA
			/* the Amiga also takes `, and tests it on the last key read even when none is waiting */
			if (kbd_stat() && (key = keyget()) == K_ESC || key == '`') {
				more = 0;
				tw_printf("   *** Cancelled ***\n");
			}
#else
			if (kbd_stat()) {
				if ((key = keyget()) == K_ESC) {
					more = 0;
					tw_printf("   *** Cancelled ***\n");
				}
			}
#endif
		}
		abtwait();
		n++;
	}
	tw_rule();
	return n;
}

VOID ops_next_cb()
{
	WORD next;

	gs.msgnext = next = ops_print_message(gs.msgnext);
	if (next > gs.msghigh)
		gs.msghigh = next;
	ops_update_buttons();
}

VOID ops_prev_cb()
{
	WORD n;

	n = ops_find_prev_header(ops_find_prev_header(gs.msgnext));
	gs.msgnext = ops_print_message(n);
	ops_update_buttons();
}

VOID ops_repeat_cb()
{
	ops_print_message(ops_curmsg);
	ops_update_buttons();
}

VOID ops_update_buttons()
{
	WORD idx, flag, y, m, d, cy, cm, cd;
	BYTE buf[OPS_MSG_BYTES];

	idx = gs.msgnext;
	flag = ((ops_curmsg < 0 && idx > 0) || ops_find_prev_header(idx) > 0) ? 0 : 1;
	ops_set_item_disabled(OMI_PREV, flag);
	flag = (ops_curmsg < 0) ? 1 : 0;
	ops_set_item_disabled(OMI_REPEAT, flag);
	if (idx < btx_size(GRP_TEXT)) {
		btx_text(GRP_TEXT, idx, buf);
		buf[2] = 0;
		buf[5] = 0;
		buf[10] = 0;
		y = atoi(buf + 6);
		m = atoi(buf + 3);
		d = atoi(buf);
		date_decode(-1, &cy, &cm, &cd);
		if (y < cy || y == cy && (m < cm || m == cm && d <= cd))
			flag = 0;
		else
			flag = 1;
	} else
		flag = 1;
	ops_set_item_disabled(OMI_NEXT, flag);
	ops_set_item_disabled(OMI_EXIT, 0);
	if (flag && ops_curmsg >= 0)
		tw_printf("   *** End of Messages ***\n");
	tw_reset_line_count();
}

WORD ops_messages_screen()
{
	WORD choice, y, m, d;

	screen_title("Messages");
	date_decode(-1, &y, &m, &d);
	prntat(AT(1), AT_MID(4), INK(CLR_BLACK, CLR_BLUE), "%02d-%02d-%04d", d, m, y);
	palette_reset();
	tw_init(AT(14), AT(4), 18, TW_LINE - 1, 1, 0);
	btx_load('A', "optext", GRP_TEXT);
	dlgnew();
	dlgadd(DI_BUTTON, AT(8), AT_MID(-80), NULL,
	    DA_IMG, IMG(TG_ALWAYS, AL_OPTIONS), DA_KEY, '#', DS_EXIT, DS_CLOSE,
	    DI_BUTTON, AT_FAR(-9), AT_MID(-72), "Prev.", DA_CALL, ops_prev_cb, DA_KEY, 'p',
	    DI_BUTTON, AT_FAR(-9), AT_MID(-32), "Repeat", DA_CALL, ops_repeat_cb, DA_KEY, 'r',
	    DI_BUTTON, AT_FAR(-9), AT_MID(8), "Next", DA_CALL, ops_next_cb, DA_KEY, 'n',
	    DI_BUTTON, AT_FAR(-9), AT_MID(48), "Exit", DA_KEY, 'e', DS_EXIT, DS_CLOSE,
	    0);
	ops_curmsg = -1;
	ops_update_buttons();
	if (DLGet(OMI_NEXT, DS_DISABLED))
		tw_printf("   There are no new messages.\n");
	else {
		setshow(-1);
		dlgeach(OMI_PREV, OMI_EXIT, DS_DISABLED);
		dlgdraw(0);
		ops_next_cb();
	}
	choice = dlgrun(0L, NULL);
	btx_release(GRP_TEXT);
	tw_noop();
	msgclose();
	return choice;
}
