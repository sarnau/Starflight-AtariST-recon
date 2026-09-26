/*
 * data_0c6c.c - initialised data D:0C6C..0CAE, between two source files of the original (unit C, in front of yesno).
 * Reconstructed from the original bytes; names from the references of the code and the notes/*_data.csv of the workers.
 */
#include "sf.h"

/* D:0C6C 12 bytes - saved a2 of the gemdos/bios/xbios wrappers (syscall.a68) */
LONG data_0c6c[3] = { 0, 0, 0 };

/* D:0C78 4 bytes */
BYTE ldr_sp[4] = { 0, 0, 0, 0 };

/* D:0C7C 4 bytes */
BYTE ldr_a6[4] = { 0, 0, 0, 0 };

/* D:0C80 4 bytes */
BYTE ldr_basepage[4] = { 0, 0, 0, 0 };

/* D:0C84 4 bytes */
BYTE endgbl[4] = { 0, 0, 0, 0 };

/* D:0C88 4 bytes */
BYTE ldr_hunktab[4] = { 0, 0, 0, 0 };

/* D:0C8C 2 bytes */
BYTE ldr_fh[2] = { 0, 0 };

/* D:0C8E 2 bytes - GAME OVER cause 1..8 (0 = none); set by over_set (C:142E) shown by menu_options */
WORD gameover = 0;

/* D:0C90 1 bytes - SOUND ON flag (sndtoggle) */
BYTE soundon = 255;

/* D:0C91 1 bytes - flag: leave the slot dialog (CANCEL button) */
BYTE menuexit = 0;

/* D:0C92 4 bytes - timer stamp of tv_tick_delay_elapsed (w7 tmr0c92 */
LONG tmr0c92 = 0;

/* D:0C96 2 bytes - last hour reported by hour_changed (init -1) */
BYTE lasthour[2] = { 255, 0 };

/* D:0C98 2 bytes - last date reported by hour_changed/day_changed (init -1) */
WORD lastdate = -1;

/* D:0C9A 4 bytes - timer channel A deadline (200 Hz tick); channel A = game clock */
LONG deadA = 0;

/* D:0C9E 4 bytes - timer channel B deadline */
LONG deadB = 0;

/* D:0CA2 2 bytes - timer channel A event counter */
WORD cntA = 0;

/* D:0CA4 2 bytes - timer channel B event counter */
WORD cntB = 0;

/* D:0CA6 1 bytes - Bridge state must be flushed before save/load (set by O1) */
BYTE bridgedirty = 0;

/* D:0CA7 1 bytes - abort-by-input check enabled (abort_enable / check_abort) */
BYTE abortflag = 255;

/* D:0CA8 2 bytes - current answer of the Yes/No toggle (0 no / -1 yes) */
BYTE yesno[2] = { 0, 0 };

/* D:0CAA 4 bytes - tick of the last scroll step in tw_newline */
LONG lasttick = 0;
