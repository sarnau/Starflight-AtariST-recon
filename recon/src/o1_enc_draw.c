/*
 * o1_enc_draw.c - drawing the encounter arena: the ships, the plasma bolts and the laser beams.
 *
 * Original: O01.OVL hunk 3, O1:0x1041E..0x109AC (1422 bytes, seven functions, two jump tables).
 * The ship sprites are tiles of group 2 chosen by the zoom (1, 2, 4): the player's ship shows frame heading + 1 / + 0x1f / + 0x30,
 * an alien frame + 0xa / + 0x28 / + 0x39; a plasma bolt is tile 0x43 / 0x45 / 0x47, erased with 0x42 / 0x44 / 0x46.
 *
 *   O1:1041E  shipblink   draw the player's ship (skipped every other call while the D:D36C mode blinks it)  (Ghidra: enc_fn_1041e_o1)
 *   O1:104CC  alienspr    draw one alien ship sprite by zoom and frame                                       (enc_fn_104cc_o1)
 *   O1:1055C  drawshot    draw a projectile at an arena position: a bolt sprite (kind 6) or a dot            (enc_draw_shot)
 *   O1:10628  eraseshot   the burst (STARS_ERASE) where a finished projectile of any class ends             (enc_erase_shot)
 *   O1:106AE  drawships   draw the player and all alien ships                                                 (enc_draw_all_ships)
 *   O1:1073E  stepdir     move (x, y) by 2 / zoom in a heading 1..8 (1 = up right, clockwise)                (enc_step_by_dir)
 *   O1:1082A  beams       laser beams: the player's shot at the target (D:D39E) and the flagged aliens' shots (D:D384[i])
 *                                                                                                            (combat_fn_1082a_o1)
 */
#include "sf.h"
#include "enc.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "gs.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

/* data moved here from the data-only modules of the relink */
/* D:5E58 2 bytes */
BYTE blinktog = -1;

extern BYTE blinktog;		/* D:5E58 */

extern VOID stepdir(), alienspr(), shipblink();

VOID shipblink()
{
	blinktog = !blinktog;
	if (ship_cloak && blinktog)
		return;
	switch (zoom) {
	case ZOOM_NEAR:
		Tblit(AT(36), AT(40), TG_MAP, heading + STARS_SHIP, TB_MASKED);
		break;
	case ZOOM_MID:
		Tblit(AT(36), AT(40), TG_MAP, heading + STARS_SHIP_M, TB_MASKED);
		break;
	case ZOOM_FAR:
		Tblit(AT(36), AT(40), TG_MAP, heading + STARS_SHIP_S, TB_MASKED);
		break;
	}
}

VOID alienspr(x, y, frame)
WORD x, y;
BYTE frame;
{
	switch (zoom) {
	case ZOOM_NEAR:
		Tblit(y, x, TG_MAP, frame + STARS_ALIEN, TB_MASKED);
		break;
	case ZOOM_MID:
		Tblit(y, x, TG_MAP, frame + STARS_ALIEN_M, TB_MASKED);
		break;
	case ZOOM_FAR:
		Tblit(y, x, TG_MAP, frame + STARS_ALIEN_S, TB_MASKED);
		break;
	}
}

VOID drawshot(x, y, colour, kind)
WORD x, y;
BYTE colour, kind;
{
	enc2scr(&x, &y);
	if (kind == MISSILE_PLASMA) {
		switch (zoom) {
		case ZOOM_NEAR:
			Tblit(y, x, TG_MAP, STARS_PLASMA, TB_MASKED);
			break;
		case ZOOM_MID:
			Tblit(y, x, TG_MAP, STARS_PLASMA_M, TB_MASKED);
			break;
		case ZOOM_FAR:
			Tblit(y, x, TG_MAP, STARS_PLASMA_S, TB_MASKED);
			break;
		}
	} else {
		scalexy(y, x, &y, &x);
		fillrec(y, x, y + 1, x + 1, colour);
	}
}

VOID eraseshot(x, y)
WORD x, y;
{
	enc2scr(&x, &y);
	switch (zoom) {
	case ZOOM_NEAR:
		Tblit(y, x, TG_MAP, STARS_ERASE, TB_MASKED);
		break;
	case ZOOM_MID:
		Tblit(y, x, TG_MAP, STARS_ERASE_M, TB_MASKED);
		break;
	case ZOOM_FAR:
		Tblit(y, x, TG_MAP, STARS_ERASE_S, TB_MASKED);
		break;
	}
}

VOID drawships()
{
	BYTE i, dir;
	WORD x, y;

	shipblink();
	for (i = 1; i <= nalien; i++) {
		x = arena[i].ar_x;
		y = arena[i].ar_y;
		enc2scr(&x, &y);
		dir = arena[i].ar_dir;
		alienspr(x, y, dir);
	}
}

VOID stepdir(px, py, dir)
WORD *px, *py;
WORD dir;
{
	BYTE s;

	s = 2 / zoom;
	switch (dir) {
	case HEAD_NE:
		*px += s;
		*py -= s;
		break;
	case HEAD_E:
		*px += s;
		break;
	case HEAD_SE:
		*px += s;
		*py += s;
		break;
	case HEAD_S:
		*py += s;
		break;
	case HEAD_SW:
		*px -= s;
		*py += s;
		break;
	case HEAD_W:
		*px -= s;
		break;
	case HEAD_NW:
		*px -= s;
		*py -= s;
		break;
	case HEAD_N:
		*py -= s;
		break;
	}
}

VOID beams()
{
	BYTE i;
	WORD x, y, sx, sy;

	if (target_slot > 0) {
		x = arena[target_slot].ar_x;
		y = arena[target_slot].ar_y;
		enc2scr(&x, &y);
		sx = AT(40);
		sy = AT(36);
		stepdir(&sx, &sy, heading);
		drwline(sy, sx, y, x, CLR_BLUE);
		target_slot = 0;
	}
	for (i = 1; i <= nalien; i++) {
		if (al_state[i]) {
			x = arena[i].ar_x;
			y = arena[i].ar_y;
			sx = AT(40);
			sy = AT(36);
			if (al_state[i] == 1) {
				sx += (rand(3) - 1) * 5;
				sy += (rand(3) - 1) * 5;
			}
			enc2scr(&x, &y);
			stepdir(&x, &y, arena[i].ar_dir);
			drwline(y, x, sy, sx, CLR_RED);
			al_state[i] = 0;
		}
	}
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:5E59 1 bytes */
BYTE enc_draw_pad = 0;
