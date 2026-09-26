/*
 * w7_gs.h - the saved-game block "GS" (D:A1CC, 0x1C00 bytes) and other globals shared by the w7 modules.
 * The game addresses the block's first fields directly (a4-relative), the rest through the accessors gsptr/gsgetl/gssetl
 * (C:6D08/6D54/6D6A).  Offsets from the block start; see analysis/30-game-architecture.md 7.2.
 */
#ifndef W7_GS_H
#define W7_GS_H
#include "sf.h"

extern BYTE gs_mode;		/* +0x00 D:A1CC main mode / resume target */
extern BYTE gs_sub;		/* +0x01 D:A1CD sub-screen */
extern BYTE gs_walkx;		/* +0x02 D:A1CE starport walker x */
extern BYTE gs_walky;		/* +0x03 D:A1CF walker y */
extern BYTE gs_engine;		/* +0x04 D:A1D0 engine class */
extern BYTE gs_engcond;		/* +0x05 D:A1D1 engine condition */
extern BYTE gs_shield;		/* +0x06 D:A1D2 shield class */
extern BYTE gs_armor;		/* +0x08 D:A1D4 armor class */
extern BYTE gs_missile;		/* +0x0A D:A1D6 missile class */
extern BYTE gs_hullcond;	/* +0x09 D:A1D5 armor/hull condition */
extern BYTE gs_laser;		/* +0x0C D:A1D8 laser class */
extern BYTE gs_pods;		/* +0x0E D:A1DA cargo pods */
extern BYTE gs_commcond;	/* +0x0F D:A1DB communications condition */
#endif
