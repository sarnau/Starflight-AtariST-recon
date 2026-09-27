/*
 * dlgproc.c - the dialog item frame and the base item procedure.
 *
 * Original: STARFLT.AGO hunk 0, C:0x157D6..0x15CDA (1284 bytes).  Omega counterpart: dlgproc.c (dlgbox, dlgproc; same source,
 * with small differences found by the verifier).  Data of this module in the game: dlgtype[] (D:2B1C, 7 item procedures) and
 * the jump table of dlgproc's switch (code, after the case bodies).
 *
 *   C:157D6  dlgbox   draw an item: its tile (di_img, or the caller's shape + state offset) and its label
 *                                                                      (Ghidra: dlg_box)
 *   C:1592E  dlgproc  the base item procedure every type falls back on (msg 1 mark drawn; 3 press-track; 4 run di_call;
 *                     5 key match; 16..22 set / 24..30 clear a flag bit; 32..44 set a field)      (dlg_proc)
 */
#include "sf.h"
#include "dlgitem.h"

extern struct dlgitem *dlgbase;
extern VOID Tdraw(), scalrel(), prntat();
extern BYTE keymatch(), msclick();
extern WORD dlgbtn(), dlgradg(), dlgradio(), dlgchk(), dlgarea(), txtitem(), kbditem();

WORD (*dlgtype[])() = {
	dlgbtn, dlgradg, dlgradio, dlgchk, dlgarea, txtitem, kbditem
};

VOID dlgbox(item, shape)
struct dlgitem *item;
WORD shape;
{
	WORD py;
	WORD px;
	WORD base;
	WORD ink;

	item->di_flag |= DF_DRAWN;
	if (item->di_flag & DF_HIDDEN)
		return;
	if (item->di_flag & DF_DISABLED)
		base = IMG_DIM;
	else {
		base = (item->di_flag & DF_HILITE) ? IMG_LIT : 0;
		if (item->di_flag & DF_ON)
			base += IMG_ON;
	}
	if (item->di_img >= 0)
		Tdraw(item->di_y, item->di_x,
		    item->di_img ? IMG_SET(item->di_img) : 0,
		    (item->di_img ? IMG_NUM(item->di_img) : shape) + base);
	if (item->di_text) {
		if (item->di_flag & DF_DISABLED) {
			if (item->di_color)
				ink = 9 | (item->di_color & 0xf0);
			else
				ink = 0x19;
		} else {
			if (item->di_color)
				ink = item->di_color;
			else
				ink = TX_INVERSE;
		}
		scalrel(item->di_y, item->di_x, 0, 0xfa6, &py, &px);
		prntat(py, px, ink, item->di_text);
	}
}

WORD dlgproc(item, msg, v)
struct dlgitem *item;
WORD msg;
union {
	struct { WORD hi, lo; } w;
	LONG l;
	WORD (*proc)();
	WORD *var;
	BYTE *text;
} v;
{
	WORD my;
	WORD mx;
	BYTE old;
	BYTE *t;
	BYTE hl;
	BYTE up;
	BYTE in;

	switch (msg) {
	case DM_DRAW:
		item->di_flag |= DF_DRAWN;
		break;
	case DM_PRESS:
		hl = (BYTE) -1;
		(*item->di_proc)(item, DS_HILITE);
		(*item->di_proc)(item, DM_DRAW);
		(*item->di_proc)(item, DM_HOLD);
		do {
			up = msclick(&my, &mx);
			in = (*item->di_proc)(item, DM_HIT, my, mx)
			    ? (BYTE) -1 : 0;
			if (hl != in) {
				hl = in;
				(*item->di_proc)(item,
				    hl ? DS_HILITE : DC_HILITE);
				(*item->di_proc)(item, DM_DRAW);
			}
			if (hl && !up)
				(*item->di_proc)(item, DM_HOLD);
		} while (!up);
		(*item->di_proc)(item, DC_HILITE);
		return (hl);
	case DM_KEY:
		if (item->di_flag & (DF_DISABLED | DF_HIDDEN))
			return (0);
		return (keymatch(item->di_key, v.w.hi) || keymatch(item->di_key2, v.w.hi));
	case DM_RUN:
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
		old = item->di_flag;
		item->di_flag |= 1 << (msg - DS_BASE);
		if (item->di_flag != old)
			item->di_flag &= ~DF_DRAWN;
		break;
	case DC_DISABLED:
	case DC_HIDDEN:
	case DC_ON:
	case DC_HILITE:
	case DC_ALT:
		old = item->di_flag;
		item->di_flag &= ~(1 << (msg - DC_BASE));
		if (item->di_flag != old)
			item->di_flag &= ~DF_DRAWN;
		break;
	case DA_KEY:
		item->di_key = v.w.hi;
		break;
	case DA_KEY2:
		item->di_key2 = v.w.hi;
		break;
	case DA_CALL:
		item->di_call = v.proc;
		break;
	case DA_VAR:
		item->di_var = v.var;
		break;
	case DA_W:
		item->di_w = v.w.hi;
		break;
	case DA_IMG:
		if (item->di_img != v.w.hi) {
			item->di_img = v.w.hi;
			item->di_flag &= ~DF_DRAWN;
		}
		break;
	case DA_COLOR:
		if (item->di_color != v.w.hi) {
			item->di_color = v.w.hi;
			item->di_flag &= ~DF_DRAWN;
		}
		break;
	case DA_TEXT:
		t = v.text;
		if (item->di_text != t) {
			item->di_text = t;
			item->di_flag &= ~DF_DRAWN;
		}
		break;
	case DA_POS:
		if (item->di_y != v.w.hi || item->di_x != v.w.lo) {
			item->di_y = v.w.hi;
			item->di_x = v.w.lo;
			item->di_flag &= ~DF_DRAWN;
		}
		break;
	case DA_CURSOR:
		item->di_cursor = v.w.hi;
		break;
	case DA_H:
		item->di_h = v.w.hi;
		break;
	case DA_TYPE:
		item->di_proc = dlgtype[v.w.hi - 1];
		break;
	case DA_PROC:
		item->di_proc = v.proc;
		break;
	}
	return (0);
}
