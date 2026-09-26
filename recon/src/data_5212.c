/*
 * data_5212.c - initialised data D:5212..5298, between two source files of the original (unit O1, in front of o1_comm_state).
 * Reconstructed from the original bytes; names from the references of the code and the notes/*_data.csv of the workers.
 */
#include "sf.h"

/* D:5212 1 bytes */
BYTE enc_move_delay = 0;

/* D:5213 1 bytes */
BYTE enc_move_phase = 0;

/* D:5214 2 bytes */
WORD repair_target = 0;

/* D:5216 2 bytes */
WORD heal_target = 0;

/* D:5218 14 bytes */
BYTE comp_item[14] = { 0, 0, 26, 96, 26, 101, 26, 100, 26, 97, 26, 98, 26, 99 };

/* D:5226 4 bytes */
LONG repair_next = 0;

/* D:522A 6 bytes - element ids a repair may ask for: 1 4 12 16 20 */
BYTE repair_items[6] = { 1, 4, 12, 16, 20, 0 };

/* D:5230 4 bytes */
LONG heal_next = 0;

/* D:5234 2 bytes - cleared by arena_init (unknown use) */
BYTE arenaflag[2] = { 0, 0 };

/* D:5236 2 bytes - cleared at the end of menu_options (unknown use) */
WORD end_code = 0;

/* D:5238 10 bytes - 3x3 direction to frame table (initialised data) */
BYTE dir_frame_tab[10] = { 6, 5, 4, 7, 0, 3, 0, 1, 2, 0 };

/* D:5242 12 bytes - base damage per laser class (initialised) */
WORD laser_dmg_tab[6] = { 0, 30, 70, 120, 170, 220 };

/* D:524E 14 bytes - base damage per missile class (initialised) */
WORD missile_dmg_tab[7] = { 0, 200, 400, 700, 1000, 1500, 4000 };

/* D:525C 4 bytes - enc_move_player: next allowed step */
LONG next_move_time = 0;

/* D:5260 4 bytes - enc_tick timer: laser flag reset */
LONG t_laser = 0;

/* D:5264 4 bytes - enc_tick timer: alien AI */
LONG t_ai = 0;

/* D:5268 4 bytes - enc_tick timer: shot movement */
LONG t_shots = 0;

/* D:526C 4 bytes - enc_tick timer: shield regeneration */
LONG t_regen = 0;

/* D:5270 2 bytes */
WORD player_mood = 0;

/* D:5272 2 bytes */
WORD cm_seen_b = 0;

/* D:5274 2 bytes - aliased: cm_ships (w16) */
WORD comm_d5274 = 1;

/* D:5276 1 bytes - bit mask of the races in the crew */
BYTE crew_races = 0;

/* D:5277 3 bytes */
BYTE crew_races_5277[3] = { 0, 0, 0 };

/* D:527A 1 bytes */
BYTE cm_ann_a = 0;

/* D:527B 1 bytes */
BYTE cm_ann_b = 0;

/* D:527C 1 bytes - set when the player fired */
BYTE flag = 0;

/* D:527D 2 bytes - set after a successful distress call */
BYTE comm_flag_527d[2] = { 0, 0 };

/* D:527F 1 bytes - conversation is over */
BYTE comm_ended = 0;

/* D:5280 8 bytes - vessels.dat read buffer (game_01404 'iapwr') */
BYTE vbuf[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

/* D:5288 16 bytes - reply delay ranges of the moods (10 20 | 10 15 | 5 10 | 4 7) (initialised) */
WORD mood_range[8] = { 10, 20, 10, 15, 5, 10, 4, 7 };
