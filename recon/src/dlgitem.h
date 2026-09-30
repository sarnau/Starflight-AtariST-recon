/*
 * dlgitem.h - the dialog toolkit's item (32 bytes), shared by dlgproc.c, dlgbtn.c, dlgradio.c, dlglist.c and dlgpoll.c.
 * Same structure as Omega's dialog.h (MicroMagic toolkit).  Messages, tags, flag bits and tile numbers as there.
 */
#ifndef DLGITEM_H
#define DLGITEM_H
#include "colours.h"		/* TX_INVERSE, INK() */

#define NDLGITEM	24

#define DM_INIT		0
#define DM_DRAW		1
#define DM_HIT		2
#define DM_PRESS	3
#define DM_RUN		4
#define DM_KEY		5
#define DM_END		6
#define DM_HOLD		7

#define DF_DISABLED	0x01
#define DF_HIDDEN	0x02
#define DF_ON		0x04
#define DF_HILITE	0x08
#define DF_EXIT		0x10
#define DF_CLOSE	0x20
#define DF_ALT		0x40
#define DF_DRAWN	0x80

#define DS_BASE		16
#define DS_DISABLED	16
#define DS_HIDDEN	17
#define DS_ON		18
#define DS_HILITE	19
#define DS_EXIT		20
#define DS_CLOSE	21
#define DS_ALT		22
#define DC_BASE		24
#define DC_DISABLED	24
#define DC_HIDDEN	25
#define DC_ON		26
#define DC_HILITE	27
#define DC_ALT		30

#define DA_KEY		32
#define DA_KEY2		33
#define DA_CALL		34
#define DA_VAR		35
#define DA_W		36
#define DA_IMG		37
#define DA_COLOR	38
#define DA_TEXT		39
#define DA_POS		40
#define DA_CURSOR	41
#define DA_H		42
#define DA_TYPE		43
#define DA_PROC		44

/* item tags of the dlgadd lists (dlglist.c) */
#define DI_BUTTON	1
#define DI_RADIOGRP	2
#define DI_RADIO	3
#define DI_CHECK	4
#define DI_AREA		5
#define DI_TEXT		6
#define DI_KEY		7
#define DI_PROC		8

#define AM_HIT		(-DM_HIT)
#define AM_MARK		(-DM_PRESS)
#define AM_RUN		(-DM_RUN)

#define IMG(set, n)	((set) << 7 | (n))	/* DA_IMG: tile n of the library in group set (tiles.h) */
#define IMG_SET(i)	((i) >> 7)
#define IMG_NUM(i)	((i) & 127)
#define IMG_BUTTON	14
#define IMG_RADIO	16
#define IMG_CHECK	21
#define IMG_ON		1
#define IMG_DIM		2
#define IMG_LIT		3


struct dlgitem {
	WORD	(*di_proc)();		/* +0x00 */
	WORD	(*di_call)();		/* +0x04 */
	WORD	*di_var;		/* +0x08 */
	BYTE	*di_text;		/* +0x0C */
	WORD	di_y;			/* +0x10 */
	WORD	di_x;			/* +0x12 */
	WORD	di_cursor;		/* +0x14 */
	WORD	di_h;			/* +0x16 */
	WORD	di_w;			/* +0x18 */
	WORD	di_img;			/* +0x1A */
	BYTE	di_flag;		/* +0x1C */
	BYTE	di_key;			/* +0x1D */
	BYTE	di_key2;			/* +0x1E */
	BYTE	di_color;		/* +0x1F */
};


/* functions (moved here from the declarations repeated in the C sources) */
/* dlgbtn.c */
extern WORD dlgradg(), dlgbtn();
/* dlglist.c */
extern VOID dlgnew(), dlgadd(), dlgdraw(), dlgend(), DLItem(), dlgeach(), dlginit(), dlgterm();
extern WORD dlghit(), DLGet(), txtitem(), kbditem();
#ifndef DLGRUN_LONG
extern WORD dlgrun();		/* main.c reads its result as a LONG (DLGRUN_LONG) */
#endif
/* dlgproc.c */
extern WORD dlgproc();
extern VOID dlgbox();
/* dlgradio.c */
extern WORD dlgradio(), dlgchk(), dlgarea();
/* keymatch.c */
extern BYTE keymatch();

/* variables (moved here from the declarations repeated in the C sources) */
/* uninitialised (globals.c) */
extern struct dlgitem *dlgbase;
extern struct dlgitem dlgitems[NDLGITEM];	/* D:9706 the items */
extern WORD ndlg;			/* D:9A06 their number */
extern BYTE dlglive;			/* D:9A08 */
extern BYTE dlgdrwn;			/* D:9A09 */
extern LONG btntime;			/* D:9A0A auto-repeat deadline of a held button */
extern WORD (*dlgtype[])();

/* the direction pad of the Bridge and the terrain vehicle (bridge.c, o2_tv_handler.c): the position and size of each of
   its nine DI_AREA items, for the argument lists of dlgadd (AT, coords.h) */
#define PAD_NW		AT(6), AT(4), 22, 28
#define PAD_N		AT(6), AT(32), 22, 18
#define PAD_NE		AT(6), AT(50), 22, 26
#define PAD_W		AT(28), AT(4), 14, 28
#define PAD_CENTRE	AT(28), AT(32), 14, 18
#define PAD_E		AT(28), AT(50), 14, 26
#define PAD_SW		AT(42), AT(4), 24, 28
#define PAD_S		AT(42), AT(32), 24, 18
#define PAD_SE		AT(42), AT(50), 24, 26

#endif
