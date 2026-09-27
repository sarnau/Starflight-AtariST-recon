/*
 * dlglist.c - the dialog item list: label and key items, set-up, the builder, drawer and loop every screen calls, the
 * poll and the item accessors.
 *
 * Original: STARFLT.AGO hunk 0, C:0x167B2..0x170CA (2328 bytes).  Omega has this as two files, dlglist.c and dlgpoll.c; in
 * Starflight it is one module: dlgrun's call of dlgpoll is a `bsr.b' (same-file call, resolved by the assembler), and the
 * Omega-only dlgstart is missing.  Strings: "To many dialog items", "not in dialog in DLDialog", "DLItem index %d/%d invalid".
 *
 *   C:167B2  txtitem   65  item type 6: text label, prntat(y, x, colour, text, h)                    (Ghidra: dlg_type_label)
 *   C:16842  kbditem  110  item type 7: passes key message 5 to its callback                         (dlg_type_key)
 *   C:168B0  dlginit   20  dlglive = dlgdrwn = 0; btntime = 0                                        (dlg_init)
 *   C:168C4  dlgterm    8  empty                                                                     (dlg_term)
 *   C:168CC  dlgnew    30  dlgbase = dlgitems; ndlg = 0; dlglive = -1; dlgdrwn = 0                   (dlg_new)
 *   C:168EA  dlgadd   724  variadic builder of 32-byte items: tags 1..8 open an item of type dlgtype[tag-1], 16..22 set /
 *                          24..27,30 clear a flag bit, 32..42 store a field, 0 ends                  (dlg_add)
 *   C:16BBE  dlgdraw  112  initialize the items once, then draw those not yet drawn (or all)         (dlg_draw)
 *   C:16C2E  dlgrun   126  dialog loop: dlgpoll until an item is chosen, or idle() returns >= 0      (dlg_run)
 *   C:16CAC  dlgpoll  522  one pass: draw, hit-test the mouse (msg 2), on a click press (3) and run (4); pointer tile;
 *                          then offer a key (msg 5), highlight, draw, run(-1), unhighlight           (dlg_poll)
 *   C:16EB6  dlghit   172  hit-test only, set the pointer tile; no callers                           (dlg_hit)
 *   C:16F62  dlgend    32  message 6 to every item; dlglive = 0                                      (dlg_end)
 *   C:16F82  DLItem   128  message to one item, range-checked                                        (dlg_item)
 *   C:17002  dlgeach   78  message to items first..last                                              (dlg_each)
 *   C:17050  DLGet    122  read flag bit (tags 16..22) or di_w (36) of an item                       (dlg_get)
 *
 * Data (defined in dlgbtn.c): dlgitems[24] (D:9706), ndlg (D:9A06), dlglive (9A08), dlgdrwn (9A09), btntime (9A0A); dlgbase
 * (D:D044) is a pointer defined elsewhere, dlgtype[] is dlgproc.c's.
 */
#include "sf.h"
#include "dlgitem.h"

#define DI_BUTTON	1
#define DI_RADIOGRP	2
#define DI_RADIO	3
#define DI_CHECK	4
#define DI_AREA		5
#define DI_TEXT		6
#define DI_KEY		7
#define DI_PROC		8

extern struct dlgitem dlgitems[];
extern struct dlgitem *dlgbase;
extern WORD ndlg;
extern BYTE dlglive;
extern BYTE dlgdrwn;
extern LONG btntime;
extern WORD (*dlgtype[])();

extern WORD dlgproc();
extern VOID prntat(), Error(), memset(), setshow(), Bell(), Tmouse(), moudef();
extern WORD getmous(), kbget();
extern BYTE kbstat();
extern VOID mspos();

WORD txtitem(item, msg, y, x)
struct dlgitem *item;
WORD msg;
WORD y;
WORD x;
{
	switch (msg) {
	case DM_DRAW:
		item->di_flag |= DF_DRAWN;
		if (item->di_flag & DF_HIDDEN)
			return (0);
		prntat(item->di_y, item->di_x,
		    item->di_color ? item->di_color : TX_INVERSE,
		    item->di_text, item->di_h);
		break;
	default:
		return (dlgproc(item, msg, y, x));
	}
	return (0);
}

