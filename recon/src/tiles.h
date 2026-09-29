/*
 * tiles.h - the tiles the code draws, by library (Tdraw, Tblit, Trect, Tmouse, TPallette and a dialog item's DA_IMG).
 *
 * A tile is (group, number): the group is the slot a library is loaded into (TG_ALWAYS .. TG_PICTURE, gfx.h), the number
 * its place in that library; tile 0 of most libraries is the palette.  Names are per library: TG_SCREEN holds STARPORT.TLB
 * in the Starport and SHIP.TLB on the Bridge and the surface, TG_MAP STARS.TLB on the Bridge and ICONS.TLB on the surface,
 * and TG_ALWAYS holds CREDITS.TLB during the intro.  Every tile is shown in docs/assets.md (recon/tools/asset_gallery.py).
 */
#ifndef TILES_H
#define TILES_H

/* ALWAYS.TLB */
#define AL_PALETTE	0
#define AL_POINTER	1		/* the pointing hand */
#define AL_GRAB		2		/* the grabbing hand */
#define AL_BUSY		3		/* the hourglass */
#define AL_BLANK	4		/* an empty pointer: the mouse is hidden */
#define AL_CENTRE	5		/* the pointers of the direction pads (Bridge, terrain vehicle) and the Galactic Map's */
#define AL_ARROW_NE	6		/* scroll areas: the circle of the pad's centre, then the arrows clockwise from NE */
#define AL_ARROW_E	7
#define AL_ARROW_SE	8
#define AL_ARROW_S	9
#define AL_ARROW_SW	10
#define AL_ARROW_W	11
#define AL_ARROW_NW	12
#define AL_ARROW_N	13
#define AL_A		26		/* the letters 'A' .. 'Z' (tiletext) */
#define AL_OPTIONS	52		/* the options button, 53 lit */
#define AL_FRAME	54		/* the full-screen frame */
#define AL_UP		55		/* the arrow buttons, each followed by its lit tile */
#define AL_DOWN		57
#define AL_YES		63		/* the YES / NO pointers */
#define AL_NO		64
#define AL_ROUND	21		/* the round radio buttons (IMG_CHECK's set: 16 are the square ones) */

/* CREDITS.TLB (in TG_ALWAYS during the intro) */
#define CRED_PALETTE	0
#define CRED_STARS	1		/* the starfield */
#define CRED_EA		2		/* "Electronic Arts presents" */
#define CRED_MICROMAGIC	3		/* "a MicroMagic adaptation" */
#define CRED_BINARY	4		/* "of a game by Binary Systems" */
#define CRED_TITLE_PALETTE 5
#define CRED_TITLE	6		/* the title picture */
#define CRED_PLANET	7		/* the turning planet, 8 frames */

/* SHIP.TLB (TG_SCREEN on the Bridge and the surface) */
#define SHIP_SCREEN	0		/* the Bridge screen */
#define SHIP_BAR	1		/* the wide bar button, 2 lit */
#define SHIP_WINDOW	3		/* the view window's frame */
#define SHIP_PALETTE	4		/* the palettes by planet class: SHIP_PALETTE + class - 1 (class 0 as 1) */
#define SHIP_CHECK	9		/* the small check box */
#define SHIP_GAUGE	14		/* the shield / armor gauge */
#define SHIP_BUTTON	15		/* the button, 16 lit */
#define SHIP_DONE	17		/* the upright DONE button, 18 lit */

/* STARS.TLB (TG_MAP on the Bridge) */
#define STARS_PALETTE	0
#define STARS_SHIP	1		/* the ship by heading 1..8: + heading, full size */
#define STARS_ALIEN	10		/* an alien ship's frames: + frame, full size */
#define STARS_STATION	19		/* the long button of a crew station */
#define STARS_SHIP_M	31		/* the same at half size */
#define STARS_ALIEN_M	40
#define STARS_SHIP_S	48		/* and at a quarter */
#define STARS_ALIEN_S	57
#define STARS_ERASE	66		/* a shot taken back, full / half / quarter size */
#define STARS_ERASE_M	68
#define STARS_ERASE_S	70
#define STARS_PLASMA	67		/* a Plasma Bolt, full / half / quarter size */
#define STARS_PLASMA_M	69
#define STARS_PLASMA_S	71
#define STARS_WRECK	74		/* the scan of a wreck */
#define STARS_BLINK	72		/* a star of the hyperspace view, two blink frames */

