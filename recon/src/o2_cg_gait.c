/*
 * o2_cg_gait.c - the creature generator: the locomotion word and speed class (plants; animals by limb word, legs by gravity, limbless by body shape).
 *
 * Original: O02.OVL code, O2:0xBB1E..0xC0BA (1436 bytes, string constants in the data segment: +S).  The bsr.b in gen_locomotion
 * to set_plant_locomotion shows these functions are one source file.
 *
 *   O2:0BB1E  pick_gait          walking / hopping / jumping / leaping and the speed class by gravity index (1..6)   (Ghidra: creature_pick_gait)
 *   O2:0BE4E  pick_limb_locomotion  by the limb word: crawling / oozing / creeping / pick_gait (leg); no limb: by body shape   (creature_pick_crawl_style)
 *   O2:0BFAE  pick_animal_locomotion  no limbs (sp_limbn 0): rolling / slithering / moving by body shape, else pick_limb_locomotion   (creature_pick_roll_style)
 *   O2:0C03E  set_plant_locomotion  plants: " crawling" (speed 4) when " mobile", else " sessile" (speed 0)   (creature_set_mobile_sessile)
 *   O2:0C088  gen_locomotion     sp_loco and sp_speed: set_plant_locomotion for plants, else pick_animal_locomotion   (creature_gen_locomotion)
 */
#include "creature.h"
#include "sys.h"
#include "txt.h"
#include "bridge.h"


VOID pick_gait(sp, grav)
struct species *sp;
BYTE grav;
{
	BYTE roll;

	roll = rand2(100);
	switch (grav) {
	case 1:
		if (roll < 5) {
			sp->sp_speed = GAIT_WALKING;
			sp->sp_loco = " walking";
		} else if (roll < 15) {
			sp->sp_speed = GAIT_HOPPING;
			sp->sp_loco = " hopping";
		} else if (roll < 45) {
			sp->sp_speed = GAIT_JUMPING;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = GAIT_LEAPING;
			sp->sp_loco = " leaping";
		}
		break;
	case 2:
		if (roll < 10) {
			sp->sp_speed = GAIT_WALKING;
			sp->sp_loco = " walking";
		} else if (roll < 25) {
			sp->sp_speed = GAIT_HOPPING;
			sp->sp_loco = " hopping";
		} else if (roll < 55) {
			sp->sp_speed = GAIT_JUMPING;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = GAIT_LEAPING;
			sp->sp_loco = " leaping";
		}
		break;
	case 3:
		if (roll < 15) {
			sp->sp_speed = GAIT_WALKING;
			sp->sp_loco = " walking";
		} else if (roll < 35) {
			sp->sp_speed = GAIT_HOPPING;
			sp->sp_loco = " hopping";
		} else if (roll < 65) {
			sp->sp_speed = GAIT_JUMPING;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = GAIT_LEAPING;
			sp->sp_loco = " leaping";
		}
		break;
	case 4:
		if (roll < 35) {
			sp->sp_speed = GAIT_WALKING;
			sp->sp_loco = " walking";
		} else if (roll < 65) {
			sp->sp_speed = GAIT_HOPPING;
			sp->sp_loco = " hopping";
		} else if (roll < 85) {
			sp->sp_speed = GAIT_JUMPING;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = GAIT_LEAPING;
			sp->sp_loco = " leaping";
		}
		break;
	case 5:
		if (roll < 45) {
			sp->sp_speed = GAIT_WALKING;
			sp->sp_loco = " walking";
		} else if (roll < 75) {
			sp->sp_speed = GAIT_HOPPING;
			sp->sp_loco = " hopping";
		} else if (roll < 95) {
			sp->sp_speed = GAIT_JUMPING;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = GAIT_LEAPING;
			sp->sp_loco = " leaping";
		}
		break;
	case 6:
		if (roll < 55) {
			sp->sp_speed = GAIT_WALKING;
			sp->sp_loco = " walking";
		} else if (roll < 85) {
			sp->sp_speed = GAIT_HOPPING;
			sp->sp_loco = " hopping";
		} else if (roll < 95) {
			sp->sp_speed = GAIT_JUMPING;
			sp->sp_loco = " jumping";
		} else {
			sp->sp_speed = GAIT_LEAPING;
			sp->sp_loco = " leaping";
		}
		break;
	default:
		Error("Gravity index: %d \n", grav);
		break;
	}
}

VOID pick_limb_locomotion(sp)
struct species *sp;
{
	BYTE grav;

	if (stricmp(sp->sp_limb, " tentacle")) {
		sp->sp_speed = GAIT_CRAWLING;
		sp->sp_loco = " crawling";
	} else if (stricmp(sp->sp_limb, " pseudopod")) {
		sp->sp_speed = GAIT_OOZING;
		sp->sp_loco = " oozing";
	} else if (stricmp(sp->sp_limb, " cilia")) {
		sp->sp_speed = GAIT_CREEPING;
		sp->sp_loco = " creeping";
	} else if (stricmp(sp->sp_limb, " leg")) {
		grav = min(curplanet->pl_mass / 100, 5) + 1;
		pick_gait(sp, grav);
	} else if (!*sp->sp_limb) {
		if (stricmp(sp->sp_shape, " spherical")) {
			sp->sp_speed = GAIT_ROLLING;
			sp->sp_loco = " rolling";
		} else if (stricmp(sp->sp_shape, " bilateral")) {
			sp->sp_speed = GAIT_SLITHERING;
			sp->sp_loco = " slithering";
		} else {
			sp->sp_speed = GAIT_MOVING;
			sp->sp_loco = " moving";
		}
	}
}

VOID pick_animal_locomotion(sp)
struct species *sp;
{
	if (!sp->sp_limbn) {
		if (stricmp(sp->sp_shape, " spherical")) {
			sp->sp_speed = GAIT_ROLLING;
			sp->sp_loco = " rolling";
		} else if (stricmp(sp->sp_shape, " bilateral")) {
			sp->sp_speed = GAIT_SLITHERING;
			sp->sp_loco = " slithering";
		} else {
			sp->sp_speed = GAIT_MOVING;
			sp->sp_loco = " moving";
		}
	} else
		pick_limb_locomotion(sp);
}

VOID set_plant_locomotion(sp)
struct species *sp;
{
	if (stricmp(sp->sp_loco, " mobile")) {
		sp->sp_speed = GAIT_CRAWLING;
		sp->sp_loco = " crawling";
	} else {
		sp->sp_speed = GAIT_SESSILE;
		sp->sp_loco = " sessile";
	}
}

VOID gen_locomotion(sp)
struct species *sp;
{
	if (niche_is_plant(sp->sp_niche))
		set_plant_locomotion(sp);
	else
		pick_animal_locomotion(sp);
}
