/*
 * data_100e.c - initialised data D:100E..106E, between two source files of the original (unit C, in front of game_vars).
 * Reconstructed from the original bytes; names from the references of the code and the notes/*_data.csv of the workers.
 */
#include "sf.h"

/* D:100E 12 bytes */
BYTE cargo_invtab[12] = { 0, 0, 1, 1, 0, 0, 0, 1, 2, 0, 4, 3 };

/* D:101A 60 bytes */
BYTE cargo_show[60] = { 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 1, 1 };

/* D:1056 1 bytes - initial 0; if set the two pad dialog items 1..2 are disabled in the cargo screens */
BYTE cargo_flag1056 = 0;

/* D:1057 1 bytes - cargo screen layout flag: -1 transfer screen / 0 trade depot (initial 0) */
BYTE cargo_dlgmode = 0;

/* D:1058 2 bytes */
BYTE cargo_scroll[2] = { 0, 0 };

/* D:105A 2 bytes - current cargo list pane (set to 2 in the cargo dialog) */
WORD cargo_hilrow = 0;

/* D:105C 2 bytes - ship_fuel_tick hour counter: every 8th tick calls ov1_03dbe */
BYTE fuel_counter[2] = { 0, 0 };

/* D:105E 2 bytes - creature database arena allocated */
BYTE creature_db_ready[2] = { 0, 0 };

/* D:1060 1 bytes - artifact flash phase toggled by planet_artifact_flash (0/1) */
BYTE flash_state = 0;

/* D:1061 1 bytes - Cargo requested from the Bridge (also w11 req_cargo) */
BYTE want_cargo = 0;

/* D:1062 1 bytes - Ship's Log mode active */
BYTE log_active = 0;

/* D:1063 1 bytes - Options requested (also w11 req_options) */
BYTE want_options = 0;

/* D:1064 1 bytes - hull heat escalation 0..4 (ship_hull_heat_damage); non-zero = "computer overheated" (Select Site / Descend refuse); w9 flag_1064 */
BYTE heat_level = 0;

/* D:1065 1 bytes - counts 0..3 between the heat messages; w9 flag_1065 */
BYTE heat_wait = 0;

/* D:1066 2 bytes - side panel 0 STATUS 1 doctor 2 engineer 3 ISS picture 4 planet map 5 sensor; also w9/w11 side_panel */
BYTE panel_kind[2] = { 0, 0 };

/* D:1068 2 bytes - comm action selected by the conversation menu entries (4 hail/distress 8 statement.. 9 posture 10 topic 11 yes/no); w9 word_1068 */
WORD comm_kind = -1;

/* D:106A 2 bytes - menu to select next in bridge_idle_cb / -1 none (set to -1 by bridge_end_comm and after use) */
WORD comm_pending = -1;

/* D:106C 2 bytes - argument of the comm action (menu item); w9 word_106c */
WORD comm_arg = -1;
