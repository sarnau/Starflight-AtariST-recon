/*
 * w13_gs.h - saved-game block (GS, D:A1CC) fields used by the overlay O00 (Starport) and its helpers.
 * The overlay code reads the block a4-relative at fixed offsets, so the fields are written here as macros on the array `gsdata'.
 * Offsets from analysis/30-game-architecture.md 7.2; see recon/notes/w13.md.
 */
#ifndef W13_GS_H
#define W13_GS_H
extern UBYTE gsdata[];			/* D:A1CC the 0x1C00-byte game state */
#define GSB(o)		(*(UBYTE *) &gsdata[o])
#define GSSB(o)		(*(BYTE *) &gsdata[o])
#define GSW(o)		(*(WORD *) &gsdata[o])
#define GSL(o)		(*(LONG *) &gsdata[o])
#define gs_msgnext	GSB(0x2a0)	/* Operations: record number of the next message */
#define gs_msghigh	GSB(0x2a1)	/* Operations: highest message record shown so far */
#define gs_sub		GSB(0x01)	/* Starport: current screen number (1..8) */
#define gs_engine	GSB(0x04)	/* engine class (0 = none); +5 condition (percent).  Likewise +6/+7 shield, +8/+9 armor (hull), */
#define gs_shield	GSB(0x06)	/* +0xA/+0xB missile, +0xC/+0xD laser; class 0..5, condition 0..100 */
#define gs_armor	GSB(0x08)
#define gs_missile	GSB(0x0a)
#define gs_laser	GSB(0x0c)
#define gs_pods		GSB(0x0e)	/* cargo pods (max 16) */
#define gs_commcond	GSB(0x0f)	/* communications condition */
#define GS_ARMORPTS	0x566		/* WORD armor points (full = class * 300) */
#define GS_SHIELDEN	0x568		/* WORD shield energy (full = class * class * 500) */
#define gs_sensors	GSB(0x56a)	/* sensors condition */
#define GS_CREW		0x22		/* 25 crew records of 0x16 bytes: name[15], 5 skills, vitality, race */
#define CR_SIZE		0x16
#define GS_SHIPNAME	0x10		/* ship name, 14 bytes */
#define GS_CREDITS	0x1e		/* LONG credits */
#define GS_POSTS	0x248		/* 6 WORDs: crew record offset per post */
#define gs_ntrans	GSB(0x29c)	/* number of bank transactions in the ring */
#define GS_TRANS	0x254		/* bank ring: 9 x 8 bytes {type, pad, WORD date, LONG amount} */
#define gs_tvlost	GSB(0x29d)	/* Terrain vehicle lost: pending supplemental evaluation (fine) */
#define gs_warned	GSB(0x56b)	/* first fine already warned */
#define gs_sunstable	GSB(0xb75)	/* sun-stable event: pays 500,000 MU once */
#define GS_EVAL		0xb76		/* 10 planet evaluation records (struct evalrec) */
#define GS_EVALDONE	0xc8e		/* bit array: planets already evaluated */

struct evalrec {			/* 0x1c bytes, GS+0xB76 (10 of them) */
	WORD	er_hazard;		/* +00 hazard mask: 1 heat 2 cold 4 gravity 8 storms 0x10 no oxygen 0x20 no water */
	WORD	er_rating;		/* +02 colonisation rating (<= 8: suitable, more: optimal) */
	BYTE	er_name[16];		/* +04 planet name */
	WORD	er_date;		/* +14 game date */
	UBYTE	er_x;			/* +16 system x (0 = record unused / done) */
	UBYTE	er_y;			/* +17 system y */
	UBYTE	er_orbit;		/* +18 orbit */
	BYTE	er_19;			/* +19 */
	WORD	er_index;		/* +1A planet number (bit in GS_EVALDONE) */
};
#endif
