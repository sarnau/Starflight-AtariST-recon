/*
 * o2_creature_f.c - the creature generator: gait, crawling and rolling styles, the locomotion words.
 *
 * Original: O02.OVL code, O2:0xBB1E..0xC0BA (1436 bytes, string constants in the data segment: +S).  The bsr.b in gen_locomotion
 * to set_mobile_sessile shows these functions are one source file.
 *
 *   O2:0BB1E  pick_gait          walking / hopping / jumping / leaping and the speed class by gravity index (1..6)   (Ghidra: creature_pick_gait)
 *   O2:0BE4E  pick_crawl_style   crawling / oozing / creeping / gait by the limb word                                (creature_pick_crawl_style)
 *   O2:0BFAE  pick_roll_style    rolling / slithering / moving by body shape (no feet), else the crawl style           (creature_pick_roll_style)
 *   O2:0C03E  set_mobile_sessile crawling when mobile, else sessile                                                  (creature_set_mobile_sessile)
 *   O2:0C088  gen_locomotion     by niche set_mobile_sessile or pick_roll_style                                       (creature_gen_locomotion)
 */
#include "w20_creature.h"

extern struct wplanet *curplanet;
extern WORD rand2(), stricmp(), min();
extern BYTE niche_test();
extern VOID Error();

VOID pick_gait(sp, grav)
struct species *sp;
BYTE grav;
{
	BYTE roll;

	roll = rand2(100);
	switch (grav) {
	case 1:
		if (roll < 5) {
			sp->sp_speed = 7;
			sp->sp_loco = " walking";
		} else if (roll < 15) {
			sp->sp_speed = 8;
			sp->sp_loco = " hopping";
		} else if (roll < 45) {
			sp->sp_speed = 9;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = 10;
			sp->sp_loco = " leaping";
		}
		break;
	case 2:
		if (roll < 10) {
			sp->sp_speed = 7;
			sp->sp_loco = " walking";
		} else if (roll < 25) {
			sp->sp_speed = 8;
			sp->sp_loco = " hopping";
		} else if (roll < 55) {
			sp->sp_speed = 9;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = 10;
			sp->sp_loco = " leaping";
		}
		break;
	case 3:
		if (roll < 15) {
			sp->sp_speed = 7;
			sp->sp_loco = " walking";
		} else if (roll < 35) {
			sp->sp_speed = 8;
			sp->sp_loco = " hopping";
		} else if (roll < 65) {
			sp->sp_speed = 9;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = 10;
			sp->sp_loco = " leaping";
		}
		break;
	case 4:
		if (roll < 35) {
			sp->sp_speed = 7;
			sp->sp_loco = " walking";
		} else if (roll < 65) {
			sp->sp_speed = 8;
			sp->sp_loco = " hopping";
		} else if (roll < 85) {
			sp->sp_speed = 9;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = 10;
			sp->sp_loco = " leaping";
		}
		break;
	case 5:
		if (roll < 45) {
			sp->sp_speed = 7;
			sp->sp_loco = " walking";
		} else if (roll < 75) {
			sp->sp_speed = 8;
			sp->sp_loco = " hopping";
		} else if (roll < 95) {
			sp->sp_speed = 9;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = 10;
			sp->sp_loco = " leaping";
		}
		break;
	case 6:
		if (roll < 55) {
			sp->sp_speed = 7;
			sp->sp_loco = " walking";
		} else if (roll < 85) {
			sp->sp_speed = 8;
			sp->sp_loco = " hopping";
		} else if (roll < 95) {
			sp->sp_speed = 9;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = 10;
			sp->sp_loco = " leaping";
		}
		break;
	default:
		Error("Gravity index: %d \n", grav);
		break;
	}
}

VOID pick_crawl_style(sp)
struct species *sp;
{
	BYTE g;

	if (stricmp(sp->sp_limb, " tentacle")) {
		sp->sp_speed = 4;
		sp->sp_loco = " crawling";
	} else if (stricmp(sp->sp_limb, " pseudopod")) {
		sp->sp_speed = 1;
		sp->sp_loco = " oozing";
	} else if (stricmp(sp->sp_limb, " cilia")) {
		sp->sp_speed = 2;
		sp->sp_loco = " creeping";
	} else if (stricmp(sp->sp_limb, " leg")) {
		g = min(curplanet->wp_temp / 100, 5) + 1;
		pick_gait(sp, g);
	} else if (!*sp->sp_limb) {
		if (stricmp(sp->sp_shape, " spherical")) {
			sp->sp_speed = 5;
			sp->sp_loco = " rolling";
		} else if (stricmp(sp->sp_shape, " bilateral")) {
			sp->sp_speed = 3;
			sp->sp_loco = " slithering";
		} else {
			sp->sp_speed = 6;
			sp->sp_loco = " moving";
		}
	}
}

VOID pick_roll_style(sp)
struct species *sp;
{
	if (!sp->sp_feet) {
		if (stricmp(sp->sp_shape, " spherical")) {
			sp->sp_speed = 5;
			sp->sp_loco = " rolling";
		} else if (stricmp(sp->sp_shape, " bilateral")) {
			sp->sp_speed = 3;
			sp->sp_loco = " slithering";
		} else {
			sp->sp_speed = 6;
			sp->sp_loco = " moving";
		}
	} else
		pick_crawl_style(sp);
}

VOID set_mobile_sessile(sp)
struct species *sp;
{
	if (stricmp(sp->sp_loco, " mobile")) {
		sp->sp_speed = 4;
		sp->sp_loco = " crawling";
	} else {
		sp->sp_speed = 0;
		sp->sp_loco = " sessile";
	}
}

VOID gen_locomotion(sp)
struct species *sp;
{
	if (niche_test(sp->sp_niche))
		set_mobile_sessile(sp);
	else
		pick_roll_style(sp);
}