/* ICONS.TLB (TG_MAP on the surface); each icon at full size and IC_SMALL further on at the small scale */
/* the walking creature icons, sp_icon (creature_gen_icon, o2_cg_gen.c) */
#define IC_PLANT_LARGE	0		/* plants of size class 7..8, one of two by a coin toss, */
#define IC_PLANT_LARGE2	1
#define IC_PLANT_MEDIUM	2		/* 4..6, */
#define IC_PLANT_MEDIUM2 3
#define IC_PLANT_SMALL	4		/* 1..3 */
#define IC_PLANT_SMALL2	5
#define IC_ANIMAL_ELONGATED 6		/* bilateral animals without limbs, of " elongated" build, */
#define IC_ANIMAL_LIMBLESS 7		/* of any other build; */
#define IC_ANIMAL_1LIMB	8		/* with one limb, */
#define IC_ANIMAL_2LIMBS 9		/* two, */
#define IC_ANIMAL_4LIMBS 10		/* three or four, */
#define IC_ANIMAL_MANYLIMBS 11		/* more */
#define IC_RADIAL	12		/* radial or spherical: no limbs, */
#define IC_RADIAL_1LIMB	13		/* one, */
#define IC_RADIAL_LIMBS	14		/* more */
#define IC_IRREGULAR	15		/* amorphous or irregular: no limbs, */
#define IC_IRREGULAR_LIMBS 16		/* limbs */
#define IC_FLYING	17		/* a flying creature */
#define IC_FLOATING	18		/* a floating creature */
#define IC_DEAD		19		/* a dead creature */
#define IC_SPECIMEN	20		/* a specimen */
#define IC_MINERAL	21		/* a mineral deposit (blank) */
#define IC_ITEM		22		/* an item, a message */
#define IC_RUIN_RECENT	23		/* a recent ruin (odd kinds), */
#define IC_RUIN_ANCIENT	24		/* an ancient one (even kinds) */
#define IC_TV		25		/* the landed ship, at its map position (the ICON KEY's "Ship") */
#define IC_TV_CREW	26		/* the terrain vehicle, the crew in it */
#define IC_ENDURIUM	27		/* a deposit of Endurium (mineral kind 6) */
#define IC_CREW		30		/* the crew on foot */
#define IC_SMALL	32
#define IC_ZOOM_OUT	64		/* the buttons of the surface screen, each followed by its lit tile */
#define IC_ZOOM_IN	66
#define IC_KEY		68		/* the icon key ("?") */
#define IC_PICKUP	70		/* automatic pick-up */

/* STARPORT.TLB (TG_SCREEN in the Starport) */
#define PORT_TABS	5		/* the tabs of the personnel file */
#define PORT_SHIP_PALETTE 6
#define PORT_SHIP	7		/* the ship, and what the Ship Configuration adds to it */
#define PORT_SHIP_MISSILES 8
#define PORT_SHIP_LASER	9
#define PORT_SHIP_SHIELD 10
#define PORT_SHIP_POD1	11		/* the cargo pods, one tile each */
#define PORT_OPS_PALETTE 27
#define PORT_LOGO	28		/* the Interstel logo */
#define PORT_CONCOURSE_PALETTE 29
#define PORT_CONCOURSE	30		/* the concourse */
#define PORT_ASTRONAUT	31		/* the walker: standing, then the eight headings HEAD_NE .. HEAD_N */
#define PORT_ASTRONAUT_STEP 9		/* + this: the same nine, the second walking frame */
#define PORT_LIGHT	49		/* the six lights of the concourse, lit (+0 Trade Depot, +1 Operations, +2 Personnel,
				   +3 Crew Assignment, +4 Bank, +5 Ship Configuration; +0 / 2 / 4 blink together), */
#define PORT_LIGHT_DIM	55		/* and dark */
#define PORT_BAY	61		/* the Docking Bay's floor, lit */

/* LAUNCH.TLB (TG_LAUNCH) */
#define LAUNCH_PALETTE	0
#define LAUNCH_WARNING	1		/* the airlock doors: "WARNING" */
#define LAUNCH_AIRLOCK	2		/*                    "AIRLOCK" */
#define LAUNCH_DIGIT	3		/* the countdown '1' .. '5', large */
#define LAUNCH_DIGIT_S	8		/* and small */
#define LAUNCH_DOT	13

/* a race's picture or the medal (TG_PICTURE) */
#define PIC_PALETTE	0
#define PIC_IMAGE	1		/* the portrait */
#define PIC_SHIP	2		/* a race's ship silhouettes for the scan, then the same scanned */
#define PIC_SCOUT	PIC_SHIP	/* the silhouettes: scout, */
#define PIC_TRANSPORT	(PIC_SHIP + 1)	/* transport, */
#define PIC_WARSHIP	(PIC_SHIP + 2)	/* warship */

/* JUNK.TLB: the scans of the ships without a library of their own, each followed by its scanned picture */
#define JUNK_UHLEK	0		/* the two Uhlek ships (scanned: + 3) */
#define JUNK_UHLEK2	2
#define JUNK_DERELICT	6
#define JUNK_ENTERPRIZE	8

#endif
