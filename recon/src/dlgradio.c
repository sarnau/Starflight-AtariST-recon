/*
 * dlgradio.c - three dialog item procedures: radio button, check box and click area.
 *
 * Original: STARFLT.AGO hunk 0, C:0x16246..0x167B2 (1388 bytes).  Omega counterpart: dlgradio.c (same source).
 *
 *   C:16246  dlgradio  490 bytes  radio button: frame style 16, hit test on its image (Trect) or label box, press selects it
 *                      through its group (message 4 to dlgradg)                   (Ghidra: dlg_type_radio)
 *   C:16430  dlgchk    352 bytes  check box: frame style 21; toggles flag bit 4 and mirrors it into *di_var; 18 sets, 26 clears
 *                                                                                 (dlg_type_check)
 *   C:16590  dlgarea   546 bytes  click area: hit test over di_h by di_w; with DF_ALT the press tracks the mouse and the
 *                      di_call gets messages -2 (hit), -3 (mark) and -4 (run)     (dlg_type_area)
 *
 * They are entries 2, 3 and 4 of dlgtype[] (D:2B1C).  A radio button finds its group by walking back to the item whose
 * procedure is dlgtype[1] (dlgradg).
 */
#include "sf.h"
#include "dlgitem.h"

extern struct dlgitem *dlgbase;
extern WORD (*dlgtype[])();
extern WORD dlgproc(), dlgradg();
extern VOID dlgbox(), Trect(), unscale(), scalrel(), scalexy();
extern WORD strlen();
extern BYTE msclick();

WORD dlgradio(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	struct dlgitem *p;
	WORD r;
	WORD c;
	WORD r2;
	WORD c2;
	WORD n;

	switch (action) {
	case DM_DRAW:
		dlgbox(item, IMG_RADIO);
		break;
	case DM_HIT:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		if (item->di_img) {
			Trect(item->di_y, item->di_x, IMG_SET(item->di_img),
			    IMG_NUM(item->di_img), &r, &c, &r2, &c2);
			if (r <= y && y < r2 && c <= x && x < c2)
				return ((BYTE) -1);
		}
		scalexy(item->di_y, item->di_x, &r, &c);
		if (y < r || x < c)
			return (0);
		if (item->di_text)
			n = strlen(item->di_text);
		else
			n = 0;
		scalrel(r, c, 0xfa4, 0xfa8 + ((item->di_h + n) << 2), &r, &c);
		return (y < r && x < c);
	case DM_RUN:
		for (n = 0, p = item; p->di_proc != dlgtype[1]; p--)
			n++;
		dlgradg(p, DM_RUN, n);
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase));
		break;
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}

WORD dlgchk(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	switch (action) {
	case DM_INIT:
		if (item->di_var)
			dlgchk(item, *item->di_var ? DS_ON : DC_ON);
		break;
	case DM_DRAW:
		dlgbox(item, IMG_CHECK);
		break;
	case DM_HIT:
		return (dlgradio(item, DM_HIT, y, x));
	case DM_RUN:
		item->di_flag ^= DF_ON;
		item->di_flag &= ~DF_DRAWN;
		if (item->di_var)
			*item->di_var = (item->di_flag & DF_ON) ? 1 : 0;
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase));
		break;
	case DS_ON:
		item->di_flag |= DF_ON;
		item->di_flag &= ~DF_DRAWN;
		if (item->di_var)
			*item->di_var = 1;
		break;
	case DC_ON:
		item->di_flag &= ~(DF_ON | DF_DRAWN);
		if (item->di_var)
			*item->di_var = 0;
		break;
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}

WORD dlgarea(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	WORD r;
	WORD c;
	WORD sel;
	WORD hit;
	BYTE on;
	BYTE now;

	switch (action) {
	case DM_HIT:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		unscale(item->di_y, item->di_x, y, x, &r, &c);
		if (r >= 0 && r < item->di_h && c >= 0 && c < item->di_w) {
			if ((item->di_flag & DF_ALT) && item->di_call) {
				if (!(*item->di_call)(AM_HIT, y, x))
					break;
			}
			return ((BYTE) -1);
		}
		break;
	case DM_PRESS:
		if (!(item->di_flag & DF_ALT))
			return ((BYTE) -1);
		on = 0;
		r = y;
		c = x;
		sel = -1;
		do {
			if (item->di_call) {
				hit = (*item->di_call)(AM_HIT, r, c);
				if (sel < 0)
					sel = hit;
				now = (hit == sel) ? (BYTE) -1 : 0;
			} else
				now = dlgarea(item, 2, r, c) ? (BYTE) -1 : 0;
			if (on != now) {
				if (item->di_call)
					(*item->di_call)(AM_MARK, sel, (WORD) on);
				on = now;
			}
		} while (!msclick(&r, &c));
		if (on && item->di_call)
			(*item->di_call)(AM_RUN, sel);
		return (on);
	case DM_RUN:
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase), y, x);
		break;
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}
