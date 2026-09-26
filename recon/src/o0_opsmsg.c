/*
 * o0_opsmsg.c - Operations building, part 1: the message bulletin board ("Messages" screen).
 *
 * Original: O00.OVL code hunk, O0:0x075A..0x0BFE (1188 bytes, seven functions; strings are in the data hunk: this module
 * is compiled with +s).  The messages are the records of the BTX group 8 ("optext"); a record that starts with a digit is
 * a date header "DD-MM-YYYY", the text records that follow belong to it.
 *
 *   O0:075A  ops_set_item_disabled       disable / enable one dialog item                           (Ghidra: ops_set_item_disabled)
 *   O0:077A  ops_find_prev_header        step back to the previous date header
 *   O0:07B6  ops_print_message           print records from n up to the next header (ESC cancels)   (ops_print_message)
 *   O0:08A6  ops_next_cb                 Next button
 *   O0:08DA  ops_prev_cb                 Prev. button
 *   O0:090A  ops_repeat_cb               Repeat button
 *   O0:091E  ops_update_buttons          enable Prev./Repeat/Next from the message position and the game date
 *   O0:0A62  ops_messages_screen         the Messages dialog: returns the chosen item                (ops_messages_screen)
 */
#include "sf.h"
#include "w13_ui.h"
#include "w13_gs.h"

WORD ops_curmsg;			/* D:9DD2 record number of the message being shown / -1 */

BYTE *Tlocate();
WORD group_fetch(), isdigit(), atoi(), dlgget(), dlgrun();
BYTE kbchk(), kbd_stat();
WORD keyget();
VOID DLItem(), dlgeach(), dlgdraw(), dlgnew(), dlgadd(), Tmouse(), msg_puts(), msg_printf(), kbtime();
VOID txt_mark_line(), txt_reset_line_count(), abtwait(), date_decode(), screen_title(), palette_reset();
VOID txt_window_init(), grpload(), grpfree(), msgclose(), ui_noop(), setshow(), prntat();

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
	BYTE buf[300];

	while (n > 0) {
		n--;
		Tlocate(8, n, buf);
		if (isdigit(buf[0]))
			break;
	}
	return n;
}

WORD ops_print_message(n)
WORD n;
{
	WORD held;
	BYTE buf[300];
	BYTE key;
	BYTE more;

	held = dlgget(3, 0x10);
	dlgeach(1, 4, 0x10);
	Tmouse(0, 3);
	if (ops_curmsg < 0 || held)
		txt_mark_line();
	ops_curmsg = n;
	more = -1;
	while (n < group_fetch(8)) {
		Tlocate(8, n, buf);
		if (n != ops_curmsg && isdigit(buf[0]))
			break;
		if (more) {
			msg_puts(buf);
			kbtime(5);
		}
		if (kbchk()) {
			txt_reset_line_count();
			if (kbd_stat()) {
				if ((key = keyget()) == 0x1b) {
					more = 0;
					msg_printf("   *** Cancelled ***\n");
				}
			}
		}
		abtwait();
		n++;
	}
	txt_mark_line();
	return n;
}

VOID ops_next_cb()
{
	WORD next;

	gs_msgnext = next = ops_print_message(gs_msgnext);
	if (next > gs_msghigh)
		gs_msghigh = next;
	ops_update_buttons();
}

VOID ops_prev_cb()
{
	WORD n;

	n = ops_find_prev_header(ops_find_prev_header(gs_msgnext));
	gs_msgnext = ops_print_message(n);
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
	BYTE buf[300];

	idx = gs_msgnext;
	flag = ((ops_curmsg < 0 && idx > 0) || ops_find_prev_header(idx) > 0) ? 0 : 1;
	ops_set_item_disabled(1, flag);
	flag = (ops_curmsg < 0) ? 1 : 0;
	ops_set_item_disabled(2, flag);
	if (idx < group_fetch(8)) {
		Tlocate(8, idx, buf);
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
	ops_set_item_disabled(3, flag);
	ops_set_item_disabled(4, 0);
	if (flag && ops_curmsg >= 0)
		msg_printf("   *** End of Messages ***\n");
	txt_reset_line_count();
}

WORD ops_messages_screen()
{
	WORD r, y, m, d;

	screen_title("Messages");
	date_decode(-1, &y, &m, &d);
	prntat(0x1f41, 0x2ee4, 0x60, "%02d-%02d-%04d", d, m, y);
	palette_reset();
	txt_window_init(0x1f4e, 0x1f44, 0x12, 0x26, 1, 0);
	grpload(0x41, "optext", 8);
	dlgnew();
	dlgadd(DI_BUTTON, 0x1f48, 0x2e90, (BYTE *) 0,
	    DA_IMG, 0x34, DA_KEY, '#', DS_EXIT, DS_CLOSE,
	    DI_BUTTON, 0x2707, 0x2e98, "Prev.", DA_CALL, ops_prev_cb, DA_KEY, 'p',
	    DI_BUTTON, 0x2707, 0x2ec0, "Repeat", DA_CALL, ops_repeat_cb, DA_KEY, 'r',
	    DI_BUTTON, 0x2707, 0x2ee8, "Next", DA_CALL, ops_next_cb, DA_KEY, 'n',
	    DI_BUTTON, 0x2707, 0x2f10, "Exit", DA_KEY, 'e', DS_EXIT, DS_CLOSE,
	    0);
	ops_curmsg = -1;
	ops_update_buttons();
	if (dlgget(3, 0x10))
		msg_printf("   There are no new messages.\n");
	else {
		setshow(-1);
		dlgeach(1, 4, 0x10);
		dlgdraw(0);
		ops_next_cb();
	}
	r = dlgrun(0L, 0L);
	grpfree(8);
	ui_noop();
	msgclose();
	return r;
}
