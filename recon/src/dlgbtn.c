/*
 * dlgbtn.c - two dialog item procedures: the push button and the radio group.
 *
 * Original: STARFLT.AGO hunk 0, C:0x15CDA..0x16246 (1388 bytes).  Omega counterpart: dlgbtn.c (same source).
 * Data of the module in the game: btntime (LONG, D:9A0A, bss) and two jump tables (code, after each function's bodies).
 *
 *   C:15CDA  dlgbtn   1006 bytes  push button: draw (tile + centred label), hit test (Trect), press (via dlgproc), auto-repeat
 *                     (message 7 calls di_call every 12 ticks while held)   (Ghidra: dlg_type_button)
 *   C:160C8  dlgradg   382 bytes  radio group: 0 select *di_var, 4 move the selection (message 26 to the old child, 18 to the
 *                     new, di_w and *di_var updated, di_call), 16..22/24..30 forwarded to the children   (dlg_type_radio_group)
 */
#include "sf.h"
#include "dlgitem.h"

extern struct dlgitem *dlgbase;
extern WORD dlgproc(), dlgradio();
extern VOID Tdraw(), Trect(), unscale(), scalrel(), scalexy(), prntat();
extern WORD scrhigh();
extern WORD strlen();
extern LONG timrd();

/* the toolkit's uninitialized data, in the image's order (D:9706..9A0E); used by dlglist.c */
struct dlgitem dlgitems[NDLGITEM];	/* D:9706 */
WORD ndlg;				/* D:9A06 */
BYTE dlglive;				/* D:9A08 */
BYTE dlgdrwn;				/* D:9A09 */
LONG btntime;				/* D:9A0A  auto-repeat deadline of a held button */

WORD dlgbtn(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	WORD r;
	WORD c;
	WORD r2;
	WORD c2;
	WORD hl;

	switch (action) {
	case DM_DRAW:
		item->di_flag |= DF_DRAWN;
		if (item->di_flag & DF_HIDDEN)
			return (0);
		if (item->di_flag & (DF_DISABLED | DF_HILITE))
			hl = 1;
		else
			hl = 0;
		if (item->di_img >= 0)
			Tdraw(item->di_y, item->di_x,
			    item->di_img ? IMG_SET(item->di_img) : 0,
			    (item->di_img ? IMG_NUM(item->di_img) : IMG_BUTTON) + hl);
		if (item->di_text) {
			if ((item->di_flag & DF_ALT) || item->di_img < 0)
				c = item->di_x;
			else {
				Trect(item->di_y, item->di_x,
				    item->di_img ? IMG_SET(item->di_img) : 0,
				    item->di_img ? IMG_NUM(item->di_img) : IMG_BUTTON,
				    &r, &c, &r2, &c2);
				unscale(0x1f40, 0x1f40, r, c, &r, &c);
				unscale(0x1f40 + r, 0x1f40 + c, r2, c2, &r2, &c2);
				scalrel(0, 0x1f40 + c, 0,
				    0xfa0 + (c2 >> 1) - strlen(item->di_text) * 2,
				    &r, &c);
			}
			scalexy(item->di_y, c, &r, &c);
			if (item->di_flag & DF_DISABLED) {
				if (item->di_color) {
					if (item->di_h)
						c2 = item->di_h;
					else
						c2 = (item->di_color & 0xf0) | 9;
				} else
					c2 = 0x19;
			} else {
				if (item->di_color)
					c2 = item->di_color;
				else
					c2 = TX_INVERSE;
			}
			if (hl) {
				if (scrhigh() >= 300)
					hl = 2;
			}
			prntat(r + hl, c, c2, item->di_text);
		}
		break;
	case DM_HIT:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		Trect(item->di_y, item->di_x,
		    item->di_img ? IMG_SET(item->di_img) : 0,
		    item->di_img ? IMG_NUM(item->di_img) : IMG_BUTTON,
		    &r, &c, &r2, &c2);
		return (r <= y && y < r2 && c <= x && x < c2);
	case DM_PRESS:
		if (item->di_flag & DF_ON)
			btntime = timrd();
		if (!(r = dlgproc(item, action, y, x)))
			btntime = 0;
		return (r);
	case DM_HOLD:
		if (btntime && btntime <= timrd()) {
			btntime = timrd() + 12;
			if (item->di_call)
				(*item->di_call)((WORD) (item - dlgbase));
		}
		break;
	case DM_RUN:
		if (btntime) {
			btntime = 0;
			break;
		}
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}

WORD dlgradg(item, action, y, x)
struct dlgitem *item;
WORD action;
WORD y;
WORD x;
{
	WORD i;

	switch (action) {
	case DM_INIT:
		if (item->di_var)
			i = *item->di_var;
		else
			i = 1;
		dlgradg(item, DM_RUN, i);
		break;
	case DM_RUN:
		if (y != item->di_w) {
			if (item->di_w)
				dlgradio(&item[item->di_w], 26);
			item->di_w = y;
			if (item->di_var)
				*item->di_var = y;
		}
		if (y)
			dlgradio(&item[y], 18);
		if (item->di_call)
			(*item->di_call)((WORD) (item - dlgbase));
		break;
	case DS_DISABLED:
	case DS_HIDDEN:
	case DS_ON:
	case DS_HILITE:
	case DS_EXIT:
	case DS_CLOSE:
	case DS_ALT:
	case DC_DISABLED:
	case DC_HIDDEN:
	case DC_ON:
	case DC_HILITE:
	case DC_ALT:
		for (i = 1; i <= item->di_h; i++)
			dlgradio(&item[i], action);
	default:
		return (dlgproc(item, action, y, x));
	}
	return (0);
}
