/*
 * o1_enc_draw.c - drawing the encounter arena: the ships, the plasma bolts and the laser beams.
 *
 * Original: O01.OVL hunk 3, O1:0x1041E..0x109AC (1422 bytes, seven functions, two jump tables).  Worker w17.
 * The ship sprites are tiles of group 2 chosen by the zoom (1, 2, 4): the player's ship shows frame heading + 1 / + 0x1f / + 0x30,
 * an alien frame + 0xa / + 0x28 / + 0x39; a plasma bolt is tile 0x43 / 0x45 / 0x47, erased with 0x42 / 0x44 / 0x46.
 *
 *   O1:1041E  shipblink   draw the player's ship (skipped every other call while the D:D36C mode blinks it)  (Ghidra: enc_fn_1041e_o1)
 *   O1:104CC  alienspr    draw one alien ship sprite by zoom and frame                                       (enc_fn_104cc_o1)
 *   O1:1055C  drawshot    draw a projectile at an arena position: a bolt sprite (kind 6) or a dot            (enc_draw_shot)
 *   O1:10628  eraseshot   erase a plasma bolt                                                                (enc_erase_shot)
 *   O1:106AE  drawships   draw the player and all alien ships                                                 (enc_draw_all_ships)
 *   O1:1073E  stepdir     move (x, y) by 2 / zoom in a heading 1..8 (1 = up right, clockwise)                (enc_step_by_dir)
 *   O1:1082A  beams       laser beams: the player's shot at the target (D:D39E) and the flagged aliens' shots (D:D384[i])
 *                                                                                                            (combat_fn_1082a_o1)
 */
#include "sf.h"
#include "o1_enc.h"

/* data moved here from the data-only modules of the relink */
/* D:5E58 2 bytes */
BYTE blinktog = -1;

extern BYTE blinktog;		/* D:5E58 */
extern BYTE ship_cloak;		/* D:D36C */
extern BYTE al_state[];		/* D:D384  per ship: 1 = it fires at the player (jittered beam), 2 = beam without jitter */
extern WORD target_slot;		/* D:D39E  the target slot of the player's shot */

extern VOID Tblit(), scalexy(), fillrec(), drwline();
extern WORD rand();
extern VOID enc2scr(), stepdir(), alienspr(), shipblink();

VOID shipblink()
{
	blinktog = !blinktog;
	if (ship_cloak && blinktog)
		return;
	switch (zoom) {
	case 1:
		Tblit(0x1f64, 0x1f68, 2, heading + 1, 2);
		break;
	case 2:
		Tblit(0x1f64, 0x1f68, 2, heading + 0x1f, 2);
		break;
	case 4:
		Tblit(0x1f64, 0x1f68, 2, heading + 0x30, 2);
		break;
	}
}

VOID alienspr(x, y, frame)
WORD x, y;
BYTE frame;
{
	switch (zoom) {
	case 1:
		Tblit(y, x, 2, frame + 0xa, 2);
		break;
	case 2:
		Tblit(y, x, 2, frame + 0x28, 2);
		break;
	case 4:
		Tblit(y, x, 2, frame + 0x39, 2);
		break;
	}
}

VOID drawshot(x, y, colour, kind)
WORD x, y;
BYTE colour, kind;
{
	enc2scr(&x, &y);
	if (kind == 6) {
		switch (zoom) {
		case 1:
			Tblit(y, x, 2, 0x43, 2);
			break;
		case 2:
			Tblit(y, x, 2, 0x45, 2);
			break;
		case 4:
			Tblit(y, x, 2, 0x47, 2);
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
	case 1:
		Tblit(y, x, 2, 0x42, 2);
		break;
	case 2:
		Tblit(y, x, 2, 0x44, 2);
		break;
	case 4:
		Tblit(y, x, 2, 0x46, 2);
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
	case 1:
		*px += s;
		*py -= s;
		break;
	case 2:
		*px += s;
		break;
	case 3:
		*px += s;
		*py += s;
		break;
	case 4:
		*py += s;
		break;
	case 5:
		*px -= s;
		*py += s;
		break;
	case 6:
		*px -= s;
		break;
	case 7:
		*px -= s;
		*py -= s;
		break;
	case 8:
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
		sx = 0x1f68;
		sy = 0x1f64;
		stepdir(&sx, &sy, heading);
		drwline(sy, sx, y, x, 6);
		target_slot = 0;
	}
	for (i = 1; i <= nalien; i++) {
		if (al_state[i]) {
			x = arena[i].ar_x;
			y = arena[i].ar_y;
			sx = 0x1f68;
			sy = 0x1f64;
			if (al_state[i] == 1) {
				sx += (rand(3) - 1) * 5;
				sy += (rand(3) - 1) * 5;
			}
			enc2scr(&x, &y);
			stepdir(&x, &y, arena[i].ar_dir);
			drwline(y, x, sy, sx, 2);
			al_state[i] = 0;
		}
	}
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:5E59 1 bytes */
BYTE data_5e59 = 0;
