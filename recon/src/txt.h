/*
 * txt.h - text output and input of the ST toolkit: text windows, the message strip, keyboard, yes / no, BTX text
 * resources.
 */
#ifndef TXT_H
#define TXT_H
#include "sf.h"

/* functions (moved here from the declarations repeated in the C sources) */
/* btxres.c */
extern VOID btx_load(), btx_release();
/* btxtext.c */
extern VOID btx_text();
/* fileproc.c */
extern VOID msgopen(), msgcolr(), msgclose(), msg(), msgfront();
/* keyget.c */
extern BYTE kbd_stat();
extern WORD keyget();
extern VOID scalexy();
/* sysinit.c */
extern BYTE kbchk();
extern VOID abtwait(), kbwait(), kbtime(), ticwait(), txtpos(), txtprnt(), prntat(), Error();
/* txtinp.c */
extern BYTE inpline();
/* txtwin.c */
extern VOID tw_init(), tw_noop(), tw_redraw_buffer(), tw_set_rows(), tw_set_rows_nh(), tw_clear(), tw_clear_nh(), tw_puts(),
	tw_printf(), tw_printf_sel(), tw_more(), tw_reset_line_count(), tw_buf_clear_from(), tw_check_more(), tw_newline();
extern BYTE tw_input(), confirm();
extern WORD confirm_at();

/* variables (moved here from the declarations repeated in the C sources) */
/* uninitialised (globals.c) */
extern WORD msgclr[];
extern WORD msgdepth;
extern WORD msgx[];
extern WORD msgy[];
extern BYTE twbuf;		/* D:9178 */
extern WORD twclr;
extern WORD twcol;
extern WORD twlines;		/* D:9264 */
extern WORD twrow;
extern BYTE txtgray;
extern WORD wincol;		/* D:9174 */
extern WORD winh;
extern WORD winw;
extern WORD winx;
extern WORD winy;

#endif