WORD kbditem(item, msg, y, x)
struct dlgitem *item;
WORD msg;
WORD y;
WORD x;
{
	if (msg == DM_KEY && item->di_call
	    && !(item->di_flag & (DF_DISABLED | DF_HIDDEN))) {
		return ((*item->di_call)((WORD) (item - dlgbase), y));
	} else if (msg == DM_RUN)
		return (0);
	return (dlgproc(item, msg, y, x));
}

VOID dlginit()
{
	dlglive = dlgdrwn = 0;
	btntime = 0L;
}

VOID dlgterm()
{
}

VOID dlgnew()
{
	dlgbase = dlgitems;
	ndlg = 0;
	dlglive = (BYTE) -1;
	dlgdrwn = 0;
}

VOID dlgadd(tag)
WORD tag;
{
	struct dlgitem *item;
	WORD *ap;

	ap = &tag;
	item = dlgbase + ndlg - 1;
	while ((BYTE) -1) {
		switch (tag = *ap++) {
		case DI_BUTTON:
		case DI_RADIOGRP:
		case DI_RADIO:
		case DI_CHECK:
		case DI_AREA:
		case DI_TEXT:
		case DI_KEY:
		case DI_PROC:
			if (ndlg >= NDLGITEM) {
				Error("To many dialog items");
				return;
			}
			ndlg++;
			item++;
			memset(item, sizeof(struct dlgitem), 0);
			if (tag == DI_PROC)
				item->di_proc = *((LONG *) ap)++;
			else {
				item->di_proc = dlgtype[tag - 1];
				if (tag == DI_RADIOGRP)
					item->di_h = *ap++;
				else if (tag == DI_KEY)
					item->di_call = *((LONG *) ap)++;
				else {
					item->di_y = *ap++;
					item->di_x = *ap++;
					if (tag == DI_AREA) {
						item->di_h = *ap++;
						item->di_w = *ap++;
					} else
						item->di_text = *((LONG *) ap)++;
				}
			}
			break;
		case DS_DISABLED:
		case DS_HIDDEN:
		case DS_ON:
		case DS_HILITE:
		case DS_EXIT:
		case DS_CLOSE:
		case DS_ALT:
			item->di_flag |= 1 << (tag - DS_BASE);
			break;
		case DC_DISABLED:
		case DC_HIDDEN:
		case DC_ON:
		case DC_HILITE:
		case DC_ALT:
			item->di_flag &= ~(1 << (tag - DS_BASE));
			break;
		case DA_KEY:
			item->di_29 = *ap++;
			break;
		case DA_KEY2:
			item->di_30 = *ap++;
			break;
		case DA_CALL:
			item->di_call = *((LONG *) ap)++;
			break;
		case DA_VAR:
			item->di_var = *((LONG *) ap)++;
			break;
		case DA_W:
			item->di_w = *ap++;
			break;
		case DA_IMG:
			item->di_img = *ap++;
			break;
		case DA_COLOR:
			item->di_color = *ap++;
			break;
		case DA_TEXT:
			item->di_text = *((LONG *) ap)++;
			break;
		case DA_POS:
			item->di_y = *ap++;
			item->di_x = *ap++;
			break;
		case DA_CURSOR:
			item->di_cursor = *ap++;
			break;
		case DA_H:
			item->di_h = *ap++;
			break;
		case 0:
			return;
		}
	}
}

VOID dlgdraw(all)
BYTE all;
{
	struct dlgitem *item;
	WORD i;

	if (!dlgdrwn) {
		dlgeach(0, ndlg - 1, DM_INIT);
		dlgdrwn = (BYTE) -1;
	}
	for (i = 0, item = dlgbase; i < ndlg; i++, item++)
		if (all || !(item->di_flag & DF_DRAWN))
			(*item->di_proc)(item, DM_DRAW);
}

