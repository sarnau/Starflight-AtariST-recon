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
extern WORD btx_size();
/* btxtext.c */
extern VOID btx_text();
/* fileproc.c */
extern VOID msgopen(), msgcolr(), msgclose(), msg(), msgfront(), msgcur();
/* keyget.c */
extern BYTE kbd_stat();
extern WORD keyget();
extern VOID scalexy();
/* sysinit.c */
extern BYTE kbchk();
extern VOID abtwait(), kbwait(), kbtime(), ticwait(), txtpos(), txtprnt(), prntat(), Error();
/* txtinp.c */
extern BYTE inpline();
/* txtres.c */
extern BYTE txt_resource();
/* txtwin.c */
extern VOID tw_init(), tw_noop(), tw_redraw_buffer(), tw_set_rows(), tw_set_rows_nh(), tw_clear(), tw_clear_nh(), tw_puts(),
	tw_printf(), tw_printf_sel(), tw_more(), tw_reset_line_count(), tw_buf_clear_from(), tw_check_more(), tw_newline(),
	tw_btx(), tw_setcursor(), tw_rule();
extern BYTE tw_input(), confirm();
extern WORD confirm_at();

/* variables (moved here from the declarations repeated in the C sources) */
/* txtwin.c */
extern BYTE *racename[5][2];	/* D:0CAE, defined at the end of txtwin.c */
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
extern WORD msgtile;
extern WORD txtclr;
extern WORD txtx;
extern WORD txty;
extern WORD prompty, promptx;	/* D:9266, D:9268 */
extern WORD winh0, twmark;	/* D:9168, D:916A */
#define TW_ROWS		6		/* the text window's lines (linebuf) */
#define TW_LINE		39		/* bytes per line in linebuf: 38 columns and a NUL */
#define TW_ROWS_SHORT	4		/* the terrain vehicle's short window: driving, walking, the weapon frame shown */
extern BYTE linebuf[];		/* D:917A TW_ROWS lines of TW_LINE */

/* keyget()'s codes above the characters: the eight directions and the centre as on the numeric keypad (the arrow keys give
 * the codes of 8, 4, 6 and 2), keypad 0, Delete, and the function keys K_F1 .. K_F1 + 9 */
#define K_SPECIAL	0x100		/* the first of them */
#define K_KP5		0x100		/*  K_KP7  K_UP    K_KP9  */
#define K_KP9		0x101		/*  K_LEFT K_KP5   K_RIGHT */
#define K_RIGHT		0x102		/*  K_KP1  K_DOWN  K_KP3  */
#define K_KP3		0x103
#define K_DOWN		0x104
#define K_KP1		0x105
#define K_LEFT		0x106
#define K_KP7		0x107
#define K_UP		0x108
#define K_KP0		0x109
#define K_DELETE	0x10a
#define K_F1		0x110

/* the control keys keyget() passes on as ASCII */
#define K_BACKSPACE	8
#define K_TAB		9
#define K_LINEFEED	10
#define K_RETURN	13
#define K_ESC		27
#define K_DEL_CHAR	127		/* the ASCII DEL the Delete key delivers; keyget turns it into K_DELETE */
#define K_CTRL(c)	((c) & 0x1f)	/* Ctrl + a letter: K_CTRL('S') */

#endif
