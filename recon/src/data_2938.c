/*
 * data_2938.c - initialised data D:2938..2AD4, between two source files of the original (unit C, in front of grpmem).
 * Reconstructed from the original bytes; names from the references of the code and the notes/*_data.csv of the workers.
 */
#include "sf.h"

extern VOID comm_elowan_ask_fuel_need(), comm_elowan_msg_elan_destroyed(), comm_elowan_msg_thrynn_aboard(), comm_elowan_msg_thrynn_ally(), comm_police_security_check(), comm_police_seize_assets(), comm_thrynn_msg_elowan_aboard(), comm_thrynn_msg_elowan_ally(), comm_thrynn_offer_buy_artifact(), comm_thrynn_offer_buy_plutonium(), comm_thrynn_offer_shield_device(), comm_veloxi_ask_egg(), comm_veloxi_ask_focusing_stone(), comm_veloxi_demand_tribute();

/* D:2938 141 bytes */
BYTE *police_msg_code[] = {
	"Okay, buddy. Let's see your security code.",
	"Our apologies captain, there's been some kind of mistake. You may go. Have a safe voyage."
};

/* D:29C5 1 bytes */
BYTE data_29c5 = 0;

/* D:29C6 16 bytes */
VOID (*script_elowan[])() = { comm_elowan_msg_elan_destroyed, comm_elowan_msg_thrynn_aboard, comm_elowan_msg_thrynn_ally, comm_elowan_ask_fuel_need };

/* D:29D6 4 bytes */
BYTE data_29d6[4] = { 0, 0, 0, 0 };

/* D:29DA 20 bytes */
VOID (*script_thrynn[])() = { comm_thrynn_msg_elowan_aboard, comm_thrynn_msg_elowan_ally, comm_thrynn_offer_buy_plutonium, comm_thrynn_offer_buy_artifact, comm_thrynn_offer_shield_device };

/* D:29EE 4 bytes */
BYTE data_29ee[4] = { 0, 0, 0, 0 };

/* D:29F2 12 bytes */
VOID (*script_veloxi[])() = { comm_veloxi_ask_egg, comm_veloxi_ask_focusing_stone, comm_veloxi_demand_tribute };

/* D:29FE 4 bytes */
BYTE data_29fe[4] = { 0, 0, 0, 0 };

/* D:2A02 8 bytes */
VOID (*script_police[])() = { comm_police_security_check, comm_police_seize_assets };

/* D:2A0A 4 bytes */
BYTE data_2a0a[4] = { 0, 0, 0, 0 };

/* D:2A0E 14 bytes - minimum temperature per planet kind (initial values 0 1 50 90 110 1000 101) */
BYTE tmin[14] = { 0, 1, 0, 50, 0, 90, 0, 110, 3, 232, 0, 101, 0, 100 };

/* D:2A1C 14 bytes - maximum temperature per planet kind (initial 50 90 110 1000 10000 102 101) */
BYTE tmax[14] = { 0, 50, 0, 90, 0, 110, 3, 232, 39, 16, 0, 102, 0, 101 };

/* D:2A2A 7 bytes - pg_pick_a table for average zone class 5 (initial 00 07 09 0a 0b 0c 0d) */
BYTE pick_a5[7] = { 0, 7, 9, 10, 11, 12, 13 };

/* D:2A31 7 bytes - pg_pick_a table for the other classes (initial 00 05 05 05 06 07 08) */
BYTE pick_a7[7] = { 0, 5, 5, 5, 6, 7, 8 };

/* D:2A38 5 bytes - pg_pick_a table for average zone class 0 (initial 00 01 02 03 04) */
BYTE pick_a0[5] = { 0, 1, 2, 3, 4 };

/* D:2A3D 7 bytes - pg_pick_b table for class 5 (initial 0e 15 16 0c 07 0d 00) */
BYTE pick_b5[7] = { 14, 21, 22, 12, 7, 13, 0 };

/* D:2A44 9 bytes - pg_pick_b table for the other classes (initial 0f 10 11 0f 12 13 14 00 0f) */
BYTE pick_b7[9] = { 15, 16, 17, 15, 18, 19, 20, 0, 15 };

/* D:2A4D 5 bytes - pg_pick_b table for class 0 (initial 0e 0c 07 06 00) */
BYTE pick_b0[5] = { 14, 12, 7, 6, 0 };

/* D:2A52 2 bytes - site cursor: keyboard offset in map columns (Right/Left keys); cleared at the start of the selection */
WORD kbdx = 0;

/* D:2A54 2 bytes - site cursor: keyboard offset in map rows (Up/Down keys) */
WORD kbdy = 0;

/* D:2A56 2 bytes - site cursor: map cell column drawn last (initial 24) */
WORD oldx = 24;

/* D:2A58 2 bytes - site cursor: map cell row drawn last (initial 12) */
WORD oldy = 12;

/* D:2A5A 2 bytes - site cursor: map cell column now (scratch) */
WORD newx = 24;

/* D:2A5C 2 bytes - site cursor: map cell row now (scratch) */
WORD newy = 12;

/* D:2A5E 8 bytes - seed of the local LCG lseed = lseed*0x7abd+0x1b0f (initial 0xFFFB) */
UWORD lseed[4] = { 65531, 1546, 270, 1280 };

/* D:2A66 48 bytes - terrain palette rows: 6 planet classes x 8 colours (elevation level 0..7) */
BYTE paltab[48] = { 15, 14, 13, 12, 11, 4, 10, 1, 7, 15, 14, 13, 12, 11, 10, 1, 7, 15, 14, 13, 12, 11, 10, 1, 15, 14, 13, 12, 11, 10, 4, 1, 7, 15, 14, 13, 12, 11, 10, 1, 14, 14, 14, 14, 14, 14, 14, 14 };

/* D:2A96 10 bytes - midpoint displacement range per recursion depth of the planet map (5f 3c 27 19 0f 09 05 03 01 01) */
BYTE spread[10] = { 95, 60, 39, 25, 15, 9, 5, 3, 1, 1 };

/* D:2AA0 8 bytes - the same for the acre grid (22 14 0d 09 06 06 06 00) */
BYTE acrespread[8] = { 34, 20, 13, 9, 6, 6, 6, 0 };

/* D:2AA8 2 bytes - round robin counter of the single-acre cache slots 4..7 (initial 0) */
WORD nextcnt = 0;

/* D:2AAA 4 bytes */
BYTE drvmap[4] = { 0, 0, 0, 0 };

/* D:2AAE 2 bytes */
BYTE msgdepth[2] = { 0, 0 };

/* D:2AB0 2 bytes */
BYTE msggrp[2] = { 255, 255 };

/* D:2AB2 10 bytes */
BYTE msgy[10] = { 39, 12, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:2ABC 10 bytes */
BYTE msgx[10] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:2AC6 10 bytes */
BYTE msgclr[10] = { 255, 255, 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:2AD0 2 bytes */
BYTE msgbeepf[2] = { 255, 0 };

/* D:2AD2 2 bytes */
BYTE sndguard[2] = { 2, 0 };