WORD dlgrun(arg, idle)
LONG arg;
WORD (*idle)();
{
	WORD r;

	if (!dlglive)
		Error("not in dialog in DLDialog");
	else if (!dlgdrwn) {
		dlgeach(0, ndlg - 1, DM_INIT);
		dlgdrwn = (BYTE) -1;
	}
	while ((BYTE) -1) {
		if ((r = dlgpoll()) >= 0)
			return (r);
		if (idle && (r = (*idle)()) >= 0)
			return (r);
	}
}

WORD dlgpoll()
{
	struct dlgitem *p;
	WORD i;
	WORD y;
	WORD x;
	WORD k;

	setshow((BYTE) -1);
	dlgdraw(0);
	k = getmous(7, &y, &x);
	for (i = 0, p = dlgbase;
	     i < ndlg && !(*p->di_proc)(p, DM_HIT, y, x); i++, p++)
		;
	if (k) {
		if (i < ndlg) {
			if ((*p->di_proc)(p, DM_PRESS, y, x)) {
				(*p->di_proc)(p, DM_RUN, y, x);
				if (p->di_flag & (DF_EXIT | DF_CLOSE)) {
					if (p->di_flag & DF_CLOSE)
						dlgend();
					return (i);
				}
				p->di_flag &= ~DF_DRAWN;
			}
		} else
			Bell();
	}
	if (i < ndlg) {
		if (p->di_cursor)
			k = p->di_cursor;
		else
			k = 1;
	} else
		k = 2;
	if (k >= 0)
		Tmouse(0, k);
	else
		moudef(0L);
	if (kbstat()) {
		k = kbget();
		for (i = 0, p = dlgbase;
		     i < ndlg && !(*p->di_proc)(p, DM_KEY, k); i++, p++)
			;
		if (i < ndlg) {
			(*p->di_proc)(p, DS_HILITE);
			(*p->di_proc)(p, DM_DRAW);
			(*p->di_proc)(p, DM_RUN, -1);
			(*p->di_proc)(p, DC_HILITE);
			if (p->di_flag & (DF_EXIT | DF_CLOSE)) {
				if (p->di_flag & DF_CLOSE)
					dlgend();
				return (i);
			}
		} else
			Bell();
	}
	return (-1);
}

WORD dlghit()
{
	struct dlgitem *p;
	WORD y;
	WORD x;
	WORD i;
	WORD k;

	mspos(&y, &x);
	for (i = 0, p = dlgbase;
	     i < ndlg && !(*p->di_proc)(p, DM_HIT, y, x); i++, p++)
		;
	if (i < ndlg) {
		if (p->di_cursor)
			k = p->di_cursor;
		else
			k = 1;
	} else {
		k = 2;
		i = -1;
	}
	if (k >= 0)
		Tmouse(0, k);
	else
		moudef(0L);
	return (i);
}

VOID dlgend()
{
	dlgeach(0, ndlg - 1, DM_END);
	dlglive = 0;
}

VOID DLItem(idx, a, b, c)
WORD idx;
WORD a;
WORD b;
WORD c;
{
	if (!dlglive)
		return;
	if (idx < 0 || idx >= ndlg) {
		Error("DLItem index %d/%d invalid", idx, ndlg);
		return;
	}
	(*(dlgbase + idx)->di_proc)(dlgbase + idx, a, b, c);
}

VOID dlgeach(first, last, a, b, c)
WORD first;
WORD last;
WORD a;
WORD b;
WORD c;
{
	if (dlglive)
		while (first <= last) {
			(*(dlgbase + first)->di_proc)(dlgbase + first, a, b, c);
			first++;
		}
}

WORD DLGet(idx, tag)
WORD idx;
WORD tag;
{
	switch (tag) {
	case DS_DISABLED:
	case DS_HIDDEN:
	case DS_ON:
	case DS_HILITE:
	case DS_EXIT:
	case DS_CLOSE:
	case DS_ALT:
		return (((dlgbase + idx)->di_flag & (1 << (tag - DS_BASE)))
		    ? -1 : 0);
	case DA_W:
		return ((dlgbase + idx)->di_w);
	}
	return (0);
}
